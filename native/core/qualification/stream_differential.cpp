// Differential check of the streaming screen decoder (document_stream.hpp) against the whole-tree decoder.
//
// For every YAML file under the given roots, and for deterministic mutations of each valid screen:
//   * the streaming decode never succeeds where the whole-tree decode fails (the stream must decline instead),
//   * when both succeed the definitions are identical,
//   * compile_stream is byte-identical to compile_document(value, {}) and its compiled stream decodes alike,
//   * pruning for a viewport equals the unpruned decode with the excluded variants emptied.
// Prints JSONL; exits non-zero on any mismatch.
#include "internal.hpp"
#include "compiled_document.hpp"
#include "document_stream.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <sstream>
using namespace smoothie_control;
using namespace smoothie_control::detail;

namespace {
std::size_t failures = 0, checked = 0, valid = 0, mutated = 0, mutated_valid = 0, compiled_checked = 0, prune_checked = 0;

std::string quote(const std::string &s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        if (c == '\n') { out += "\\n"; continue; }
        if (static_cast<unsigned char>(c) < 0x20) continue;
        out += c;
    }
    return out + "\"";
}
void fail(const std::string &file, const std::string &what, const std::string &detail = "") {
    if (++failures <= 60) std::cout << "{\"type\":\"error\",\"file\":" << quote(file) << ",\"check\":" << quote(what) << ",\"detail\":" << quote(detail.substr(0, 300)) << "}\n";
}

Result<ScreenDefinition> legacy(const Bytes &bytes, const Limits &l, const ComponentRegistry *r, const Viewport *prune) {
    auto parsed = read_yaml_document(bytes, l, "x.yaml", true);
    if (!parsed.ok) return Result<ScreenDefinition>::failure(parsed.error);
    return validate_screen(parsed.value.value, l, r, prune);
}
Result<ScreenDefinition> streamed(const Bytes &bytes, const Limits &l, const ComponentRegistry *r, const Viewport *prune) {
    auto s = yaml_stream(bytes, l, "x.yaml");
    if (!s) return Result<ScreenDefinition>::failure(sc_error("stream_declined", "no stream"));
    return stream_screen(*s, l, r, prune);
}

/** Compares one document; returns whether the whole-tree decode accepted it. */
bool compare(const std::string &file, const Bytes &bytes, const Limits &l, const ComponentRegistry *r, bool deep) {
    ++checked;
    auto a = legacy(bytes, l, r, nullptr);
    auto b = streamed(bytes, l, r, nullptr);
    if (!a.ok) {
        if (b.ok) fail(file, "stream accepted a document the whole-tree decoder rejects", a.error.message);
        // The public entry point must report exactly the whole-tree error.
        auto pub = decode_screen_bytes(bytes, l, "x.yaml", r, nullptr);
        auto parsed = read_yaml_document(bytes, l, "x.yaml", true);
        auto expect = parsed.ok ? screen_from_document(parsed.value.value, parsed.value.locations, l, "x.yaml", r) : Result<ScreenDefinition>::failure(parsed.error);
        if (pub.ok || pub.error.code != expect.error.code || pub.error.message != expect.error.message || pub.error.source_line != expect.error.source_line ||
            pub.error.source_column != expect.error.source_column)
            fail(file, "public decode error differs from the whole-tree error", pub.error.message + " | " + expect.error.message);
        return false;
    }
    if (!b.ok) { fail(file, "stream declined a valid document", b.error.message); return true; }
    if (!(screen_json(a.value) == screen_json(b.value))) fail(file, "stream definition differs");
    if (!b.value.source_locations.empty()) fail(file, "stream definition kept source locations");
    auto pub = decode_screen_bytes(bytes, l, "x.yaml", r, nullptr);
    if (!pub.ok || !(screen_json(pub.value) == screen_json(a.value))) fail(file, "public decode differs");
    if (!deep) return true;
    // Compiled tier.
    ++compiled_checked;
    auto parsed = read_yaml_document(bytes, l, "x.yaml", false);
    auto whole = compile_document(parsed.value.value, {});
    auto s = yaml_stream(bytes, l, "x.yaml");
    auto piecewise = s ? compile_stream(*s) : std::nullopt;
    if (!whole || !piecewise || *whole != *piecewise) fail(file, "compile_stream differs from compile_document");
    else {
        auto cs = compiled_stream(*piecewise, l);
        auto c = cs ? stream_screen(*cs, l, r, nullptr) : Result<ScreenDefinition>::failure(sc_error("x", "no compiled stream"));
        if (!c.ok || !(screen_json(c.value) == screen_json(a.value))) fail(file, "compiled stream decode differs", c.ok ? "" : c.error.message);
    }
    // Pruning.
    const Viewport::Shape shapes[] = {Viewport::Shape::rect, Viewport::Shape::round};
    const std::pair<double, double> sizes[] = {{256, 144}, {320, 240}, {480, 320}, {800, 480}, {1280, 720}, {360, 360}};
    for (auto shape : shapes)
        for (auto size : sizes) {
            Viewport vp;
            vp.width = size.first;
            vp.height = size.second;
            vp.shape = shape;
            ++prune_checked;
            auto expect = a.value;
            for (auto &v : expect.variants)
                if (!variant_fits(v, vp)) v.root = NodeDefinition{};
            auto lp = legacy(bytes, l, r, &vp);
            auto sp = streamed(bytes, l, r, &vp);
            if (!lp.ok || !sp.ok) { fail(file, "pruned decode failed", lp.ok ? sp.error.message : lp.error.message); continue; }
            if (!(screen_json(lp.value) == screen_json(expect)) || !(screen_json(sp.value) == screen_json(expect))) fail(file, "pruned decode differs");
        }
    return true;
}

