#pragma once
#include "sc_platform/screen_cache_auth.hpp"
#include "sc_platform/base.hpp"
#include <string>

namespace smoothie_control::platform {
class Settings;
using ScreenCacheRandom = bool (*)(ScreenCacheKey &);
// Only a successfully persisted private key may identify cache files. Invalid
// existing records must never be replaced by a newly generated identity. Call
// only after settings initialization and serialize with other settings access.
Status load_screen_cache_identity(Settings &, ScreenCacheRandom, ScreenCacheKey &, std::string &);
}
