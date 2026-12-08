#pragma once
// Wire records between the device and the screen compiler Wasm module (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md
// §3.8, Tasks 6.1-6.5). Header-only: the module (native/compiler-wasm/entry.cpp), the WAMR host
// (native/plugins/src/screen_compiler_module.cpp) and the tests share these encoders, so both sides always agree.
//
// Every record is little-endian and starts with a 4-byte magic. Strings are u32 length + UTF-8 bytes. Doubles are their
// IEEE-754 bits (u64), so viewports cross the boundary exactly; Limits travel as a counted list of u64 in contracts.hpp
// declaration order, and a count that differs from this build's is refused (firmware and module out of step).
//   compile job   "SCJ1" flags:u8 (1 = pc_stamps, 2 = retain adaptive variants) viewport source_path:str limits
//   customize job "SCU1" base:str current:str screen_id:str node_id:str has_variant:u8 variant:u64 kind:u8 step:f64
//                 ids:u32 count + str... limits
//   diagnostics   "SCD1" count:u32 then {path:str line:u32 column:u32 code:str message:str}...
//   customization "SCC1" changed:u8 target_pointer:str bytes:str        (scc_customize success)
//   error         "SCE1" code:str message:str                            (scc_customize failure)
#include <smoothie_control/screen_compiler.hpp>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

