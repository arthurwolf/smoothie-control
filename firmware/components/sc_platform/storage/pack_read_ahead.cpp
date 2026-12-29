// PackReadAhead (plan Task 4.7): see pack_read_ahead.hpp.
#include "sc_platform/pack_read_ahead.hpp"
#include "sc_platform/content_layout.hpp"
#include <algorithm>

namespace smoothie_control::platform {

bool PackReadAhead::want(ContentRoot root, const std::string& target, const std::string& source,
                         const std::vector<std::string>& links) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (root != history_root_ || target != history_target_) {
        history_root_ = root;
        history_target_ = target;
        last_source_.clear();
        transitions_.clear();
        consecutive_returns_ = 0;
        ++epoch_;
    }
    if (!last_source_.empty() && last_source_ != source) {
        const bool returning = !transitions_.empty() && transitions_.back().first == source;
        consecutive_returns_ = returning ? std::min(3u, consecutive_returns_ + 1) : 0;
        // Each origin occurs once. Evict before insertion so a full history
        // never grows its backing allocation just to discard the oldest pair.
        const auto previous = std::find_if(transitions_.begin(), transitions_.end(),
                                           [&](const auto& t) { return t.first == last_source_; });
        if (previous != transitions_.end()) transitions_.erase(previous);
        else if (transitions_.size() == kMaxTransitions) transitions_.erase(transitions_.begin());
        transitions_.emplace_back(std::move(last_source_), source);
    }
    last_source_ = source;

    // Only the first two distinct links can ever be used. Avoid copying and
    // deduplicating the entire menu, particularly on large settings screens.
    std::vector<Entry> next;
    next.reserve(std::min(kMaxPacks, links.size()));
    const auto queue = [&](const std::string& link) {
        const ContentPath pack{root, content_layout::pack_relative(target, link)};
        const auto kept = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.pack == pack; });
        // Keep bytes still unused (or a read pending); a used or failed entry is read again for the new screen.
        if (kept != entries_.end() && (!kept->read || !kept->bytes.empty())) next.push_back(std::move(*kept));
        else next.push_back(Entry{pack, 0, {}, false});
    };
    const std::string *first = nullptr;
    for (auto t = transitions_.rbegin(); t != transitions_.rend(); ++t) {
        if (t->first != source) continue;
        if (std::find(links.begin(), links.end(), t->second) != links.end()) {
            first = &t->second;
            queue(*first);
        }
        break;
    }
    if (!first || consecutive_returns_ < 3) {
        for (const auto& link : links) {
            if (link == source || (first && link == *first)) continue;
            if (!first) first = &link;
            queue(link);
            if (next.size() == kMaxPacks) break;
        }
    }
    for (const auto& entry : entries_)
        if (entry.read && !entry.bytes.empty()) ++counters_.dropped;  // read but never used
    entries_ = std::move(next);
    return std::any_of(entries_.begin(), entries_.end(), [](const Entry& entry) { return !entry.read; });
}

bool PackReadAhead::fill_one(const ContentStore& store) {
    ContentPath pack;
    uint64_t epoch = 0;
    size_t budget = kMaxBytes;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto todo = std::find_if(entries_.begin(), entries_.end(), [](const Entry& e) { return !e.read; });
        if (todo == entries_.end()) return false;
        pack = todo->pack;
        epoch = epoch_;
        for (const auto& entry : entries_) budget -= std::min(budget, entry.bytes.size());
    }
    const uint64_t generation = store.generation(pack.root);
    std::vector<uint8_t> bytes;
    const bool ok = budget && store.read(pack, budget, bytes).ok();
    std::lock_guard<std::mutex> lock(mutex_);
    const auto entry = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.pack == pack && !e.read; });
    if (entry == entries_.end() || epoch != epoch_) {
        ++counters_.dropped;  // invalidated or no longer wanted while reading
        return true;
    }
    entry->read = true;  // an unreadable or too large pack is not retried until wanted again
    if (!ok) {
        ++counters_.dropped;
        return true;
    }
    entry->generation = generation;
    entry->bytes = std::move(bytes);
    ++counters_.reads;
    return true;
}

bool PackReadAhead::take(const ContentPath& pack, uint64_t generation, std::vector<uint8_t>& out) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto entry = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.pack == pack; });
    if (entry == entries_.end() || !entry->read || entry->bytes.empty() || entry->generation != generation) {
        ++counters_.misses;
        return false;
    }
    out = std::move(entry->bytes);
    entry->bytes.clear();  // used once; stays "read" so it is not fetched again for this screen
    ++counters_.hits;
    return true;
}

void PackReadAhead::on_change(const ChangeEvent& event) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (event.path.root != history_root_) return;
    if (event.kind == ChangeKind::volume_reset) {
        transitions_.clear();
        last_source_.clear();
    }
    // A background compile of another pack does not affect the bytes
    // requested here. Source edits can affect dependencies, so stay conservative.
    if (event.kind == ChangeKind::written && event.origin == ChangeOrigin::compiler &&
        content_layout::starts_with(event.path.relative, content_layout::kCompiledPrefix) &&
        content_layout::ends_with(event.path.relative, content_layout::kPackExtension) &&
        std::none_of(entries_.begin(), entries_.end(),
                     [&](const Entry& entry) { return entry.pack == event.path; })) return;
    ++epoch_;
    consecutive_returns_ = 0;
    entries_.clear();
}

PackReadAhead::Counters PackReadAhead::counters() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return counters_;
}
}  // namespace smoothie_control::platform
