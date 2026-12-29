#pragma once

#include <chrono>
#include <optional>

namespace smoothie_control::linux_host {
// Monotonic time prevents a wall-clock correction from reviving old observations.
class NetworkObservationFreshness {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr auto max_age = std::chrono::seconds(15);

    void observed(Clock::time_point now) { observed_at_ = now; }
    void clear() { observed_at_.reset(); }
    bool stale(Clock::time_point now) const {
        return !observed_at_ || now < *observed_at_ || now - *observed_at_ >= max_age;
    }

private:
    std::optional<Clock::time_point> observed_at_;
};
}
