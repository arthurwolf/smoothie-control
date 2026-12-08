#pragma once

#include "../transport/smoothieware_v2_staging.hpp"

#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>

namespace smoothie_control::linux_host {

// Read from offset zero without changing the caller's descriptor position.
inline std::optional<Bytes> read_reviewed_program_file(int file, std::size_t size) {
    if (!size || size > max_program_bytes) return {};
    struct stat before {};
    if (fstat(file, &before) != 0 || !S_ISREG(before.st_mode) ||
        before.st_size != static_cast<off_t>(size)) return {};

    Bytes bytes(size);
    std::size_t offset = 0;
    while (offset < size) {
        const auto count = pread(file, bytes.data() + offset, size - offset, offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return {};
        offset += static_cast<std::size_t>(count);
    }
    std::uint8_t extra;
    ssize_t tail;
    do { tail = pread(file, &extra, 1, offset); } while (tail < 0 && errno == EINTR);
    struct stat after {};
    if (tail != 0 || fstat(file, &after) != 0 || after.st_size != before.st_size ||
        after.st_mtim.tv_sec != before.st_mtim.tv_sec || after.st_mtim.tv_nsec != before.st_mtim.tv_nsec ||
        after.st_ctim.tv_sec != before.st_ctim.tv_sec || after.st_ctim.tv_nsec != before.st_ctim.tv_nsec) return {};
    return bytes;
}

} // namespace smoothie_control::linux_host
