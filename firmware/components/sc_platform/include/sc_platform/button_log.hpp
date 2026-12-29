#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
namespace smoothie_control::platform {

/**
 * Debounce of a button pin from periodically sampled LEVELS (not interrupt edges). It is the redundant second path
 * beside the GPIO interrupt: an interrupt handler reads the pin level inside the handler, so a contact bounce can make
 * it read a level that is already gone, and an edge lost while the flash cache is off never arrives at all. A level
 * that has been the same for `stable_ms` is the truth, whatever the edges said.
 *
 * Pure logic: the caller supplies the sampled level and the clock, so it is tested on the host without a task.
 */
class ButtonLevelDebouncer {
public:
    struct Change {
        bool level = false;      ///< The new debounced level (true = pin high).
        uint64_t since_ms = 0;   ///< When that level was first seen, i.e. the physical edge time.
    };

    ButtonLevelDebouncer() = default;
    explicit ButtonLevelDebouncer(uint32_t stable_ms) : stable_ms_(stable_ms) {}

    /** Feeds one sample; returns a Change exactly once per settled level change. The first sample only seeds. */
    std::optional<Change> observe(bool level, uint64_t now_ms) {
        if (!seeded_) {
            seeded_ = true;
            candidate_ = reported_ = level;
            candidate_since_ = now_ms;
            return std::nullopt;
        }
        if (level != candidate_) {
            candidate_ = level;
            candidate_since_ = now_ms;
        }
        if (candidate_ != reported_ && now_ms >= candidate_since_ && now_ms - candidate_since_ >= stable_ms_) {
            reported_ = candidate_;
            return Change{reported_, candidate_since_};
        }
        return std::nullopt;
    }

    bool seeded() const { return seeded_; }
    bool reported() const { return reported_; }

private:
    uint32_t stable_ms_ = 15;
    bool seeded_ = false, candidate_ = false, reported_ = false;
    uint64_t candidate_since_ = 0;
};

/**
 * Fixed ring of recent physical button events with the time each happened, so a person (or button_watch.py) can see
 * exactly what the firmware observed and what it did with it.
 *
 * Sources: 'i' an edge the GPIO interrupt captured, 'p' a corrective edge the level poller injected because the
 * debounced level disagreed with what the interrupt reported, 'e' an edge as the UI consumed it (value = ms between
 * the edge and its consumption), 'a' an input action delivered to the UI (value = InputEvent kind number).
 * Bar touch reports use pin -1. 't' records down/up, 'm' the distance from the preceding point in pixels,
 * 'c' cancellation (value = consecutive read errors), 'r' report (level = accepted,
 * value = gesture byte, count byte and two event bits). No coordinates are stored.
 *
 * Threading: writers are the scheduler task and the poller task; a slot is claimed with one atomic increment. A
 * reader can in theory observe one slot while it is being rewritten after the ring wrapped; this is diagnostics, so a
 * torn entry is tolerated rather than paying a lock.
 */
class ButtonEventLog {
public:
    static constexpr unsigned capacity = 32;
    struct Entry {
        uint32_t sequence = 0;
        uint32_t at_ms = 0;
        int16_t pin = -1;
        char source = '?';
        uint8_t level = 0;
        uint32_t value = 0;
    };

    __attribute__((always_inline)) void record(char source, int pin, bool level, uint32_t at_ms, uint32_t value = 0) {
        const uint32_t sequence = next_.fetch_add(1, std::memory_order_relaxed);
        Entry& slot = entries_[sequence % capacity];
        slot = Entry{sequence + 1, at_ms, int16_t(pin), source, uint8_t(level), value};
    }

    /** Number of entries ever recorded; the next entry gets sequence next()+1. */
    uint32_t total() const { return next_.load(std::memory_order_relaxed); }

    /**
     * Text of the newest `limit` entries, oldest first, as `seq,at_ms,source,pin,level,value` joined by ';',
     * preceded by `total`. A client keeps the highest sequence it has printed and ignores older ones.
     */
    std::string format_recent(unsigned limit = 20) const {
        const uint32_t total_now = total();
        const uint32_t count = total_now < capacity ? total_now : capacity;
        const uint32_t shown = count < limit ? count : limit;
        std::string text = "log_total=" + std::to_string(total_now) + " log=";
        for (uint32_t i = 0; i < shown; ++i) {
            const Entry& e = entries_[(total_now - shown + i) % capacity];
            if (i) text += ';';
            text += std::to_string(e.sequence) + ',' + std::to_string(e.at_ms) + ',' + e.source + ',' +
                    std::to_string(e.pin) + ',' + std::to_string(e.level) + ',' + std::to_string(e.value);
        }
        return text;
    }

private:
    std::array<Entry, capacity> entries_{};
    std::atomic<uint32_t> next_{0};
};

}  // namespace smoothie_control::platform
