#include "definition_cache.hpp"
#include "compiled_document.hpp"
#include "document_stream.hpp"
#include "internal.hpp"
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

const Bytes *DefinitionCache::find_compiled(const DefinitionKey &key) {
    auto found = compiled_.find(key);
    if (found == compiled_.end())
        return nullptr;
    ++stats_.compiled_hits;
    compiled_recency_.splice(compiled_recency_.begin(), compiled_recency_, found->second.position);
    return &found->second.bytes;
}

void DefinitionCache::insert_compiled(DefinitionKey key, Bytes compiled) {
    if (!compiled_enabled() || compiled.size() > limits_.max_compiled_bytes || compiled_.count(key))
        return;
    compiled_recency_.push_front(key);
    RollbackRecency rollback{compiled_recency_};
    const auto bytes = compiled.size();
    const auto inserted = compiled_.emplace(std::move(key), CompiledEntry{std::move(compiled), compiled_recency_.begin()});
    if (!inserted.second)
        return;
    rollback.committed = true;
    compiled_bytes_ += bytes;
    while (compiled_bytes_ > limits_.max_compiled_bytes)
        evict_oldest_compiled();
}

namespace {
std::string persistent_identity(const DefinitionKey &key) {
    // Length delimiters distinguish paths and revisions even when they contain separators.
    const auto text = std::to_string(key.interface_id.size()) + ":" + key.interface_id +
                      std::to_string(key.path.size()) + ":" + key.path + key.sha256;
    return sha256(Bytes(text.begin(), text.end()));
}
} // namespace

std::optional<Bytes> DefinitionCache::export_persistent(const DefinitionKey &key, const std::string &engine) {
    if (!compiled_enabled())
        return {};
    const auto *compiled = find_compiled(key);
    return compiled ? seal_persistent_document(*compiled, persistent_identity(key), engine, limits_.max_compiled_bytes)
                    : std::optional<Bytes>{};
}

bool DefinitionCache::import_persistent(const DefinitionKey &key, const std::string &engine, const Bytes &envelope) {
    if (!compiled_enabled())
        return false;
    auto compiled = open_persistent_document(envelope, persistent_identity(key), engine, limits_.max_compiled_bytes);
    if (!compiled)
        return false;
    if (compiled_.count(key))
        return true;
    insert_compiled(key, std::move(*compiled));
    return compiled_.count(key) != 0;
}

void DefinitionCache::drop_compiled(const DefinitionKey &key) {
    auto found = compiled_.find(key);
    if (found == compiled_.end())
        return;
    compiled_bytes_ -= found->second.bytes.size();
    compiled_recency_.erase(found->second.position);
    compiled_.erase(found);
}

void DefinitionCache::evict_oldest_compiled() {
    auto oldest = compiled_.find(compiled_recency_.back());
    compiled_bytes_ -= oldest->second.bytes.size();
    compiled_.erase(oldest);
    compiled_recency_.pop_back();
}

void DefinitionCache::evict_oldest() {
    auto oldest = entries_.find(recency_.back());
    source_bytes_ -= oldest->second.source_bytes;
    entries_.erase(oldest);
    recency_.pop_back();
    ++stats_.evictions;
}

void DefinitionCache::retain_revision(const std::string &interface_id) {
    for (auto entry = compiled_.begin(); entry != compiled_.end();) {
        if (entry->first.interface_id == interface_id) {
            ++entry;
            continue;
        }
        compiled_bytes_ -= entry->second.bytes.size();
        compiled_recency_.erase(entry->second.position);
        entry = compiled_.erase(entry);
    }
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
    result.compiled_entries = compiled_.size();
    result.compiled_bytes = compiled_bytes_;
    return result;
}

namespace {

/**
 * Decodes `bytes`, reading the compact form of the same document (same `key`) instead of the YAML when it is
 * still held, and keeping the compact form of a document that was decoded. Both are read piece by piece
 * (document_stream.hpp); only an invalid document is parsed as a whole tree, for its error location.
 */
Result<ScreenDefinition> decode_with_compiled_tier(DefinitionCache *cache, const DefinitionKey &key, const Bytes &bytes,
                                                   const Limits &limits, const ContentPath &path,
                                                   const ComponentRegistry *registry, const Viewport *prune) {
    if (cache) {
        if (const Bytes *compiled = cache->find_compiled(key)) {
            if (auto stream = compiled_stream(*compiled, limits)) {
                auto decoded = stream_screen(*stream, limits, registry, prune);
                if (decoded.ok)
                    return decoded;
            }
            cache->drop_compiled(key);
        }
    }
    auto decoded = decode_screen_bytes(bytes, limits, path, registry, prune);
    if (cache && decoded.ok && cache->keeps_compiled())
        if (auto stream = yaml_stream(bytes, limits, path))
            if (auto compiled = compile_stream(*stream))
                cache->insert_compiled(key, std::move(*compiled));
    return decoded;
}

} // namespace

Result<std::shared_ptr<const ScreenDefinition>> load_screen(DefinitionCache *cache, const std::string &interface_id,
                                                            const ContentPath &path, const Bytes &bytes,
                                                            const Limits &limits, const ComponentRegistry *registry,
                                                            bool *reused, const Viewport *prune) {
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
    auto decoded = decode_with_compiled_tier(cache, key, bytes, limits, path, registry, prune);
    if (!decoded.ok)
        return Output::failure(decoded.error);
    auto definition = std::make_shared<const ScreenDefinition>(std::move(decoded.value));
    if (cache)
        cache->insert(std::move(key), definition, bytes.size());
    return Output::success(std::move(definition));
}

} // namespace smoothie_control::detail
