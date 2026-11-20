#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace smoothie_control::platform::interface_flash_mount_policy {

inline constexpr size_t erased_scan_chunk_bytes = 4096;

template <class Read>
bool partition_is_erased(size_t size, Read&& read) {
    std::array<uint8_t, erased_scan_chunk_bytes> bytes;
    for (size_t offset = 0; offset < size;) {
        const size_t count = std::min(bytes.size(), size - offset);
        if (!read(offset, bytes.data(), count))
            return false;
        for (size_t index = 0; index < count; ++index)
            if (bytes[index] != 0xff)
                return false;
        offset += count;
    }
    return true;
}

template <class Result>
struct MountOutcome {
    Result result;
    bool freshly_formatted;
};

// A valid filesystem has a programmed first sector. Only when that sector is
// erased do we scan the remaining partition, preserving the pristine-only
// format rule without retrying a failed wear-levelling mount.
template <class Result, class IsErasedPrefix, class IsErased, class Mount>
MountOutcome<Result> mount_existing_or_format_pristine(
    Result success, IsErasedPrefix&& is_erased_prefix, IsErased&& is_erased,
    Mount&& mount) {
    const bool pristine = is_erased_prefix() && is_erased();
    const Result mounted = mount(pristine);
    return {mounted, pristine && mounted == success};
}

} // namespace smoothie_control::platform::interface_flash_mount_policy
