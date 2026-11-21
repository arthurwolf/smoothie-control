// Headless Linux host harness (plan 14): runs the unchanged ESP32 Renderer on real LVGL against an emulated board
// and writes the pixels it flushes. Board and storage stand-ins are the minimum the renderer links against.
#include "sc_platform/renderer.hpp"
#include <cstdio>
#include <cstring>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <deque>
#include <functional>
#include <csignal>
#include <chrono>
#include <thread>
#include "display/drm_display.hpp"
#include "input/evdev_input.hpp"
#include <optional>
#include <smoothie_control/core.hpp>
#include <algorithm>
#include "components.hpp"
#include <mbedtls/sha256.h>
#include <esp_lcd_st77916.h>
using namespace smoothie_control;
using namespace smoothie_control::platform;
namespace {
std::vector<uint16_t> surface;
unsigned surface_width = 0, flushes = 0, completes = 0;
std::function<void(int, int, int, int)> flush_hook;   // live mode: forwards each painted strip (x, y, w, h) to the DRM display
volatile std::sig_atomic_t stop_requested = 0;
void on_signal(int) { stop_requested = 1; }
}
namespace smoothie_control::platform {
void debug_flush(int x1, int y1, int x2, int y2, const uint8_t* pixels, bool, uint64_t) {
    ++flushes;
    const int w = x2 - x1 + 1;
    for (int y = y1; y <= y2; ++y)
        std::memcpy(&surface[size_t(y) * surface_width + x1], pixels + size_t(y - y1) * w * 2, size_t(w) * 2);
    if (flush_hook) flush_hook(x1, y1, w, y2 - y1 + 1);
}
void debug_complete() { ++completes; }
void debug_fail_frame() {}
void debug_present() {}
void debug_stage(const char*) {}
std::string sha256_hex(const uint8_t* p, size_t n) {
    uint8_t d[32]{}; mbedtls_sha256(p, n, d, 0);
    static const char* h = "0123456789abcdef"; std::string s;
    for (uint8_t b : d) { s += h[b >> 4]; s += h[b & 15]; }
    return s;
}
void debug_record(const char*, uint64_t, uint64_t) {}
Status Board::initialize(bool) { ready_ = true; return {}; }
Status Board::shutdown() { return {}; }
Status Board::backlight(bool) { return {}; }
Status Board::pulse_alt_lcd_reset() { return {}; }
Status SdSelect::shutdown() { return {}; }
Status Volume::unmount() { return {}; }
}
// panel.cpp references the AXS15231B driver for boards that use it; an emulated board never calls it.
extern "C" esp_err_t esp_lcd_new_panel_axs15231b(esp_lcd_panel_io_handle_t, const esp_lcd_panel_dev_config_t*, esp_lcd_panel_handle_t*) { return ESP_FAIL; }

