// Emulation only: the "SD card" is a host directory served over UART1, multiplexed with the debug protocol (QEMU's esp32s3 machine wires only two UARTs), exposed to the
// application as a regular VFS mount. QEMU's Espressif fork has no SPI SD-card controller model, and the staged
// content tree (tens of MB) does not fit QEMU's 16 MB flash, so this replaces the SDSPI/FAT stack as a whole.
#include "sc_platform/emulated_sd.hpp"
#include "sdkconfig.h"
#if CONFIG_SC_BOARD_EMULATED
#include <driver/uart.h>
#include <dirent.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <esp_vfs.h>
#include <cerrno>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <vector>
namespace smoothie_control::platform {
namespace {
constexpr uart_port_t port = UART_NUM_1;
constexpr size_t chunk = 4096;
enum Op : uint8_t { op_open = 1, op_close, op_read, op_write, op_seek, op_fstat, op_stat, op_unlink, op_rename, op_mkdir, op_rmdir, op_list, op_fsync, op_space };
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
std::mutex queue_lock, tx_lock;
std::deque<uint8_t> sd_in, debug_in;
int rx_state = 0;
uint32_t rx_need = 0;
uint8_t rx_length[4];
int rx_length_pos = 0;
void pump(TickType_t wait) {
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
    const int64_t deadline = esp_timer_get_time() + 5000000;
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
        config.baud_rate = 115200;
        config.data_bits = UART_DATA_8_BITS;
        config.parity = UART_PARITY_DISABLE;
        config.stop_bits = UART_STOP_BITS_1;
        config.source_clk = UART_SCLK_DEFAULT;
        if (uart_driver_install(port, 8192, 8192, 0, nullptr, 0) != ESP_OK || uart_param_config(port, &config) != ESP_OK ||
            uart_set_pin(port, 17, 18, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK)
            return false;
    }
    installed = true;
    return true;
}
void put32(std::vector<uint8_t> &b, uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * i))); }
uint32_t get32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }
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
    if (size && !read_exact(target.data(), size))
        return -EIO;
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
    const int result = rpc(op_open, path, uint32_t(flags), 0, nullptr, 0, nullptr);
    return result < 0 ? fail(result) : result;
}
int vfs_close(void *, int fd) { const int r = rpc(op_close, "", uint32_t(fd), 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
ssize_t vfs_read(void *, int fd, void *dst, size_t size) {
    size_t total = 0;
    while (total < size) {
        std::vector<uint8_t> reply;
        const int r = rpc(op_read, "", uint32_t(fd), uint32_t(std::min(chunk, size - total)), nullptr, 0, &reply);
        if (r < 0)
            return total ? ssize_t(total) : fail(r);
        std::memcpy(static_cast<uint8_t *>(dst) + total, reply.data(), reply.size());
        total += reply.size();
        if (reply.empty())
            break;
    }
    return ssize_t(total);
}
ssize_t vfs_write(void *, int fd, const void *src, size_t size) {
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
    const uint8_t mode = uint8_t(whence);
    const int r = rpc(op_seek, "", uint32_t(fd), uint32_t(offset), &mode, 1, nullptr);
    return r < 0 ? fail(r) : off_t(r);
}
int vfs_fstat(void *, int fd, struct stat *st) {
    std::vector<uint8_t> reply;
    const int r = rpc(op_fstat, "", uint32_t(fd), 0, nullptr, 0, &reply);
    if (r < 0)
        return fail(r);
    fill_stat(reply, st);
    return 0;
}
int vfs_stat(void *, const char *path, struct stat *st) {
    std::vector<uint8_t> reply;
    const int r = rpc(op_stat, path, 0, 0, nullptr, 0, &reply);
    if (r < 0)
        return fail(r);
    fill_stat(reply, st);
    return 0;
}
int vfs_unlink(void *, const char *path) { const int r = rpc(op_unlink, path, 0, 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
int vfs_rename(void *, const char *from, const char *to) {
    const std::string target(to);
    const int r = rpc(op_rename, from, 0, 0, target.data(), target.size(), nullptr);
    return r < 0 ? fail(r) : 0;
}
int vfs_mkdir(void *, const char *path, mode_t) { const int r = rpc(op_mkdir, path, 0, 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
int vfs_rmdir(void *, const char *path) { const int r = rpc(op_rmdir, path, 0, 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
int vfs_fsync(void *, int fd) { const int r = rpc(op_fsync, "", uint32_t(fd), 0, nullptr, 0, nullptr); return r < 0 ? fail(r) : 0; }
DIR *vfs_opendir(void *, const char *path) {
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
    std::vector<uint8_t> reply;
    if (rpc(op_space, "", 0, 0, nullptr, 0, &reply) < 0)
        return Status::failure("storage_unavailable", "Emulated SD host did not answer on UART1");
    esp_vfs_t vfs{};
    vfs.flags = ESP_VFS_FLAG_CONTEXT_PTR;
    vfs.open_p = vfs_open;
    vfs.close_p = vfs_close;
    vfs.read_p = vfs_read;
    vfs.write_p = vfs_write;
    vfs.lseek_p = vfs_lseek;
    vfs.fstat_p = vfs_fstat;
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
