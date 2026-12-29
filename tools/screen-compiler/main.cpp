// sc-compile: compiles the screen YAML of an SD content tree into SCPK v1 packs (plan Task 3.4, sections 3.1 and 3.9).
//
//   sc-compile --src <dir containing src/> --out <dir containing compiled/> (--target <key>)... [--all-board-targets]
//              [--only <path relative to src/>] [--jsonl]
//
// Every `*.yaml`/`*.yml` under <src>/src/ (names starting with '.' skipped; package.yaml, interface.yaml and config.yaml
// are metadata and stay YAML) is compiled for every target into <out>/compiled/<target>/<path>.scpk, written through a
// temporary file and a rename. A source that fails loses its old pack for that target, so a stale pack never survives a
// broken edit. compiled/FORMAT is written last. Stamps are the host's stat() values, flagged as PC stamps.
// Exit status: 0 all compiled, 2 at least one diagnostic, 3 internal error (arguments, I/O). With --jsonl every line is
// one JSON object: {"type":"result",...}, {"type":"error",...}, then {"type":"summary","compiled":n,"failed":m}.
#include "cli_support.hpp"
#include "cli_files.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <set>
#include <vector>

// native/compiler-wasm/host_run.cpp defines SC_COMPILE_FUNCTION to run this same CLI through the Wasm module.
#ifndef SC_COMPILE_FUNCTION
#define SC_COMPILE_FUNCTION compile_source
#endif

namespace fs = std::filesystem;
namespace files = smoothie_control::compiler_cli::files;
using namespace smoothie_control;
using smoothie_control::compiler_cli::board_targets;
using smoothie_control::compiler_cli::json_string;
using smoothie_control::compiler_cli::parse_target;

namespace {
struct Options { fs::path src, out; std::vector<std::string> targets; std::optional<std::string> only; bool jsonl = false; };

class Run {
public:
    explicit Run(Options options) : o_(std::move(options)) {}

