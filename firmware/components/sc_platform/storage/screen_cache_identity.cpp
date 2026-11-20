#include "sc_platform/screen_cache_identity.hpp"
#include "sc_platform/storage.hpp"
#include <algorithm>
namespace smoothie_control::platform {
Status load_screen_cache_identity(Settings &settings, ScreenCacheRandom random, ScreenCacheKey &key, std::string &owner) {
    key.fill(0);
    owner.clear();
    std::vector<uint8_t> stored;
    auto status = settings.read("scr_cache_key", stored, true);
    if (status.code == "settings_not_found") {
        ScreenCacheKey candidate{};
        if (!random || !random(candidate) || std::all_of(candidate.begin(), candidate.end(), [](uint8_t b) { return b == 0; }))
            return Status::failure("cache_random_failed", "Cannot create cache identity");
        stored.assign(candidate.begin(), candidate.end());
        status = settings.write("scr_cache_key", stored, true);
    }
    if (!status.ok()) return status;
    if (stored.size() != key.size() || std::all_of(stored.begin(), stored.end(), [](uint8_t b) { return b == 0; }))
        return Status::failure("cache_identity_invalid", "Invalid persisted cache key");
    std::copy(stored.begin(), stored.end(), key.begin());
    static constexpr char domain[] = "Smoothie Control cache ownership v1";
    ScreenCacheTag tag{};
    if (!screen_cache_tag(key, reinterpret_cast<const uint8_t *>(domain), sizeof(domain) - 1, tag)) {
        key.fill(0);
        return Status::failure("cache_identity_failed", "Cannot derive cache identity");
    }
    static constexpr char hex[] = "0123456789abcdef";
    owner.reserve(tag.size() * 2);
    for (auto byte : tag) { owner += hex[byte >> 4]; owner += hex[byte & 15]; }
    return {};
}
}