namespace {
using J = JsonValue;
const J* get(const J& v, const char* key) {
    auto* o = std::get_if<J::Object>(&v.data); if (!o) return nullptr;
    auto it = o->find(key); return it == o->end() ? nullptr : &it->second;
}
double num(const J* v, double d = 0) { if (!v) return d; auto* n = std::get_if<double>(&v->data); return n ? *n : d; }
std::optional<std::string> str(const J* v) { if (!v) return std::nullopt; auto* s = std::get_if<std::string>(&v->data); if (!s) return std::nullopt; return *s; }
Rect rect(const J* v) { return v ? Rect{num(get(*v, "x")), num(get(*v, "y")), num(get(*v, "width")), num(get(*v, "height"))} : Rect{}; }
PrimitiveKind kind(const std::string& s) {
    static const std::map<std::string, PrimitiveKind> k{{"container", PrimitiveKind::container}, {"text", PrimitiveKind::text}, {"image", PrimitiveKind::image},
        {"icon", PrimitiveKind::icon}, {"button", PrimitiveKind::button}, {"value", PrimitiveKind::value}, {"progress", PrimitiveKind::progress},
        {"toggle", PrimitiveKind::toggle}, {"number_input", PrimitiveKind::number_input}, {"text_input", PrimitiveKind::text_input},
        {"list", PrimitiveKind::list}, {"canvas", PrimitiveKind::canvas}, {"svg", PrimitiveKind::svg}};
    auto it = k.find(s); return it == k.end() ? PrimitiveKind::container : it->second;
}
// Maps the JSON frame the engine fixtures carry onto a RenderFrame: the fields the painter reads for the basic primitives.
RenderFrame frame_from_json(const J& f) {
    RenderFrame out; out.revision = uint64_t(num(get(f, "revision"), 1)); out.screen_instance_id = 1;
    if (auto* vp = get(f, "viewport")) { out.viewport.width = num(get(*vp, "width")); out.viewport.height = num(get(*vp, "height"));
        if (str(get(*vp, "shape")) == "round") out.viewport.shape = Viewport::Shape::round; }
    if (auto* nodes = get(f, "nodes")) if (auto* a = std::get_if<J::Array>(&nodes->data)) for (const auto& n : *a) {
        RenderNode r; r.id = str(get(n, "id")).value_or(""); r.kind = kind(str(get(n, "kind")).value_or("container"));
        r.bounds = rect(get(n, "bounds")); r.clip = rect(get(n, "clip")); r.text = str(get(n, "text"));
        if (auto* s = get(n, "style")) { r.style.foreground = str(get(*s, "foreground")); r.style.background = str(get(*s, "background"));
            r.style.border_color = str(get(*s, "border_color")); r.style.text_role = str(get(*s, "text_role"));
            if (auto* w = get(*s, "border_width")) r.style.border_width = num(w); if (auto* x = get(*s, "radius")) r.style.radius = num(x);
            if (auto* o = get(*s, "opacity")) r.style.opacity = num(o); }
        if (auto* v = get(n, "value")) r.value = *v;
        if (auto* i = get(n, "interaction")) { if (auto* e = get(*i, "enabled")) if (auto* b = std::get_if<bool>(&e->data)) r.interaction.enabled = *b; }
        out.nodes.push_back(std::move(r)); }
    return out;
}
uint32_t fnv(const std::vector<uint16_t>& px) { uint32_t h = 2166136261u; for (uint16_t p : px) { h = (h ^ (p & 255)) * 16777619u; h = (h ^ (p >> 8)) * 16777619u; } return h; }
}
// Paints one frame on a fresh renderer sized to the frame's viewport and returns the flushed RGB565 surface.
bool render_one(RenderFrame frame, unsigned w, unsigned h, std::vector<uint16_t>& pixels, std::string& error) {
    BoardProfile p;
    p.id = "linux-headless"; p.complete = true; p.emulated = true; p.width = w; p.height = h;
    surface_width = w; surface.assign(size_t(w) * h, 0);
    Board board{p};
    Volume store{board};
    AssetCache assets{store, 1024};
    Diagnostics diagnostics;
    Renderer renderer{board, assets, diagnostics};
    if (!board.initialize(true).ok()) { error = "board"; return false; }
    auto s = renderer.initialize(8);
    if (!s.ok()) { error = "initialize: " + s.code + " " + s.message; return false; }
    s = renderer.present(std::move(frame));
    if (!s.ok()) { error = "present: " + s.code + " " + s.message; return false; }
    for (int i = 0; i < 20; ++i) renderer.tick();
    pixels = surface;
    auto down = renderer.shutdown();
    if (!down.ok()) { error = "shutdown: " + down.code; return false; }
    return true;
}
static void write_png(const std::string& path, const std::vector<uint16_t>& px, unsigned w, unsigned h);

