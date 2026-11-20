#include "sc_platform/network_time.hpp"
#include <esp_netif_sntp.h>
#include <freertos/FreeRTOS.h>
namespace smoothie_control::platform {
Status synchronize_network_time() {
    // This runs only after a station has an address, on the network worker.
    // Do not fabricate a clock value or disable certificate verification.
    const esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    const auto initialized = esp_netif_sntp_init(&config);
    if (initialized != ESP_OK)
        return Status::failure("time_sync_unavailable", "Could not start network time synchronization");
    const auto synchronized = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000));
    esp_netif_sntp_deinit();
    if (synchronized == ESP_ERR_TIMEOUT)
        return Status::failure("time_sync_timeout", "Network time synchronization timed out");
    if (synchronized != ESP_OK)
        return Status::failure("time_sync_failed", "Network time synchronization failed");
    return {};
}
}
