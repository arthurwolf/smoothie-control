#pragma once

#include <chrono>
#include <cstdint>
#include <linux/input.h>
#include <optional>
#include <sys/ioctl.h>
#include <time.h>

namespace smoothie_control::linux_host {
using InputStamp = std::optional<std::chrono::steady_clock::time_point>;

inline bool use_monotonic_events(int fd) {
    int clock = CLOCK_MONOTONIC;
    return ::ioctl(fd, EVIOCSCLOCKID, &clock) == 0;
}

// Linux libstdc++ steady_clock and evdev with EVIOCSCLOCKID use CLOCK_MONOTONIC.
// Validate against now before conversion to avoid overflow on malformed input.
inline InputStamp input_stamp(const input_event& event, bool monotonic,
                              std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now()) {
    using namespace std::chrono;
    if (!monotonic || now.time_since_epoch() <= steady_clock::duration::zero()) return {};
    const auto seconds_part = static_cast<std::uint64_t>(event.input_event_sec);
    const auto micros_part = static_cast<std::uint64_t>(event.input_event_usec);
    const auto current = static_cast<std::uint64_t>(duration_cast<microseconds>(now.time_since_epoch()).count());
    if (micros_part >= 1000000 || seconds_part > current / 1000000) return {};
    const auto stamp = seconds_part * 1000000 + micros_part;
    if (!stamp || stamp > current) return {};
    return steady_clock::time_point{microseconds(stamp)};
}
}
