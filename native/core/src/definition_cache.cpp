#include "definition_cache.hpp"
#include "internal.hpp"
#include <smoothie_control/screen_pack.hpp>
#include <tuple>

namespace smoothie_control::detail {

namespace {
struct RollbackRecency {
    std::list<DefinitionKey> &entries;
    bool committed = false;
    ~RollbackRecency() { if (!committed) entries.pop_front(); }
};
} // namespace

bool DefinitionKey::operator<(const DefinitionKey &other) const {
    return std::tie(interface_id, path, sha256) < std::tie(other.interface_id, other.path, other.sha256);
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

std::shared_ptr<const ScreenDefinition> DefinitionCache::peek(const std::string &interface_id,
                                                              const ContentPath &path) const {
    // Recency order makes the first match the newest decode of this path.
    for (const auto &key : recency_)
        if (key.path == path && key.interface_id == interface_id)
            return entries_.at(key).definition;
    return nullptr;
}

std::optional<std::string> DefinitionCache::peek_source_sha256(const std::string& interface_id, const ContentPath& path) const {
    for (const auto& key : recency_)
        if (key.path == path && key.interface_id == interface_id)
            return key.sha256;
    return {};
}

void DefinitionCache::insert(DefinitionKey key, std::shared_ptr<const ScreenDefinition> definition,
                             std::size_t source_bytes) {
    if (!enabled() || !definition || source_bytes > limits_.max_source_bytes || entries_.count(key))
        return;
    recency_.push_front(key);
    RollbackRecency rollback{recency_};
    const auto inserted = entries_.emplace(std::move(key), Entry{std::move(definition), source_bytes, recency_.begin()});
    if (!inserted.second)
        return;
    rollback.committed = true;
    source_bytes_ += source_bytes;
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

void DefinitionCache::retain_revision(const std::string &interface_id) {
    for (auto entry = entries_.begin(); entry != entries_.end();) {
        if (entry->first.interface_id == interface_id) {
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

Result<std::shared_ptr<const ScreenDefinition>> load_screen(DefinitionCache *cache, const std::string &interface_id,
                                                            const ContentPath &path, const Bytes &bytes,
                                                            const Limits &limits, const ComponentRegistry *registry,
                                                            bool *reused, const Viewport *prune,
                                                            const AdaptiveScreenPackReply *pack) {
    using Output = Result<std::shared_ptr<const ScreenDefinition>>;
    if (reused)
        *reused = false;
    DefinitionKey key;
    if (cache) {
        key = {interface_id, path, sha256(bytes)};
        if (auto cached = cache->find(key)) {
            if (reused)
                *reused = true;
            return Output::success(std::move(cached));
        }
    }
    if (pack && !prune) {
        const auto& source = pack->admission.source_path;
        const auto separator = source.find('/');
        if (source == path || (separator != std::string::npos && source.compare(separator + 1, std::string::npos, path) == 0)) {
            auto admitted = admit_adaptive_screen_pack(pack->bytes, bytes, pack->admission, limits);
            if (admitted.ok) {
                if (cache)
                    cache->insert(std::move(key), admitted.value, bytes.size());
                return admitted;
            }
        }
    }
    auto decoded = decode_screen_bytes(bytes, limits, path, registry, prune);
    if (!decoded.ok)
        return Output::failure(decoded.error);
    auto definition = std::make_shared<const ScreenDefinition>(std::move(decoded.value));
    if (cache)
        cache->insert(std::move(key), definition, bytes.size());
    return Output::success(std::move(definition));
}

} // namespace smoothie_control::detail