namespace smoothie_control::compiler_job {
/** Version of the module contract (imports, exports, these records). The module file is screen-compiler-v<kAbi>.wasm. */
inline constexpr std::int32_t kAbi = 1;
inline constexpr std::uint32_t kLimitCount = 30;
// A field added to Limits changes its size: extend each_limit (and kLimitCount) before this assertion passes again.
static_assert(sizeof(Limits) == (29 * sizeof(std::size_t) + alignof(std::uint64_t) - 1) / alignof(std::uint64_t) * alignof(std::uint64_t) + sizeof(std::uint64_t),
              "Limits changed: update compiler_job::each_limit");
enum Status : std::int32_t { ok = 0, diagnostics = 1, internal_error = 2 };

class Writer {
public:
    explicit Writer(const char (&magic)[5]) { out_.insert(out_.end(), magic, magic + 4); }
    void u8(std::uint8_t v) { out_.push_back(v); }
    void u32(std::uint32_t v) { for (int i = 0; i < 4; ++i) out_.push_back(std::uint8_t(v >> (8 * i))); }
    void u64(std::uint64_t v) { for (int i = 0; i < 8; ++i) out_.push_back(std::uint8_t(v >> (8 * i))); }
    void f64(double v) { std::uint64_t bits; std::memcpy(&bits, &v, 8); u64(bits); }
    void str(const std::string& s) { u32(std::uint32_t(s.size())); out_.insert(out_.end(), s.begin(), s.end()); }
    void bytes(const Bytes& b) { u32(std::uint32_t(b.size())); out_.insert(out_.end(), b.begin(), b.end()); }
    Bytes take() { return std::move(out_); }
private:
    Bytes out_;
};

class Reader {
public:
    Reader(const std::uint8_t* data, std::size_t size, const char (&magic)[5]) : p_(data), end_(data + size) {
        ok_ = size >= 4 && std::memcmp(data, magic, 4) == 0;
        p_ += ok_ ? 4 : 0;
    }
    bool ok() const { return ok_; }
    bool done() const { return ok_ && p_ == end_; }
    std::uint8_t u8() { return need(1) ? *p_++ : 0; }
    std::uint32_t u32() { std::uint32_t v = 0; if (need(4)) { for (int i = 0; i < 4; ++i) v |= std::uint32_t(p_[i]) << (8 * i); p_ += 4; } return v; }
    std::uint64_t u64() { std::uint64_t v = 0; if (need(8)) { for (int i = 0; i < 8; ++i) v |= std::uint64_t(p_[i]) << (8 * i); p_ += 8; } return v; }
    double f64() { const auto bits = u64(); double v; std::memcpy(&v, &bits, 8); return v; }
    std::string str() { const auto n = u32(); if (!need(n)) return {}; std::string s(reinterpret_cast<const char*>(p_), n); p_ += n; return s; }
    Bytes bytes() { const auto n = u32(); if (!need(n)) return {}; Bytes b(p_, p_ + n); p_ += n; return b; }
private:
    bool need(std::size_t n) { if (!ok_ || std::size_t(end_ - p_) < n) { ok_ = false; return false; } return true; }
    const std::uint8_t* p_;
    const std::uint8_t* end_;
    bool ok_ = false;
};

/** Limits in contracts.hpp declaration order; keep in step with `struct Limits` (kLimitCount entries). */
template <class F> void each_limit(Limits& l, F&& f) {
    f(l.max_document_bytes); f(l.max_depth); f(l.max_nodes); f(l.max_mapping_properties); f(l.max_sequence_items);
    f(l.max_string_bytes); f(l.max_binding_depth); f(l.max_binding_operations); f(l.max_navigation_depth);
    f(l.max_theme_depth); f(l.max_pending_effects); f(l.max_package_files); f(l.max_package_bytes); f(l.max_asset_bytes);
    f(l.max_actions_per_dispatch); f(l.max_dialogs); f(l.max_draw_primitives); f(l.max_dirty_regions);
    f(l.max_path_segments); f(l.max_repeat_count); f(l.max_group_depth); f(l.max_expanded_nodes);
    f(l.max_expansion_depth); f(l.max_svg_bytes); f(l.max_draw_operations); f(l.max_flattened_points);
    f(l.max_animation_fps); f(l.max_timers); f(l.max_text_lines); f(l.request_timeout_ms);
}
inline std::uint32_t counted_limits() { return kLimitCount; }

inline void write_limits(Writer& w, Limits limits) {
    w.u32(counted_limits());
    each_limit(limits, [&](auto& v) { w.u64(std::uint64_t(v)); });
}
inline bool read_limits(Reader& r, Limits& limits) {
    if (r.u32() != counted_limits()) return false;
    each_limit(limits, [&](auto& v) { v = static_cast<std::remove_reference_t<decltype(v)>>(r.u64()); });
    return r.ok();
}
inline void write_viewport(Writer& w, const Viewport& v) {
    w.u8(std::uint8_t(v.shape)); w.u8(std::uint8_t(v.orientation)); w.u8(std::uint8_t(v.round_layout)); w.u8(v.round_depth);
    w.f64(v.width); w.f64(v.height); w.f64(v.scale); w.f64(v.density);
    w.f64(v.safe_insets.top); w.f64(v.safe_insets.right); w.f64(v.safe_insets.bottom); w.f64(v.safe_insets.left);
}
inline bool read_viewport(Reader& r, Viewport& v) {
    const auto shape = r.u8(), orientation = r.u8(), layout = r.u8();
    v.round_depth = r.u8();
    if (shape > 1 || orientation > 1 || layout > 2) return false;
    v.shape = Viewport::Shape(shape); v.orientation = Viewport::Orientation(orientation); v.round_layout = Viewport::RoundLayout(layout);
    v.width = r.f64(); v.height = r.f64(); v.scale = r.f64(); v.density = r.f64();
    v.safe_insets.top = r.f64(); v.safe_insets.right = r.f64(); v.safe_insets.bottom = r.f64(); v.safe_insets.left = r.f64();
    return r.ok();
}

struct CompileJob { std::string source_path; Viewport target; Limits limits; bool pc_stamps = false, retain_adaptive_variants = false; };
inline Bytes encode_compile_job(const CompileJob& job) {
    Writer w("SCJ1");
    w.u8(std::uint8_t((job.pc_stamps ? 1 : 0) | (job.retain_adaptive_variants ? 2 : 0)));
    write_viewport(w, job.target);
    w.str(job.source_path);
    write_limits(w, job.limits);
    return w.take();
}
inline std::optional<CompileJob> decode_compile_job(const std::uint8_t* data, std::size_t size) {
    Reader r(data, size, "SCJ1");
    CompileJob job;
    const auto flags = r.u8();
    if (flags > 3 || !read_viewport(r, job.target)) return std::nullopt;
    job.pc_stamps = flags & 1;
    job.retain_adaptive_variants = flags & 2;
    job.source_path = r.str();
    if (!read_limits(r, job.limits) || !r.done()) return std::nullopt;
    return job;
}

struct CustomizeJob { Bytes base, current; ScreenCustomization customization; Limits limits; };
inline Bytes encode_customize_job(const CustomizeJob& job) {
    Writer w("SCU1");
    w.bytes(job.base); w.bytes(job.current);
    const auto& c = job.customization;
    w.str(c.screen_id); w.str(c.node_id);
    w.u8(c.variant ? 1 : 0); w.u64(c.variant ? std::uint64_t(*c.variant) : 0);
    w.u8(std::uint8_t(c.change.kind)); w.f64(c.change.step);
    w.u32(std::uint32_t(c.change.ids.size()));
    for (const auto& id : c.change.ids) w.str(id);
    write_limits(w, job.limits);
    return w.take();
}
inline std::optional<CustomizeJob> decode_customize_job(const std::uint8_t* data, std::size_t size) {
    Reader r(data, size, "SCU1");
    CustomizeJob job;
    job.base = r.bytes(); job.current = r.bytes();
    auto& c = job.customization;
    c.screen_id = r.str(); c.node_id = r.str();
    const auto has_variant = r.u8();
    const auto variant = r.u64();
    if (has_variant > 1) return std::nullopt;
    if (has_variant) c.variant = std::size_t(variant);
    const auto kind = r.u8();
    if (kind > 1) return std::nullopt;
    c.change.kind = ScreenCustomization::Kind(kind);
    c.change.step = r.f64();
    const auto count = r.u32();
    if (!r.ok() || count > size) return std::nullopt;
    for (std::uint32_t i = 0; i < count && r.ok(); ++i) c.change.ids.push_back(r.str());
    if (!read_limits(r, job.limits) || !r.done()) return std::nullopt;
    return job;
}

inline Bytes encode_diagnostics(const std::vector<CompileDiagnostic>& diagnostics) {
    Writer w("SCD1");
    w.u32(std::uint32_t(diagnostics.size()));
    for (const auto& d : diagnostics) { w.str(d.path); w.u32(d.line); w.u32(d.column); w.str(d.code); w.str(d.message); }
    return w.take();
}
inline std::optional<std::vector<CompileDiagnostic>> decode_diagnostics(const std::uint8_t* data, std::size_t size) {
    Reader r(data, size, "SCD1");
    const auto count = r.u32();
    if (!r.ok() || count > size) return std::nullopt;
    std::vector<CompileDiagnostic> out;
    for (std::uint32_t i = 0; i < count && r.ok(); ++i) {
        CompileDiagnostic d;
        d.path = r.str(); d.line = r.u32(); d.column = r.u32(); d.code = r.str(); d.message = r.str();
        out.push_back(std::move(d));
    }
    if (!r.done()) return std::nullopt;
    return out;
}

inline Bytes encode_customization(const ScreenCustomizationResult& result) {
    Writer w("SCC1");
    w.u8(result.changed ? 1 : 0); w.str(result.target_pointer); w.bytes(result.bytes);
    return w.take();
}
inline std::optional<ScreenCustomizationResult> decode_customization(const std::uint8_t* data, std::size_t size) {
    Reader r(data, size, "SCC1");
    ScreenCustomizationResult result;
    const auto changed = r.u8();
    result.target_pointer = r.str();
    result.bytes = r.bytes();
    if (changed > 1 || !r.done()) return std::nullopt;
    result.changed = changed == 1;
    return result;
}
inline Bytes encode_error(const std::string& code, const std::string& message) {
    Writer w("SCE1");
    w.str(code); w.str(message);
    return w.take();
}
inline std::optional<std::pair<std::string, std::string>> decode_error(const std::uint8_t* data, std::size_t size) {
    Reader r(data, size, "SCE1");
    auto code = r.str();
    auto message = r.str();
    if (!r.done()) return std::nullopt;
    return std::make_pair(std::move(code), std::move(message));
}
}  // namespace smoothie_control::compiler_job
