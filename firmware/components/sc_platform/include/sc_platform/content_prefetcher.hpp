#pragma once
// Idle-time preparation of the screens that the visible screen can navigate to.
//
// Why it exists: opening a screen costs an SD read of its document plus a decode
// of 80-100 KB of YAML. Both can be done before the user presses the button, in
// the time the device is idle. While a screen is visible, this class reads the
// documents of its navigation targets into a bounded RAM cache and, one screen
// per idle tick, decodes them into the core's definition cache.
//
// The class is a pure state machine: time, activity and every side effect come
// through `PrefetchView` and `PrefetchPorts`, so the policy is tested on the host
// without storage, a runtime or a scheduler.
//
// Invariants (the reasons the feature cannot hurt interaction or correctness):
//   * Input first. Any input activity cancels the outstanding read and restarts
//     the quiet period; nothing starts until the device has been quiet for
//     `quiet_period_ms`, and a screen change counts as activity.
//   * At most one read is outstanding, and only while the storage queue is
//     empty. The caller cancels it (`cancel_outstanding`) before it submits a
//     real read, so a user read never waits behind a prefetch.
//   * Prefetch only adds cache entries. Opening a screen verifies a cached
//     document against the manifest record again (`take`), so a stale or altered
//     entry degrades to a normal read, never to wrong content.
//   * Each target is attempted at most once per (revision, visible screen), so a
//     budget smaller than the target set cannot cause a read/evict loop. A missing
//     or unreadable target is remembered until the revision changes.
//   * At most one action (start a read, decode one screen or lay one out again) happens per tick.
//   * A layout prepared ahead is lost when the host measurements change (an icon or font finished
//     loading) and when the screen is opened. The policy therefore asks for the layout of every
//     decoded target once per (visible screen, scene epoch): the epoch is the host measurement
//     generation. Asking again for a layout that is still current is a cheap comparison.
#include <smoothie_control/contracts.hpp>
#include "content_bytes_cache.hpp"
#include <algorithm>
#include <optional>
#include <set>

namespace smoothie_control::platform {

/** Tunables, set from Kconfig by the firmware. */
struct ContentPrefetchConfig {
    static constexpr unsigned max_depth = 2;

    /** How long the device must be free of input and screen changes before prefetching starts. */
    uint64_t quiet_period_ms = 250;
    /** 1 prefetches the targets of the visible screen, 2 also the targets of those once decoded. */
    unsigned depth = 1;
    /** Budget of the RAM document cache; 0 disables prefetching altogether. */
    size_t cache_bytes = 512 * 1024;
    /** Decode prefetched screens into the core's definition cache. */
    bool decode_ahead = true;
    /** A document larger than this is read but not decoded ahead (a decode blocks the scheduler). */
    size_t decode_ahead_max_bytes = 128 * 1024;

    bool enabled() const { return cache_bytes > 0; }
    unsigned effective_depth() const { return depth < 1 ? 1 : depth > max_depth ? max_depth : depth; }
};

/** What the scheduler knows at the start of an idle tick. */
struct PrefetchView {
    uint64_t now_ms = 0;
    /** A control was admitted this turn. */
    bool input_active = false;
    /** No queued events or effects are waiting for the scheduler. */
    bool scheduler_idle = false;
    /** The storage queue is empty and its worker can accept a read. */
    bool storage_idle = false;
    /** Active package revision and visible screen path; empty when nothing is visible. */
    std::string revision;
    smoothie_control::ContentPath screen;
    /** Changes whenever scenes prepared ahead of time are invalidated (the host measurement generation). */
    uint64_t scene_epoch = 0;
};

/** Result of a prefetch read, delivered on the scheduler through `read_finished`. */
struct PrefetchedRead {
    bool ok = false;
    /** Verified against the manifest record by the reader, not by this class. */
    std::string sha256;
    std::shared_ptr<const Bytes> bytes;
};

/** Everything the policy needs from the platform. */
class PrefetchPorts {
  public:
    virtual ~PrefetchPorts() = default;
    /** Literal navigation targets of the visible screen. */
    virtual std::vector<smoothie_control::ContentPath> visible_targets() = 0;
    /** Navigation targets of a screen that is decoded in the core cache; empty otherwise. */
    virtual std::vector<smoothie_control::ContentPath> targets_of_decoded(const smoothie_control::ContentPath &screen) = 0;
    virtual bool is_decoded(const smoothie_control::ContentPath &screen) = 0;
    virtual std::optional<FileRecord> manifest_record(const std::string &revision, const smoothie_control::ContentPath &path) = 0;
    /** Starts one asynchronous read; the result comes back through `read_finished`. False when refused. */
    virtual bool start_read(const std::string &revision, const FileRecord &record) = 0;
    virtual void cancel_read() = 0;
    /** Decodes a document into the core's definition cache. False when the document is not a valid screen. */
    virtual bool decode(const smoothie_control::ContentPath &screen, const Bytes &bytes) = 0;
    /** Optional platform admission for speculative decoding; raw bytes remain cached when refused. */
    virtual bool can_decode(size_t) { return true; }
};

struct ContentPrefetchStats {
    uint32_t reads_started = 0, reads_cached = 0, reads_failed = 0, reads_cancelled = 0;
    uint32_t hits = 0, misses = 0;
    uint32_t decodes = 0, decode_failures = 0;
    /** Decoded targets whose layout was requested again (a scene epoch change or a return to the screen). */
    uint32_t scene_refreshes = 0;
    size_t cache_bytes = 0, cache_entries = 0;
};

class ContentPrefetcher {
  public:
    ContentPrefetcher(ContentPrefetchConfig config, PrefetchPorts &ports)
        : config_(config), ports_(ports), cache_(config.enabled() ? config.cache_bytes : 0) {}

