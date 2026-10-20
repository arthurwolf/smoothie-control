#include "sc_platform/boot_trace.hpp"
#ifdef ESP_PLATFORM
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_debug_helpers.h>
#include <esp_log.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <cstring>
#include <cstdio>
// Fixed words, readable from the flashed ELF's symbol address in ROM recovery.
// 0 magic, 1 version, 2 boot counter, 3 free internal, 4 largest internal block,
// 5 failed allocation bytes, 6 failed capabilities, 7..31 stage text (no pointers).
// RTC retention depends on reset/power history; absent/stale data is inconclusive.
extern "C" { RTC_NOINIT_ATTR volatile uint32_t sc_boot_trace[32]; }
namespace smoothie_control::platform {
namespace {
uint32_t allocation_frames[64]{};
void persist_stage(const char* name,const char* key="stage") noexcept {
#if CONFIG_SC_DEBUG_USB && !CONFIG_SC_BOARD_EMULATED  // QEMU flash writes crash the emulator; the trace stays in RAM there
    // Diagnostic namespace only: never erase NVS or touch settings/credentials.
    // RTC RAM is lost on this board's recovery reset; NVS survives that reset.
    static nvs_handle_t handle=0;
    if(!handle){
        if(nvs_flash_init()!=ESP_OK || nvs_open("sc_boot_trace",NVS_READWRITE,&handle)!=ESP_OK)return;
    }
    char snapshot[1024];
    std::snprintf(snapshot,sizeof(snapshot),"%s free=%lu largest=%lu failed=%lu caps=%lx external=%lu extlargest=%lu",name,
        static_cast<unsigned long>(sc_boot_trace[3]),static_cast<unsigned long>(sc_boot_trace[4]),
        static_cast<unsigned long>(sc_boot_trace[5]),static_cast<unsigned long>(sc_boot_trace[6]),
        static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)),
        static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)));
    if(sc_boot_trace[5]){
        size_t used=std::strlen(snapshot);
        for(auto pc:allocation_frames){
            if(!pc)break;
            used+=std::snprintf(snapshot+used,sizeof(snapshot)-used," %08lx",static_cast<unsigned long>(pc));
        }
    }
    const auto result=nvs_set_str(handle,key,snapshot);
    if(result==ESP_OK)nvs_commit(handle);
#else
    (void)name;
    (void)key;
#endif
}
}
void boot_trace_stage(const char* name)noexcept{
    if(std::strcmp(name,"app_main")==0){
        const auto count=sc_boot_trace[0]==0x53434254&&sc_boot_trace[1]==1?sc_boot_trace[2]+1:1;
        sc_boot_trace[0]=0x53434254;sc_boot_trace[1]=1;sc_boot_trace[2]=count;
        sc_boot_trace[5]=0;sc_boot_trace[6]=0;
        persist_stage("none","usb_error");
    }
    sc_boot_trace[3]=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    sc_boot_trace[4]=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    auto* destination=reinterpret_cast<volatile char*>(&sc_boot_trace[7]);
    size_t i=0;for(;i<99&&name[i];++i)destination[i]=name[i];
    for(;i<100;++i)destination[i]=0;
    persist_stage(name);
    ESP_LOGI("sc_boot","Stage %s: internal free %lu, largest %lu",name,
        static_cast<unsigned long>(sc_boot_trace[3]),static_cast<unsigned long>(sc_boot_trace[4]));
}
void boot_trace_error(const char* name)noexcept{persist_stage(name,"usb_error");}
void boot_trace_allocation_failed(size_t bytes,uint32_t caps)noexcept{
    // Preserve the original failure; secondary cleanup failures obscure it.
    // Backtrace helpers use the current stack and fixed storage, never the heap.
    if(sc_boot_trace[5])return;
    sc_boot_trace[5]=static_cast<uint32_t>(bytes);sc_boot_trace[6]=caps;
#if CONFIG_IDF_TARGET_ARCH_XTENSA
    esp_backtrace_frame_t frame{};
    esp_backtrace_get_start(&frame.pc,&frame.sp,&frame.next_pc);
    for(size_t i=0;i<64;++i){
        allocation_frames[i]=frame.pc;
        if(!frame.next_pc || !esp_backtrace_get_next_frame(&frame))break;
    }
#else
    // RISC-V (ESP32-C6) has no frame-walking helper; only the failed size and caps are recorded.
    allocation_frames[0]=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(__builtin_return_address(0)));
#endif
}
}
#endif
