// PackLoader (plan Task 4.3): see pack_loader.hpp.
#include "sc_platform/pack_loader.hpp"
#include <mbedtls/sha256.h>
#include <chrono>

namespace smoothie_control::platform {
namespace {
constexpr size_t kMaxPackBytes = 1u << 20;
constexpr size_t kMaxFormatBytes = 256;
std::array<uint8_t, 32> sha256_of(const Bytes& bytes) {
    std::array<uint8_t, 32> out{};
    mbedtls_sha256(bytes.data(), bytes.size(), out.data(), 0);
    return out;
}
uint32_t micros_since(std::chrono::steady_clock::time_point start) {
    return uint32_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
}
bool same_stamp(const FileStamp& file, const PackStamp& pack) {
    return file.size == pack.size && file.mtime == pack.mtime;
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

bool PackLoader::format_matches(ContentRoot root, uint64_t generation) {
    const size_t index = size_t(root) % 3;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (format_ok_generation_[index] == generation) return true;
    }
    Bytes bytes;
    if (!store_.read(ContentPath{root, std::string(content_layout::kCompiledPrefix) + "FORMAT"}, kMaxFormatBytes, bytes).ok())
        return false;
    std::string line(bytes.begin(), bytes.end());
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == ' ')) line.pop_back();
    if (line != format_line_) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    format_ok_generation_[index] = generation;
    return true;
}

bool PackLoader::decode(const Bytes& pack, const PackHeader& header, LoadedContent& out) const {
    out.header = header;
    if (header.kind == PackKind::theme) {
        auto theme = decode_theme_pack(pack.data(), pack.size(), limits_);
        if (!theme.ok) return false;
        out.theme = std::move(theme.value);
        return true;
    }
    if (header.kind != PackKind::screen) return false;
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
            if (header.ok) decode(*bytes, header.value, out);
        }
    }
    out.header.source_path = requested;
    return out;
}

void PackLoader::compile(const ContentPath& source, const std::string& below_src, Deliver deliver) {
    count(&Counters::compiles);
    deliver(builtin_screen(kCompilingScreen, LoadedContent::Kind::compiling_placeholder, below_src));
    compiler_.submit(CompileJob{source.root, below_src, viewport_, CompileJob::Priority::foreground},
                     [this, below_src, deliver](const CompileResult& result) {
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

void PackLoader::load(const ContentPath& source, Deliver deliver) {
    LoadedContent missing;
    missing.kind = LoadedContent::Kind::not_found;
    const auto below_src = content_layout::source_relative(source.relative);
    if (!below_src || !content_layout::is_yaml_name(*below_src)) {
        missing.diagnostics.push_back(diagnostic(source.relative, "source_path", "Not a screen source under data/screens/src/"));
        count(&Counters::not_found);
        deliver(std::move(missing));
        return;
    }
    const std::string below = *below_src;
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
        if (!header.ok || !decode(*bytes, header.value, out)) {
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
                           store_.read(pack_path, kMaxPackBytes, pack).ok();
    const uint32_t read_us = micros_since(read_started);
    if (pack_read) {
        auto parsed = read_pack_header(pack.data(), pack.size(), limits_);  // also rejects another compiler ABI
        if (parsed.ok && parsed.value.target == target_ && parsed.value.registry_sha256 == registry_sha256_)
            header = std::move(parsed.value);
    }

    // 3. Verified since the last volume reset: no stat, no source read.
    if (header && checked_.contains(root, generation, key)) {
        LoadedContent out;
        out.kind = LoadedContent::Kind::pack;
        const auto decode_started = std::chrono::steady_clock::now();
        if (decode(pack, *header, out)) {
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
    if (!header || !format_matches(root, generation)) {
        compile(source, below, std::move(deliver));
        return;
    }

    // 4. Stamps of the source and every dependency.
    std::vector<FileStamp> dependency_stamps(header->dependencies.size());
    bool stamps_equal = !header->pc_stamps && same_stamp(source_stamp, header->source);
    for (size_t i = 0; i < header->dependencies.size(); ++i) {
        if (!store_.stat(source_path(root, header->dependencies[i].path), dependency_stamps[i]).ok()) {
            compile(source, below, std::move(deliver));  // a dependency vanished: the compile reports it
            return;
        }
        stamps_equal = stamps_equal && same_stamp(dependency_stamps[i], header->dependencies[i].stamp);
    }
    std::vector<uint64_t> dependency_keys;
    for (const auto& dependency : header->dependencies) dependency_keys.push_back(CheckedSet::key(root, dependency.path));
    if (stamps_equal) {
        LoadedContent out;
        out.kind = LoadedContent::Kind::pack;
        const auto decode_started = std::chrono::steady_clock::now();
        if (decode(pack, *header, out)) {
            timed(read_us, micros_since(decode_started));
            checked_.mark(root, generation, key, dependency_keys, &ticket);
            count(&Counters::stamp_hits);
            deliver(std::move(out));
            return;
        }
        compile(source, below, std::move(deliver));
        return;
    }

    // 5. Hash what may have changed; equal content only needs the device's stamps in the header.
    Bytes source_bytes;
    if (!store_.read(source, limits_.max_document_bytes, source_bytes).ok() || sha256_of(source_bytes) != header->source.sha256) {
        compile(source, below, std::move(deliver));
        return;
    }
    std::vector<Bytes> dependency_bytes(header->dependencies.size());
    std::vector<ContentWriteExpectation> expected{ContentWriteExpectation{source, &source_bytes}};
    std::vector<PackDependency> restamped_dependencies;
    for (size_t i = 0; i < header->dependencies.size(); ++i) {
        const auto& dependency = header->dependencies[i];
        if (header->pc_stamps || !same_stamp(dependency_stamps[i], dependency.stamp)) {
            const auto path = source_path(root, dependency.path);
            if (!store_.read(path, limits_.max_document_bytes, dependency_bytes[i]).ok() ||
                sha256_of(dependency_bytes[i]) != dependency.stamp.sha256) {
                compile(source, below, std::move(deliver));
                return;
            }
            expected.push_back(ContentWriteExpectation{path, &dependency_bytes[i]});
        }
        restamped_dependencies.push_back(PackDependency{
            dependency.path, PackStamp{dependency_stamps[i].size, dependency_stamps[i].mtime, dependency.stamp.sha256}});
    }
    const Bytes restamped = restamp_pack(
        pack, PackStamp{source_stamp.size, source_stamp.mtime, header->source.sha256}, restamped_dependencies);
    LoadedContent out;
    out.kind = LoadedContent::Kind::pack;
    if (restamped.empty()) {
        compile(source, below, std::move(deliver));
        return;
    }
    auto restamped_header = read_pack_header(restamped.data(), restamped.size(), limits_);
    if (!restamped_header.ok || !decode(restamped, restamped_header.value, out)) {
        compile(source, below, std::move(deliver));
        return;
    }
    // Published only if the files still hold the bytes just hashed; a failed write still opens the screen.
    if (store_.write_atomic_if(pack_path, restamped, ChangeOrigin::compiler, expected).ok())
        checked_.mark(root, generation, key, dependency_keys, &ticket);
    else
        count(&Counters::restamp_write_failures);
    count(&Counters::hash_restamps);
    deliver(std::move(out));
}
}  // namespace smoothie_control::platform
