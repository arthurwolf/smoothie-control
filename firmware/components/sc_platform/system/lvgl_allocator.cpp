// LVGL allocator hook (CONFIG_LV_USE_CUSTOM_MALLOC): keeps small and medium LVGL blocks in internal RAM while a
// floor of internal RAM stays free, and sends everything else to the default heap (PSRAM). Policy: memory_placement.hpp.
#include <lvgl.h>

#if LV_USE_STDLIB_MALLOC == LV_STDLIB_CUSTOM
#include "sc_platform/memory_placement.hpp"
#include <cstdlib>
#include <esp_heap_caps.h>
#include <sdkconfig.h>

namespace {
using smoothie_control::platform::kLvglContiguousProbeBytes;
using smoothie_control::platform::lvgl_allocation_is_internal;

constexpr unsigned kInternalCaps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;

void *allocate_preferring_internal(size_t bytes) {
    // The probe runs before the allocation because a failed heap_caps_malloc trips the global allocation-failure
    // boundary even when the fallback would have succeeded.
    const size_t available = bytes < kLvglContiguousProbeBytes ? heap_caps_get_free_size(kInternalCaps)
                                                               : heap_caps_get_largest_free_block(kInternalCaps);
    if (lvgl_allocation_is_internal(bytes, available, CONFIG_SC_LVGL_INTERNAL_MAX_BLOCK_BYTES,
                                    CONFIG_SC_LVGL_INTERNAL_FLOOR_BYTES))
        if (void *internal = heap_caps_malloc(bytes, kInternalCaps))
            return internal;
    return std::malloc(bytes);
}
}  // namespace

extern "C" {
void lv_mem_init(void) {}
void lv_mem_deinit(void) {}
lv_mem_pool_t lv_mem_add_pool(void *, size_t) { return nullptr; }
void lv_mem_remove_pool(lv_mem_pool_t) {}

void *lv_malloc_core(size_t size) { return allocate_preferring_internal(size); }
void lv_free_core(void *pointer) { std::free(pointer); }

// Resizing keeps the block wherever the heap puts it: LVGL only grows long-lived lists and buffers this way.
void *lv_realloc_core(void *pointer, size_t new_size) { return std::realloc(pointer, new_size); }

void lv_mem_monitor_core(lv_mem_monitor_t *) {}
lv_result_t lv_mem_test_core(void) { return LV_RESULT_OK; }
}
#endif

// Retain the allocator hooks when LVGL references them across static archives.
namespace smoothie_control::platform { void lvgl_allocator_link_anchor() noexcept {} }