std::vector<std::string> lines_of(const Bytes &bytes) {
    std::vector<std::string> out;
    std::string cur;
    for (auto c : bytes) {
        if (c == '\n') { out.push_back(cur); cur.clear(); }
        else cur += char(c);
    }
    out.push_back(cur);
    return out;
}
Bytes join(const std::vector<std::string> &lines) {
    Bytes out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        out.insert(out.end(), lines[i].begin(), lines[i].end());
        if (i + 1 < lines.size()) out.push_back('\n');
    }
    return out;
}
/** One deterministic mutation of a valid screen, chosen to stress structure, deferral boundaries and limits. */
Bytes mutate(const Bytes &bytes, std::mt19937 &rng) {
    auto lines = lines_of(bytes);
    if (lines.size() < 3) return bytes;
    std::uniform_int_distribution<std::size_t> pick(0, lines.size() - 1);
    std::size_t i = pick(rng);
    switch (rng() % 12) {
    case 0: lines.erase(lines.begin() + i); break;
    case 1: lines.insert(lines.begin() + i, lines[pick(rng)]); break;
    case 2: lines[i] = " " + lines[i]; break;
    case 3: if (!lines[i].empty() && lines[i][0] == ' ') lines[i].erase(0, 1); break;
    case 4: lines[i] = "  " + lines[i]; break;
    case 5: lines.resize(i + 1); break;
    case 6: lines[i] += " # c"; break;
    case 7: lines[i] = std::string("\t") + lines[i]; break;
    case 8: { auto colon = lines[i].find(':'); if (colon != std::string::npos) lines[i].insert(colon, "_x"); break; }
    case 9: { auto colon = lines[i].find(": "); if (colon != std::string::npos) lines[i] = lines[i].substr(0, colon + 1); break; }
    case 10: lines.insert(lines.begin() + i, ""); break;
    default: { auto dash = lines[i].find("- "); if (dash != std::string::npos) lines[i].replace(dash, 2, "  "); else lines[i] = lines[i] + ":"; break; }
    }
    return join(lines);
}

Bytes read_file(const std::filesystem::path &p) {
    std::ifstream in(p, std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
} // namespace

int main(int argc, char **argv) {
    if (argc < 2) return 2;
    const ComponentRegistry &registry = generated_component_registry();
    std::vector<std::filesystem::path> files;
    for (int i = 1; i < argc; ++i)
        for (const auto &e : std::filesystem::recursive_directory_iterator(argv[i]))
            if (e.is_regular_file() && e.path().extension() == ".yaml" && e.path().string().find("node_modules") == std::string::npos) files.push_back(e.path());
    std::sort(files.begin(), files.end());
    std::mt19937 rng(20261120);
    Limits limits;
    Limits tight;
    tight.max_document_bytes = 20000;
    tight.max_sequence_items = 12;
    tight.max_mapping_properties = 24;
    tight.max_depth = 12;
    // The limits the ESP32 firmware decodes with (firmware/main/composition.cpp); a silent stream decline there would cost the RAM saving.
    Limits device;
    device.max_pending_effects = 64;
    device.max_nodes = 1024;
    device.max_package_files = 512;
    device.max_draw_primitives = 256;
    device.max_animation_fps = 20;
    for (const auto &file : files) {
        const auto name = file.string();
        const Bytes bytes = read_file(file);
        bool ok = false;
        for (const ComponentRegistry *r : {static_cast<const ComponentRegistry *>(nullptr), &registry}) ok = compare(name, bytes, limits, r, r != nullptr) || ok;
        compare(name + " [tight limits]", bytes, tight, &registry, false);
        compare(name + " [device limits]", bytes, device, &registry, false);
        if (!ok) continue;
        ++valid;
        for (int m = 0; m < 24; ++m) {
            Bytes changed = mutate(bytes, rng);
            if (m % 3 == 2) changed = mutate(changed, rng);
            ++mutated;
            if (compare(name + " [mutation " + std::to_string(m) + "]", changed, limits, &registry, false)) ++mutated_valid;
        }
    }
    std::cout << "{\"type\":\"summary\",\"files\":" << files.size() << ",\"valid_screens\":" << valid << ",\"comparisons\":" << checked << ",\"mutations\":" << mutated
              << ",\"mutations_still_valid\":" << mutated_valid << ",\"compiled_checked\":" << compiled_checked << ",\"prune_checked\":" << prune_checked << ",\"failures\":" << failures << "}\n";
    return failures ? 1 : 0;
}
