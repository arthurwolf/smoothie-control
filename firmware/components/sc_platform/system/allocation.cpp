#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/base.hpp"
#include "sc_platform/boot_trace.hpp"
#ifdef ESP_PLATFORM
#include <esp_attr.h>
#include <esp_log.h>
#endif
#ifndef CONFIG_SC_ALLOCATION_RESERVE_INTERNAL_BYTES
#define CONFIG_SC_ALLOCATION_RESERVE_INTERNAL_BYTES 32768  // the ESP-IDF test projects do not load firmware/Kconfig.projbuild
#endif
namespace smoothie_control::platform {
#ifdef ESP_PLATFORM
void lvgl_allocator_link_anchor() noexcept;
#endif
std::atomic<bool> AllocationBoundary::failed_{false};
std::atomic<void*> AllocationBoundary::internal_{nullptr},AllocationBoundary::external_{nullptr};
std::atomic<void*> AllocationBoundary::optional_owner_{nullptr};
std::atomic<bool> AllocationBoundary::optional_failed_{false};
#if defined(ESP_PLATFORM) && CONFIG_IDF_TARGET_ESP32S3
namespace {
// Explicit internal state avoids the SDK's hidden atomic-helper spinlock.
// Never hold this mux across allocation, logging, callbacks or another lock.
DRAM_ATTR portMUX_TYPE optional_mux=portMUX_INITIALIZER_UNLOCKED;
DRAM_ATTR void* optional_owner=nullptr;
DRAM_ATTR bool optional_failure=false;
class OptionalStateLock {
public:
    OptionalStateLock()noexcept{portENTER_CRITICAL(&optional_mux);}
    ~OptionalStateLock(){portEXIT_CRITICAL(&optional_mux);}
};
}
#endif
OptionalAllocationAdmission AllocationBoundary::begin_optional()noexcept{
    using R=OptionalAllocationAdmission;
#if CONFIG_HEAP_ABORT_WHEN_ALLOCATION_FAILS
    return R::abort_policy;
#else
#if !defined(ESP_PLATFORM) || !CONFIG_IDF_TARGET_ESP32S3
    if constexpr (!std::atomic<void*>::is_always_lock_free || !std::atomic<bool>::is_always_lock_free) return R::unsupported;
#endif
    if(xPortInIsrContext())return R::interrupt;
    if(failed_.load())return R::fatal;
    if(!internal_.load())return R::missing_internal_reserve;
    if(!external_.load())return R::missing_external_reserve;
    void* task=xTaskGetCurrentTaskHandle();if(!task)return R::missing_task;
#if defined(ESP_PLATFORM) && CONFIG_IDF_TARGET_ESP32S3
    OptionalStateLock lock;
    if(optional_owner)return optional_owner==task?R::same_owner:R::foreign_owner;
    optional_owner=task;optional_failure=false;return R::admitted;
#else
    void* expected=nullptr;
    if(!optional_owner_.compare_exchange_strong(expected,task))return expected==task?R::same_owner:R::foreign_owner;
    optional_failed_.store(false);return R::admitted;
#endif
#endif
}
bool AllocationBoundary::optional_failed()noexcept{
#if defined(ESP_PLATFORM) && CONFIG_IDF_TARGET_ESP32S3
    if(xPortInIsrContext())return false;
    void* task=xTaskGetCurrentTaskHandle();
    OptionalStateLock lock;
    return task&&task==optional_owner&&optional_failure;
#elif !defined(ESP_PLATFORM)
    void* task=xTaskGetCurrentTaskHandle();
    return task&&task==optional_owner_.load()&&optional_failed_.load();
#else
    return optional_failed_.load();
#endif
}
void AllocationBoundary::end_optional()noexcept{
#if defined(ESP_PLATFORM) && CONFIG_IDF_TARGET_ESP32S3
    if(xPortInIsrContext())return;
    void* task=xTaskGetCurrentTaskHandle();
    OptionalStateLock lock;
    if(task&&task==optional_owner){optional_owner=nullptr;optional_failure=false;}
#elif !defined(ESP_PLATFORM)
    void* task=xTaskGetCurrentTaskHandle();
    if(task)optional_owner_.compare_exchange_strong(task,nullptr);
#else
    optional_owner_.store(nullptr);
#endif
}
void AllocationBoundary::notice(size_t bytes,uint32_t caps,const char* function)noexcept{
#if defined(ESP_PLATFORM) && CONFIG_IDF_TARGET_ESP32S3
    if(!xPortInIsrContext()){
        void* task=xTaskGetCurrentTaskHandle();
        OptionalStateLock lock;
        if(task&&task==optional_owner){optional_failure=true;return;}
    }
#else
    if constexpr (std::atomic<void*>::is_always_lock_free && std::atomic<bool>::is_always_lock_free) {
        if(!xPortInIsrContext()){
            void* task=xTaskGetCurrentTaskHandle();
            if(task&&task==optional_owner_.load()){optional_failed_.store(true);return;}
        }
    }
#endif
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
    auto* internal=heap_caps_malloc(smoothie_control::platform::kHasBulkMemory?CONFIG_SC_ALLOCATION_RESERVE_INTERNAL_BYTES:16384,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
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
