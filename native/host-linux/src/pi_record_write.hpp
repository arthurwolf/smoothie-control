#pragma once

#include <smoothie_control/contracts.hpp>
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace smoothie_control::linux_host {
enum class Publication { failed, uncertain, durable };

class PiRecordDirectory {
    int fd_;
public:
    explicit PiRecordDirectory(const std::string& path)
        : fd_(::open(path.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW)) {}
    PiRecordDirectory(const PiRecordDirectory&) = delete;
    PiRecordDirectory& operator=(const PiRecordDirectory&) = delete;
    ~PiRecordDirectory() { if (fd_ >= 0) ::close(fd_); }
    int fd() const { return fd_; }
    using Identity = std::pair<dev_t, ino_t>;
    std::optional<Identity> identity() const {
        struct stat info{};
        if (::fstat(fd_, &info) != 0) return {};
        return Identity{info.st_dev, info.st_ino};
    }
    bool lock() const { return fd_ >= 0 && ::flock(fd_, LOCK_EX | LOCK_NB) == 0; }

    // Missing records are distinct from an unreadable directory, short read,
    // replacement by a special file, or growth beyond the reviewed size.
    bool read(const char* name, std::optional<Bytes>& record,
              std::size_t maximum = 4096, bool allow_empty = false) const {
        return read_at(fd_, name, record, maximum, allow_empty);
    }

    static bool read_at(int directory, const char* name, std::optional<Bytes>& record,
                        std::size_t maximum, bool allow_empty = false) {
        record.reset();
        if (directory < 0) return false;
        const int file = ::openat(directory, name, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
        if (file < 0) return errno == ENOENT;
        struct stat info{};
        if (::fstat(file, &info) || !S_ISREG(info.st_mode) || info.st_nlink != 1 ||
            info.st_size < (allow_empty ? 0 : 1) || static_cast<std::uint64_t>(info.st_size) > maximum) {
            ::close(file);
            return false;
        }
        Bytes bytes(static_cast<std::size_t>(info.st_size) + 1);
        std::size_t used = 0;
        while (used < bytes.size()) {
            const auto count = ::read(file, bytes.data() + used, bytes.size() - used);
            if (count < 0 && errno == EINTR) continue;
            if (count < 0) { used = 0; break; }
            if (count == 0) break;
            used += static_cast<std::size_t>(count);
        }
        if (::close(file) != 0 || used + 1 != bytes.size()) return false;
        bytes.resize(used);
        record.emplace(std::move(bytes));
        return true;
    }
};

// Caller holds the directory lock across comparison, publication and readback.
// Use the same directory descriptor even if the mount path changes.
inline Publication publish_pi_record(int directory, const std::string& name, const Bytes& bytes) {
    std::string temporary;
    int fd = -1;
    for (unsigned attempt = 0; attempt < 32 && fd < 0; ++attempt) {
        temporary = ".pi-record-" + std::to_string(::getpid()) + "-" + std::to_string(attempt);
        fd = ::openat(directory, temporary.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
        if (fd < 0 && errno != EEXIST) break;
    }
    if (fd < 0) return Publication::failed;
    std::size_t written = 0;
    while (written < bytes.size()) {
        const auto count = ::write(fd, bytes.data() + written, bytes.size() - written);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) break;
        written += static_cast<std::size_t>(count);
    }
    const bool synced = written == bytes.size() && ::fsync(fd) == 0;
    const bool closed = ::close(fd) == 0;
    const bool published = synced && closed && ::renameat(directory, temporary.c_str(), directory, name.c_str()) == 0;
    if (!published) ::unlinkat(directory, temporary.c_str(), 0);
    const bool durable = published && ::fsync(directory) == 0;
    if (!published) return Publication::failed;
    return durable ? Publication::durable : Publication::uncertain;
}
} // namespace smoothie_control::linux_host
