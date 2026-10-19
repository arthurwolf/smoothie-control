#pragma once
// Placement policy for the allocations LVGL makes through its allocator hook.
//
// Ordinary malloc goes to PSRAM (CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=0), which is slow and contends with the LCD DMA.
// LVGL's own objects, styles, draw tasks and layer buffers are touched on every strip, so they are worth keeping in
// internal RAM, but only while enough internal RAM is left for DMA buffers, USB and Wi-Fi.
//
// Invariants:
//   * A block above `max_block` bytes never goes internal; `max_block == 0` disables the preference entirely.
//   * An internal block is only chosen when `available` still leaves `floor` bytes afterwards. `available` is the
//     caller's best measure of what one allocation could use (the total free size for small requests, the largest free
//     block for large ones, because a failed internal allocation trips the global allocation-failure boundary).
//   * The decision is pure: no heap access, so it is testable on the host.
#include <cstddef>

namespace smoothie_control::platform {

/** Whether a LVGL allocation of `bytes` should be tried in internal RAM first. */
constexpr bool lvgl_allocation_is_internal(size_t bytes, size_t available, size_t max_block, size_t floor) noexcept {
    if (bytes == 0 || bytes > max_block) return false;
    return available > floor && available - floor >= bytes;
}

/** Requests from this size up are measured by the largest free block instead of the cheaper total free size. */
constexpr size_t kLvglContiguousProbeBytes = 1024;

}  // namespace smoothie_control::platform