    /**
     * The one idle hook: observes the situation and performs at most one action.
     * Returns true when it started a read or decoded a screen, so the caller can
     * keep other idle work out of the same scheduler turn.
     */
    bool tick(const PrefetchView &view) {
        if (!config_.enabled())
            return false;
        observe(view);
        if (settled_ || !is_quiet(view) || !view.scheduler_idle || active_revision_.empty() || screen_.empty())
            return false;
        const auto read = outstanding_ || !view.storage_idle ? ReadStep::blocked : start_next_read();
        if (read == ReadStep::started)
            return true;
        const bool decoded = decode_next();
        settled_ = read == ReadStep::nothing_to_read && !decoded && !outstanding_;
        return decoded;
    }

    /**
     * Cached bytes for a content read, or null. The entry must match the manifest
     * record's digest and length and fit `max_bytes`; anything else is a miss and
     * the caller reads from storage as usual.
     */
    std::shared_ptr<const Bytes> take(const std::string &revision, const FileRecord &record, size_t max_bytes) {
        auto found = cache_.find(revision, record.path);
        const bool usable = found && found->sha256 == record.sha256 && found->bytes->size() == record.byte_length &&
                            found->bytes->size() <= max_bytes;
        ++(usable ? stats_.hits : stats_.misses);
        return usable ? found->bytes : nullptr;
    }

    /** Completes the outstanding read. Late or unexpected completions are ignored. */
    void read_finished(const std::string &revision, const smoothie_control::ContentPath &path, PrefetchedRead read) {
        if (!outstanding_ || *outstanding_ != path || revision != active_revision_)
            return;
        outstanding_.reset();
        settled_ = false;
        if (read.ok && read.bytes) {
            cache_.insert(revision, path, std::move(read.sha256), std::move(read.bytes));
            ++stats_.reads_cached;
            return;
        }
        ++stats_.reads_failed;
        unavailable_.insert(path);
    }

    /** Called before a real storage read is submitted, so it never queues behind a prefetch. */
    void cancel_outstanding() {
        if (!outstanding_)
            return;
        // The target may be read again once the device is quiet.
        attempted_reads_.erase(*outstanding_);
        outstanding_.reset();
        settled_ = false;
        ports_.cancel_read();
        ++stats_.reads_cancelled;
    }

    bool read_outstanding() const { return outstanding_.has_value(); }
    ContentPrefetchStats stats() const {
        auto copy = stats_;
        copy.cache_bytes = cache_.used_bytes();
        copy.cache_entries = cache_.entry_count();
        return copy;
    }

  private:
    void observe(const PrefetchView &view) {
        const bool new_revision = view.revision != active_revision_;
        const bool new_screen = new_revision || view.screen != screen_;
        if (new_revision) {
            cache_.retain_revision(view.revision);
            unavailable_.clear();
        }
        if (new_screen) {
            attempted_reads_.clear();
            attempted_decodes_.clear();
            scenes_asked_.clear();
            screen_ = view.screen;
            active_revision_ = view.revision;
            settled_ = false;
        }
        if (view.scene_epoch != scene_epoch_) {
            scene_epoch_ = view.scene_epoch;
            scenes_asked_.clear();
            settled_ = false;
        }
        if (view.input_active || new_screen) {
            quiet_since_ = view.now_ms;
            settled_ = false;
            cancel_outstanding();
        }
    }

