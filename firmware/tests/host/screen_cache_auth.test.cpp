#include "sc_platform/screen_cache_auth.hpp"
#include <cassert>
#include <iostream>
#include <string>
using namespace smoothie_control::platform;
int main() {
    std::array<uint8_t, 32> executable{};
    assert(screen_cache_engine_identity(executable.data(), executable.size()).empty());
    assert(screen_cache_engine_identity(nullptr, executable.size()).empty());
    executable[0] = 0x0a; executable[31] = 0xff;
    assert(screen_cache_engine_identity(executable.data(), executable.size()) ==
           std::string("0a") + std::string(60, '0') + "ff");
    assert(screen_cache_engine_identity(executable.data(), executable.size() - 1).empty());
    ScreenCacheKey key{}; key.fill(0x0b);
    const std::string text = "Hi There";
    ScreenCacheTag tag{};
    assert(screen_cache_tag(key, reinterpret_cast<const uint8_t*>(text.data()), text.size(), tag));
    const ScreenCacheTag expected{0x19,0x8a,0x60,0x7e,0xb4,0x4b,0xfb,0xc6,0x99,0x03,0xa0,0xf1,0xcf,0x2b,0xbd,0xc5,
                                  0xba,0x0a,0xa3,0xf3,0xd9,0xae,0x3c,0x1c,0x7a,0x3b,0x16,0x96,0xa0,0xb6,0x8c,0xf7};
    assert(tag == expected);
    assert(screen_cache_verify(key, reinterpret_cast<const uint8_t*>(text.data()), text.size(), tag));
    auto changed_key = key; changed_key[0] ^= 1;
    assert(!screen_cache_verify(changed_key, reinterpret_cast<const uint8_t*>(text.data()), text.size(), tag));
    auto changed_tag = tag; changed_tag[31] ^= 1;
    assert(!screen_cache_verify(key, reinterpret_cast<const uint8_t*>(text.data()), text.size(), changed_tag));
    assert(!screen_cache_verify(key, reinterpret_cast<const uint8_t*>(text.data()), text.size()-1, tag));
    assert(!screen_cache_tag(key, nullptr, 1, tag));
    assert(!screen_cache_tag(ScreenCacheKey{}, reinterpret_cast<const uint8_t*>(text.data()), text.size(), tag));
    const auto name = screen_cache_record_name(key, "revision", "screen.yaml", "source-hash", "engine-hash");
    assert(name.size() == 64 && name.find_first_not_of("0123456789abcdef") == std::string::npos);
    assert(name != screen_cache_record_name(key, "revision", "screen.yaml", "changed-hash", "engine-hash"));
    assert(name != screen_cache_record_name(key, "revision", "screen.yaml", "source-hash", "new-engine"));
    assert(name != screen_cache_record_name(key, "revision", "other.yaml", "source-hash", "engine-hash"));
    assert(screen_cache_record_name(key, "ab", "c", "digest", "engine") !=
           screen_cache_record_name(key, "a", "bc", "digest", "engine"));
    assert(screen_cache_record_name(key, "", "screen.yaml", "source-hash", "engine-hash").empty());
    assert(screen_cache_record_name(ScreenCacheKey{}, "revision", "screen.yaml", "source-hash", "engine-hash").empty());
    const std::vector<uint8_t> source{1, 2, 3};
    std::vector<uint8_t> record, opened;
    assert(screen_cache_seal(key, name, source, record));
    assert(screen_cache_open(key, name, record, opened) && opened == source);
    assert(!screen_cache_open(changed_key, name, record, opened) && opened.empty());
    assert(!screen_cache_open(key, std::string(64, 'a'), record, opened) && opened.empty());
    auto truncated = record; truncated.resize(96);
    assert(!screen_cache_open(key, name, truncated, opened) && opened.empty());
    record.back() ^= 1;
    assert(!screen_cache_open(key, name, record, opened) && opened.empty());
    assert(!screen_cache_seal(key, name, {}, record) && record.empty());
    assert(!screen_cache_seal(key, name, std::vector<uint8_t>(512 * 1024, 1), record) && record.empty());
    std::cout << "{\"type\":\"result\",\"scenario\":\"screen_cache_hmac\",\"status\":\"passed\"}\n";
}
