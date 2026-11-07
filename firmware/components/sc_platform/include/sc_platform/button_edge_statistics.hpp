#pragma once
#include <array>
#include <atomic>
#include <cstdint>
namespace smoothie_control::platform {

/**
 * Lock-free account of the level changes of one button pin, written from the GPIO interrupt and read from the
 * scheduler for the `button-status` debug command. It exists to answer, with numbers, whether a physical button line
 * is quiet at idle (no edges), chattering (many edges closer together than a person can press) or silent.
 *
 * Threading: exactly one producer (the pin's interrupt handler calls record()); any task may call snapshot().
 * Only 32-bit atomics are used so the handler never takes the library lock a 64-bit atomic would need on Xtensa.
 * Times are the low 32 bits of a microsecond clock; gaps are computed with unsigned subtraction and stay valid for
 * gaps under about 71 minutes.
 */
class EdgeStatistics {
public:
    static constexpr unsigned recent_count = 4;

    struct Snapshot {
        uint32_t edges = 0, falling = 0, rising = 0;
        /** Number of gaps between consecutive edges shorter than 1 ms, 5 ms and 25 ms (a gap under 1 ms counts in all three). */
        uint32_t gaps_under_1ms = 0, gaps_under_5ms = 0, gaps_under_25ms = 0;
        /** Shortest gap seen between two edges; 0xffffffff while fewer than two edges happened. */
        uint32_t min_gap_us = 0xffffffffu;
        uint32_t last_edge_us = 0;
        bool last_level = false;
        /** Most recent gaps in microseconds, newest first, with the level the edge changed to; unused slots are zero. */
        std::array<uint32_t, recent_count> recent_gap_us{};
        std::array<bool, recent_count> recent_level{};
    };

    /** Interrupt-context only. `level` is the pin level read by the handler, true = high. */
    __attribute__((always_inline)) void record(uint32_t at_us, bool level) {
        const uint32_t edges_before = edges_.fetch_add(1, std::memory_order_relaxed);
        (level ? rising_ : falling_).fetch_add(1, std::memory_order_relaxed);
        last_level_.store(level, std::memory_order_relaxed);
        if (edges_before != 0) {
            const uint32_t gap = at_us - last_us_.load(std::memory_order_relaxed);
            if (gap < 1000) gaps_1_.fetch_add(1, std::memory_order_relaxed);
            if (gap < 5000) gaps_5_.fetch_add(1, std::memory_order_relaxed);
            if (gap < 25000) gaps_25_.fetch_add(1, std::memory_order_relaxed);
            if (gap < min_gap_.load(std::memory_order_relaxed)) min_gap_.store(gap, std::memory_order_relaxed);
            // The ring packs the gap above the level bit so one atomic store publishes both.
            const uint32_t slot = next_slot_.load(std::memory_order_relaxed);
            recent_[slot % recent_count].store((gap > 0x7fffffffu ? 0x7fffffffu : gap) << 1 | (level ? 1u : 0u),
                                               std::memory_order_relaxed);
            next_slot_.store(slot + 1, std::memory_order_relaxed);
        }
        last_us_.store(at_us, std::memory_order_relaxed);
    }

    Snapshot snapshot() const {
        Snapshot result;
        result.edges = edges_.load(std::memory_order_relaxed);
        result.falling = falling_.load(std::memory_order_relaxed);
        result.rising = rising_.load(std::memory_order_relaxed);
        result.gaps_under_1ms = gaps_1_.load(std::memory_order_relaxed);
        result.gaps_under_5ms = gaps_5_.load(std::memory_order_relaxed);
        result.gaps_under_25ms = gaps_25_.load(std::memory_order_relaxed);
        result.min_gap_us = min_gap_.load(std::memory_order_relaxed);
        result.last_edge_us = last_us_.load(std::memory_order_relaxed);
        result.last_level = last_level_.load(std::memory_order_relaxed);
        const uint32_t slot = next_slot_.load(std::memory_order_relaxed);
        for (unsigned i = 0; i < recent_count && i < slot; ++i) {
            const uint32_t packed = recent_[(slot - 1 - i) % recent_count].load(std::memory_order_relaxed);
            result.recent_gap_us[i] = packed >> 1;
            result.recent_level[i] = packed & 1u;
        }
        return result;
    }

private:
    std::atomic<uint32_t> edges_{0}, falling_{0}, rising_{0}, gaps_1_{0}, gaps_5_{0}, gaps_25_{0};
    std::atomic<uint32_t> min_gap_{0xffffffffu}, last_us_{0}, next_slot_{0};
    std::atomic<bool> last_level_{false};
    std::array<std::atomic<uint32_t>, recent_count> recent_{};
};

}  // namespace smoothie_control::platform
