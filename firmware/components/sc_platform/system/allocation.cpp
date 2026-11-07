#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/base.hpp"
#include "sc_platform/boot_trace.hpp"
#ifdef ESP_PLATFORM
#include <esp_log.h>
#endif
namespace smoothie_control::platform {
#ifdef ESP_PLATFORM
void lvgl_allocator_link_anchor() noexcept;
#endif
std::atomic<bool> AllocationBoundary::failed_{false};
std::atomic<void*> AllocationBoundary::internal_{nullptr},AllocationBoundary::external_{nullptr};
void AllocationBoundary::notice(size_t bytes,uint32_t caps,const char* function)noexcept{
    failed_.store(true);
    boot_trace_allocation_failed(bytes,caps);
#ifdef ESP_PLATFORM
    ESP_EARLY_LOGE("sc_memory","Allocation failed: %u bytes caps 0x%lx at %s",static_cast<unsigned>(bytes),static_cast<unsigned long>(caps),function);
    ESP_EARLY_LOGE("sc_memory","Free after failure: internal %u (largest %u), external %u (largest %u)",
        static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)),
        static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)));
#else
    (void)bytes;(void)caps;(void)function;
#endif
}
bool AllocationBoundary::initialize()noexcept{
#ifdef ESP_PLATFORM
    lvgl_allocator_link_anchor();
#endif
    if(failed_.load())return false;
    auto* internal=heap_caps_malloc(smoothie_control::platform::kHasBulkMemory?32768:16384,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    // Without PSRAM the "external" reserve is internal RAM too, so keep it small.
    auto* external=heap_caps_malloc(smoothie_control::platform::kHasBulkMemory?65536:8192,smoothie_control::platform::kBulkCaps);
    if(!internal||!external){heap_caps_free(internal);heap_caps_free(external);return false;}
    internal_.store(internal);external_.store(external);
    if(heap_caps_register_failed_alloc_callback(&AllocationBoundary::notice)!=ESP_OK){failed();return false;}
    return true;
}
void AllocationBoundary::release()noexcept{heap_caps_free(internal_.exchange(nullptr));heap_caps_free(external_.exchange(nullptr));}
void AllocationBoundary::failed()noexcept{failed_.store(true);release();}
}
