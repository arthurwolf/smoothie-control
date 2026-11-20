#include "sc_platform/screen_cache_auth.hpp"
#include "sc_platform/screen_cache_files.hpp"
#include <algorithm>
#include <mbedtls/md.h>

namespace smoothie_control::platform {
std::string screen_cache_engine_identity(const uint8_t *digest, std::size_t size) {
    if (!digest || size != 32) return {};
    uint8_t any = 0;
    for (std::size_t i = 0; i < size; ++i) any |= digest[i];
    if (!any) return {};
    constexpr char hex[] = "0123456789abcdef";
    std::string identity;
    identity.reserve(size * 2);
    for (std::size_t i = 0; i < size; ++i) {
        identity += hex[digest[i] >> 4];
        identity += hex[digest[i] & 15];
    }
    return identity;
}
bool screen_cache_tag(const ScreenCacheKey &key, const uint8_t *data, std::size_t size, ScreenCacheTag &tag) {
    uint8_t any = 0;
    for (auto byte : key) any |= byte;
    if (!data || !any) return false;
    const auto *sha = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    if (!sha) return false;
    return mbedtls_md_hmac(sha, key.data(), key.size(), data, size, tag.data()) == 0;
}
bool screen_cache_verify(const ScreenCacheKey &key, const uint8_t *data, std::size_t size, const ScreenCacheTag &tag) {
    ScreenCacheTag computed{};
    if (!screen_cache_tag(key, data, size, computed)) return false;
    uint8_t difference = 0;
    for (std::size_t i = 0; i < tag.size(); ++i) difference |= computed[i] ^ tag[i];
    return difference == 0;
}
namespace {
bool valid_name(const std::string &name) {
    return name.size() == 64 && name.find_first_not_of("0123456789abcdef") == std::string::npos;
}
}
std::string screen_cache_record_name(const ScreenCacheKey &key, const std::string &revision,
                                     const std::string &path, const std::string &source_digest,
                                     const std::string &engine_identity) {
    std::string input = "Smoothie Control screen cache record v1:";
    for (const auto *field : {&revision, &path, &source_digest, &engine_identity}) {
        if (field->empty() || field->size() > 4096) return {};
        input += std::to_string(field->size()) + ":" + *field;
    }
    ScreenCacheTag tag{};
    if (!screen_cache_tag(key, reinterpret_cast<const uint8_t *>(input.data()), input.size(), tag)) return {};
    constexpr char hex[] = "0123456789abcdef";
    std::string name;
    name.reserve(tag.size() * 2);
    for (auto byte : tag) { name += hex[byte >> 4]; name += hex[byte & 15]; }
    return name;
}
bool screen_cache_seal(const ScreenCacheKey &key, const std::string &name, const std::vector<uint8_t> &envelope,
                       std::vector<uint8_t> &record) {
    if (&envelope == &record) return false;
    record.clear();
    constexpr std::size_t prefix = ScreenCacheTag{}.size() + 64;
    if (!valid_name(name) || envelope.empty() || envelope.size() > ScreenCacheFiles::max_entry_bytes - prefix)
        return false;
    record.resize(prefix + envelope.size());
    std::copy(name.begin(), name.end(), record.begin() + ScreenCacheTag{}.size());
    std::copy(envelope.begin(), envelope.end(), record.begin() + prefix);
    ScreenCacheTag tag{};
    if (!screen_cache_tag(key, record.data() + tag.size(), record.size() - tag.size(), tag)) {
        record.clear();
        return false;
    }
    std::copy(tag.begin(), tag.end(), record.begin());
    return true;
}
bool screen_cache_open(const ScreenCacheKey &key, const std::string &name, const std::vector<uint8_t> &record,
                       std::vector<uint8_t> &envelope) {
    if (&record == &envelope) return false;
    envelope.clear();
    constexpr std::size_t prefix = ScreenCacheTag{}.size() + 64;
    if (!valid_name(name) || record.size() <= prefix || record.size() > ScreenCacheFiles::max_entry_bytes ||
        !std::equal(name.begin(), name.end(), record.begin() + ScreenCacheTag{}.size())) return false;
    ScreenCacheTag tag{};
    std::copy_n(record.begin(), tag.size(), tag.begin());
    if (!screen_cache_verify(key, record.data() + tag.size(), record.size() - tag.size(), tag)) return false;
    envelope.assign(record.begin() + prefix, record.end());
    return true;
}
}
