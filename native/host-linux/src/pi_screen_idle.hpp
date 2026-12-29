#pragma once

#include <chrono>

namespace smoothie_control::linux_host {
class PiScreenIdle {
    using Clock = std::chrono::steady_clock;
    Clock::time_point last_;
    bool blank_ = false;
    bool contact_ = false;
    bool waking_touch_ = false;
    bool waking_key_ = false;

public:
    explicit PiScreenIdle(Clock::time_point start) : last_(start) {}
    bool blank() const { return blank_; }

    void update(Clock::time_point now, int seconds, bool eligible) {
        if (!eligible || seconds <= 0 || contact_ || now < last_) last_ = now;
        blank_ = eligible && seconds > 0 && now - last_ >= std::chrono::seconds(seconds);
    }

    // Swallow all input from the waking contact, including its release.
    bool pointer(Clock::time_point now, bool down, bool released) {
        last_ = now;
        if (down) contact_ = true;
        if (blank_ && down) waking_touch_ = true;
        const bool consumed = blank_ || waking_touch_;
        // The display stays black until update() after both input queues drain.
        if (released) contact_ = waking_touch_ = false;
        return consumed;
    }

    bool key(Clock::time_point now, bool pressed, bool repeat) {
        last_ = now;
        if (blank_) waking_key_ = true;
        else if (pressed && !repeat) waking_key_ = false;
        return waking_key_;
    }
};
} // namespace smoothie_control::linux_host
