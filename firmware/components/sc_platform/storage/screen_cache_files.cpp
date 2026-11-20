#include "sc_platform/screen_cache_files.hpp"
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>

namespace smoothie_control::platform {
namespace {
constexpr char marker[] = "Smoothie Control disposable screen cache v1\n";
constexpr std::size_t max_entries = 32, max_total_bytes = 4 * 1024 * 1024;
constexpr unsigned namespaces = 4, slots = 4;
struct DirectoryCloser {
    void operator()(DIR *directory) const { if (directory) closedir(directory); }
};

bool key_valid(const std::string &key) {
    return key.size() == 64 && key.find_first_not_of("0123456789abcdef") == std::string::npos;
}
std::string directory(const std::string &root, unsigned index) {
    return root + "/.smoothie-screen-cache-" + std::to_string(index);
}
std::string filename(const std::string &dir, const std::string &key, unsigned slot) {
    return dir + "/" + key + "-" + std::to_string(slot);
}
int path_stat(const char *path, struct stat *st) {
#ifdef ESP_PLATFORM
    return stat(path, st); // FAT cannot represent symlinks.
#else
    return lstat(path, st);
#endif
}
bool owned(const std::string &dir, const std::string &token) {
    struct stat st{};
    if (path_stat(dir.c_str(), &st) || !S_ISDIR(st.st_mode)) return false;
    const auto path = dir + "/owner";
    const std::string expected = std::string(marker) + token;
    if (path_stat(path.c_str(), &st) || !S_ISREG(st.st_mode) || st.st_size != static_cast<off_t>(expected.size())) return false;
    std::vector<char> data(expected.size());
    const int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) return false;
    const auto count = ::read(fd, data.data(), data.size());
    const bool ok = count == static_cast<ssize_t>(data.size()) && std::memcmp(data.data(), expected.data(), data.size()) == 0;
    close(fd);
    return ok;
}
bool create_owned(const std::string &dir, const std::string &token) {
    // Allocate before creating anything, including the exclusive owner file.
    const auto path = dir + "/owner";
    const std::string record = std::string(marker) + token;
    // A pre-existing directory, including an interrupted creation, is never adopted.
    if (mkdir(dir.c_str(), 0700) != 0) return false;
    const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) return false;
    const auto count = ::write(fd, record.data(), record.size());
    const bool ok = count == static_cast<ssize_t>(record.size()) && fsync(fd) == 0;
    const bool closed = close(fd) == 0;
    return ok && closed;
}
bool room(const std::string &dir, std::size_t size) {
    std::unique_ptr<DIR, DirectoryCloser> d(opendir(dir.c_str()));
    if (!d) return false;
    std::size_t count = 0, total = 0;
    bool ok = true;
    for (;;) {
        errno = 0;
        auto *entry = readdir(d.get());
        if (!entry) { if (errno) ok = false; break; }
        if (!std::strcmp(entry->d_name, ".") || !std::strcmp(entry->d_name, "..") || !std::strcmp(entry->d_name, "owner")) continue;
        struct stat st{};
        const auto path = dir + "/" + entry->d_name;
        if (path_stat(path.c_str(), &st) || !S_ISREG(st.st_mode) || st.st_size < 0 ||
            static_cast<uint64_t>(st.st_size) > max_total_bytes ||
            total > max_total_bytes - static_cast<std::size_t>(st.st_size)) { ok = false; break; }
        total += static_cast<std::size_t>(st.st_size);
        if (++count >= max_entries) { ok = false; break; }
    }
    return ok && size <= max_total_bytes - total;
}
}

bool ScreenCacheFiles::read(const std::string &key, std::size_t candidate, std::vector<uint8_t> &out) const {
    out.clear();
    if (!key_valid(owner_token_) || !key_valid(key) || candidate >= candidates) return false;
    const auto dir = directory(root_, static_cast<unsigned>(candidate / slots));
    if (!owned(dir, owner_token_)) return false;
    const auto path = filename(dir, key, static_cast<unsigned>(candidate % slots));
    struct stat st{};
    if (path_stat(path.c_str(), &st) || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
        static_cast<uint64_t>(st.st_size) > entry_budget_) return false;
    // A failed allocation must not leave an open descriptor behind.
    out.resize(static_cast<std::size_t>(st.st_size));
    const int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) { out.clear(); return false; }
    std::size_t offset = 0;
    while (offset < out.size()) {
        const auto n = ::read(fd, out.data() + offset, out.size() - offset);
        if (n <= 0) { close(fd); out.clear(); return false; }
        offset += static_cast<std::size_t>(n);
    }
    if (close(fd) != 0) { out.clear(); return false; }
    return true;
}

bool ScreenCacheFiles::write(const std::string &key, const std::vector<uint8_t> &bytes) const {
    if (!key_valid(owner_token_) || !key_valid(key) || bytes.empty() || bytes.size() > entry_budget_) return false;
#ifdef ESP_PLATFORM
    if (!hide_) return false;
#endif
    for (unsigned ns = 0; ns < namespaces; ++ns) {
        const auto dir = directory(root_, ns);
        if (!owned(dir, owner_token_) && !create_owned(dir, owner_token_)) continue;
        if (hide_ && !hide_(dir)) continue;
        if (!room(dir, bytes.size())) continue;
        for (unsigned slot = 0; slot < slots; ++slot) {
            const auto path = filename(dir, key, slot);
            const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
            if (fd < 0) { if (errno == EEXIST) continue; break; }
            std::size_t offset = 0;
            while (offset < bytes.size()) {
                const auto n = ::write(fd, bytes.data() + offset, bytes.size() - offset);
                if (n <= 0) break;
                offset += static_cast<std::size_t>(n);
            }
            const bool ok = offset == bytes.size() && fsync(fd) == 0;
            const bool closed = close(fd) == 0;
            return ok && closed; // Leave a partial file intact; the envelope check rejects it.
        }
    }
    return false;
}
}
