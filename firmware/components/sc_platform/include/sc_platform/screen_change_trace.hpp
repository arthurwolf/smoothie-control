#pragma once
// Timeline of one screen change, from the content read that loads the screen to
// the moment the LCD finished showing it, so the latency of every stage is
// measured on the device instead of guessed.
//
// Stages, each recorded with the navigation request id as its value so they can
// be matched in the debug trace (the core's own `core_decode` marks fall between
// `nav_storage_read` and `nav_activate`):
//   nav_storage_read  time the storage worker spent reading and verifying
//   nav_activate      time the scheduler spent applying the loaded screen
//                     (decode, layout, commit)
//   nav_present       request to the frame being handed to the renderer
//   nav_lcd           request to the LCD link finishing the transfer
//
// Linking a change to the input that caused it: when the change was triggered
// by a console-injected input, `nav_origin` is recorded the moment the read is
// requested, with the navigation request id as its duration field and the
// console input request id (the value of the matching `input_admitted` record)
// as its value. An analyzer follows input_admitted -> nav_origin -> the nav_*
// stages that carry that navigation request id. Changes not caused by a console
// input have no `nav_origin`.
//
// Invariants:
//   * Only the scheduler task touches `ScreenChangeTrace`. The storage worker
//     reports its read time through `ReadDurations`, whose methods lock.
//   * The sink is the only output; with no debug build it is a no-op, so the
//     trace costs a few comparisons per screen change in a release image.
//   * At most `capacity` changes are tracked; the oldest is dropped, so a
//     request that never presents (a theme read, a failed load) cannot leak.
#include <smoothie_control/contracts.hpp>
#include <functional>
#include <mutex>
#include <optional>
#include <vector>

namespace smoothie_control::platform {

/** Read times measured on the storage worker, handed to the scheduler by request key. */
class ReadDurations {
  public:
    void post(RequestKey key, uint64_t read_us) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (entries_.size() == capacity)
            entries_.erase(entries_.begin());
        entries_.emplace_back(key, read_us);
    }

    /** The posted time for `key`, removed on the way out; empty when none was posted. */
    std::optional<uint64_t> take(RequestKey key) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto entry = entries_.begin(); entry != entries_.end(); ++entry) {
            if (!(entry->first == key))
                continue;
            const auto read_us = entry->second;
            entries_.erase(entry);
            return read_us;
        }
        return std::nullopt;
    }

  private:
    static constexpr size_t capacity = 8;
    std::mutex mutex_;
    std::vector<std::pair<RequestKey, uint64_t>> entries_;
};

class ScreenChangeTrace {
  public:
    using Sink = std::function<void(const char *stage, uint64_t duration_us, uint64_t request_id)>;
    static constexpr size_t capacity = 4;

    explicit ScreenChangeTrace(Sink sink) : sink_(std::move(sink)) {}

    /**
     * Declares that the read `key` was caused by the console input
     * `input_request_id`. Call before `requested(key, ...)`; an attribution
     * whose read is never requested is dropped once newer ones push it out.
     */
    void attribute_to_input(RequestKey key, uint64_t input_request_id) {
        if (origins_.size() == capacity)
            origins_.erase(origins_.begin());
        origins_.emplace_back(key, input_request_id);
    }

    /** A screen document was requested from storage. */
    void requested(RequestKey key, uint64_t at_us) {
        if (changes_.size() == capacity)
            changes_.erase(changes_.begin());
        changes_.push_back(Change{key, at_us, std::nullopt, Phase::requested});
        report_origin(key);
    }

    /**
     * The loaded screen was applied. `screen_instance` is the new visible screen
     * when the load produced a frame; a load that did not (rejected, or a theme)
     * ends its trace here.
     */
    void activated(RequestKey key, std::optional<uint64_t> read_us, uint64_t dispatch_us,
                   std::optional<uint32_t> screen_instance) {
        auto change = find(key);
        if (!change)
            return;
        if (read_us)
            sink_("nav_storage_read", *read_us, key.request_id);
        sink_("nav_activate", dispatch_us, key.request_id);
        if (!screen_instance) {
            drop(key);
            return;
        }
        change->instance = screen_instance;
        change->phase = Phase::activated;
    }

    /** The content read failed; nothing will be shown for it. */
    void failed(RequestKey key) { drop(key); }

    /** A frame of `screen_instance` was handed to the renderer. */
    void presented(uint32_t screen_instance, uint64_t at_us) {
        for (auto &change : changes_)
            if (change.phase == Phase::activated && change.instance == screen_instance) {
                sink_("nav_present", at_us - change.requested_at_us, change.key.request_id);
                change.phase = Phase::presented;
            }
    }

    /**
     * Samples the LCD link once per scheduler turn, after the renderer ran. The
     * first sample with an idle link after a frame was handed over completes the
     * change, so the figure is accurate to one turn.
     */
    void lcd_sample(bool link_busy, uint64_t at_us) {
        if (link_busy)
            return;
        for (auto change = changes_.begin(); change != changes_.end();) {
            if (change->phase != Phase::presented) {
                ++change;
                continue;
            }
            sink_("nav_lcd", at_us - change->requested_at_us, change->key.request_id);
            change = changes_.erase(change);
        }
    }

    size_t tracked() const { return changes_.size(); }

  private:
    enum class Phase { requested, activated, presented };
    struct Change {
        RequestKey key;
        uint64_t requested_at_us;
        std::optional<uint32_t> instance;
        Phase phase;
    };

    Change *find(RequestKey key) {
        for (auto &change : changes_)
            if (change.key == key)
                return &change;
        return nullptr;
    }
    void drop(RequestKey key) {
        for (auto change = changes_.begin(); change != changes_.end(); ++change)
            if (change->key == key) {
                changes_.erase(change);
                return;
            }
    }

    /** Emits `nav_origin` for `key` when an input was declared its cause. */
    void report_origin(RequestKey key) {
        for (auto origin = origins_.begin(); origin != origins_.end(); ++origin) {
            if (!(origin->first == key))
                continue;
            sink_("nav_origin", key.request_id, origin->second);
            origins_.erase(origin);
            return;
        }
    }

    Sink sink_;
    std::vector<Change> changes_;
    std::vector<std::pair<RequestKey, uint64_t>> origins_;
};

} // namespace smoothie_control::platform
