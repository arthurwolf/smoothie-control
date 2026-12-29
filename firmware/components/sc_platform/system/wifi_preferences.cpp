#include "sc_platform/wifi_preferences.hpp"
namespace smoothie_control::platform {
namespace {
bool valid_text(const std::string &text, size_t maximum) {
    return text.size() <= maximum && std::none_of(text.begin(), text.end(), [](unsigned char c) { return c < 0x20 || c == 0x7f; });
}
}
Status encode_wifi_preferences(const WifiPreferences &preferences, std::vector<uint8_t> &record) {
    if (!valid_text(preferences.ssid, 32) || !valid_text(preferences.password, 64))
        return Status::failure("wifi_record_invalid", "Wi-Fi preference length or characters");
    std::vector<uint8_t> encoded{1, uint8_t(preferences.enabled), uint8_t(preferences.ssid.size()), uint8_t(preferences.password.size())};
    encoded.insert(encoded.end(), preferences.ssid.begin(), preferences.ssid.end());
    encoded.insert(encoded.end(), preferences.password.begin(), preferences.password.end());
    record = std::move(encoded);
    return {};
}
Status decode_wifi_preferences(const std::vector<uint8_t> &record, WifiPreferences &preferences) {
    if (record.size() < 4)
        return Status::failure("wifi_record_invalid", "Wi-Fi preference record is truncated");
    if (record[0] != 1)
        return Status::failure("wifi_record_version", "Unsupported Wi-Fi preference record version");
    if (record[1] > 1 || record.size() != 4 + size_t(record[2]) + size_t(record[3]))
        return Status::failure("wifi_record_invalid", "Wi-Fi preference record length or flag");
    WifiPreferences decoded{record[1] != 0,
                            std::string(record.begin() + 4, record.begin() + 4 + record[2]),
                            std::string(record.begin() + 4 + record[2], record.end())};
    if (!valid_text(decoded.ssid, 32) || !valid_text(decoded.password, 64))
        return Status::failure("wifi_record_invalid", "Wi-Fi preference length or characters");
    preferences = std::move(decoded);
    return {};
}
} // namespace smoothie_control::platform
