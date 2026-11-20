#pragma once
#include <cstdint>
namespace recovery_double { inline int64_t now=1000000; }
inline int64_t esp_timer_get_time() { return recovery_double::now; }
