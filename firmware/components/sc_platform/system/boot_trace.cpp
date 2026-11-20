#include "sc_platform/boot_trace.hpp"
#ifdef ESP_PLATFORM
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_debug_helpers.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <cstring>
#include <cstdio>
#include <atomic>
// Fixed words, readable from the flashed ELF's symbol address in ROM recovery.
// 0 magic, 1 version, 2 boot counter, 3 free internal, 4 largest internal block,
// 5 failed allocation bytes, 6 failed capabilities, 7..31 stage text (no pointers).
// RTC retention depends on reset/power history; absent/stale data is inconclusive.
extern "C" { RTC_NOINIT_ATTR volatile uint32_t sc_boot_trace[32]; }
namespace smoothie_control::platform {
namespace {
uint32_t allocation_frames[64]{};
// Heap state of the failed allocation's own caps, captured inside the failure callback (DIAG wifi-2026-11-07); the stage snapshot is taken later, after shutdown freed memory.
uint32_t failure_free=0,failure_largest=0;
char previous_stage[1100]="unknown";
char previous_catalogue[128]="unknown";
char previous_selection[128]="unknown";
std::atomic<bool> catalogue_write_failed{false};
// Last stage the previous run stored before it stopped; read once at app_main, before this run overwrites it.
void read_previous_stage() noexcept {
#if CONFIG_SC_DEBUG_USB && !CONFIG_SC_BOARD_EMULATED
    nvs_handle_t reader=0;
    if(nvs_flash_init()!=ESP_OK || nvs_open("sc_boot_trace",NVS_READONLY,&reader)!=ESP_OK)return;
    size_t size=sizeof(previous_stage);
    if(nvs_get_str(reader,"stage",previous_stage,&size)!=ESP_OK)std::snprintf(previous_stage,sizeof(previous_stage),"none");
    size=sizeof(previous_catalogue);
    if(nvs_get_str(reader,"cat_stage",previous_catalogue,&size)!=ESP_OK)std::snprintf(previous_catalogue,sizeof(previous_catalogue),"none");
    size=sizeof(previous_selection);
    if(nvs_get_str(reader,"select_stage",previous_selection,&size)!=ESP_OK)std::snprintf(previous_selection,sizeof(previous_selection),"none");
    nvs_close(reader);
#endif
}
void persist_stage(const char* name,const char* key="stage") noexcept {
#if CONFIG_SC_DEBUG_USB && !CONFIG_SC_BOARD_EMULATED  // QEMU flash writes crash the emulator; the trace stays in RAM there
    // Diagnostic namespace only: never erase NVS or touch settings/credentials.
    // RTC RAM is lost on this board's recovery reset; NVS survives that reset.
    static nvs_handle_t handle=0;
    if(!handle){
        if(nvs_flash_init()!=ESP_OK || nvs_open("sc_boot_trace",NVS_READWRITE,&handle)!=ESP_OK)return;
    }
    char snapshot[1024];
    std::snprintf(snapshot,sizeof(snapshot),"%s free=%lu largest=%lu failed=%lu caps=%lx external=%lu extlargest=%lu stack_low_bytes=%lu",name,
        static_cast<unsigned long>(sc_boot_trace[3]),static_cast<unsigned long>(sc_boot_trace[4]),
        static_cast<unsigned long>(sc_boot_trace[5]),static_cast<unsigned long>(sc_boot_trace[6]),
        static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)),
        static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)),
        static_cast<unsigned long>(uxTaskGetStackHighWaterMark(nullptr)));
    if(sc_boot_trace[5]){
        size_t used=std::strlen(snapshot);
        used+=std::snprintf(snapshot+used,sizeof(snapshot)-used," atfail_free=%lu atfail_largest=%lu",
            static_cast<unsigned long>(failure_free),static_cast<unsigned long>(failure_largest));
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
        read_previous_stage();
        boot_trace_catalogue_stage("not_entered",0);
#if CONFIG_SC_DIAG_ROUND_STORAGE_STACK
        boot_trace_selection_stage("not_entered");
#endif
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
const char* boot_trace_previous_stage()noexcept{return previous_stage;}
const char* boot_trace_previous_catalogue()noexcept{return previous_catalogue;}
const char* boot_trace_previous_selection()noexcept{return previous_selection;}
void boot_trace_selection_stage(const char* stage)noexcept{
#if CONFIG_SC_DEBUG_USB && !CONFIG_SC_BOARD_EMULATED && CONFIG_SC_DIAG_ROUND_STORAGE_STACK
    // Called at startup and then only by the serial storage worker; own key avoids other stage writers.
    static unsigned writes=0;
    if(writes>=32)return;
    if(++writes==32)stage="trace_limit";
    nvs_handle_t handle=0;
    if(nvs_open("sc_boot_trace",NVS_READWRITE,&handle)!=ESP_OK)return;
    char snapshot[128];
    std::snprintf(snapshot,sizeof(snapshot),"%s stack_low_bytes=%lu",stage,
        static_cast<unsigned long>(uxTaskGetStackHighWaterMark(nullptr)));
    if(nvs_set_str(handle,"select_stage",snapshot)==ESP_OK)(void)nvs_commit(handle);
    nvs_close(handle);
#else
    (void)stage;
#endif
}
bool boot_trace_catalogue_write_failed()noexcept{return catalogue_write_failed.load();}
void boot_trace_catalogue_stage(const char* stage,unsigned candidate,uint32_t identity)noexcept{
#if CONFIG_SC_DEBUG_USB && !CONFIG_SC_BOARD_EMULATED
    // The catalogue runs on the storage worker. Keep its trace separate from
    // the global stage, which other tasks can overwrite while decoding.
    static unsigned writes=0;
    if(writes>=32)return;
    if(++writes==32)stage="trace_limit";
    nvs_handle_t handle=0;
    if(nvs_open("sc_boot_trace",NVS_READWRITE,&handle)!=ESP_OK){catalogue_write_failed=true;return;}
    char snapshot[128];
    std::snprintf(snapshot,sizeof(snapshot),"%s candidate=%u id=%08lx stack_low_bytes=%lu",stage,candidate,
        static_cast<unsigned long>(identity),
        static_cast<unsigned long>(uxTaskGetStackHighWaterMark(nullptr)));
    const auto stored=nvs_set_str(handle,"cat_stage",snapshot);
    if(stored!=ESP_OK || nvs_commit(handle)!=ESP_OK)catalogue_write_failed=true;
    nvs_close(handle);
#else
    (void)stage;(void)candidate;(void)identity;
#endif
}
void boot_trace_error(const char* name)noexcept{persist_stage(name,"usb_error");}
void boot_trace_allocation_failed(size_t bytes,uint32_t caps)noexcept{
    // Preserve the original failure; secondary cleanup failures obscure it.
    // Backtrace helpers use the current stack and fixed storage, never the heap.
    if(sc_boot_trace[5])return;
    sc_boot_trace[5]=static_cast<uint32_t>(bytes);sc_boot_trace[6]=caps;
    failure_free=static_cast<uint32_t>(heap_caps_get_free_size(caps));
    failure_largest=static_cast<uint32_t>(heap_caps_get_largest_free_block(caps));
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
