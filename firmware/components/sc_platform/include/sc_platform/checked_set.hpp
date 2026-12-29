#pragma once
// CheckedSet: which source files have been verified against their compiled pack since the last
// volume reset (docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.5, decision U4).
//
// "Checked" means: since the last volume_reset of that root, the source stamp and every dependency
// stamp matched the pack header (or the hashes matched and the header was restamped), and the pack
// decoded. A checked screen opens with zero source reads and zero stats.
//
// Memory: 8 bytes per checked file (a 64-bit key, the first 8 bytes of SHA-256 over
// "<root>\0<path below src/ without its .yaml/.yml extension>") plus 8 bytes per distinct dependency.
// Not a Bloom filter: a key is only ever reported checked after an explicit mark. At most
// kMaxChecked keys per root; overflowing clears that root (no recency tracking: clearing only costs
// extra stats, never a stale load). On the S3 these vectors land in PSRAM through
// CONFIG_SPIRAM_USE_MALLOC with CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=0.
//
// The extension is dropped from the key so an event for compiled/<target>/<stem>.scpk (which does
// not say whether its source is .yaml or .yml) erases the right key.
//
// Thread safety: invalidate() runs on whichever thread mutated the volume (ContentFiles listeners:
// USB/MTP, shell, storage worker, compile worker); every method takes the internal mutex.
// A caller that stats/reads files and later marks opens a CheckTicket before its first stat. The
// ticket records every invalidation that happens while it is open, and mark() is refused when one
// of them touched the source, one of its dependencies or the whole root: a file written between the
// check and the mark must never be recorded as checked. Pack writes and removals by the compiler
// itself (origin compiler under compiled/) are not recorded, so the compile service's own pack
// write does not refuse its mark (plan §3.5 last rule).
#include "sc_platform/content_files.hpp"
#include "sc_platform/content_layout.hpp"
#include <mbedtls/sha256.h>
#include <algorithm>
#include <array>
#include <mutex>
#include <optional>
#include <vector>

namespace smoothie_control::platform {
class CheckedSet;
/** Move-only handle of one in-progress check (see CheckedSet::open_ticket). */
class CheckTicket {
    friend class CheckedSet;
    CheckedSet* owner_ = nullptr;
    uint64_t id_ = 0;
    CheckTicket(CheckedSet* owner, uint64_t id) : owner_(owner), id_(id) {}
public:
    CheckTicket() = default;
    CheckTicket(const CheckTicket&) = delete;
    CheckTicket& operator=(const CheckTicket&) = delete;
    CheckTicket(CheckTicket&& other) noexcept : owner_(other.owner_), id_(other.id_) { other.owner_ = nullptr; }
    CheckTicket& operator=(CheckTicket&& other) noexcept;
    ~CheckTicket();
    bool valid() const { return owner_ != nullptr; }
};

class CheckedSet {
    friend class CheckTicket;
public:
    static constexpr size_t kMaxChecked = 4096;  // keys per root (32 KiB)

    /** Key of a source path below src/ ("cnc/home.yaml", "shared/device-v1/x.yaml"). */
    static uint64_t key(ContentRoot root, std::string_view below_src) {
        std::string material = content_root_name(root);
        material.push_back('\0');
        material += content_layout::without_yaml_extension(below_src);
        uint8_t digest[32]{};
        mbedtls_sha256(reinterpret_cast<const uint8_t*>(material.data()), material.size(), digest, 0);
        uint64_t out = 0;
        for (int i = 7; i >= 0; --i) out = (out << 8) | digest[i];  // little-endian first 8 bytes
        return out;
    }