// Live mode: the real engine over an interface folder, the ESP32 Renderer as MeasurementPort and painter, folder-backed ReadContent.
static bool read_file(const std::string& path, Bytes& out) {
    std::ifstream in(path, std::ios::binary); if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()); return true;
}
static int run_interface(const std::string& dir, const std::string& entry, const std::string& out, unsigned w, unsigned h, const std::string& theme_file,
                         const std::vector<std::pair<double, double>>& taps, const std::string& drm_device = "", const std::string& touch_device = "") {
    linux_host::DrmDisplay drm; linux_host::EvdevInput touch;
    if (!drm_device.empty()) { if (!drm.open(drm_device)) { std::fprintf(stderr, "drm: %s\n", drm.error().c_str()); return 6; } w = drm.width(); h = drm.height(); }
    BoardProfile p; p.id = "linux-headless"; p.complete = true; p.emulated = true; p.width = w; p.height = h;
    surface_width = w; surface.assign(size_t(w) * h, 0);
    if (!drm_device.empty()) flush_hook = [&](int x, int y, int fw, int fh) { drm.present(surface.data(), unsigned(x), unsigned(y), unsigned(fw), unsigned(fh)); };
    Board board{p}; Volume store{board}; AssetCache assets{store, 4u << 20}; Diagnostics diagnostics; Renderer renderer{board, assets, diagnostics};
    if (!board.initialize(true).ok() || !renderer.initialize(8).ok()) { std::fprintf(stderr, "renderer init failed\n"); return 3; }
    RuntimeConfig cfg; cfg.viewport.width = w; cfg.viewport.height = h; cfg.measurement_port = &renderer;
    Bytes theme_bytes; if (!theme_file.empty()) { if (!read_file(theme_file, theme_bytes)) { std::fprintf(stderr, "theme unreadable\n"); return 3; }
        auto decoded = decode_theme(theme_bytes, cfg.limits, theme_file); if (!decoded.ok) { std::fprintf(stderr, "theme: %s\n", decoded.error.message.c_str()); return 3; } cfg.theme = std::move(decoded.value); }
    auto created = create_runtime(cfg); if (!created.ok) { std::fprintf(stderr, "runtime: %s\n", created.error.message.c_str()); return 3; }
    auto runtime = std::move(created.value);
    std::uint64_t now = 1; unsigned frame_no = 0, reads = 0, failed_reads = 0, missing_assets = 0; std::optional<RenderFrame> last;
    auto drain = [&](std::vector<CoreEffect> effects) {
        std::deque<CoreEffect> queue(effects.begin(), effects.end());
        while (!queue.empty()) {
            CoreEffect e = std::move(queue.front()); queue.pop_front();
            if (auto* r = std::get_if<ReadContent>(&e)) {
                ++reads; Bytes bytes; std::string rel = r->path; while (!rel.empty() && rel[0] == '/') rel.erase(0, 1);
                CoreEvent ev; ev.now_ms = ++now;
                if (read_file(dir + "/" + rel, bytes)) ev.data = ContentLoaded{r->key, r->path, std::move(bytes)};
                else { ++failed_reads; ev.data = ContentFailed{r->key, sc_error("not_found", rel)}; }
                auto res = runtime->dispatch(ev); if (res.ok) for (auto& x : res.value) queue.push_back(std::move(x));
                else std::fprintf(stderr, "dispatch: %s %s\n", res.error.code.c_str(), res.error.message.c_str());
            } else if (auto* r = std::get_if<Render>(&e)) last = std::move(r->frame);
        }
    };
    auto snapshot = [&](const char* what) {
        if (!last) { std::fprintf(stderr, "%s: no frame\n", what); return; }
        { // serve the assets this frame references from the interface folder, as the ESP32 composition does from the SD card
            const auto iface = runtime->get_snapshot().interface_id.value_or(""); renderer.interface_id(iface);
            std::set<std::string> seen; auto want = [&](AssetReference ref) {
                if (!seen.insert(ref.path).second || assets.find(ref)) return;
                Bytes bytes; std::string rel = ref.path; while (!rel.empty() && rel[0] == '/') rel.erase(0, 1);
                if (!read_file(dir + "/" + rel, bytes)) { ++missing_assets; return; }
                std::shared_ptr<AssetCache::Entry> entry; const auto digest = sha256_hex(bytes.data(), bytes.size());
                auto st = assets.ingest(ref, digest, std::move(bytes), entry); if (!st.ok()) { ++missing_assets; std::fprintf(stderr, "asset %s: %s %s\n", ref.path.c_str(), st.code.c_str(), st.message.c_str()); } };
            for (const auto& n : last->nodes) { if (n.asset) want(*n.asset); for (const auto& d : n.draw) if (d.kind == DrawPrimitive::Kind::image) want({iface, d.asset}); }
        }
        if (!renderer.present(*last).ok()) { std::fprintf(stderr, "%s: present failed\n", what); return; }
        for (int i = 0; i < 20; ++i) renderer.tick();
        std::set<uint16_t> distinct(surface.begin(), surface.end()); char name[64]; std::snprintf(name, sizeof name, "/frame-%02u.png", frame_no++);
        if (!out.empty()) write_png(out + name, surface, w, h);
        std::printf("{\"type\":\"frame\",\"step\":\"%s\",\"file\":\"%s\",\"nodes\":%zu,\"colors\":%zu,\"fnv\":\"%08x\",\"reads\":%u,\"failed_reads\":%u,\"missing_assets\":%u}\n", what, name + 1, last->nodes.size(), distinct.size(), fnv(surface), reads, failed_reads, missing_assets);
        last.reset();
    };
    { CoreEvent ev; ev.now_ms = now; ev.data = CoreStart{"linux-host", entry}; auto res = runtime->dispatch(ev); if (!res.ok) { std::fprintf(stderr, "start: %s\n", res.error.message.c_str()); return 4; } drain(std::move(res.value)); }
    snapshot("start");
    for (auto [x, y] : taps) {
        for (bool down : {true, false}) { InputEvent in; in.kind = down ? InputEvent::Kind::pointer_down : InputEvent::Kind::pointer_up; in.source = InputEvent::Source::touch; in.x = x; in.y = y; in.pressed = down; in.timestamp = now;
            CoreEvent ev; ev.now_ms = ++now; ev.data = CoreInput{in}; auto res = runtime->dispatch(ev); if (!res.ok) { std::fprintf(stderr, "input: %s\n", res.error.message.c_str()); return 4; } drain(std::move(res.value)); }
        char what[48]; std::snprintf(what, sizeof what, "tap %.0f,%.0f", x, y); snapshot(what);
    }
    if (!drm_device.empty()) { // live: scanout every painted strip, feed touch, tick the engine until SIGTERM/SIGINT
        if (!touch_device.empty() && !touch.open(touch_device, int(w), int(h))) std::fprintf(stderr, "touch: %s (continuing without input)\n", touch.error().c_str());
        std::signal(SIGTERM, on_signal); std::signal(SIGINT, on_signal);
        std::vector<linux_host::PointerEvent> events;
        while (!stop_requested) {
            events.clear(); touch.poll(events);
            for (const auto& pe : events) { InputEvent in; in.source = InputEvent::Source::touch; in.x = pe.x; in.y = pe.y; in.timestamp = now;
                in.kind = pe.kind == linux_host::PointerEvent::Kind::down ? InputEvent::Kind::pointer_down : pe.kind == linux_host::PointerEvent::Kind::up ? InputEvent::Kind::pointer_up : InputEvent::Kind::pointer_move;
                in.pressed = pe.kind != linux_host::PointerEvent::Kind::up; CoreEvent ev; ev.now_ms = ++now; ev.data = CoreInput{in}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); }
            { CoreEvent ev; ev.now_ms = ++now; ev.data = Tick{}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); }
            if (last) snapshot("live");
            renderer.tick(); std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        flush_hook = nullptr;
    }
    renderer.shutdown(); return frame_no ? 0 : 5;
}
int main(int argc, char** argv) {
    if (argc > 6 && std::string(argv[1]) == "--run") { // --run DIR ENTRY OUTDIR W H [--theme FILE] [--tap X,Y]...
        std::vector<std::pair<double, double>> taps; std::string theme, drm, touch;
        for (int a = 7; a + 1 < argc; a += 2) { std::string k = argv[a]; if (k == "--theme") theme = argv[a + 1]; else if (k == "--drm") drm = argv[a + 1]; else if (k == "--touch") touch = argv[a + 1]; else if (k == "--tap") { double x = 0, y = 0; std::sscanf(argv[a + 1], "%lf,%lf", &x, &y); taps.emplace_back(x, y); } }
        return run_interface(argv[2], argv[3], argv[4], unsigned(std::atoi(argv[5])), unsigned(std::atoi(argv[6])), theme, taps, drm, touch);
    }
    if (argc > 3 && std::string(argv[1]) == "--fixtures") { // --fixtures OUTDIR fixture.json...
        int failures = 0;
        for (int a = 3; a < argc; ++a) {
            std::ifstream in(argv[a]); std::stringstream ss; ss << in.rdbuf();
            auto parsed = detail::parse_json_text(ss.str());
            const std::string name = std::string(argv[a]).substr(std::string(argv[a]).find_last_of('/') + 1);
            const J* frame = nullptr;
            if (parsed.ok) if (auto* steps = get(parsed.value, "steps")) if (auto* arr = std::get_if<J::Array>(&steps->data)) if (!arr->empty())
                if (auto* ex = get((*arr)[0], "expected")) frame = get(*ex, "frame");
            if (!frame) { std::printf("{\"fixture\":\"%s\",\"status\":\"skipped\"}\n", name.c_str()); continue; }
            auto rf = frame_from_json(*frame);
            const unsigned w = unsigned(rf.viewport.width), h = unsigned(rf.viewport.height);
            std::vector<uint16_t> px; std::string error;
            if (w < 8 || h < 8 || !render_one(std::move(rf), w, h, px, error)) {
                std::printf("{\"fixture\":\"%s\",\"status\":\"error\",\"error\":\"%s\"}\n", name.c_str(), error.c_str()); ++failures; continue; }
            std::set<uint16_t> distinct(px.begin(), px.end());
            write_png(std::string(argv[2]) + "/" + name + ".png", px, w, h);
            std::printf("{\"fixture\":\"%s\",\"status\":\"ok\",\"width\":%u,\"height\":%u,\"colors\":%zu,\"fnv\":\"%08x\"}\n", name.c_str(), w, h, distinct.size(), fnv(px));
        }
        return failures ? 1 : 0;
    }
    const char* out = argc > 1 ? argv[1] : "frame.rgb565";
    RenderFrame frame; frame.revision = 1; frame.screen_instance_id = 1;
    RenderNode node; node.id = "root"; node.bounds = {0, 0, 360, 360}; node.clip = node.bounds;
    node.style.background = "#2040a0"; node.style.radius = 40;
    frame.nodes.push_back(node);
    RenderNode label; label.id = "label"; label.kind = PrimitiveKind::text; label.bounds = {60, 150, 240, 60}; label.clip = label.bounds;
    label.text = "Smoothie Control"; label.style.foreground = "#ffffff";
    frame.nodes.push_back(label);
    std::vector<uint16_t> px; std::string error;
    if (!render_one(std::move(frame), 360, 360, px, error)) { std::fprintf(stderr, "%s\n", error.c_str()); return 3; }
    std::fprintf(stderr, "flushes=%u completes=%u\n", flushes, completes);
    if (FILE* f = std::fopen(out, "wb")) { std::fwrite(px.data(), 2, px.size(), f); std::fclose(f); }
    return 0;
}
static uint32_t crc32_of(const uint8_t* d, size_t n, uint32_t c = 0xffffffffu) { for (size_t i = 0; i < n; ++i) { c ^= d[i]; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1))); } return c; }
static void put32(std::string& s, uint32_t v) { for (int i = 3; i >= 0; --i) s += char(v >> (8 * i)); }
static void chunk(std::string& png, const char* type, const std::string& body) {
    put32(png, uint32_t(body.size())); std::string tb = std::string(type) + body; png += tb; put32(png, ~crc32_of(reinterpret_cast<const uint8_t*>(tb.data()), tb.size()));
}
static void write_png(const std::string& path, const std::vector<uint16_t>& px, unsigned w, unsigned h) {
    std::string raw;
    for (unsigned y = 0; y < h; ++y) { raw += char(0); for (unsigned x = 0; x < w; ++x) { uint16_t p = px[size_t(y) * w + x];
        raw += char(((p >> 11) & 31) * 255 / 31); raw += char(((p >> 5) & 63) * 255 / 63); raw += char((p & 31) * 255 / 31); } }
    // Stored (uncompressed) deflate blocks keep this free of a zlib dependency.
    std::string z = "\x78\x01"; uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw.size(); i += 65535) { size_t n = std::min<size_t>(65535, raw.size() - i); z += char(i + n >= raw.size()); z += char(n & 255); z += char(n >> 8); z += char(~n & 255); z += char((~n >> 8) & 255); z.append(raw, i, n); }
    for (unsigned char c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    put32(z, (b << 16) | a);
    std::string png = "\x89PNG\r\n\x1a\n", ihdr; put32(ihdr, w); put32(ihdr, h); ihdr += char(8); ihdr += char(2); ihdr += char(0); ihdr += char(0); ihdr += char(0);
    chunk(png, "IHDR", ihdr); chunk(png, "IDAT", z); chunk(png, "IEND", "");
    if (FILE* f = std::fopen(path.c_str(), "wb")) { std::fwrite(png.data(), 1, png.size(), f); std::fclose(f); }
}
