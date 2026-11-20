#include "sc_platform/screen_cache_auth.hpp"
#include <unity.h>

using namespace smoothie_control::platform;

TEST_CASE("SDK cache records authenticate their screen identity and contents", "[platform]") {
    ScreenCacheKey key{};
    key.fill(0x0b);
    const auto name = screen_cache_record_name(key, "revision", "home.yaml", "source-digest", "engine-digest");
    TEST_ASSERT_EQUAL_UINT(64, name.size());
    std::vector<uint8_t> source{1, 2, 3}, record, decoded;
    TEST_ASSERT_TRUE(screen_cache_seal(key, name, source, record));
    TEST_ASSERT_TRUE(screen_cache_open(key, name, record, decoded));
    TEST_ASSERT_TRUE(source == decoded);
    const auto other = screen_cache_record_name(key, "revision", "home.yaml", "changed-source", "engine-digest");
    TEST_ASSERT_FALSE(screen_cache_open(key, other, record, decoded));
    TEST_ASSERT_TRUE(decoded.empty());
    record.back() ^= 1;
    TEST_ASSERT_FALSE(screen_cache_open(key, name, record, decoded));
    TEST_ASSERT_TRUE(decoded.empty());
}
