#pragma once
// PackLoader: opens one screen or theme source as its compiled pack (plan
// docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.6, Task 4.3). The decision ladder:
//   1. builtin root -> the embedded pack, never a stat or a mark.
//   2. read compiled/<target>/<P>.scpk (missing or unreadable header -> 6).
//   3. CheckedSet::contains -> decode (zero source reads, zero stats).
//   4. stat source + every dependency; compiled/FORMAT matches, header target/registry match, !pc_stamps and every
//      stamp equal -> mark, decode (no source read).
//   5. else read and hash the source and the dependencies whose stamps differ (all of them for pc_stamps); all hashes
//      equal the header -> restamp_pack with the device stamps, write_atomic_if (origin compiler), mark, decode.
//   6. else submit a foreground compile and deliver the built-in "compiling" placeholder now; deliver the compiled
//      screen, or the built-in compile-error screen with the diagnostics, when the job finishes.
// A missing source is "not found" even when a pack exists (the source is the truth; the orphan is swept later).
//
// load() runs on the storage worker and never waits for a compile: `deliver` is called once (steps 1-5, not found) or
// twice (placeholder, then the final result from the compile worker's thread).
// A result-only miss omits the placeholder. A warm-theme miss signals the
// synchronous YAML fallback once and compiles in the background without delivery.
#include "sc_platform/compile_service.hpp"
#include "sc_platform/pack_read_ahead.hpp"

namespace smoothie_control::platform {
struct LoadedContent {
    enum class Kind : uint8_t { pack, compiling_placeholder, compile_error, not_found };
    Kind kind = Kind::not_found;
    std::shared_ptr<const ScreenDefinition> screen;  // the screen, or the built-in placeholder/error screen
    std::optional<ThemeDefinition> theme;            // a theme source
    std::vector<CompileDiagnostic> diagnostics;      // compile_error, not_found
    PackHeader header;                               // of the delivered pack (source_path = the requested source)
};

class PackLoader {
public:
    /** Embedded pack bytes by path below src/ ("demo/home.yaml", "system/compiling.yaml"); nullopt when absent. */
    using BuiltinPacks = std::function<std::optional<Bytes>(std::string_view below_src)>;
    using Deliver = std::function<void(LoadedContent)>;
    static constexpr char kCompilingScreen[] = "system/compiling.yaml";
    static constexpr char kCompileErrorScreen[] = "system/compile-error.yaml";
    struct Counters {
        uint32_t bit_hits = 0, stamp_hits = 0, hash_restamps = 0, compiles = 0, not_found = 0, builtin = 0, restamp_write_failures = 0;
        // Of the last load that opened a pack from storage: microseconds reading the pack file, then decoding it.
        uint32_t last_read_us = 0, last_decode_us = 0;
    };

    /** `registry_sha256` is the digest packs must record (generated_registry_sha256_bytes() in the firmware). */
    PackLoader(ContentStore& store, CheckedSet& checked, CompileService& compiler, Viewport target, Limits limits,
               std::array<uint8_t, 32> registry_sha256, BuiltinPacks builtin);
    PackLoader(const PackLoader&) = delete;
    PackLoader& operator=(const PackLoader&) = delete;

    /** `source` is a root-relative path under data/screens/src/ (any root). */
    enum class OnMiss {
        placeholder_then_result,  // show the built-in screen until the foreground compile finishes
        result_only,              // arguments or reload: keep the current screen visible
        warm_theme                // use YAML now and compile for a later open
    };
    void load(const ContentPath& source, Deliver deliver, OnMiss on_miss = OnMiss::placeholder_then_result);
    Counters counters() const;
    const std::string& target() const { return target_; }
    /** Step 2 takes the pack bytes from `read_ahead` when it holds them (set before the first load; may be null). */
    void set_read_ahead(PackReadAhead* read_ahead) { read_ahead_ = read_ahead; }

private:
    ContentStore& store_;
    CheckedSet& checked_;
    CompileService& compiler_;
    Viewport viewport_;
    std::string target_;
    Limits limits_;
    std::array<uint8_t, 32> registry_sha256_;
    std::string format_line_;
    BuiltinPacks builtin_;
    PackReadAhead* read_ahead_ = nullptr;
    mutable std::mutex mutex_;
    Counters counters_;
    // Decodes a pack into `out` (screen or theme); false when the body does not decode.
    bool decode(const Bytes& pack, PackHeader header, LoadedContent& out) const;
    LoadedContent builtin_screen(const char* below_src, LoadedContent::Kind kind, const std::string& requested) const;
    void compile(const ContentPath& source, const std::string& below_src, Deliver deliver, OnMiss on_miss);
    void count(uint32_t Counters::*field);
    void timed(uint32_t read_us, uint32_t decode_us);
};
}  // namespace smoothie_control::platform
