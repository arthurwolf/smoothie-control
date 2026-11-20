#pragma once
#include <esp_err.h>
struct esp_partition_t {};
enum esp_ota_img_states_t {ESP_OTA_IMG_NEW,ESP_OTA_IMG_PENDING_VERIFY,ESP_OTA_IMG_VALID};
namespace recovery_double {
inline esp_partition_t partition;
inline bool partition_present=true;
inline esp_err_t state_error=ESP_OK;
inline esp_ota_img_states_t state=ESP_OTA_IMG_PENDING_VERIFY;
}
inline const esp_partition_t* esp_ota_get_running_partition() { return recovery_double::partition_present?&recovery_double::partition:nullptr; }
inline esp_err_t esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t* out) {
    *out=recovery_double::state; return recovery_double::state_error;
}
