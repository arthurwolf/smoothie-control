#pragma once
// Pure button timing rules. Nothing here touches hardware, clocks or queues, so
// every rule is driven by timestamps the caller supplies. That is the property
// that keeps a gesture's meaning independent of how often the UI loop polls: a
// release edge captured by the GPIO interrupt carries its own time, and these
// rules only ever compare edge times with each other.
#include <cstdint>
namespace smoothie_control::platform {

/** What one completed press of a navigation button means. */
enum class ButtonGesture { focus_next, activate, back };

/** Documented hold thresholds (firmware/docs/hardware.md, "Remaining physical input checks"). */
struct ButtonGestureThresholds {
    /** A BOOT hold of at least this long activates instead of moving focus. */
    static constexpr uint64_t activate_ms = 600;
    /** A hold of at least this long, on either button, is Back. */
    static constexpr uint64_t back_ms = 1500;
};

/**
 * Classifies a completed press from its duration, measured between the press
 * edge and the release edge (never between poll times).
 *
 * The select button (PWR) has no focus-next role: a short press activates.
 * Both buttons treat a long hold as Back.
 */
constexpr ButtonGesture classify_button_hold(uint64_t held_ms, bool select_button) {
    if (held_ms >= ButtonGestureThresholds::back_ms)
        return ButtonGesture::back;
    if (select_button)
        return ButtonGesture::activate;
    return held_ms < ButtonGestureThresholds::activate_ms ? ButtonGesture::focus_next : ButtonGesture::activate;
}

/**
 * Time-based debounce of one digital line.
 *
 * Invariants:
 *  - The first observation only seeds the state (a button already held at boot
 *    is therefore never reported as a fresh press).
 *  - A level change restarts the settle timer at the time the change was
 *    observed. When the caller replays interrupt edges that time is the edge
 *    time, so the result does not depend on when the replay happens.
 *  - The stable level changes only after the raw level has been unchanged for
 *    the debounce interval; a bounce shorter than the interval is absorbed.
 *  - With release_at_once the change to the released level (false) settles at
 *    the edge itself. Only a press is filtered, so contact bounce after the
 *    release is still absorbed (a re-press needs the full interval, and a
 *    bounce back to released equals the stable level) while the release
 *    reaches the caller without waiting out the interval. A glitch to the
 *    released level while held therefore ends that press.
 *  - A caller that observes times going backwards (it should not) gets zero
 *    elapsed time, never an unsigned wrap that would settle the line at once.
 */
class ButtonDebouncer {
public:
    struct Observation {
        bool seeded_now = false;   ///< First sample after construction or rebaseline().
        bool raw_changed = false;  ///< The raw level differs from the previous sample.
        bool settled = false;      ///< The stable level changed during this call.
    };

    Observation observe(bool raw_level, uint64_t at_ms, uint32_t debounce_ms, bool release_at_once = false) {
        Observation result;
        if (!seeded_) {
            raw_ = stable_ = raw_level;
            changed_at_ = at_ms;
            seeded_ = true;
            result.seeded_now = true;
            return result;
        }
        if (raw_level != raw_) {
            raw_ = raw_level;
            changed_at_ = at_ms;
            result.raw_changed = true;
        }
        const uint64_t settled_for = at_ms > changed_at_ ? at_ms - changed_at_ : 0;
        if (raw_ != stable_ && (settled_for >= debounce_ms || (release_at_once && !raw_))) {
            stable_ = raw_;
            result.settled = true;
        }
        return result;
    }

    /** Forgets the line's history; the next observation seeds it again. */
    void rebaseline() { seeded_ = false; }

    bool seeded() const { return seeded_; }
    bool raw() const { return raw_; }
    bool stable() const { return stable_; }
    /** Time of the last raw level change; on a settled press this is the press edge. */
    uint64_t changed_at() const { return changed_at_; }

private:
    bool seeded_ = false;
    bool raw_ = false;
    bool stable_ = false;
    uint64_t changed_at_ = 0;
};

}  // namespace smoothie_control::platform
