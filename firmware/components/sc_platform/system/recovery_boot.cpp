#include "sc_platform/recovery_boot.hpp"
#include <atomic>
#include "sdkconfig.h"
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "hal/wdt_hal.h"
#include "sc_recovery_policy.h"
#endif
namespace smoothie_control::platform {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
namespace {
bool supervised=true, acknowledged=false;
std::atomic<int64_t> heartbeat{0};
std::atomic<int64_t> host_ping{0};
std::atomic<bool> metadata_valid{false};
}
#endif
void recovery_watchdog_start() {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    heartbeat.store(esp_timer_get_time(),std::memory_order_relaxed);
    host_ping.store(0,std::memory_order_relaxed);
    metadata_valid.store(false,std::memory_order_relaxed);
    acknowledged=false;
    supervised=true;
    nvs_handle_t handle=0;
    if (nvs_flash_init_partition("rescue_state")==ESP_OK &&
        nvs_open_from_partition("rescue_state","sc_rescue",NVS_READONLY,&handle)==ESP_OK) {
        sc_recovery_metadata record{};
        record.has_attempts=nvs_get_u32(handle,"attempts",&record.attempts)==ESP_OK;
        record.has_lease=nvs_get_u32(handle,"lease",&record.lease)==ESP_OK;
        record.has_hold=nvs_get_u32(handle,"hold",&record.hold)==ESP_OK;
        const bool valid=sc_recovery_metadata_valid(&record);
        metadata_valid.store(valid,std::memory_order_relaxed);
        // Missing/corrupt metadata retains the supervised lease and cannot
        // qualify a local-only OTA trial.
        if(valid)supervised=record.lease==1;
        nvs_close(handle);
    }
    esp_task_wdt_config_t config{30000, 0, true};
    const auto result=esp_task_wdt_status(nullptr)==ESP_ERR_INVALID_STATE
        ? esp_task_wdt_init(&config) : esp_task_wdt_reconfigure(&config);
    ESP_ERROR_CHECK(result);
    ESP_ERROR_CHECK(esp_task_wdt_add(nullptr));
    // Hand off the boot watchdog only after the main scheduler is supervised.
    wdt_hal_context_t rtc_watchdog=RWDT_HAL_CONTEXT_DEFAULT();
    wdt_hal_write_protect_disable(&rtc_watchdog);
    wdt_hal_disable(&rtc_watchdog);
    wdt_hal_write_protect_enable(&rtc_watchdog);
#endif
}
void recovery_watchdog_feed() {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    const auto now=esp_timer_get_time();
    // A healthy loop cannot conceal a broken USB interface during development.
    if (!sc_recovery_lease_alive(supervised, now/1000, heartbeat.load(std::memory_order_relaxed)/1000)) return;
    ESP_ERROR_CHECK(esp_task_wdt_reset());
#endif
}
void recovery_host_heartbeat() {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    const auto now=esp_timer_get_time();
    heartbeat.store(now,std::memory_order_relaxed);
    host_ping.store(now,std::memory_order_relaxed);
#endif
}
bool recovery_usb_heartbeat_recent() {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    const auto now=esp_timer_get_time();
    const auto at=host_ping.load(std::memory_order_relaxed);
    return at>0 && now>=at && now-at<15000000;
#else
    return false;
#endif
}
bool recovery_metadata_valid() {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    return metadata_valid.load(std::memory_order_relaxed);
#else
    return false;
#endif
}
bool recovery_boot_healthy(bool healthy) {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    static int64_t since=0;
    if (!healthy) { since=0; return false; }
    const auto now=esp_timer_get_time();
    if (!since) since=now;
    if (now-since<30000000) return false;
    // A loss of health after acknowledgement starts another continuous interval.
    if (acknowledged) return true;
    nvs_handle_t handle=0;
    if (nvs_flash_init_partition("rescue_state")!=ESP_OK ||
        nvs_open_from_partition("rescue_state","sc_rescue",NVS_READWRITE,&handle)!=ESP_OK) return false;
    uint32_t readback=UINT32_MAX;
    const bool saved=nvs_set_u32(handle,"attempts",0)==ESP_OK &&
        nvs_commit(handle)==ESP_OK &&
        nvs_get_u32(handle,"attempts",&readback)==ESP_OK && readback==0;
    nvs_close(handle);
    acknowledged=saved;
    return saved;
#else
    return healthy;
#endif
}
}
