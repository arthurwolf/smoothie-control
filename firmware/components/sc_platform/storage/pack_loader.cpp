// PackLoader (plan Task 4.3): see pack_loader.hpp.
#include "sc_platform/pack_loader.hpp"
#include "sc_platform/pack_freshness.hpp"
#include <mbedtls/sha256.h>
#include <chrono>

namespace smoothie_control::platform {
namespace {
// A pack may depend on many large files. Verify one bounded block at a time
// and retain only the digest for the conditional write.
bool verify_input(ContentStore& store, const ContentPath& path, const FileStamp& stamp,
                  const PackStamp& packed, size_t limit) {
    if (stamp.size > limit || stamp.size != packed.size) return false;
    mbedtls_sha256_context context{};
    mbedtls_sha256_init(&context);
    ScopeExit cleanup([&] { mbedtls_sha256_free(&context); });
    if (mbedtls_sha256_starts(&context, 0) != 0) return false;
    bool valid = true;
    uint64_t received = 0;
    const auto read = store.read_blocks(path, stamp, [&](const uint8_t* bytes, size_t length) {
        if (!valid) return;
        valid = length <= stamp.size - received && mbedtls_sha256_update(&context, bytes, length) == 0;
        if (valid) received += length;
    });
    std::array<uint8_t, 32> digest{};
    return read.ok() && valid && received == stamp.size && mbedtls_sha256_finish(&context, digest.data()) == 0 &&
           digest == packed.sha256;
}
uint32_t micros_since(std::chrono::steady_clock::time_point start) {
    return uint32_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
}
CompileDiagnostic diagnostic(const std::string& path, std::string code, std::string message) {
    return CompileDiagnostic{path, 0, 0, std::move(code), std::move(message)};
}
ContentPath source_path(ContentRoot root, const std::string& below_src) {
    return ContentPath{root, std::string(content_layout::kSourcePrefix) + below_src};
}
}  // namespace

PackLoader::PackLoader(ContentStore& store, CheckedSet& checked, CompileService& compiler, Viewport target, Limits limits,
                       std::array<uint8_t, 32> registry_sha256, BuiltinPacks builtin)
    : store_(store), checked_(checked), compiler_(compiler), viewport_(target), target_(target_key(target)),
      limits_(std::move(limits)), registry_sha256_(registry_sha256), format_line_(compiled_format_line(registry_sha256)),
      builtin_(std::move(builtin)) {}

PackLoader::Counters PackLoader::counters() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return counters_;
}
void PackLoader::count(uint32_t Counters::*field) {
    std::lock_guard<std::mutex> lock(mutex_);
    ++(counters_.*field);
}
void PackLoader::timed(uint32_t read_us, uint32_t decode_us) {
    std::lock_guard<std::mutex> lock(mutex_);
    counters_.last_read_us = read_us;
    counters_.last_decode_us = decode_us;
}

bool PackLoader::decode(const Bytes& pack, PackHeader header, LoadedContent& out) const {
    out.header = std::move(header);
    if (out.header.kind == PackKind::theme) {
        auto theme = decode_theme_pack(pack.data(), pack.size(), limits_);
        if (!theme.ok) return false;
        out.theme = std::move(theme.value);
        return true;
    }
    if (out.header.kind != PackKind::screen) return false;
    auto screen = decode_screen_pack(pack.data(), pack.size(), limits_);
    if (!screen.ok) return false;
    out.screen = std::move(screen.value);
    return true;
}

LoadedContent PackLoader::builtin_screen(const char* below_src, LoadedContent::Kind kind, const std::string& requested) const {
    LoadedContent out;
    out.kind = kind;
    if (builtin_) {
        if (auto bytes = builtin_(below_src)) {
            auto header = read_pack_header(bytes->data(), bytes->size(), limits_);
            if (header.ok) decode(*bytes, std::move(header.value), out);
        }
    }
    out.header.source_path = requested;
    return out;
}

