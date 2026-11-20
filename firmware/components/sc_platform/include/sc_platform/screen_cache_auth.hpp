#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace smoothie_control::platform {
using ScreenCacheKey = std::array<uint8_t, 32>;
using ScreenCacheTag = std::array<uint8_t, 32>;
// Use only a complete, nonzero executable SHA-256 as the cache engine identity.
std::string screen_cache_engine_identity(const uint8_t *digest, std::size_t size);
// The key is private device state. Never write it to the card or derive it
// from card data. Authenticate the entire versioned cache envelope.
bool screen_cache_tag(const ScreenCacheKey &key, const uint8_t *data, std::size_t size, ScreenCacheTag &tag);
bool screen_cache_verify(const ScreenCacheKey &key, const uint8_t *data, std::size_t size, const ScreenCacheTag &tag);
// Bind a card record to one verified source and one executable. Empty fields
// disable caching. The private key never appears in the resulting filename.
std::string screen_cache_record_name(const ScreenCacheKey &, const std::string &revision,
                                     const std::string &path, const std::string &source_digest,
                                     const std::string &engine_identity);
bool screen_cache_seal(const ScreenCacheKey &, const std::string &name,
                       const std::vector<uint8_t> &envelope, std::vector<uint8_t> &record);
bool screen_cache_open(const ScreenCacheKey &, const std::string &name,
                       const std::vector<uint8_t> &record, std::vector<uint8_t> &envelope);
}
