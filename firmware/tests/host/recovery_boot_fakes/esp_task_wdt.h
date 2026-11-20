#pragma once
#include <esp_err.h>
#include <cassert>
struct esp_task_wdt_config_t { unsigned timeout_ms, idle_core_mask; bool trigger_panic; };
namespace recovery_double {
inline unsigned initialized=0, added=0, feeds=0;
inline bool already_initialized=false;
}
inline esp_err_t esp_task_wdt_status(void*) { return recovery_double::already_initialized?ESP_OK:ESP_ERR_INVALID_STATE; }
inline esp_err_t esp_task_wdt_init(const esp_task_wdt_config_t* config) {
    assert(config->timeout_ms==30000 && config->idle_core_mask==0 && config->trigger_panic);
    ++recovery_double::initialized; return ESP_OK;
}
inline esp_err_t esp_task_wdt_reconfigure(const esp_task_wdt_config_t* config) { return esp_task_wdt_init(config); }
inline esp_err_t esp_task_wdt_add(void*) { ++recovery_double::added; return ESP_OK; }
inline esp_err_t esp_task_wdt_reset() { ++recovery_double::feeds; return ESP_OK; }
#define ESP_ERROR_CHECK(value) assert((value)==ESP_OK)
