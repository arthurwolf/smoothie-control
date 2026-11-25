#include "composition.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/dev_watchdog.hpp"
#include "sc_platform/recovery_boot.hpp"
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
namespace {[[noreturn]] void retain_faulted_owners(){for(;;)vTaskDelay(pdMS_TO_TICKS(1000));}}
extern "C" void app_main(){
    using namespace smoothie_control::platform;
    recovery_watchdog_start();
    dev_watchdog_start();
    debug_stage("app_main");
    // Allocation exceptions are a private implementation mechanism, with an
    // emergency pool and no unwinding through the ESP-IDF C/task boundary.
    if(!AllocationBoundary::initialize()){
        ESP_LOGE("sc_boot","resource_limit: emergency allocation reserve");
        for(;;)vTaskDelay(pdMS_TO_TICKS(1000));
    }
    try{
        // The composition root owns large diagnostics and service state. Keep
        // that object off the finite main-task stack, alive through teardown.
        auto application_owner=std::make_unique<Application>();
        Application& application=*application_owner;
#ifdef CONFIG_SC_SCHEDULER_PRIORITY
        // IDF FreeRTOS has no vTaskCoreAffinitySet; the core split comes from the latency profile's Kconfig pinning,
        // so the scheduler can only claim priority over the storage, audio, plugin, update and net workers.
        vTaskPrioritySet(nullptr,CONFIG_SC_SCHEDULER_PRIORITY);
#endif
        try{
            const auto status=application.initialize();
            if(!status.ok())ESP_LOGE("sc_boot","%s: %s",status.code.c_str(),status.message.c_str());
            if(status.ok()&&application.services_initialized())ESP_LOGI("sc_boot","Application services initialized");
            if(!application.services_initialized())application.shutdown();
            bool first_turn=true;
            for(;;){
                try{if(application.shutdown_requested()||AllocationBoundary::is_failed()){if(AllocationBoundary::is_failed()){AllocationBoundary::failed();debug_stage("scheduler_allocation_failed");smoothie_control::platform::dev_watchdog_command("now");}application.shutdown();}else application.turn();}
                catch(const std::bad_alloc&){
                    ESP_LOGE("sc_memory","main stack free minimum at allocation failure: %u bytes",unsigned(uxTaskGetStackHighWaterMark(nullptr)));
                    const bool exhausted=AllocationBoundary::is_failed();AllocationBoundary::failed();debug_stage("scheduler_exception");ESP_LOGE("sc_memory","resource_limit: scheduler allocation; retiring services");if(exhausted)retain_faulted_owners();}
                catch(const std::length_error&){const bool exhausted=AllocationBoundary::is_failed();AllocationBoundary::failed();debug_stage("scheduler_exception");ESP_LOGE("sc_memory","resource_limit: scheduler container bound; retiring services");if(exhausted)retain_faulted_owners();}
                if(first_turn){first_turn=false;ESP_LOGI("sc_boot","First scheduler turn on core %d at priority %u; main stack free minimum: %u bytes",int(xPortGetCoreID()),unsigned(uxTaskPriorityGet(nullptr)),unsigned(uxTaskGetStackHighWaterMark(nullptr)));}
                if(!application.shutdown_requested()&&!AllocationBoundary::is_failed()&&application.services_initialized())
                    recovery_watchdog_feed();
                application.wait_for_work();
            }
        }catch(const std::bad_alloc&){AllocationBoundary::failed();ESP_LOGE("sc_boot","resource_limit: startup allocation");}
         catch(const std::length_error&){AllocationBoundary::failed();ESP_LOGE("sc_boot","resource_limit: startup container bound");}
        // Keep partial-startup owners alive until checked teardown succeeds.
        for(;;){try{application.shutdown();}catch(const std::bad_alloc&){AllocationBoundary::failed();retain_faulted_owners();}catch(const std::length_error&){AllocationBoundary::failed();retain_faulted_owners();}vTaskDelay(pdMS_TO_TICKS(1000));}
    }catch(const std::bad_alloc&){AllocationBoundary::failed();ESP_LOGE("sc_boot","resource_limit: application ownership construction");}
     catch(const std::length_error&){AllocationBoundary::failed();ESP_LOGE("sc_boot","resource_limit: application ownership bound");}
    for(;;)vTaskDelay(pdMS_TO_TICKS(1000));
}
