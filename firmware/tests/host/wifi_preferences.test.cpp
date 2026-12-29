// Wi-Fi credential persistence codec: fixture values only, never live credentials.
#include "sc_platform/wifi_preferences.hpp"
#include <cstdlib>
#include <iostream>
using namespace smoothie_control::platform;
static unsigned checks = 0;
#define CHECK(condition) do { ++checks; if (!(condition)) { std::cerr << "FAIL " << __func__ << ':' << __LINE__ << " " #condition "\n"; std::exit(1); } } while (false)
int main() {
    WifiPreferences source{true, "Fixture network", "fixture-password"}, decoded;
    std::vector<uint8_t> record;
    CHECK(encode_wifi_preferences(source, record).ok());
    CHECK(decode_wifi_preferences(record, decoded).ok());
    CHECK(decoded.enabled && decoded.ssid == source.ssid && decoded.password == source.password);
    source = {false, "", ""};
    CHECK(encode_wifi_preferences(source, record).ok());
    CHECK(decode_wifi_preferences(record, decoded).ok());
    CHECK(!decoded.enabled && decoded.ssid.empty() && decoded.password.empty());
    CHECK(!decode_wifi_preferences({}, decoded).ok());
    auto malformed = record; malformed[0] = 2;
    CHECK(decode_wifi_preferences(malformed, decoded).code == "wifi_record_version");
    malformed = record; malformed[2] = 32;
    CHECK(!decode_wifi_preferences(malformed, decoded).ok());
    malformed = record; malformed[1] = 2;
    CHECK(!decode_wifi_preferences(malformed, decoded).ok());
    CHECK(!encode_wifi_preferences({true, std::string(33, 'x'), ""}, record).ok());
    CHECK(encode_wifi_preferences({true, "test", std::string(64, 'a')}, record).ok());
    CHECK(decode_wifi_preferences(record, decoded).ok());
    CHECK(decoded.password == std::string(64, 'a'));
    auto oversized = record; oversized[3] = 65; oversized.push_back('a');
    CHECK(!decode_wifi_preferences(oversized, decoded).ok());
    CHECK(decoded.password == std::string(64, 'a'));
    CHECK(!encode_wifi_preferences({true, "test", std::string(65, 'x')}, record).ok());
    std::cout << "{\"type\":\"result\",\"suite\":\"wifi_preferences\",\"checks\":" << checks << ",\"status\":\"passed\"}\n";
}
