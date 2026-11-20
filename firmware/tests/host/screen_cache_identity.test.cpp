#include "sc_platform/screen_cache_identity.hpp"
#include "sc_platform/storage.hpp"
#include <mbedtls/sha256.h>
#include <cassert>
#include <iostream>

using namespace smoothie_control::platform;
namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t *bytes, size_t count) {
    uint8_t digest[32];
    if (mbedtls_sha256(bytes, count, digest, 0)) return {};
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (auto byte : digest) { result += hex[byte >> 4]; result += hex[byte & 15]; }
    return result;
}
}
static bool random_key(ScreenCacheKey &key) { key.fill(7); return true; }
static bool zero_key(ScreenCacheKey &key) { key.fill(0); return true; }
int main() {
    Settings settings;
    assert(settings.initialize().ok());
    ScreenCacheKey key{};
    std::string owner;
    assert(load_screen_cache_identity(settings, random_key, key, owner).ok());
    assert(key[0] == 7 && owner.size() == 64);
    assert(nvs_double::records.count("2:scr_cache_key") == 1);
    const auto stored = nvs_double::records;
    settings.shutdown();
    assert(settings.initialize().ok());
    ScreenCacheKey reopened{};
    std::string reopened_owner;
    assert(load_screen_cache_identity(settings, zero_key, reopened, reopened_owner).ok());
    assert(reopened == key && reopened_owner == owner && nvs_double::records == stored);
    auto &raw = nvs_double::records["2:scr_cache_key"];
    raw.back() ^= 1;
    const auto damaged = nvs_double::records;
    assert(!load_screen_cache_identity(settings, random_key, reopened, reopened_owner).ok());
    assert(nvs_double::records == damaged);
    assert(reopened == ScreenCacheKey{} && reopened_owner.empty());
    nvs_double::records.clear();
    assert(!load_screen_cache_identity(settings, zero_key, reopened, reopened_owner).ok());
    assert(nvs_double::records.empty());
    assert(!load_screen_cache_identity(settings, nullptr, reopened, reopened_owner).ok());
    assert(nvs_double::records.empty());
    assert(settings.write("scr_cache_key", std::vector<uint8_t>{1, 2}, true).ok());
    const auto malformed = nvs_double::records;
    assert(!load_screen_cache_identity(settings, random_key, reopened, reopened_owner).ok());
    assert(nvs_double::records == malformed);
    nvs_double::records.clear();
    nvs_double::commit_error = ESP_FAIL;
    assert(!load_screen_cache_identity(settings, random_key, reopened, reopened_owner).ok());
    assert(reopened == ScreenCacheKey{} && reopened_owner.empty());
    nvs_double::commit_error = ESP_OK;
    std::cout << "{\"type\":\"result\",\"scenario\":\"screen_cache_identity\",\"status\":\"passed\"}\n";
}
