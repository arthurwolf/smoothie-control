#pragma once
#include "network_state.hpp"
#include <freertos/FreeRTOS.h>
struct esp_sntp_config_t { const char *server; };
#define ESP_NETIF_SNTP_DEFAULT_CONFIG(name) esp_sntp_config_t{name}
namespace sntp_double { inline esp_err_t init=ESP_OK, wait=ESP_OK; inline unsigned initializes=0, waits=0, deinits=0; inline TickType_t timeout=0; }
inline esp_err_t esp_netif_sntp_init(const esp_sntp_config_t*) { ++sntp_double::initializes; return sntp_double::init; }
inline esp_err_t esp_netif_sntp_sync_wait(TickType_t ticks) { ++sntp_double::waits; sntp_double::timeout=ticks; return sntp_double::wait; }
inline void esp_netif_sntp_deinit() { ++sntp_double::deinits; }
