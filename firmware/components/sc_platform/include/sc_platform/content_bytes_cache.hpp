#pragma once
// Bounded RAM cache of verified content documents, filled ahead of time by the
// content prefetcher so that opening a screen does not wait for the SD card.
//
// Invariants:
//   * An entry holds the exact bytes whose SHA-256 was verified against the
//     pinned manifest record when it was read, plus that digest. A later lookup
//     compares the stored digest with the manifest record again, so a manifest
//     that no longer lists those bytes can never be served.
//   * Entries are immutable and shared (`shared_ptr<const Bytes>`), so a hit
//     costs one copy into the core event and nothing else.
//   * The total of cached document sizes never exceeds `max_bytes`; the least
//     recently used entries are evicted first. A document larger than the whole
//     budget is not stored. A budget of zero disables the cache.
#include <smoothie_control/contracts.hpp>
#include <list>
#include <map>
#include <memory>
#include <optional>

namespace smoothie_control::platform {

/** One verified document held by the cache. */
struct CachedContent {
    std::shared_ptr<const Bytes> bytes;
    std::string sha256;
};

class ContentBytesCache {
  public:
    explicit ContentBytesCache(size_t max_bytes = 0) : max_bytes_(max_bytes) {}

    /** The entry for (revision, path), promoted to most recently used; empty when absent. */
    std::optional<CachedContent> find(const std::string &revision, const smoothie_control::ContentPath &path) {
        auto found = entries_.find(Key{revision, path});
        if (found == entries_.end())
            return std::nullopt;
        recency_.splice(recency_.begin(), recency_, found->second.position);
        return found->second.content;
    }

    bool contains(const std::string &revision, const smoothie_control::ContentPath &path) const {
        return entries_.count(Key{revision, path}) != 0;
    }

    /** True when the cache holds this path with exactly this digest; does not change recency. */
    bool holds(const std::string &revision, const smoothie_control::ContentPath &path, const std::string &sha256) const {
        auto found = entries_.find(Key{revision, path});
        return found != entries_.end() && found->second.content.sha256 == sha256;
    }

    /** Stores a verified document, replacing an older entry of the same identity, then evicts to fit the budget. */
    void insert(const std::string &revision, const smoothie_control::ContentPath &path, std::string sha256,
                std::shared_ptr<const Bytes> bytes) {
        if (!bytes || bytes->size() > max_bytes_)
            return;
        erase(Key{revision, path});
        Key key{revision, path};
        recency_.push_front(key);
        used_bytes_ += bytes->size();
        entries_.emplace(std::move(key), Entry{{std::move(bytes), std::move(sha256)}, recency_.begin()});
        while (used_bytes_ > max_bytes_ && !recency_.empty())
            erase(recency_.back());
    }

    /** Drops every entry that belongs to another package revision. */
    void retain_revision(const std::string &revision) {
        for (auto key = recency_.begin(); key != recency_.end();) {
            auto current = key++;
            if (current->revision != revision)
                erase(*current);
        }
    }

    size_t used_bytes() const { return used_bytes_; }
    size_t entry_count() const { return entries_.size(); }
    size_t max_bytes() const { return max_bytes_; }

  private:
    struct Key {
        std::string revision;
        smoothie_control::ContentPath path;
        bool operator<(const Key &other) const {
            return revision != other.revision ? revision < other.revision : path < other.path;
        }
    };
    struct Entry {
        CachedContent content;
        std::list<Key>::iterator position;
    };

    void erase(const Key &key) {
        auto found = entries_.find(key);
        if (found == entries_.end())
            return;
        used_bytes_ -= found->second.content.bytes->size();
        recency_.erase(found->second.position);
        entries_.erase(found);
    }

    size_t max_bytes_;
    size_t used_bytes_ = 0;
    std::map<Key, Entry> entries_;
    std::list<Key> recency_; // front = most recently used
};

} // namespace smoothie_control::platform