    // What a ChangeEvent means for checked state; shared with the decoded-definition cache (§3.6).
    struct Effect {
        enum class Kind : uint8_t { none, erase_key, clear_root } kind = Kind::none;
        uint64_t key = 0;  // erase_key: the source key whose file (or pack) changed
    };
    static Effect classify(const ChangeEvent& event) {
        using K = ChangeKind;
        const auto& relative = event.path.relative;
        const bool rename = event.kind == K::renamed_from || event.kind == K::renamed_to;
        if (event.kind == K::volume_reset) return {Effect::Kind::clear_root, 0};
        if (event.kind == K::directory_created) return {};
        if (content_layout::starts_with(relative, content_layout::kCompiledPrefix) &&
            std::string_view(relative).substr(content_layout::kCompiledPrefix.size()) == "FORMAT")
            return {Effect::Kind::clear_root, 0};  // freshness of every pack in the root
        if (event.kind == K::directory_removed || rename) {
            // Hidden names (".trash-cnc-1", ".x.sc-tmp-1") hold no active content: sources and packs are never dot-names,
            // and the other side of a trash move or restore names the visible folder, which clears the root.
            const auto slash = relative.rfind('/');
            if (relative.compare(slash == std::string::npos ? 0 : slash + 1, 1, ".") == 0) return {};
            if (is_screens_ancestor_or_inside(relative)) {
                // A YAML file renamed below src/ is one key; any other rename may be a directory.
                if (rename) {
                    if (const auto below = content_layout::source_relative(relative); below && content_layout::is_yaml_name(*below))
                        return {Effect::Kind::erase_key, key(event.path.root, *below)};
                    if (const auto stem = content_layout::source_stem_for_pack(relative);
                        stem && content_layout::ends_with(relative, content_layout::kPackExtension))
                        return {Effect::Kind::erase_key, key(event.path.root, *stem)};
                }
                return {Effect::Kind::clear_root, 0};
            }
            return {};
        }
        // written / removed
        if (const auto below = content_layout::source_relative(relative)) return {Effect::Kind::erase_key, key(event.path.root, *below)};
        if (const auto stem = content_layout::source_stem_for_pack(relative)) return {Effect::Kind::erase_key, key(event.path.root, *stem)};
        return {};
    }
    /** True when the event changes the file `source_key` or any of its dependencies. */
    static bool affected_by(const ChangeEvent& event, uint64_t source_key, const std::vector<uint64_t>& dependency_keys) {
        return affected_by(classify(event), source_key, dependency_keys);
    }
    static bool affected_by(Effect effect, uint64_t source_key, const std::vector<uint64_t>& dependency_keys) {
        if (effect.kind == Effect::Kind::clear_root) return true;
        if (effect.kind == Effect::Kind::none) return false;
        return effect.key == source_key ||
               std::find(dependency_keys.begin(), dependency_keys.end(), effect.key) != dependency_keys.end();
    }

    // A positive FORMAT check is shared by the foreground and idle readers.
    // The generation alone is insufficient: replacing FORMAT on the same
    // volume invalidates it. Never hold the checked-set lock across a read.
    template<class Verify>
    bool verify_format(ContentRoot root, uint64_t generation, const std::string& line, Verify verify) {
        auto& keys = roots_[index(root)];
        uint64_t revision;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            sync_locked(keys, generation);
            if (!line.empty() && keys.format == line) return true;
            revision = keys.revision;
        }
        if (!verify()) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        if (keys.generation != generation || keys.revision != revision) return false;
        keys.format = line;
        return true;
    }

    /** A different generation clears the root first (the volume was reset since its keys were marked). */
    bool contains(ContentRoot root, uint64_t generation, uint64_t source_key) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto& r = roots_[index(root)];
        sync_locked(r, generation);
        return std::binary_search(r.checked.begin(), r.checked.end(), source_key);
    }
    /** Records `source_key` as checked with its dependencies. Refused (false) for the builtin root and when
     *  `ticket` saw an invalidation of the source, a dependency or the root since it was opened. */
    bool mark(ContentRoot root, uint64_t generation, uint64_t source_key, const std::vector<uint64_t>& dependency_keys,
              const CheckTicket* ticket = nullptr) {
        if (root == ContentRoot::builtin) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        if (ticket && ticket_spoiled_locked(*ticket, root, source_key, dependency_keys)) return false;
        auto& r = roots_[index(root)];
        sync_locked(r, generation);
        const bool present = std::binary_search(r.checked.begin(), r.checked.end(), source_key);
        if (!present && r.checked.size() >= kMaxChecked) clear_locked(r);
        size_t new_dependencies = 0;
        for (const auto dependency : dependency_keys)
            if (!std::binary_search(r.dependencies.begin(), r.dependencies.end(), dependency)) ++new_dependencies;
        if (r.dependencies.size() + new_dependencies > kMaxChecked) clear_locked(r);
        if (dependency_keys.size() > kMaxChecked) return false;
        insert_sorted(r.checked, source_key);
        for (const auto dependency : dependency_keys) insert_sorted(r.dependencies, dependency);
        return true;
    }
    Effect invalidate(const ChangeEvent& event) {
        const auto effect = classify(event);
        // The listener can pass this classification on without hashing the
        // source path again for each consumer.
        if (effect.kind == Effect::Kind::none) return effect;
        std::lock_guard<std::mutex> lock(mutex_);
        record_for_tickets_locked(event, effect);
        auto& r = roots_[index(event.path.root)];
        if (event.kind == ChangeKind::volume_reset) {
            clear_locked(r);
            r.generation = event.generation;
            return effect;
        }
        if (effect.kind == Effect::Kind::clear_root) { clear_locked(r); return effect; }
        if (effect.kind != Effect::Kind::erase_key) return effect;
        // The compiler's own pack write (a compile or restamp) leaves every source unchanged: screens that depend on
        // the one compiled stay verified. Packs copied in by anyone else are treated like a source change.
        const bool own_pack = event.origin == ChangeOrigin::compiler &&
                              content_layout::starts_with(event.path.relative, content_layout::kCompiledPrefix);
        // A library, theme, frame or package.yaml changed: rare, so the whole root is re-verified.
        if (!own_pack && std::binary_search(r.dependencies.begin(), r.dependencies.end(), effect.key)) { clear_locked(r); return effect; }
        const auto at = std::lower_bound(r.checked.begin(), r.checked.end(), effect.key);
        if (at != r.checked.end() && *at == effect.key) r.checked.erase(at);
        return effect;
    }
    void clear(ContentRoot root) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& pending : pending_)
            if (pending.root == root) pending.cleared = true;
        clear_locked(roots_[index(root)]);
    }
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        size_t total = 0;
        for (const auto& r : roots_) total += r.checked.size();
        return total;
    }
    /** Reserved checked-key slots of one root (never above kMaxChecked). */
    size_t capacity(ContentRoot root) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return roots_[index(root)].checked.capacity();
    }
    /** Opens a ticket for one check of `root`; pass it to mark(). Closed by its destructor. */
    CheckTicket open_ticket(ContentRoot root) {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto id = ++next_ticket_;
        pending_.push_back(Pending{id, root, false, {}});
        return CheckTicket(this, id);
    }
    size_t open_tickets() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return pending_.size();
    }

