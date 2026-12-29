#pragma once
// PackReadAhead: reads the packs of the screens the displayed screen links to before they are opened (plan
// docs/plan/2026-11-20-compiled-screens-plain-folders.md Task 4.7: the round board's pack reads missed the 100 ms gate,
// so a `links` read-ahead of at most 2 packs and 256 KiB replaces the removed prefetcher).
//
// Only bytes are kept, never decoded screens: PackLoader still runs its whole decision ladder (header, checked set,
// stamps) on the bytes it takes, so a read-ahead can make an open faster but never changes what it shows.
//
// Invariants:
//   * at most kMaxPacks entries and kMaxBytes bytes; an entry is used once (take() removes it);
//   * a relevant screen change clears every entry on its volume (until the next delivered screen wants its links again) and bumps the
//     epoch, and a read that started before that bump is dropped instead of stored, so stale bytes never outlive the
//     event that made them stale;
//   * an entry also records the volume generation it was read under and is ignored under another generation.
// Thread-safe: the delivered listener (want), the storage worker (fill_one, take) and change listeners may run on
// different tasks.
#include "sc_platform/content_files.hpp"
#include <mutex>
#include <string>
#include <vector>

namespace smoothie_control::platform {
class PackReadAhead {
public:
    static constexpr size_t kMaxPacks = 2;
    static constexpr size_t kMaxBytes = 256 * 1024;
    struct Counters {
        uint32_t reads = 0;    // packs read ahead
        uint32_t hits = 0;     // storage pack opens served from a read-ahead
        uint32_t misses = 0;   // storage pack opens that had to read the file
        uint32_t dropped = 0;  // reads discarded: invalidated meanwhile, unreadable, too large, no longer wanted
    };

    /**
     * The screen `source` (a source path below data/screens/src/, e.g. "demo/wifi.yaml") was delivered with these
     * `links` (also below src/). Wants the packs of up to kMaxPacks links on `root`: first the screen the user went to
     * from `source` last time, then the links in their recorded order. During repeated A-B-A-B navigation,
     * read just the predicted return link. Entries no longer wanted are dropped.
     * Return true if a storage slice is needed, including a retained pending read.
     */
    bool want(ContentRoot root, const std::string& target, const std::string& source, const std::vector<std::string>& links);
    /** Storage worker, while no screen read waits: reads one wanted pack. False when there was nothing to read. */
    bool fill_one(const ContentStore& store);
    /** PackLoader: moves the read-ahead bytes of `pack` into `out` when present for `generation`; counts a hit or miss. */
    bool take(const ContentPath& pack, uint64_t generation, std::vector<uint8_t>& out);
    void on_change(const ChangeEvent& event);
    Counters counters() const;

private:
    struct Entry {
        ContentPath pack;
        uint64_t generation = 0;
        std::vector<uint8_t> bytes;
        bool read = false;  // bytes hold the file (false: still wanted, not read yet)
    };
    static constexpr size_t kMaxTransitions = 32;
    mutable std::mutex mutex_;
    std::vector<Entry> entries_;
    uint64_t epoch_ = 0;
    ContentRoot history_root_ = ContentRoot::builtin;
    std::string history_target_;
    std::string last_source_;
    unsigned consecutive_returns_ = 0;
    // (from, to) screen transitions seen, newest last; used to order the links of `from`.
    std::vector<std::pair<std::string, std::string>> transitions_;
    Counters counters_;
};
}  // namespace smoothie_control::platform