    bool is_quiet(const PrefetchView &view) const { return view.now_ms - quiet_since_ >= config_.quiet_period_ms; }

    /** Navigation targets to prepare, nearest first, without duplicates and without the visible screen. */
    std::vector<smoothie_control::ContentPath> targets() {
        std::vector<smoothie_control::ContentPath> ordered;
        auto add = [&](const smoothie_control::ContentPath &path) {
            if (path != screen_ && std::find(ordered.begin(), ordered.end(), path) == ordered.end())
                ordered.push_back(path);
        };
        const auto nearest = ports_.visible_targets();
        for (const auto &path : nearest)
            add(path);
        if (config_.effective_depth() < 2)
            return ordered;
        for (const auto &path : nearest)
            if (ports_.is_decoded(path))
                for (const auto &farther : ports_.targets_of_decoded(path))
                    add(farther);
        return ordered;
    }

    enum class ReadStep { started, blocked, nothing_to_read };

    ReadStep start_next_read() {
        for (const auto &path : targets()) {
            if (attempted_reads_.count(path) || unavailable_.count(path))
                continue;
            attempted_reads_.insert(path);
            const auto record = ports_.manifest_record(active_revision_, path);
            if (!record) {
                unavailable_.insert(path);
                continue;
            }
            if (cache_.holds(active_revision_, path, record->sha256))
                continue;
            if (!ports_.start_read(active_revision_, *record)) {
                attempted_reads_.erase(path);
                return ReadStep::blocked;
            }
            outstanding_ = path;
            ++stats_.reads_started;
            return ReadStep::started;
        }
        return ReadStep::nothing_to_read;
    }

    /** Decodes one cached, not yet decoded target. True when it decoded (or tried to) something. */
    bool decode_next() {
        if (!config_.decode_ahead)
            return false;
        for (const auto &path : targets()) {
            if (attempted_decodes_.count(path) || ports_.is_decoded(path))
                continue;
            auto cached = cache_.find(active_revision_, path);
            if (!cached || cached->bytes->size() > config_.decode_ahead_max_bytes ||
                !ports_.can_decode(cached->bytes->size()))
                continue;
            attempted_decodes_.insert(path);
            ++(ports_.decode(path, *cached->bytes) ? stats_.decodes : stats_.decode_failures);
            scenes_asked_.insert(path);
            return true;
        }
        return refresh_stale_scene();
    }

    /**
     * Asks for the layout of one decoded target whose scene was not requested yet in this
     * (screen, epoch). The decode port is the way to ask: on a document the core already holds it is a
     * decoded-cache hit that only triggers the layout preparation. A target is asked once whatever the
     * outcome, so a screen that cannot be laid out ahead (it reads the clock) costs one cheap refusal;
     * a target whose bytes are not cached yet is asked after its read completes.
     */
    bool refresh_stale_scene() {
        for (const auto &path : targets()) {
            if (scenes_asked_.count(path))
                continue;
            const auto cached = cache_.find(active_revision_, path);
            if (!cached || cached->bytes->size() > config_.decode_ahead_max_bytes ||
                !ports_.can_decode(cached->bytes->size()) || !ports_.is_decoded(path))
                continue;
            scenes_asked_.insert(path);
            if (ports_.decode(path, *cached->bytes))
                ++stats_.scene_refreshes;
            return true;
        }
        return false;
    }

    ContentPrefetchConfig config_;
    PrefetchPorts &ports_;
    ContentBytesCache cache_;
    ContentPrefetchStats stats_;
    std::string active_revision_;
    smoothie_control::ContentPath screen_;
    uint64_t quiet_since_ = 0;
    /** Nothing is left to do for the current screen; cleared by any event that could create work. */
    bool settled_ = false;
    std::optional<smoothie_control::ContentPath> outstanding_;
    std::set<smoothie_control::ContentPath> attempted_reads_, attempted_decodes_, unavailable_;
    /** Scene epoch of the last tick, and the targets whose layout was already requested in it. */
    uint64_t scene_epoch_ = 0;
    std::set<smoothie_control::ContentPath> scenes_asked_;
};

} // namespace smoothie_control::platform
