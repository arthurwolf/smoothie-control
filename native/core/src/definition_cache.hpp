#pragma once
// Memo of decoded screens, so a screen whose bytes were already decoded is not
// parsed again.
//
// Why it exists: decoding an 80-100 KB YAML screen is the dominant cost of a
// screen change on the ESP32. The firmware prefetches the screens reachable
// from the visible one while idle (see firmware ContentPrefetcher) and primes
// this cache, so the later navigation finds a finished definition.
//
// Invariants (the reasons this is safe to bolt next to the transactional model):
//   * Entries are immutable (`shared_ptr<const ScreenDefinition>`), so sharing
//     one between the cache and any number of screen sessions is race free.
//   * The key is (package revision, path, SHA-256 of the exact bytes). A changed
//     byte, a republished path or a new revision can never return a stale
//     definition; equal bytes decode to equal definitions.
//   * Decoding depends on Limits and the component registry. Both are fixed for
//     the lifetime of a Runtime, which owns exactly one cache; a cache must not
//     be shared between runtimes with different limits.
//   * The cache is a pure memo: a rolled-back transaction may leave entries
//     behind, which only costs memory until eviction. It is never rolled back
//     with the model and never observable through behaviour.
//   * The compiled tier (compiled_document.hpp) follows the same key and the same fixed Limits and
//     registry. It holds parsed documents only (all variants, no source locations), so validation always
//     runs again on what it restores.
#include <smoothie_control/core.hpp>
#include <list>
#include <map>
#include <memory>

namespace smoothie_control::detail {

/** Identity of one decoded document. */
struct DefinitionKey {
    std::string interface_id;
    ContentPath path;
    std::string sha256;
    bool operator<(const DefinitionKey &other) const;
};

class DefinitionCache {
  public:
    explicit DefinitionCache(DefinitionCacheLimits limits = {}) : limits_(limits) {}

    /** Entry for `key`, promoted to most recently used; counts a hit or a miss. Null when absent. */
    std::shared_ptr<const ScreenDefinition> find(const DefinitionKey &key);

    /**
     * Newest entry for (revision, path) regardless of digest; does not count as a hit or promote.
     * Used to ask "which screens can this cached screen reach" without the bytes.
     */
    std::shared_ptr<const ScreenDefinition> peek(const std::string &interface_id, const ContentPath &path) const;

    /** Stores `definition` and evicts least recently used entries until the budgets hold. Oversized documents are not stored. */
    void insert(DefinitionKey key, std::shared_ptr<const ScreenDefinition> definition, std::size_t source_bytes);

    /** Compact parsed form of the document under `key`, promoted to most recently used; null when absent. Valid until the next call. */
    const Bytes *find_compiled(const DefinitionKey &key);

    /** Keeps `compiled` for `key`, evicting least recently used forms until the budget holds. Oversized forms are not stored. */
    void insert_compiled(DefinitionKey key, Bytes compiled);

    /** Export or import a bounded persistent envelope for this exact revision, path and source digest.
     * Imported documents are still decompiled and screen-validated by load_screen; a failure falls back to YAML. */
    std::optional<Bytes> export_persistent(const DefinitionKey &key, const std::string &engine);
    bool import_persistent(const DefinitionKey &key, const std::string &engine, const Bytes &envelope);

    /** Forgets the compact form of `key`, for example because it did not decode. */
    void drop_compiled(const DefinitionKey &key);

    /** Drops every entry that belongs to another package revision. */
    void retain_revision(const std::string &interface_id);

    bool contains(const DefinitionKey &key) const { return entries_.count(key) != 0; }
    /** Whether compact forms are kept at all, so a caller can skip building one. */
    bool keeps_compiled() const { return compiled_enabled(); }
    DefinitionCacheStats stats() const;

  private:
    struct Entry {
        std::shared_ptr<const ScreenDefinition> definition;
        std::size_t source_bytes = 0;
        std::list<DefinitionKey>::iterator position;
    };

    struct CompiledEntry {
        Bytes bytes;
        std::list<DefinitionKey>::iterator position;
    };

    bool enabled() const { return limits_.max_entries > 0 && limits_.max_source_bytes > 0; }
    bool compiled_enabled() const { return enabled() && limits_.max_compiled_bytes > 0; }
    void evict_oldest();
    void evict_oldest_compiled();

    DefinitionCacheLimits limits_;
    std::map<DefinitionKey, Entry> entries_;
    std::list<DefinitionKey> recency_; // front = most recently used
    std::size_t source_bytes_ = 0;
    std::map<DefinitionKey, CompiledEntry> compiled_;
    std::list<DefinitionKey> compiled_recency_; // front = most recently used
    std::size_t compiled_bytes_ = 0;
    DefinitionCacheStats stats_;
};

/**
 * Decodes `bytes` as a screen, reusing the cached definition when the same
 * bytes were decoded before. `cache` may be null (always decode).
 * `reused` reports whether the result came from the cache. `prune` is the runtime's fixed viewport when it
 * prunes unreachable variants (RuntimeConfig::prune_unreachable_variants); it is fixed for the cache's lifetime
 * like Limits, so it is not part of the key. The definition carries no source locations.
 */
Result<std::shared_ptr<const ScreenDefinition>> load_screen(DefinitionCache *cache, const std::string &interface_id,
                                                            const ContentPath &path, const Bytes &bytes,
                                                            const Limits &limits, const ComponentRegistry *registry,
                                                            bool *reused = nullptr, const Viewport *prune = nullptr);

} // namespace smoothie_control::detail
