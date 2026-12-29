#pragma once

#include "../transport/smoothieware_v2_staging.hpp"

#include <algorithm>
#include <cerrno>
#include <functional>
#include <sys/stat.h>
#include <unistd.h>

namespace smoothie_control::linux_host {

inline bool matches_program_revision(int file, const struct stat& reviewed) {
    struct stat current {};
    return fstat(file, &current) == 0 && S_ISREG(current.st_mode) &&
           current.st_dev == reviewed.st_dev && current.st_ino == reviewed.st_ino &&
           current.st_size == reviewed.st_size &&
           current.st_mtim.tv_sec == reviewed.st_mtim.tv_sec && current.st_mtim.tv_nsec == reviewed.st_mtim.tv_nsec &&
           current.st_ctim.tv_sec == reviewed.st_ctim.tv_sec && current.st_ctim.tv_nsec == reviewed.st_ctim.tv_nsec;
}

// Read from offset zero without changing the caller's descriptor position.
inline std::optional<Bytes> read_reviewed_program_file(int file, std::size_t size,
                                                       const std::function<bool()>& still_current) {
    if (!size || size > max_program_bytes || !still_current || !still_current()) return {};
    struct stat before {};
    if (fstat(file, &before) != 0 || !S_ISREG(before.st_mode) ||
        before.st_size != static_cast<off_t>(size)) return {};

    Bytes bytes(size);
    std::size_t offset = 0;
    constexpr std::size_t chunk_size = 64 * 1024;
    while (offset < size) {
        if (!still_current()) return {};
        const auto count = pread(file, bytes.data() + offset, std::min(chunk_size, size - offset), offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return {};
        offset += static_cast<std::size_t>(count);
    }
    std::uint8_t extra;
    ssize_t tail;
    do {
        if (!still_current()) return {};
        tail = pread(file, &extra, 1, offset);
    } while (tail < 0 && errno == EINTR);
    if (tail != 0 || !matches_program_revision(file, before) || !still_current()) return {};
    return bytes;
}

} // namespace smoothie_control::linux_host
