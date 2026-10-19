#pragma once
// Pure rule for how long the scheduler task may sleep between turns. It only
// compares timestamps the caller supplies, so it is host-testable and never
// touches FreeRTOS. Sleeping ends early whenever an interrupt or another task
// notifies the scheduler; this only bounds the sleep for sources without a wake.
#include <algorithm>
#include <cstdint>
#include <optional>
namespace smoothie_control::platform {

class WakeDeadlines {
public:
    /**
     * Longest idle sleep. The UART and USB console, power timers, content
     * background work and the plugin pump are polled once per turn and have no
     * interrupt wake, so they set this bound.
     */
    static constexpr uint32_t idle_cap_ms = 5;
    /** Shortest sleep: the scheduler outranks only the IDLE task, which must run at least once per tick. */
    static constexpr uint32_t floor_ms = 1;

    /** Registers a time (ms, scheduler clock) at which a turn is needed; work that is due already registers `now`. */
    void add(std::optional<uint64_t> at) {
        if (at && (!earliest_ || *at < *earliest_))
            earliest_ = at;
    }
    std::optional<uint64_t> earliest() const { return earliest_; }
    /** Sleep until the earliest registered time, clamped to [floor_ms, idle_cap_ms]. */
    uint32_t sleep_ms(uint64_t now) const {
        if (!earliest_)
            return idle_cap_ms;
        const uint64_t wait = *earliest_ > now ? *earliest_ - now : 0;
        return uint32_t(std::clamp<uint64_t>(wait, floor_ms, idle_cap_ms));
    }

private:
    std::optional<uint64_t> earliest_;
};

}  // namespace smoothie_control::platform
