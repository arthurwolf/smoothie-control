// Hardware acceptance only: this image deliberately fails and has no USB
// command handler. Install through the inactive-slot updater, never as rescue.
#include "sc_platform/recovery_boot.hpp"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdlib>
extern "C" void app_main() {
    using namespace smoothie_control::platform;
    recovery_watchdog_start();
    // Keep this deliberate crash image selected for three independent trials
    // so the rescue crash latch, rather than OTA rollback, is also exercised.
    ESP_ERROR_CHECK(esp_ota_mark_app_valid_cancel_rollback());
    nvs_handle_t handle=0;
    ESP_ERROR_CHECK(nvs_open_from_partition("rescue_state","sc_rescue",NVS_READONLY,&handle));
    uint32_t attempts=0;
    ESP_ERROR_CHECK(nvs_get_u32(handle,"attempts",&attempts));
    nvs_close(handle);
    if (attempts==1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        abort(); // Panic before the application could establish its console.
    }
    const auto started=esp_timer_get_time();
    for (;;) {
        // Second trial: a blocked scheduler. Third trial: scheduler alive but
        // no USB heartbeat; use the production lease/feed implementation.
        if (attempts>=3 && esp_timer_get_time()-started<15000000)
            recovery_watchdog_feed();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