private:
    struct RootKeys {
        std::vector<uint64_t> checked, dependencies;  // both sorted
        uint64_t generation = 0, revision = 0;
        std::string format;
    };
    static size_t index(ContentRoot root) { return size_t(root) % 3; }
    static bool is_screens_ancestor_or_inside(const std::string& relative) {
        static constexpr std::string_view screens = "data/screens";
        if (content_layout::starts_with(relative, screens) &&
            (relative.size() == screens.size() || relative[screens.size()] == '/'))
            return true;
        // "", "data" (an ancestor of data/screens)
        return relative.empty() || (content_layout::starts_with(screens, relative) && screens[relative.size()] == '/');
    }
    static void insert_sorted(std::vector<uint64_t>& keys, uint64_t value) {
        const auto at = std::lower_bound(keys.begin(), keys.end(), value);
        if (at != keys.end() && *at == value) return;
        // Grow by hand so the reservation never exceeds kMaxChecked (vector doubling could overshoot).
        const auto offset = at - keys.begin();  // reserve can invalidate at
        if (keys.size() == keys.capacity()) keys.reserve(std::min(kMaxChecked, std::max<size_t>(16, keys.capacity() * 2)));
        keys.insert(keys.begin() + offset, value);
    }
    static void clear_locked(RootKeys& r) {
        ++r.revision;
        r.format.clear();
        r.checked.clear();
        r.dependencies.clear();
    }
    static void sync_locked(RootKeys& r, uint64_t generation) {
        if (r.generation == generation) return;
        clear_locked(r);
        r.generation = generation;
    }

    // Invalidations seen by an open ticket: at most kTicketKeys keys, then the ticket counts as cleared.
    static constexpr size_t kTicketKeys = 32;
    struct Pending {
        uint64_t id = 0;
        ContentRoot root = ContentRoot::sd;
        bool cleared = false;
        std::vector<uint64_t> keys;
    };
    void record_for_tickets_locked(const ChangeEvent& event, const Effect& effect) {
        if (effect.kind == Effect::Kind::none) return;
        // The compiler's own pack writes (and the loader's restamps) do not spoil its check.
        if (event.origin == ChangeOrigin::compiler && content_layout::starts_with(event.path.relative, content_layout::kCompiledPrefix) &&
            event.kind != ChangeKind::volume_reset)
            return;
        for (auto& pending : pending_) {
            if (pending.root != event.path.root) continue;
            if (effect.kind == Effect::Kind::clear_root || pending.keys.size() >= kTicketKeys) pending.cleared = true;
            else pending.keys.push_back(effect.key);
        }
    }
    bool ticket_spoiled_locked(const CheckTicket& ticket, ContentRoot root, uint64_t source_key,
                               const std::vector<uint64_t>& dependency_keys) const {
        for (const auto& pending : pending_) {
            if (pending.id != ticket.id_) continue;
            if (pending.root != root || pending.cleared) return true;
            for (const auto key : pending.keys)
                if (key == source_key || std::find(dependency_keys.begin(), dependency_keys.end(), key) != dependency_keys.end())
                    return true;
            return false;
        }
        return true;  // unknown or already closed ticket
    }
    void close_ticket(uint64_t id) {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_.erase(std::remove_if(pending_.begin(), pending_.end(), [&](const Pending& p) { return p.id == id; }), pending_.end());
    }

    mutable std::mutex mutex_;
    std::array<RootKeys, 3> roots_;
    std::vector<Pending> pending_;
    uint64_t next_ticket_ = 0;
};

inline CheckTicket::~CheckTicket() {
    if (owner_) owner_->close_ticket(id_);
}
inline CheckTicket& CheckTicket::operator=(CheckTicket&& other) noexcept {
    if (this != &other) {
        if (owner_) owner_->close_ticket(id_);
        owner_ = other.owner_;
        id_ = other.id_;
        other.owner_ = nullptr;
    }
    return *this;
}
}  // namespace smoothie_control::platform
