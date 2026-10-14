#include "sc_platform/base.hpp"
namespace smoothie_control::platform {
std::atomic<bool> AllocationBoundary::failed_{false};
std::atomic<void*> AllocationBoundary::internal_{nullptr},AllocationBoundary::external_{nullptr};
bool AllocationBoundary::initialize()noexcept{
    if(failed_.load())return false;
    auto* internal=heap_caps_malloc(32768,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    auto* external=heap_caps_malloc(65536,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!internal||!external){heap_caps_free(internal);heap_caps_free(external);return false;}
    internal_.store(internal);external_.store(external);
    if(heap_caps_register_failed_alloc_callback(&AllocationBoundary::notice)!=ESP_OK){failed();return false;}
    return true;
}
void AllocationBoundary::release()noexcept{heap_caps_free(internal_.exchange(nullptr));heap_caps_free(external_.exchange(nullptr));}
void AllocationBoundary::failed()noexcept{failed_.store(true);release();}
}
