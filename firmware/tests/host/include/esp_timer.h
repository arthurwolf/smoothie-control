#pragma once
#include <atomic>
#include <cstdint>
inline std::atomic<int64_t> host_time_us{1000000};
inline int64_t esp_timer_get_time(){return host_time_us.load();}
