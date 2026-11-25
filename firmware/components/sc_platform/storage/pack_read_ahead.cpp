// PackReadAhead (plan Task 4.7): see pack_read_ahead.hpp.
#include "sc_platform/pack_read_ahead.hpp"
#include "sc_platform/content_layout.hpp"
#include <algorithm>

namespace smoothie_control::platform {

void PackReadAhead::want(ContentRoot root, const std::string& target, const std::string& source,
                         const std::vector<std::string>& links) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!last_source_.empty() && last_source_ != source) {
        transitions_.erase(std::remove_if(transitions_.begin(), transitions_.end(),
                                          [&](const auto& t) { return t.first == last_source_; }),
                           transitions_.end());
        transitions_.emplace_back(last_source_, source);
        if (transitions_.size() > kMaxTransitions) transitions_.erase(transitions_.begin());
    }
    last_source_ = source;

    std::vector<std::string> order;
    for (auto t = transitions_.rbegin(); t != transitions_.rend(); ++t)
        if (t->first == source && std::find(links.begin(), links.end(), t->second) != links.end()) order.push_back(t->second);
    for (const auto& link : links)
        if (link != source && std::find(order.begin(), order.end(), link) == order.end()) order.push_back(link);
    if (order.size() > kMaxPacks) order.resize(kMaxPacks);

    std::vector<Entry> next;
    for (const auto& link : order) {
        const ContentPath pack{root, content_layout::pack_relative(target, link)};
        const auto kept = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.pack == pack; });
        if (kept != entries_.end()) next.push_back(std::move(*kept));
        else next.push_back(Entry{pack, 0, {}, false});
    }
    for (const auto& entry : entries_)
        if (entry.read && !entry.bytes.empty()) ++counters_.dropped;  // read but never used
    entries_ = std::move(next);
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
    const bool ok = store.read(pack, budget, bytes).ok();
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
    // Source edits never change pack bytes (the loader's ladder catches stale packs); everything else might.
    if (event.kind != ChangeKind::volume_reset &&
        event.path.relative.compare(0, content_layout::kSourcePrefix.size(), content_layout::kSourcePrefix) == 0)
        return;
    std::lock_guard<std::mutex> lock(mutex_);
    ++epoch_;
    for (auto& entry : entries_) {
        entry.bytes.clear();
        entry.read = false;  // re-read on the next idle slice
    }
}

PackReadAhead::Counters PackReadAhead::counters() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return counters_;
}
}  // namespace smoothie_control::platform
