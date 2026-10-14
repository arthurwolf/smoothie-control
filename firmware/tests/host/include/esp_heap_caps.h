#pragma once
#include "esp_err.h"
#include <atomic>
#include <cstdlib>
inline constexpr unsigned MALLOC_CAP_DMA=1,MALLOC_CAP_INTERNAL=2,MALLOC_CAP_8BIT=4,MALLOC_CAP_SPIRAM=8;
inline std::atomic<bool> host_fail_allocation{false};
inline std::atomic<size_t> host_live_allocations{0};
using HostAllocationFailure=void(*)(size_t,uint32_t,const char*);
inline HostAllocationFailure host_allocation_failure=nullptr;
inline void* heap_caps_malloc(size_t bytes,unsigned capabilities){
    if(host_fail_allocation.load()){if(host_allocation_failure)host_allocation_failure(bytes,capabilities,"host");return nullptr;}
    auto* p=std::malloc(bytes);if(p)++host_live_allocations;return p;
}
inline void heap_caps_free(void* p){if(p){--host_live_allocations;std::free(p);}}
inline esp_err_t heap_caps_register_failed_alloc_callback(HostAllocationFailure callback){host_allocation_failure=callback;return ESP_OK;}