void PackLoader::compile(const ContentPath& source, const std::string& below_src, Deliver deliver, OnMiss on_miss) {
    count(&Counters::compiles);
    if (on_miss == OnMiss::warm_theme) {
        // The theme reader falls back to YAML synchronously. Neither the
        // loading screen nor the eventual compiled theme would be displayed.
        LoadedContent pending;
        pending.kind = LoadedContent::Kind::compiling_placeholder;
        deliver(std::move(pending));
        compiler_.submit(CompileJob{source.root, below_src, viewport_, CompileJob::Priority::background}, {});
        return;
    }
    if (on_miss == OnMiss::placeholder_then_result)
        deliver(builtin_screen(kCompilingScreen, LoadedContent::Kind::compiling_placeholder, below_src));
    compiler_.submit(CompileJob{source.root, below_src, viewport_, CompileJob::Priority::foreground},
                     [this, below_src, deliver = std::move(deliver)](const CompileResult& result) {
                         if (result.ok) {
                             LoadedContent out;
                             out.kind = LoadedContent::Kind::pack;
                             if (decode(result.pack, result.header, out)) {
                                 deliver(std::move(out));
                                 return;
                             }
                         }
                         auto error = builtin_screen(kCompileErrorScreen, LoadedContent::Kind::compile_error, below_src);
                         error.diagnostics = result.diagnostics;
                         if (result.ok)
                             error.diagnostics.push_back(diagnostic(below_src, "pack_invalid", "Compiled pack does not decode"));
                         deliver(std::move(error));
                     });
}