    int main() {
        std::vector<std::pair<std::string, Viewport>> targets;
        for (const auto& key : o_.targets) {
            const auto v = parse_target(key);
            if (!v) return internal("argument", "Invalid target key '" + key + "' (adaptive, round-<d> or rect-<w>x<h>)");
            if (std::none_of(targets.begin(), targets.end(), [&](const auto& t) { return t.first == key; })) targets.emplace_back(key, *v);
        }
        if (targets.empty()) return internal("argument", "No target: give --target <key> or --all-board-targets");
        const fs::path src_root = o_.src / "src";
        std::error_code ec;
        if (!fs::is_directory(src_root, ec)) return internal("argument", "Missing source folder " + src_root.string());
        std::vector<std::string> sources;
        if (o_.only) {
            if (!files::relative_member(*o_.only) || !fs::is_regular_file(fs::symlink_status(src_root / *o_.only, ec)))
                return internal("argument", "--only names no file under " + src_root.string() + ": " + *o_.only);
            sources.push_back(*o_.only);
        } else if (!files::list_sources(src_root, sources)) return internal("io", "Cannot list " + src_root.string());
        std::set<std::string> destinations;
        for (const auto& source : sources) {
            const auto destination = fs::path(source).replace_extension(".scpk").generic_string();
            if (!destinations.insert(destination).second)
                return internal("argument", "Multiple sources target " + destination);
        }
        const auto registry_sha = generated_registry_sha256_bytes();
        CompileInput input;
        input.read = [&](std::string_view path) { return files::read_source(src_root, path); };
        input.registry = &generated_component_registry();
        input.registry_sha256 = registry_sha;
        input.pc_stamps = true;
        for (const auto& [key, viewport] : targets) {
            input.target = viewport;
            input.retain_adaptive_variants = key == kAdaptivePackTarget;
            const auto compiled = fs::path("compiled") / key;
            for (const auto& source : sources) {
                input.source_path = source;
                const auto result = SC_COMPILE_FUNCTION(input);
                const auto relative = compiled / fs::path(source).replace_extension(".scpk");
                const auto pack = o_.out / relative;
                if (!result.ok) {
                    ++failed_;
                    for (const auto& d : result.diagnostics) error(source, key, d);
                    if (fs::is_regular_file(fs::symlink_status(pack, ec))) fs::remove(pack, ec);
                    if (ec && ec != std::errc::no_such_file_or_directory)
                        return internal("io", "Cannot retire stale pack " + pack.string());
                    continue;
                }
                if (!files::write_atomic(pack, result.pack)) return internal("io", "Cannot write " + pack.string());
                ++compiled_;
                if (o_.jsonl) std::cout << "{\"type\":\"result\",\"source\":" << json_string(source) << ",\"target\":" << json_string(key)
                                        << ",\"pack\":" << json_string(relative.generic_string()) << ",\"bytes\":" << result.pack.size() << "}\n";
                else std::cout << "ok " << source << " " << key << " " << result.pack.size() << " bytes\n";
            }
        }
        if (!files::write_atomic(o_.out / "compiled" / "FORMAT", compiled_format_line(registry_sha) + "\n")) return internal("io", "Cannot write compiled/FORMAT");
        summary();
        return failed_ ? 2 : 0;
    }

private:
    void error(const std::string& source, const std::string& target, const CompileDiagnostic& d) {
        if (o_.jsonl) std::cout << "{\"type\":\"error\",\"source\":" << json_string(source) << ",\"target\":" << json_string(target)
                                << ",\"path\":" << json_string(d.path) << ",\"line\":" << d.line << ",\"column\":" << d.column
                                << ",\"code\":" << json_string(d.code) << ",\"message\":" << json_string(d.message) << "}\n";
        else std::cerr << d.path << ":" << d.line << ":" << d.column << ": " << d.code << ": " << d.message << " (" << source << ", " << target << ")\n";
    }
    void summary() {
        if (o_.jsonl) std::cout << "{\"type\":\"summary\",\"compiled\":" << compiled_ << ",\"failed\":" << failed_ << "}\n";
        else std::cout << compiled_ << " compiled, " << failed_ << " failed\n";
    }
    int internal(const std::string& code, const std::string& message) {
        if (o_.jsonl) std::cout << "{\"type\":\"error\",\"code\":" << json_string(code) << ",\"message\":" << json_string(message) << ",\"internal\":true}\n";
        else std::cerr << "sc-compile: " << code << ": " << message << "\n";
        summary();
        return 3;
    }

    Options o_;
    std::size_t compiled_ = 0, failed_ = 0;
};
}

int main(int argc, char** argv) {
    Options options;
    std::string bad;
    for (int k = 1; k < argc; ++k) {
        const std::string arg = argv[k];
        auto value = [&]() -> std::optional<std::string> { if (k + 1 < argc) return std::string(argv[++k]); bad = arg + " needs a value"; return std::nullopt; };
        if (arg == "--src") { if (auto v = value()) options.src = *v; }
        else if (arg == "--out") { if (auto v = value()) options.out = *v; }
        else if (arg == "--target") { if (auto v = value()) options.targets.push_back(*v); }
        else if (arg == "--only") { if (auto v = value()) options.only = *v; }
        else if (arg == "--all-board-targets") { for (auto& t : board_targets()) options.targets.push_back(t); }
        else if (arg == "--jsonl") options.jsonl = true;
        else if (arg == "--help" || arg == "-h") {
            std::cout << "sc-compile --src <dir containing src/> --out <dir containing compiled/> (--target <key>)... [--all-board-targets] [--only <path>] [--jsonl]\n";
            return 0;
        } else bad = "Unknown argument " + arg;
        if (!bad.empty()) break;
    }
    if (bad.empty() && (options.src.empty() || options.out.empty())) bad = "--src and --out are required";
    if (!bad.empty()) {
        if (options.jsonl) std::cout << "{\"type\":\"error\",\"code\":\"argument\",\"message\":" << json_string(bad) << ",\"internal\":true}\n";
        else std::cerr << "sc-compile: " << bad << "\n";
        return 3;
    }
    try {
        return Run(std::move(options)).main();
    } catch (const std::exception& error) {
        std::cerr << "sc-compile: internal error: " << error.what() << "\n";
        return 3;
    }
}
