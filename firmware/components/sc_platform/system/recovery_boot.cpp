#include "sc_platform/recovery_boot.hpp"
#include <atomic>
#include "sdkconfig.h"
#if CONFIG_SC_DIAG_USB_SD_ONLY && CONFIG_IDF_TARGET_ESP32S3 && \
    (CONFIG_SC_BOARD_WS_349_BAR || CONFIG_SC_BOARD_WS_241_AMOLED) && \
    !CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
#define SC_DIAG_USB_TRIAL_RECOVERY 1
#if !CONFIG_SC_PROFILE_CONFIRMED || !CONFIG_SC_USB_COMPOSITE || !CONFIG_SC_DEBUG_USB || CONFIG_SC_MACHINE_ENABLED
#error "SD-only USB trial recovery requires a confirmed machine-disabled composite debug image"
#endif
#if !(CONFIG_ESP_SYSTEM_PANIC_PRINT_REBOOT || CONFIG_ESP_SYSTEM_PANIC_SILENT_REBOOT)
#error "SD-only USB trial recovery requires a rebooting panic policy"
#endif
#if !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
#error "SD-only USB trial recovery requires SDK application rollback"
#endif
#else
#define SC_DIAG_USB_TRIAL_RECOVERY 0
#endif
#if (CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED) || SC_DIAG_USB_TRIAL_RECOVERY
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "sc_recovery_policy.h"
#endif
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
#include "nvs.h"
#include "nvs_flash.h"
#include "hal/wdt_hal.h"
#elif SC_DIAG_USB_TRIAL_RECOVERY
#include "esp_ota_ops.h"
#endif
namespace smoothie_control::platform {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
namespace {
bool supervised=true, acknowledged=false;
std::atomic<int64_t> heartbeat{0};
std::atomic<int64_t> host_ping{0};
std::atomic<bool> metadata_valid{false};
}
#elif SC_DIAG_USB_TRIAL_RECOVERY
namespace {
std::atomic<int64_t> heartbeat{0}, host_ping{0};
std::atomic<int64_t> continuous_host_since{0};
int64_t healthy_since=0;
bool healthy_interval=false;
bool running_state(esp_ota_img_states_t& state) {
    const auto* partition=esp_ota_get_running_partition();
    return partition && esp_ota_get_state_partition(partition,&state)==ESP_OK &&
           (state==ESP_OTA_IMG_NEW || state==ESP_OTA_IMG_PENDING_VERIFY || state==ESP_OTA_IMG_VALID);
}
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
#elif SC_DIAG_USB_TRIAL_RECOVERY
    // Native-USB boards have no independent rescue application. Keep a trial
    // pending until the real host has demonstrated its only recovery link.
    heartbeat.store(esp_timer_get_time(),std::memory_order_relaxed);
    host_ping.store(0,std::memory_order_relaxed);
    continuous_host_since.store(0,std::memory_order_relaxed);
    healthy_since=0;
    healthy_interval=false;
    esp_task_wdt_config_t config{30000, 0, true};
    const auto result=esp_task_wdt_status(nullptr)==ESP_ERR_INVALID_STATE
        ? esp_task_wdt_init(&config) : esp_task_wdt_reconfigure(&config);
    ESP_ERROR_CHECK(result);
    ESP_ERROR_CHECK(esp_task_wdt_add(nullptr));
#endif
}
void recovery_watchdog_feed() {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    const auto now=esp_timer_get_time();
    // A healthy loop cannot conceal a broken USB interface during development.
    if (!sc_recovery_lease_alive(supervised, now/1000, heartbeat.load(std::memory_order_relaxed)/1000)) return;
    ESP_ERROR_CHECK(esp_task_wdt_reset());
#elif SC_DIAG_USB_TRIAL_RECOVERY
    esp_ota_img_states_t state{};
    if (!running_state(state)) return;
    const auto now=esp_timer_get_time();
    if (state!=ESP_OTA_IMG_VALID &&
        !sc_recovery_lease_alive(true,now/1000,heartbeat.load(std::memory_order_relaxed)/1000)) return;
    ESP_ERROR_CHECK(esp_task_wdt_reset());
#endif
}
void recovery_host_heartbeat() {
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED
    const auto now=esp_timer_get_time();
    heartbeat.store(now,std::memory_order_relaxed);
    host_ping.store(now,std::memory_order_relaxed);
#elif SC_DIAG_USB_TRIAL_RECOVERY
    const auto now=esp_timer_get_time();
    const auto previous=host_ping.load(std::memory_order_acquire);
    if (!previous || now<previous || now-previous>=15000000)
        continuous_host_since.store(now,std::memory_order_relaxed);
    heartbeat.store(now,std::memory_order_relaxed);
    // Publish the continuity boundary before the timestamp that makes this
    // ping recent. A delayed health sample cannot bridge a lost host lease.
    host_ping.store(now,std::memory_order_release);
#endif
}
bool recovery_usb_heartbeat_recent() {
#if (CONFIG_IDF_TARGET_ESP32S3 && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC && !CONFIG_SC_BOARD_EMULATED) || SC_DIAG_USB_TRIAL_RECOVERY
    const auto now=esp_timer_get_time();
#if SC_DIAG_USB_TRIAL_RECOVERY
    const auto at=host_ping.load(std::memory_order_acquire);
#else
    const auto at=host_ping.load(std::memory_order_relaxed);
#endif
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
#elif SC_DIAG_USB_TRIAL_RECOVERY
    esp_ota_img_states_t state{};
    if (!healthy || !running_state(state) ||
        (state!=ESP_OTA_IMG_VALID && !recovery_usb_heartbeat_recent())) {
        healthy_interval=false;
        return false;
    }
    const auto now=esp_timer_get_time();
    if (!healthy_interval || now<healthy_since) {
        healthy_since=now;
        healthy_interval=true;
    }
    const auto host_since=continuous_host_since.load(std::memory_order_relaxed);
    if (state!=ESP_OTA_IMG_VALID && host_since>healthy_since)
        healthy_since=host_since;
    return now-healthy_since>=30000000;
#else
    return healthy;
#endif
}
}
