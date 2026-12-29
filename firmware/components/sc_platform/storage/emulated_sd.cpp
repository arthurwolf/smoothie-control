// Emulation only: the "SD card" is a host directory served over UART1, multiplexed with the debug protocol (QEMU's esp32s3 machine wires only two UARTs), exposed to the
// application as a regular VFS mount. QEMU's Espressif fork has no SPI SD-card controller model, and the staged
// content tree (tens of MB) does not fit QEMU's 16 MB flash, so this replaces the SDSPI/FAT stack as a whole.
#include "sc_platform/emulated_sd.hpp"
#include "sdkconfig.h"
#if CONFIG_SC_BOARD_EMULATED
#include <driver/uart.h>
#include <dirent.h>
#include <fcntl.h>
#include <esp_log.h>
#include <esp_flash.h>
#include <esp_timer.h>
#include <esp_vfs.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <cerrno>
#include <cstring>
#include <algorithm>
#include "sc_platform/emulated_link.hpp"
#include "sc_platform/emulated_overlay.hpp"
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <vector>
namespace smoothie_control::platform {
namespace {
constexpr uart_port_t port = UART_NUM_1;
constexpr size_t chunk = 4096;
enum Op : uint8_t { op_open = 1, op_close, op_read, op_write, op_seek, op_fstat, op_stat, op_unlink, op_rename, op_mkdir, op_rmdir, op_list, op_fsync, op_space, op_fcntl, op_fetch };
constexpr size_t reply_page_bytes = emulated_link::page_bytes;
std::mutex lock;
bool installed = false;
struct Listing {
    DIR marker;  // first member so a Listing* is a DIR* for the VFS
    // One type byte and one NUL-terminated name per entry, as on the wire.
    std::vector<uint8_t> entries;
    const emulated_overlay::Index::Offsets *children = nullptr;
    size_t next = 0;
    dirent entry{};
};
// The scheduler can collect debug commands while a worker waits for card
// data. Never make a nonblocking debug read wait for the worker's UART timeout.
std::mutex queue_lock, tx_lock, pump_lock;
emulated_link::Receiver receiver;
void pump(TickType_t wait) {
    std::unique_lock<std::mutex> pump_guard(pump_lock, std::defer_lock);
    if (!wait) {
        if (!pump_guard.try_lock()) return;
    } else {
        pump_guard.lock();
        std::lock_guard<std::mutex> guard(queue_lock);
        if (receiver.ready()) return;
    }
    uint8_t buffer[256];
    const int n = uart_read_bytes(port, buffer, sizeof(buffer), wait);
    if (n <= 0) return;
    std::lock_guard<std::mutex> guard(queue_lock);
    receiver.feed(buffer, size_t(n));
}

bool read_reply(emulated_link::Reply& reply) {
    // A loaded build host can take more than five seconds to schedule QEMU.
    const int64_t deadline = esp_timer_get_time() + 30000000;
    for (;;) {
        {
            std::lock_guard<std::mutex> guard(queue_lock);
            if (receiver.ready()) return receiver.take(reply);
        }
        if (esp_timer_get_time() > deadline) return false;
        pump(pdMS_TO_TICKS(10));
    }
}
bool open_link() {
    if (installed)
        return true;
    if (!uart_is_driver_installed(port)) {
        uart_config_t config{};
        config.baud_rate = 2000000;
        config.data_bits = UART_DATA_8_BITS;
        config.parity = UART_PARITY_DISABLE;
        config.stop_bits = UART_STOP_BITS_1;
        config.source_clk = UART_SCLK_DEFAULT;
        if (uart_driver_install(port, 8192, 8192, 0, nullptr, 0) != ESP_OK || uart_param_config(port, &config) != ESP_OK ||
            uart_set_pin(port, 17, 18, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK)
            return false;
    }
    // A reply with no data is 13 wire bytes. Deliver even a short final
    // fragment without relying on the emulated UART's idle interrupt.
    if (uart_set_rx_full_threshold(port, 1) != ESP_OK)
        return false;
    installed = true;
    return true;
}
void put32(std::vector<uint8_t> &b, uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * i))); }
uint32_t get32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }
// Read-only flash overlay ("content" partition, built by tools/pack_emulated_content.py): the serial link carries only a few
// KB/s, so bulk SD content (interface packages, shared screens, fonts) is read straight from flash. Paths found here shadow
// the host card for stat, directory listing and read-only open; everything else (config, selection records, writes) still
// goes to the host. Writable entries are indexed for directory listing, but their bytes and metadata always come
// from the host so the flash copy cannot shadow a committed write after guest reset.
using RomEntry = emulated_overlay::Entry;
emulated_overlay::Index rom_index;
// Fixed by partitions/qemu-16mb.csv. The partition API is unusable here: in QEMU the PSRAM mapping leaves no virtual
// address range for its table mmap, so the flash is read directly.
constexpr uint32_t rom_partition_offset = 0x620000;
uint32_t rom_flash_offset = rom_partition_offset;  // adjusted by rom_load if QEMU's flash view is shifted
esp_err_t rom_read_direct(uint32_t offset, void *dst, size_t size) {
    // QEMU's flash read returns the data shifted by two bytes and, in every 64-byte stretch of the read (counted from the
    // read start), zeroes the first two (runs 78 and 80 raw dumps). Read 64 bytes at a time and keep the 62 valid ones.
    alignas(4) uint8_t block[64];
    auto *out = static_cast<uint8_t *>(dst);
    while (size) {
        const size_t take = size < 62 ? size : 62;
        const esp_err_t status = esp_flash_read(nullptr, block, rom_flash_offset + offset, sizeof(block));
        if (status != ESP_OK)
            return status;
        std::memcpy(out, block + 2, take);
        out += take;
        offset += uint32_t(take);
        size -= take;
    }
    return ESP_OK;
}
constexpr int rom_fd_base = 0x80; // the ESP-IDF VFS keeps the per-driver fd in 8 bits (256 arrived as 0), so ROM fds live in 128..255
struct RomHandle {
    bool open = false;
    RomEntry entry{};
    uint32_t position = 0;
};
std::vector<RomHandle> rom_handles;
std::mutex rom_lock;
// esp_flash_read asserts when its caller's stack is not in internal RAM (it disables the cache), and the emulated
// storage worker's stack lives in PSRAM: a small internal-stack helper task performs the flash reads for every caller.
struct RomRequest {
    uint32_t offset;
    void *dst;
    size_t size;
    esp_err_t status;
    SemaphoreHandle_t done;
};
QueueHandle_t rom_requests = nullptr;
std::mutex rom_helper_lock;
// Only one caller can be waiting under rom_helper_lock. Keep its signal
// alongside the permanently resident worker instead of allocating per read.
SemaphoreHandle_t rom_done = nullptr;
void rom_helper_task(void *) {
    for (;;) {
        RomRequest *request = nullptr;
        if (xQueueReceive(rom_requests, &request, portMAX_DELAY) != pdTRUE)
            continue;
        request->status = rom_read_direct(request->offset, request->dst, request->size);
        xSemaphoreGive(request->done);
    }
}
esp_err_t rom_read(uint32_t offset, void *dst, size_t size) {
    std::lock_guard<std::mutex> guard(rom_helper_lock);
    if (!rom_done) {
        rom_done = xSemaphoreCreateBinary();
        if (!rom_done) return ESP_ERR_NO_MEM;
    }
    if (!rom_requests) {
        rom_requests = xQueueCreate(1, sizeof(RomRequest *));
        if (!rom_requests)
            return ESP_ERR_NO_MEM;
        if (xTaskCreate(rom_helper_task, "sc_emu_rom", 4096, nullptr, 3, nullptr) != pdPASS) {
            // Never publish a queue without a consumer: subsequent reads must
            // retry initialization instead of waiting forever on that queue.
            vQueueDelete(rom_requests);
            rom_requests = nullptr;
            return ESP_ERR_NO_MEM;
        }
    }
    RomRequest request{offset, dst, size, ESP_OK, rom_done};
    RomRequest *pointer = &request;
    if (xQueueSend(rom_requests, &pointer, portMAX_DELAY) != pdTRUE) return ESP_FAIL;
    // The helper uses this stack frame until it signals completion.
    while (xSemaphoreTake(rom_done, portMAX_DELAY) != pdTRUE) {}
    return request.status;
}
void rom_load() {
    std::lock_guard<std::mutex> guard(rom_lock);
    if (rom_index.ready()) return;
    uint8_t header[16] = {};
    const esp_err_t header_status = rom_read(0, header, sizeof(header));
    if (header_status != ESP_OK || std::memcmp(header, "SCROFS1\0", 8) != 0) {
        ESP_LOGW("sc_emu_sd", "content flash region holds no overlay image (read %s, first bytes %02x %02x %02x %02x); all SD reads go over the serial link",
                 esp_err_to_name(header_status), header[0], header[1], header[2], header[3]);
        return;
    }
    const uint32_t count = get32(header + 8);
    const uint32_t index_bytes = get32(header + 12);
    if (!emulated_overlay::Index::valid_size(count, index_bytes)) return;
    std::vector<uint8_t> index(index_bytes);
    if (rom_read(sizeof(header), index.data(), index_bytes) != ESP_OK ||
        !rom_index.load(std::move(index), count)) return;
    ESP_LOGW("sc_emu_sd", "flash overlay: %u entries, %u index bytes", unsigned(count), unsigned(index_bytes));
}
void rom_fill_stat(const RomEntry &entry, struct stat *st) {
    std::memset(st, 0, sizeof(*st));
    st->st_size = entry.size;
    st->st_mode = entry.is_dir ? (S_IFDIR | 0755) : (S_IFREG | 0644);
}
// One request/response; returns the host's result (>= 0, or -errno) and fills reply. -EIO when the link fails.
int rpc(Op op, const std::string &path, uint32_t a, uint32_t b, const void *data, size_t data_size, std::vector<uint8_t> *reply) {
    std::lock_guard<std::mutex> guard(lock);
    // Construct the complete UART frame once. The receiver expects a marker,
    // a little-endian payload length and the 17-byte operation header.
    const size_t length = 17 + path.size() + data_size;
    std::vector<uint8_t> wire;
    wire.reserve(5 + length);
    wire.push_back(3);
    put32(wire, uint32_t(length));
    wire.push_back(op);
    put32(wire, uint32_t(path.size()));
    put32(wire, a);
    put32(wire, b);
    put32(wire, uint32_t(data_size));
    wire.insert(wire.end(), path.begin(), path.end());
    if (data_size)
        wire.insert(wire.end(), static_cast<const uint8_t *>(data), static_cast<const uint8_t *>(data) + data_size);
    {
        std::lock_guard<std::mutex> queue_guard(queue_lock);
        if (!receiver.begin_request()) return -EIO;
    }
    int written;
    {
        std::lock_guard<std::mutex> tx_guard(tx_lock);
        written = uart_write_bytes(port, wire.data(), wire.size());
    }
    if (written != int(wire.size()))
        return -EIO;
    emulated_link::Reply frame;
    if (!read_reply(frame)) {
        ESP_LOGW("sc_emu_sd", "missing or invalid reply for op %d", int(op));
        return -EIO;
    }
    const int result = int32_t(get32(frame.bytes));
    const uint32_t size = get32(frame.bytes + 4);
    if (frame.size != emulated_link::header_bytes + std::min<size_t>(reply_page_bytes, size)) return -EIO;
    if (result < 0) return size == 0 ? result : -EIO;
    if (!reply) return size == 0 ? result : -EIO;
    if ((op == op_read && size > b) || (op == op_space && size != 8) ||
        ((op == op_stat || op == op_fstat) && size != 12) ||
        (op == op_list && size > 8192u * 257u)) return -EIO;
    reply->resize(size);
    size_t received = 0;
    while (received < size) {
        const size_t page = std::min(reply_page_bytes, size_t(size) - received);
        std::memcpy(reply->data() + received, frame.bytes + emulated_link::header_bytes, page);
        received += page;
        if (received == size)
            break;
        // Fetch only after consuming the preceding page: pacing by time cannot
        // establish that QEMU's FIFO has drained under a loaded scheduler.
        static constexpr uint8_t fetch[22] = {3, 17, 0, 0, 0, op_fetch};
        {
            std::lock_guard<std::mutex> tx_guard(tx_lock);
            written = uart_write_bytes(port, fetch, sizeof(fetch));
        }
        if (written != int(sizeof(fetch)) || !read_reply(frame))
            return -EIO;
        const size_t expected = std::min(reply_page_bytes, size_t(size) - received);
        if (frame.size != emulated_link::header_bytes + expected ||
            int32_t(get32(frame.bytes)) != 0 || get32(frame.bytes + 4) != expected)
            return -EIO;
    }
    return result;
}
int fail(int result) { errno = -result; return -1; }
void fill_stat(const std::vector<uint8_t> &r, struct stat *st) {
    std::memset(st, 0, sizeof(*st));
    if (r.size() < 12)
        return;
    st->st_size = off_t(get32(r.data()));
    st->st_mtime = time_t(get32(r.data() + 4));
    st->st_mode = get32(r.data() + 8) ? (S_IFDIR | 0755) : (S_IFREG | 0644);
}
int vfs_open(void *, const char *path, int flags, int) {
    if ((flags & O_ACCMODE) == O_RDONLY && !(flags & (O_CREAT | O_TRUNC))) {
        std::lock_guard<std::mutex> guard(rom_lock);
        const auto entry = rom_index.find(path);
        if (entry && !entry->is_dir) {
            for (size_t i = 0; i < rom_handles.size(); ++i) {
                if (!rom_handles[i].open) {
                    rom_handles[i] = {true, *entry, 0};
                    return rom_fd_base + int(i);
                }
            }
            if (rom_handles.size() >= 127)
                return fail(-EMFILE);
            rom_handles.push_back({true, *entry, 0});
            return rom_fd_base + int(rom_handles.size() - 1);
        }
    }
    const int result = rpc(op_open, path, uint32_t(flags), 0, nullptr, 0, nullptr);
    return result < 0 ? fail(result) : result;
}
int vfs_fcntl(void *, int fd, int command, int) {
    // Newlib fdopen requires F_GETFL to check the existing access mode.
    if (command != F_GETFL)
        return fail(-EINVAL);
    if (fd >= rom_fd_base) {
        std::lock_guard<std::mutex> guard(rom_lock);
        const size_t slot = size_t(fd - rom_fd_base);
        return slot < rom_handles.size() && rom_handles[slot].open ? O_RDONLY : fail(-EBADF);
    }
    const int result = rpc(op_fcntl, "", uint32_t(fd), uint32_t(command), nullptr, 0, nullptr);
    return result < 0 ? fail(result) : result;
}
// Read-ahead: each round trip costs tens of milliseconds, while callers read in small blocks. One cached block of
// the most recently read file; the host's file position is the cached block's end, so any other operation on that
// file first rewinds the host by the unread remainder.
std::mutex cache_lock;
int cache_fd = -1;
std::vector<uint8_t> cache;
size_t cache_pos = 0;
void clear_cache() {
    cache_fd = -1;
    cache.clear();
    cache_pos = 0;
}
int drop_cache() {
    if (cache_fd >= 0 && cache_pos < cache.size()) {
        const uint8_t whence = SEEK_CUR;
        const int result = rpc(op_seek, "", uint32_t(cache_fd), uint32_t(-int32_t(cache.size() - cache_pos)), &whence, 1, nullptr);
        if (result < 0) return result;
    }
    clear_cache();
    return 0;
}
int vfs_close(void *, int fd) {
    if (fd >= rom_fd_base) {
        std::lock_guard<std::mutex> guard(rom_lock);
        const size_t slot = size_t(fd - rom_fd_base);
        if (slot >= rom_handles.size() || !rom_handles[slot].open)
            return fail(-EBADF);
        rom_handles[slot].open = false;
        return 0;
    }
    {
        std::lock_guard<std::mutex> guard(cache_lock);
        if (cache_fd == fd) clear_cache();
    }
    const int r = rpc(op_close, "", uint32_t(fd), 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
ssize_t vfs_read(void *, int fd, void *dst, size_t size) {
    if (fd >= rom_fd_base) {
        std::lock_guard<std::mutex> guard(rom_lock);
        const size_t slot = size_t(fd - rom_fd_base);
        if (slot >= rom_handles.size() || !rom_handles[slot].open) {
            return fail(-EBADF);
        }
        RomHandle &handle = rom_handles[slot];
        const size_t n = std::min<size_t>(size, handle.entry.size - std::min(handle.position, handle.entry.size));
        if (n) {
            const esp_err_t rs = rom_read(handle.entry.offset + handle.position, dst, n);
            if (rs != ESP_OK)
                return fail(-EIO);
        }
        handle.position += uint32_t(n);
        return ssize_t(n);
    }
    std::lock_guard<std::mutex> guard(cache_lock);
    size_t total = 0;
    while (total < size) {
        if (cache_fd == fd && cache_pos < cache.size()) {
            const size_t n = std::min(size - total, cache.size() - cache_pos);
            std::memcpy(static_cast<uint8_t *>(dst) + total, cache.data() + cache_pos, n);
            cache_pos += n;
            total += n;
            continue;
        }
        if (cache_fd != fd) {
            const int rewind = drop_cache();
            if (rewind < 0) return total ? ssize_t(total) : fail(rewind);
        }
        // Never expose partially received bytes after a transport failure.
        clear_cache();
        const int r = rpc(op_read, "", uint32_t(fd), uint32_t(chunk), nullptr, 0, &cache);
        if (r < 0)
            return total ? ssize_t(total) : fail(r);
        if (cache.empty())
            break;
        cache_fd = fd;
    }
    return ssize_t(total);
}
ssize_t vfs_write(void *, int fd, const void *src, size_t size) {
    if (fd >= rom_fd_base)
        return fail(-EBADF);
    std::lock_guard<std::mutex> guard(cache_lock);
    if (!size) return 0;
    const int rewind = drop_cache();
    if (rewind < 0) return fail(rewind);
    size_t total = 0;
    while (total < size) {
        const size_t n = std::min(chunk, size - total);
        const int r = rpc(op_write, "", uint32_t(fd), 0, static_cast<const uint8_t *>(src) + total, n, nullptr);
        if (r < 0)
            return total ? ssize_t(total) : fail(r);
        if (!r || size_t(r) > n) return total ? ssize_t(total) : fail(-EIO);
        total += size_t(r);
    }
    return ssize_t(total);
}
off_t vfs_lseek(void *, int fd, off_t offset, int whence) {
    if (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END) return fail(-EINVAL);
    if (fd >= rom_fd_base) {
        std::lock_guard<std::mutex> guard(rom_lock);
        const size_t slot = size_t(fd - rom_fd_base);
        if (slot >= rom_handles.size() || !rom_handles[slot].open)
            return fail(-EBADF);
        RomHandle &handle = rom_handles[slot];
        const int64_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? int64_t(handle.position) : int64_t(handle.entry.size);
        const int64_t target = base + int64_t(offset);
        if (target < 0 || target > int64_t(handle.entry.size))
            return fail(-EINVAL);
        handle.position = uint32_t(target);
        return off_t(target);
    }
    std::lock_guard<std::mutex> guard(cache_lock);
    // The host descriptor is ahead of the logical reader. Only relative
    // seeks need that correction; other descriptors keep their read-ahead.
    int64_t delta = offset;
    if (cache_fd == fd && whence == SEEK_CUR)
        delta -= int64_t(cache.size() - cache_pos);
    if (delta < INT32_MIN || delta > INT32_MAX) return fail(-EOVERFLOW);
    const uint8_t mode = uint8_t(whence);
    const int r = rpc(op_seek, "", uint32_t(fd), uint32_t(delta), &mode, 1, nullptr);
    if (r >= 0 && cache_fd == fd) clear_cache();
    return r < 0 ? fail(r) : off_t(r);
}
int vfs_fstat(void *, int fd, struct stat *st) {
    if (fd >= rom_fd_base) {
        std::lock_guard<std::mutex> guard(rom_lock);
        const size_t slot = size_t(fd - rom_fd_base);
        if (slot >= rom_handles.size() || !rom_handles[slot].open) {
            return fail(-EBADF);
        }
        rom_fill_stat(rom_handles[slot].entry, st);
        return 0;
    }
    std::vector<uint8_t> reply;
    const int r = rpc(op_fstat, "", uint32_t(fd), 0, nullptr, 0, &reply);
    if (r < 0) {
        return fail(r);
    }
    fill_stat(reply, st);
    return 0;
}
int vfs_stat(void *, const char *path, struct stat *st) {
    {
        std::lock_guard<std::mutex> guard(rom_lock);
        if (const auto entry = rom_index.find(path)) {
            rom_fill_stat(*entry, st);
            return 0;
        }
    }
    std::vector<uint8_t> reply;
    const int r = rpc(op_stat, path, 0, 0, nullptr, 0, &reply);
    if (r < 0)
        return fail(r);
    fill_stat(reply, st);
    return 0;
}
int vfs_unlink(void *, const char *path) {
    const int r = rpc(op_unlink, path, 0, 0, nullptr, 0, nullptr);
    if (r < 0) return fail(r);
    return 0;
}
int vfs_rename(void *, const char *from, const char *to) {
    const std::string target(to);
    const int r = rpc(op_rename, from, 0, 0, target.data(), target.size(), nullptr);
    if (r < 0) return fail(r);
    return 0;
}
int vfs_mkdir(void *, const char *path, mode_t) { const int r = rpc(op_mkdir, path, 0, 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
int vfs_rmdir(void *, const char *path) { const int r = rpc(op_rmdir, path, 0, 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
int vfs_fsync(void *, int fd) { const int r = rpc(op_fsync, "", uint32_t(fd), 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
DIR *vfs_opendir(void *, const char *path) {
    {
        std::lock_guard<std::mutex> guard(rom_lock);
        const auto entry = rom_index.find(path);
        // The root also holds host-only files, so it is listed by the host.
        if (entry && entry->is_dir) {
            auto *listing = new Listing();
            listing->children = rom_index.children(path);
            return reinterpret_cast<DIR *>(listing);
        }
    }
    std::vector<uint8_t> reply;
    const int r = rpc(op_list, path, 0, 0, nullptr, 0, &reply);
    if (r < 0) {
        errno = -r;
        return nullptr;
    }
    auto *listing = new Listing();
    listing->entries = std::move(reply);
    return reinterpret_cast<DIR *>(listing);
}
dirent *vfs_readdir(void *, DIR *dir) {
    auto *listing = reinterpret_cast<Listing *>(dir);
    if (listing->children) {
        if (listing->next >= listing->children->size()) return nullptr;
        const auto child = rom_index.child((*listing->children)[listing->next++]);
        if (child.name.size() >= sizeof(listing->entry.d_name)) {
            errno = ENAMETOOLONG;
            return nullptr;
        }
        listing->entry.d_type = child.is_dir ? DT_DIR : DT_REG;
        std::memcpy(listing->entry.d_name, child.name.data(), child.name.size());
        listing->entry.d_name[child.name.size()] = 0;
        return &listing->entry;
    }
    const auto &entries = listing->entries;
    if (listing->next >= entries.size()) return nullptr;
    const auto type = entries[listing->next++];
    const auto first = entries.begin() + listing->next;
    const auto end = std::find(first, entries.end(), 0);
    if (type > 1 || end == entries.end() || first == end ||
        size_t(end - first) >= sizeof(listing->entry.d_name)) {
        listing->next = entries.size();
        errno = EIO;
        return nullptr;
    }
    listing->entry.d_type = type ? DT_DIR : DT_REG;
    std::memcpy(listing->entry.d_name, &*first, size_t(end - first) + 1);
    listing->next += size_t(end - first) + 1;
    return &listing->entry;
}
int vfs_closedir(void *, DIR *dir) { delete reinterpret_cast<Listing *>(dir); return 0; }
}
Status emulated_sd_mount(const char *mount_path) {
    if (!open_link())
        return Status::failure("storage_unavailable", "Emulated SD link (UART1) unavailable");
#if defined(SC_EMULATED_NO_SD)
    // Qualification mode: retain the debug UART but expose no SD filesystem,
    // so the real startup/recovery path must load the linked package.
    return Status::failure("storage_unavailable", "SD deliberately absent in internal-demo qualification");
#endif
    std::vector<uint8_t> reply;
    if (rpc(op_space, "", 0, 0, nullptr, 0, &reply) < 0)
        return Status::failure("storage_unavailable", "Emulated SD host did not answer on UART1");
    rom_load();
    esp_vfs_t vfs{};
    vfs.flags = ESP_VFS_FLAG_CONTEXT_PTR;
    vfs.open_p = vfs_open;
    vfs.close_p = vfs_close;
    vfs.read_p = vfs_read;
    vfs.write_p = vfs_write;
    vfs.lseek_p = vfs_lseek;
    vfs.fstat_p = vfs_fstat;
    vfs.fcntl_p = vfs_fcntl;
    vfs.stat_p = vfs_stat;
    vfs.unlink_p = vfs_unlink;
    vfs.rename_p = vfs_rename;
    vfs.mkdir_p = vfs_mkdir;
    vfs.rmdir_p = vfs_rmdir;
    vfs.fsync_p = vfs_fsync;
    vfs.opendir_p = vfs_opendir;
    vfs.readdir_p = vfs_readdir;
    vfs.closedir_p = vfs_closedir;
    const auto registered = esp_vfs_register(mount_path, &vfs, nullptr);
    if (registered != ESP_OK)
        return Status::failure("storage_unavailable", "Emulated SD VFS registration failed");
    return {};
}
bool emulated_link_open() { return open_link(); }
size_t emulated_link_debug_pending() {
    pump(0);
    std::lock_guard<std::mutex> guard(queue_lock);
    return receiver.pending();
}
int emulated_link_read(uint8_t *bytes, size_t count) {
    {
        std::lock_guard<std::mutex> guard(queue_lock);
        if (receiver.pending()) return int(receiver.read(bytes, count));
    }
    pump(0);
    std::lock_guard<std::mutex> guard(queue_lock);
    return int(receiver.read(bytes, count));
}
int emulated_link_write(const void *bytes, size_t count) {
    std::lock_guard<std::mutex> guard(tx_lock);
    return uart_write_bytes(port, bytes, count);
}
void emulated_sd_unmount(const char *mount_path) { esp_vfs_unregister(mount_path); }
bool emulated_sd_space(uint64_t &total, uint64_t &free_bytes) {
    std::vector<uint8_t> reply;
    if (rpc(op_space, "", 0, 0, nullptr, 0, &reply) < 0 || reply.size() < 8)
        return false;
    total = uint64_t(get32(reply.data())) * 1024;
    free_bytes = uint64_t(get32(reply.data() + 4)) * 1024;
    return true;
}
}
#endif