void PackLoader::load(const ContentPath& source, Deliver deliver, OnMiss on_miss) {
    LoadedContent missing;
    missing.kind = LoadedContent::Kind::not_found;
    const auto below_src = content_layout::source_relative(source.relative);
    if (!below_src || !content_layout::is_yaml_name(*below_src)) {
        missing.diagnostics.push_back(diagnostic(source.relative, "source_path", "Not a screen source under data/screens/src/"));
        count(&Counters::not_found);
        deliver(std::move(missing));
        return;
    }
    const auto& below = *below_src;
    missing.header.source_path = below;

    // 1. Built-in content is compiled at firmware build time.
    if (source.root == ContentRoot::builtin) {
        count(&Counters::builtin);
        const auto bytes = builtin_ ? builtin_(below) : std::nullopt;
        if (!bytes) {
            count(&Counters::not_found);
            deliver(std::move(missing));
            return;
        }
        LoadedContent out;
        out.kind = LoadedContent::Kind::pack;
        auto header = read_pack_header(bytes->data(), bytes->size(), limits_);
        if (!header.ok || !decode(*bytes, std::move(header.value), out)) {
            out = builtin_screen(kCompileErrorScreen, LoadedContent::Kind::compile_error, below);
            out.diagnostics.push_back(diagnostic(below, header.ok ? "pack_invalid" : header.error.code, "Built-in pack does not decode"));
        }
        deliver(std::move(out));
        return;
    }

    // 2. The pack for this target.
    const ContentRoot root = source.root;
    const uint64_t generation = store_.generation(root);
    const uint64_t key = CheckedSet::key(root, below);
    const ContentPath pack_path{root, content_layout::pack_relative(target_, below)};
    Bytes pack;
    std::optional<PackHeader> header;
    const auto read_started = std::chrono::steady_clock::now();
    const bool pack_read = (read_ahead_ && read_ahead_->take(pack_path, generation, pack)) ||
                           store_.read(pack_path, pack_freshness::kMaxPackBytes, pack).ok();
    const uint32_t read_us = micros_since(read_started);
    if (pack_read) {
        auto parsed = read_pack_header(pack.data(), pack.size(), limits_);  // also rejects another compiler ABI
        if (parsed.ok && pack_freshness::matches_request(parsed.value, below, target_, registry_sha256_))
            header = std::move(parsed.value);
    }

    // 3. Verified since the last volume reset: no stat, no source read.
    if (header && checked_.contains(root, generation, key)) {
        LoadedContent out;
        out.kind = LoadedContent::Kind::pack;
        const auto decode_started = std::chrono::steady_clock::now();
        if (decode(pack, std::move(*header), out)) {
            timed(read_us, micros_since(decode_started));
            count(&Counters::bit_hits);
            deliver(std::move(out));
            return;
        }
        header.reset();  // undecodable: compile below
    }

    // From here every check may end in a mark: changes made meanwhile must refuse it.
    auto ticket = checked_.open_ticket(root);
    FileStamp source_stamp;
    if (const auto status = store_.stat(source, source_stamp); !status.ok()) {
        if (status.code == "content_not_found") {
            count(&Counters::not_found);
            deliver(std::move(missing));
            return;
        }
        auto error = builtin_screen(kCompileErrorScreen, LoadedContent::Kind::compile_error, below);
        error.diagnostics.push_back(diagnostic(below, status.code, status.message));
        deliver(std::move(error));
        return;
    }
    if (!header || !pack_freshness::format_matches(store_, checked_, root, generation, format_line_)) {
        compile(source, below, std::move(deliver), on_miss);
        return;
    }

    // 4. Stamps of the source and every dependency.
    std::vector<FileStamp> dependency_stamps(header->dependencies.size());
    bool stamps_equal = !header->pc_stamps && pack_freshness::same_stamp(source_stamp, header->source);
    for (size_t i = 0; i < header->dependencies.size(); ++i) {
        if (!store_.stat(source_path(root, header->dependencies[i].path), dependency_stamps[i]).ok()) {
            compile(source, below, std::move(deliver), on_miss);  // a dependency vanished: the compile reports it
            return;
        }
        stamps_equal = stamps_equal && pack_freshness::same_stamp(dependency_stamps[i], header->dependencies[i].stamp);
    }
    const auto dependency_keys = pack_freshness::dependency_keys(root, *header);
    if (stamps_equal) {
        LoadedContent out;
        out.kind = LoadedContent::Kind::pack;
        const auto decode_started = std::chrono::steady_clock::now();
        if (decode(pack, std::move(*header), out)) {
            timed(read_us, micros_since(decode_started));
            checked_.mark(root, generation, key, dependency_keys, &ticket);
            count(&Counters::stamp_hits);
            deliver(std::move(out));
            return;
        }
        compile(source, below, std::move(deliver), on_miss);
        return;
    }

    // 5. Hash what may have changed; equal content only needs the device's stamps in the header.
    if (!verify_input(store_, source, source_stamp, header->source, limits_.max_document_bytes)) {
        compile(source, below, std::move(deliver), on_miss);
        return;
    }
    std::vector<ContentWriteExpectation> expected;
    expected.reserve(1 + header->dependencies.size());
    expected.push_back({source, nullptr, 0, ContentDigest{generation, source_stamp.size, header->source.sha256}});
    for (size_t i = 0; i < header->dependencies.size(); ++i) {
        const auto& dependency = header->dependencies[i];
        if (!header->pc_stamps && pack_freshness::same_stamp(dependency_stamps[i], dependency.stamp)) continue;
        auto path = source_path(root, dependency.path);
        if (!verify_input(store_, path, dependency_stamps[i], dependency.stamp, limits_.max_document_bytes)) {
            compile(source, below, std::move(deliver), on_miss);
            return;
        }
        expected.push_back({std::move(path), nullptr, 0, ContentDigest{generation, dependency_stamps[i].size, dependency.stamp.sha256}});
    }
    // Release the original bytes before decoding the replacement.
    pack = pack_freshness::restamp_verified(pack, *header, source_stamp, dependency_stamps);
    header.reset();
    LoadedContent out;
    out.kind = LoadedContent::Kind::pack;
    if (pack.empty()) {
        compile(source, below, std::move(deliver), on_miss);
        return;
    }
    auto restamped_header = read_pack_header(pack.data(), pack.size(), limits_);
    if (!restamped_header.ok || !decode(pack, std::move(restamped_header.value), out)) {
        compile(source, below, std::move(deliver), on_miss);
        return;
    }
    // A read-only card can still serve a verified screen. A concurrent edit
    // invalidates that decision, even if the new file has the same length.
    const auto published = store_.write_atomic_if(pack_path, pack, ChangeOrigin::compiler, expected);
    if (published.ok()) {
        checked_.mark(root, generation, key, dependency_keys, &ticket);
    } else {
        count(&Counters::restamp_write_failures);
        if (published.code == "edit_conflict" || published.code == "content_volume_changed" ||
            store_.generation(root) != generation) {
            compile(source, below, std::move(deliver), on_miss);
            return;
        }
    }
    count(&Counters::hash_restamps);
    deliver(std::move(out));
}
}  // namespace smoothie_control::platform
