#include "definition_cache.hpp"
#include "internal.hpp"
#include <tuple>

namespace smoothie_control::detail {

bool DefinitionKey::operator<(const DefinitionKey &other) const {
    return std::tie(package_revision, path, sha256) < std::tie(other.package_revision, other.path, other.sha256);
}

std::shared_ptr<const ScreenDefinition> DefinitionCache::find(const DefinitionKey &key) {
    auto found = entries_.find(key);
    if (found == entries_.end()) {
        ++stats_.misses;
        return nullptr;
    }
    ++stats_.hits;
    recency_.splice(recency_.begin(), recency_, found->second.position);
    return found->second.definition;
}

std::shared_ptr<const ScreenDefinition> DefinitionCache::peek(const std::string &package_revision,
                                                              const ContentPath &path) const {
    // Recency order makes the first match the newest decode of this path.
    for (const auto &key : recency_)
        if (key.path == path && key.package_revision == package_revision)
            return entries_.at(key).definition;
    return nullptr;
}

void DefinitionCache::insert(DefinitionKey key, std::shared_ptr<const ScreenDefinition> definition,
                             std::size_t source_bytes) {
    if (!enabled() || !definition || source_bytes > limits_.max_source_bytes || entries_.count(key))
        return;
    recency_.push_front(key);
    source_bytes_ += source_bytes;
    entries_.emplace(std::move(key), Entry{std::move(definition), source_bytes, recency_.begin()});
    while (entries_.size() > limits_.max_entries || source_bytes_ > limits_.max_source_bytes)
        evict_oldest();
    ++stats_.inserts;
}

void DefinitionCache::evict_oldest() {
    auto oldest = entries_.find(recency_.back());
    source_bytes_ -= oldest->second.source_bytes;
    entries_.erase(oldest);
    recency_.pop_back();
    ++stats_.evictions;
}

void DefinitionCache::retain_revision(const std::string &package_revision) {
    for (auto entry = entries_.begin(); entry != entries_.end();) {
        if (entry->first.package_revision == package_revision) {
            ++entry;
            continue;
        }
        source_bytes_ -= entry->second.source_bytes;
        recency_.erase(entry->second.position);
        entry = entries_.erase(entry);
        ++stats_.evictions;
    }
}

DefinitionCacheStats DefinitionCache::stats() const {
    auto result = stats_;
    result.entries = entries_.size();
    result.source_bytes = source_bytes_;
    return result;
}

Result<std::shared_ptr<const ScreenDefinition>> load_screen(DefinitionCache *cache, const std::string &package_revision,
                                                            const ContentPath &path, const Bytes &bytes,
                                                            const Limits &limits, const ComponentRegistry *registry,
                                                            bool *reused) {
    using Output = Result<std::shared_ptr<const ScreenDefinition>>;
    if (reused)
        *reused = false;
    DefinitionKey key;
    if (cache) {
        key = {package_revision, path, sha256(bytes)};
        if (auto cached = cache->find(key)) {
            if (reused)
                *reused = true;
            return Output::success(std::move(cached));
        }
    }
    auto decoded = decode_screen(bytes, limits, path, registry);
    if (!decoded.ok)
        return Output::failure(decoded.error);
    auto definition = std::make_shared<const ScreenDefinition>(std::move(decoded.value));
    if (cache)
        cache->insert(std::move(key), definition, bytes.size());
    return Output::success(std::move(definition));
}

} // namespace smoothie_control::detail
