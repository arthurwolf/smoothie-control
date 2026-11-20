#pragma once
#include "esp_err.h"
#include <atomic>
#include <cstdlib>
#include <cstring>
inline constexpr unsigned MALLOC_CAP_DMA=1,MALLOC_CAP_INTERNAL=2,MALLOC_CAP_8BIT=4,MALLOC_CAP_SPIRAM=8;
inline std::atomic<bool> host_fail_allocation{false};
inline std::atomic<size_t> host_live_allocations{0};
inline std::atomic<int> host_allocations_before_failure{-1};
inline std::atomic<bool> host_enforce_largest_block{false};
inline std::atomic<size_t> host_free_bytes{8*1024*1024};
// Host double: tests lower the ceiling to model fragmented internal DMA RAM.
inline std::atomic<size_t> host_largest_free_block{8*1024*1024};
// Model fragmentation after the two image allocations, independently of aggregate free RAM.
inline std::atomic<int> host_allocations_before_fragmentation{-1};
inline std::atomic<size_t> host_fragmented_largest_block{8*1024*1024};
inline size_t heap_caps_get_largest_free_block(unsigned){return host_fail_allocation.load()?0:host_largest_free_block.load();}
// Diagnostics doubles keep aggregate free space distinct from the largest block.
inline size_t heap_caps_get_free_size(unsigned){return host_fail_allocation.load()?0:host_free_bytes.load();}
inline size_t heap_caps_get_minimum_free_size(unsigned caps){return heap_caps_get_largest_free_block(caps);}
using HostAllocationFailure=void(*)(size_t,uint32_t,const char*);
inline HostAllocationFailure host_allocation_failure=nullptr;
inline void* heap_caps_malloc(size_t bytes,unsigned capabilities){
    if(host_fail_allocation.load()||host_allocations_before_failure.load()==0||
       (host_enforce_largest_block.load()&&bytes>host_largest_free_block.load())){if(host_allocation_failure)host_allocation_failure(bytes,capabilities,"host");return nullptr;}
    auto* p=std::malloc(bytes);if(p){
        ++host_live_allocations;if(host_allocations_before_failure.load()>0)--host_allocations_before_failure;
        if(host_allocations_before_fragmentation.load()>0&&--host_allocations_before_fragmentation==0)
            host_largest_free_block=host_fragmented_largest_block.load();
    }return p;
}
inline void heap_caps_free(void* p){if(p){--host_live_allocations;std::free(p);}}
inline esp_err_t heap_caps_register_failed_alloc_callback(HostAllocationFailure callback){host_allocation_failure=callback;return ESP_OK;}

inline void* heap_caps_calloc(size_t count,size_t size,unsigned caps){auto* p=heap_caps_malloc(count*size,caps);if(p)std::memset(p,0,count*size);return p;}
