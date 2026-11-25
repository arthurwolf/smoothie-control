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
#include <smoothie_control/screen_compiler.hpp>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <vector>

#ifndef SC_BOARD_TARGETS
#error "SC_BOARD_TARGETS (comma-separated target keys from tools/screen-compiler/targets.txt) must be defined by the build"
#endif

namespace fs = std::filesystem;
using namespace smoothie_control;

namespace {
std::string json_string(const std::string& text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') { out += '\\'; out += char(c); }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20) { char buffer[8]; std::snprintf(buffer, sizeof buffer, "\\u%04x", c); out += buffer; }
        else out += char(c);
    }
    return out + "\"";
}

struct Options { fs::path src, out; std::vector<std::string> targets; std::optional<std::string> only; bool jsonl = false; };

std::optional<Viewport> parse_target(const std::string& key) {
    auto number = [](const std::string& text) -> std::optional<double> {
        if (text.empty() || text.size() > 5 || !std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; })) return std::nullopt;
        return double(std::stoi(text));
    };
    Viewport v;
    if (key.rfind("round-", 0) == 0) {
        const auto d = number(key.substr(6));
        if (!d) return std::nullopt;
        v.shape = Viewport::Shape::round; v.width = v.height = *d;
    } else if (key.rfind("rect-", 0) == 0) {
        const auto x = key.find('x', 5);
        if (x == std::string::npos) return std::nullopt;
        const auto w = number(key.substr(5, x - 5)), h = number(key.substr(x + 1));
        if (!w || !h) return std::nullopt;
        v.shape = Viewport::Shape::rect; v.width = *w; v.height = *h;
    } else return std::nullopt;
    if (target_key(v) != key) return std::nullopt;
    return v;
}

class Run {
public:
    explicit Run(Options options) : o_(std::move(options)) {}

    int main() {
        std::vector<std::pair<std::string, Viewport>> targets;
        for (const auto& key : o_.targets) {
            const auto v = key == kAdaptivePackTarget ? std::optional<Viewport>{Viewport{}} : parse_target(key);
            if (!v) return internal("argument", "Invalid target key '" + key + "' (adaptive, round-<d> or rect-<w>x<h>)");
            if (std::none_of(targets.begin(), targets.end(), [&](const auto& t) { return t.first == key; })) targets.emplace_back(key, *v);
        }
        if (targets.empty()) return internal("argument", "No target: give --target <key> or --all-board-targets");
        const fs::path src_root = o_.src / "src";
        std::error_code ec;
        if (!fs::is_directory(src_root, ec)) return internal("argument", "Missing source folder " + src_root.string());
        std::vector<std::string> sources;
        if (o_.only) {
            if (!fs::is_regular_file(src_root / *o_.only, ec)) return internal("argument", "--only names no file under " + src_root.string() + ": " + *o_.only);
            sources.push_back(*o_.only);
        } else if (!list_sources(src_root, sources)) return internal("io", "Cannot list " + src_root.string());
        const SourceReader reader = [&](std::string_view path) -> std::optional<SourceFile> { return read_source(src_root, std::string(path)); };
        const auto registry_sha = generated_registry_sha256_bytes();
        for (const auto& [key, viewport] : targets) {
            for (const auto& source : sources) {
                CompileInput input;
                input.source_path = source;
                input.target = viewport;
                input.retain_adaptive_variants = key == kAdaptivePackTarget;
                input.read = reader;
                input.registry = &generated_component_registry();
                input.registry_sha256 = registry_sha;
                input.pc_stamps = true;
                const auto result = compile_source(input);
                const fs::path pack = o_.out / "compiled" / key / fs::path(source).replace_extension(".scpk");
                if (!result.ok) {
                    ++failed_;
                    for (const auto& d : result.diagnostics) error(source, key, d);
                    fs::remove(pack, ec);   // never leave the previous pack beside a source that no longer compiles
                    continue;
                }
                if (!write_atomic(pack, std::string(result.pack.begin(), result.pack.end()))) return internal("io", "Cannot write " + pack.string());
                ++compiled_;
                const auto relative = fs::path("compiled") / key / fs::path(source).replace_extension(".scpk");
                if (o_.jsonl) std::cout << "{\"type\":\"result\",\"source\":" << json_string(source) << ",\"target\":" << json_string(key)
                                        << ",\"pack\":" << json_string(relative.generic_string()) << ",\"bytes\":" << result.pack.size() << "}\n";
                else std::cout << "ok " << source << " " << key << " " << result.pack.size() << " bytes\n";
            }
        }
        if (!write_atomic(o_.out / "compiled" / "FORMAT", compiled_format_line(registry_sha) + "\n")) return internal("io", "Cannot write compiled/FORMAT");
        summary();
        return failed_ ? 2 : 0;
    }

private:
    static bool skipped(const std::string& name) { return name.empty() || name[0] == '.'; }
    bool list_sources(const fs::path& root, std::vector<std::string>& out) {
        std::error_code ec;
        fs::recursive_directory_iterator it(root, ec), end;
        if (ec) return false;
        for (; it != end; it.increment(ec)) {
            if (ec) return false;
            const auto name = it->path().filename().string();
            if (skipped(name)) { if (it->is_directory(ec)) it.disable_recursion_pending(); continue; }
            if (!it->is_regular_file(ec)) continue;
            const auto extension = it->path().extension().string();
            if (extension != ".yaml" && extension != ".yml") continue;
            if (name == "package.yaml" || name == "interface.yaml" || name == "config.yaml") continue;
            out.push_back(fs::relative(it->path(), root, ec).generic_string());
        }
        std::sort(out.begin(), out.end());
        return true;
    }
    static std::optional<SourceFile> read_source(const fs::path& root, const std::string& path) {
        if (path.empty() || path[0] == '/' || path.find("..") != std::string::npos) return std::nullopt;
        const auto file = root / path;
        struct stat st {};
        if (::stat(file.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) return std::nullopt;
        std::ifstream in(file, std::ios::binary);
        if (!in) return std::nullopt;
        Bytes bytes{std::istreambuf_iterator<char>(in), {}};
        return SourceFile{path, std::move(bytes), SourceStamp{std::uint64_t(st.st_size), std::int64_t(st.st_mtime)}};
    }
    static bool write_atomic(const fs::path& path, const std::string& bytes) {
        std::error_code ec;
        fs::create_directories(path.parent_path(), ec);
        if (ec) return false;
        const fs::path temp = path.parent_path() / ("." + path.filename().string() + ".sc-tmp");
        {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            if (!out) return false;
            out.write(bytes.data(), std::streamsize(bytes.size()));
            out.flush();
            if (!out) { fs::remove(temp, ec); return false; }
        }
        fs::rename(temp, path, ec);
        if (ec) { fs::remove(temp, ec); return false; }
        return true;
    }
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

std::vector<std::string> board_targets() {
    std::vector<std::string> out;
    std::string list = SC_BOARD_TARGETS;
    std::size_t start = 0;
    while (start < list.size()) {
        const auto comma = std::min(list.find(',', start), list.size());
        if (comma > start) out.push_back(list.substr(start, comma - start));
        start = comma + 1;
    }
    return out;
}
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
