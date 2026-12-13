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
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <vector>
namespace smoothie_control::platform {
namespace {
constexpr uart_port_t port = UART_NUM_1;
constexpr size_t chunk = 4096;
enum Op : uint8_t { op_open = 1, op_close, op_read, op_write, op_seek, op_fstat, op_stat, op_unlink, op_rename, op_mkdir, op_rmdir, op_list, op_fsync, op_space, op_fcntl, op_fetch };
constexpr size_t reply_page_bytes = 96; // A framed page fits the emulated UART's receive FIFO.
std::mutex lock;
bool installed = false;
struct Listing {
    DIR marker;  // first member so a Listing* is a DIR* for the VFS
    std::vector<std::string> names;
    std::vector<uint8_t> is_dir;
    size_t next = 0;
    dirent entry{};
};
// Shared UART1 link. Host-to-guest SD replies arrive as 0x03 + u32 length + payload; any other byte belongs to the
// debug protocol. pump() sorts incoming bytes into the two queues so either consumer may drive the reads.
std::mutex queue_lock, tx_lock, pump_lock;  // pump_lock keeps reads and their classification in order across threads
std::deque<uint8_t> sd_in, debug_in;
int rx_state = 0;
uint32_t rx_need = 0;
uint8_t rx_length[4];
int rx_length_pos = 0;
void pump(TickType_t wait) {
    std::lock_guard<std::mutex> pump_guard(pump_lock);
    uint8_t buffer[256];
    const int n = uart_read_bytes(port, buffer, sizeof(buffer), wait);
    if (n <= 0)
        return;
    std::lock_guard<std::mutex> guard(queue_lock);
    for (int i = 0; i < n; ++i) {
        const uint8_t byte = buffer[i];
        if (rx_state == 0) {
            if (byte == 3) {
                rx_state = 1;
                rx_length_pos = 0;
            } else
                debug_in.push_back(byte);
        } else if (rx_state == 1) {
            rx_length[rx_length_pos++] = byte;
            if (rx_length_pos == 4) {
                rx_need = rx_length[0] | (rx_length[1] << 8) | (rx_length[2] << 16) | (uint32_t(rx_length[3]) << 24);
                rx_state = rx_need ? 2 : 0;
            }
        } else {
            sd_in.push_back(byte);
            if (--rx_need == 0)
                rx_state = 0;
        }
    }
}
bool read_exact(uint8_t *out, size_t n) {
    size_t got = 0;
    // QEMU and its host filesystem share a loaded build worker; a successful
    // host operation can take longer than five seconds to deliver its reply.
    const int64_t deadline = esp_timer_get_time() + 30000000;
    while (got < n) {
        {
            std::lock_guard<std::mutex> guard(queue_lock);
            while (got < n && !sd_in.empty()) {
                out[got++] = sd_in.front();
                sd_in.pop_front();
            }
        }
        if (got < n) {
            if (esp_timer_get_time() > deadline)
                return false;
            pump(pdMS_TO_TICKS(10));
        }
    }
    return true;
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
struct RomEntry {
    bool is_dir = false;
    bool writable = false;
    uint32_t offset = 0;
    uint32_t size = 0;
};
// Fixed by partitions/qemu-16mb.csv. The partition API is unusable here: in QEMU the PSRAM mapping leaves no virtual
// address range for its table mmap, so the flash is read directly.
constexpr uint32_t rom_partition_offset = 0x620000;
uint32_t rom_flash_offset = rom_partition_offset;  // adjusted by rom_load if QEMU's flash view is shifted
bool rom_ready = false;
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
std::map<std::string, RomEntry> rom_files;
std::map<std::string, std::vector<std::string>> rom_children;  // directory -> child names
constexpr int rom_fd_base = 0x80; // the ESP-IDF VFS keeps the per-driver fd in 8 bits (256 arrived as 0), so ROM fds live in 128..255
struct RomHandle {
    bool open = false;
    RomEntry entry;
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
    RomRequest request{offset, dst, size, ESP_OK, xSemaphoreCreateBinary()};
    if (!request.done)
        return ESP_ERR_NO_MEM;
    RomRequest *pointer = &request;
    xQueueSend(rom_requests, &pointer, portMAX_DELAY);
    xSemaphoreTake(request.done, portMAX_DELAY);
    vSemaphoreDelete(request.done);
    return request.status;
}
void rom_load() {
    uint8_t header[16] = {};
    const esp_err_t header_status = rom_read(0, header, sizeof(header));
    if (header_status != ESP_OK || std::memcmp(header, "SCROFS1\0", 8) != 0) {
        ESP_LOGW("sc_emu_sd", "content flash region holds no overlay image (read %s, first bytes %02x %02x %02x %02x); all SD reads go over the serial link",
                 esp_err_to_name(header_status), header[0], header[1], header[2], header[3]);
        return;
    }
    const uint32_t count = get32(header + 8);
    const uint32_t index_bytes = get32(header + 12);
    std::vector<uint8_t> index(index_bytes);
    if (rom_read(16, index.data(), index_bytes) != ESP_OK) {
        return;
    }
    size_t cursor = 0;
    for (uint32_t i = 0; i < count && cursor + 12 <= index.size(); ++i) {
        RomEntry entry;
        entry.is_dir = index[cursor] != 0;
        entry.writable = index[cursor + 1] != 0;
        const size_t length = index[cursor + 2] | (index[cursor + 3] << 8);
        entry.offset = get32(&index[cursor + 4]);
        entry.size = get32(&index[cursor + 8]);
        const std::string path(reinterpret_cast<const char *>(&index[cursor + 12]), length);
        cursor += 12 + length;
        rom_files[path] = entry;
        const size_t slash = path.rfind('/');
        rom_children[slash == 0 ? "/" : path.substr(0, slash)].push_back(path.substr(slash + 1));
    }
    rom_ready = true;
    ESP_LOGW("sc_emu_sd", "flash overlay: %u of %u entries, index cursor %u of %u", unsigned(rom_files.size()), unsigned(count),
             unsigned(cursor), unsigned(index.size()));
}
// Card paths arrive with the mount path stripped ("/interfaces/demo/home.yaml"); tolerate a trailing slash.
const RomEntry *rom_find(const char *path) {
    if (rom_files.empty())
        return nullptr;
    std::string key(path);
    while (key.size() > 1 && key.back() == '/')
        key.pop_back();
    const auto found = rom_files.find(key);
    return found == rom_files.end() || found->second.writable ? nullptr : &found->second;
}
void rom_fill_stat(const RomEntry &entry, struct stat *st) {
    std::memset(st, 0, sizeof(*st));
    st->st_size = entry.size;
    st->st_mode = entry.is_dir ? (S_IFDIR | 0755) : (S_IFREG | 0644);
}
// One request/response; returns the host's result (>= 0, or -errno) and fills reply. -EIO when the link fails.
int rpc(Op op, const std::string &path, uint32_t a, uint32_t b, const void *data, size_t data_size, std::vector<uint8_t> *reply) {
    std::lock_guard<std::mutex> guard(lock);
    std::vector<uint8_t> frame{op};
    put32(frame, uint32_t(path.size()));
    put32(frame, a);
    put32(frame, b);
    put32(frame, uint32_t(data_size));
    frame.insert(frame.end(), path.begin(), path.end());
    if (data_size)
        frame.insert(frame.end(), static_cast<const uint8_t *>(data), static_cast<const uint8_t *>(data) + data_size);
    {
        std::lock_guard<std::mutex> queue_guard(queue_lock);
        sd_in.clear();  // a late reply to an earlier timed-out request
    }
    std::vector<uint8_t> wire{3};
    put32(wire, uint32_t(frame.size()));
    wire.insert(wire.end(), frame.begin(), frame.end());
    int written;
    {
        std::lock_guard<std::mutex> tx_guard(tx_lock);
        written = uart_write_bytes(port, wire.data(), wire.size());
    }
    if (written < 0)
        return -EIO;
    uint8_t header[8];
    if (!read_exact(header, 8)) {
        ESP_LOGW("sc_emu_sd", "no reply header for op %d", int(op));
        return -EIO;
    }
    const int result = int32_t(get32(header));
    const uint32_t size = get32(header + 4);
    if (reply)
        reply->assign(size, 0);
    std::vector<uint8_t> sink;
    auto &target = reply ? *reply : sink;
    if (!reply)
        target.assign(size, 0);
    size_t received = 0;
    while (received < size) {
        const size_t page = std::min(reply_page_bytes, size_t(size) - received);
        if (!read_exact(target.data() + received, page)) {
            ESP_LOGW("sc_emu_sd", "incomplete reply body for op %d, expected %lu bytes", int(op), static_cast<unsigned long>(size));
            return -EIO;
        }
        received += page;
        if (received == size)
            break;
        // Fetch only after consuming the preceding page: pacing by time cannot
        // establish that QEMU's FIFO has drained under a loaded scheduler.
        std::vector<uint8_t> fetch{3};
        put32(fetch, 17);
        fetch.push_back(op_fetch);
        for (int i = 0; i < 4; ++i)
            put32(fetch, 0);
        {
            std::lock_guard<std::mutex> tx_guard(tx_lock);
            written = uart_write_bytes(port, fetch.data(), fetch.size());
        }
        if (written != int(fetch.size()) || !read_exact(header, sizeof(header)))
            return -EIO;
        const size_t expected = std::min(reply_page_bytes, size_t(size) - received);
        if (int32_t(get32(header)) != 0 || get32(header + 4) != expected)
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
        const RomEntry *entry = rom_find(path);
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
void drop_cache() {
    if (cache_fd >= 0 && cache_pos < cache.size()) {
        const uint8_t whence = SEEK_CUR;
        rpc(op_seek, "", uint32_t(cache_fd), uint32_t(-int32_t(cache.size() - cache_pos)), &whence, 1, nullptr);
    }
    cache_fd = -1;
    cache.clear();
    cache_pos = 0;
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
        if (cache_fd == fd) {
            cache_fd = -1;
            cache.clear();
            cache_pos = 0;
        }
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
        if (cache_fd != fd)
            drop_cache();
        std::vector<uint8_t> reply;
        const int r = rpc(op_read, "", uint32_t(fd), uint32_t(chunk), nullptr, 0, &reply);
        if (r < 0)
            return total ? ssize_t(total) : fail(r);
        if (reply.empty())
            break;
        cache_fd = fd;
        cache = std::move(reply);
        cache_pos = 0;
    }
    return ssize_t(total);
}
ssize_t vfs_write(void *, int fd, const void *src, size_t size) {
    if (fd >= rom_fd_base)
        return fail(-EBADF);
    std::lock_guard<std::mutex> guard(cache_lock);
    drop_cache();
    size_t total = 0;
    while (total < size) {
        const size_t n = std::min(chunk, size - total);
        const int r = rpc(op_write, "", uint32_t(fd), 0, static_cast<const uint8_t *>(src) + total, n, nullptr);
        if (r < 0)
            return total ? ssize_t(total) : fail(r);
        total += size_t(r);
    }
    return ssize_t(total);
}
off_t vfs_lseek(void *, int fd, off_t offset, int whence) {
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
    drop_cache();
    const uint8_t mode = uint8_t(whence);
    const int r = rpc(op_seek, "", uint32_t(fd), uint32_t(offset), &mode, 1, nullptr);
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
        if (const RomEntry *entry = rom_find(path)) {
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
        const RomEntry *entry = rom_find(path);
        std::string key(path);
        while (key.size() > 1 && key.back() == '/')
            key.pop_back();
        // The card root also holds host-only files (config, selection records), so it is listed by the host.
        if (entry && entry->is_dir && key != "/") {
            auto *listing = new Listing();
            for (const auto &name : rom_children[key]) {
                listing->names.push_back(name);
                listing->is_dir.push_back(rom_files[(key == "/" ? "" : key) + "/" + name].is_dir);
            }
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
    // Entries: type byte (1 directory) then NUL-terminated name.
    for (size_t i = 0; i + 1 < reply.size();) {
        listing->is_dir.push_back(reply[i]);
        const char *name = reinterpret_cast<const char *>(&reply[i + 1]);
        listing->names.emplace_back(name);
        i += 2 + std::strlen(name);
    }
    return reinterpret_cast<DIR *>(listing);
}
dirent *vfs_readdir(void *, DIR *dir) {
    auto *listing = reinterpret_cast<Listing *>(dir);
    if (listing->next >= listing->names.size())
        return nullptr;
    std::memset(&listing->entry, 0, sizeof(listing->entry));
    listing->entry.d_type = listing->is_dir[listing->next] ? DT_DIR : DT_REG;
    std::strncpy(listing->entry.d_name, listing->names[listing->next].c_str(), sizeof(listing->entry.d_name) - 1);
    ++listing->next;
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
    return debug_in.size();
}
int emulated_link_read(uint8_t *bytes, size_t count) {
    {
        std::lock_guard<std::mutex> guard(queue_lock);
        if (debug_in.empty()) {
            // fall through to pump below
        } else {
            size_t n = 0;
            while (n < count && !debug_in.empty()) {
                bytes[n++] = debug_in.front();
                debug_in.pop_front();
            }
            return int(n);
        }
    }
    pump(0);
    std::lock_guard<std::mutex> guard(queue_lock);
    size_t n = 0;
    while (n < count && !debug_in.empty()) {
        bytes[n++] = debug_in.front();
        debug_in.pop_front();
    }
    return int(n);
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
