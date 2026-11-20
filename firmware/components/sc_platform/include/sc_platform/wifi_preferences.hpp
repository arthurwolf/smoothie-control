#pragma once
#include "base.hpp"
namespace smoothie_control::platform {
// One atomic record keeps the selected network, password and radio preference together.
struct WifiPreferences {
    bool enabled = false;
    std::string ssid, password;
};
Status encode_wifi_preferences(const WifiPreferences &preferences, std::vector<uint8_t> &record);
Status decode_wifi_preferences(const std::vector<uint8_t> &record, WifiPreferences &preferences);
} // namespace smoothie_control::platform
