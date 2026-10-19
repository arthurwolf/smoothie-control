#pragma once
#include "esp_err.h"
#include <atomic>
#include <cstdlib>
#include <cstring>
inline constexpr unsigned MALLOC_CAP_DMA=1,MALLOC_CAP_INTERNAL=2,MALLOC_CAP_8BIT=4,MALLOC_CAP_SPIRAM=8;
inline std::atomic<bool> host_fail_allocation{false};
inline std::atomic<size_t> host_live_allocations{0};
// Host double: tests lower the ceiling to model fragmented internal DMA RAM.
inline std::atomic<size_t> host_largest_free_block{8*1024*1024};
inline size_t heap_caps_get_largest_free_block(unsigned){return host_fail_allocation.load()?0:host_largest_free_block.load();}
using HostAllocationFailure=void(*)(size_t,uint32_t,const char*);
inline HostAllocationFailure host_allocation_failure=nullptr;
inline void* heap_caps_malloc(size_t bytes,unsigned capabilities){
    if(host_fail_allocation.load()){if(host_allocation_failure)host_allocation_failure(bytes,capabilities,"host");return nullptr;}
    auto* p=std::malloc(bytes);if(p)++host_live_allocations;return p;
}
inline void heap_caps_free(void* p){if(p){--host_live_allocations;std::free(p);}}
inline esp_err_t heap_caps_register_failed_alloc_callback(HostAllocationFailure callback){host_allocation_failure=callback;return ESP_OK;}

inline void* heap_caps_calloc(size_t count,size_t size,unsigned caps){auto* p=heap_caps_malloc(count*size,caps);if(p)std::memset(p,0,count*size);return p;}
