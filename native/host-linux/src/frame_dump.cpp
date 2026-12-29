// Headless Linux host harness (plan 14): runs the unchanged ESP32 Renderer on real LVGL against an emulated board
// and writes the pixels it flushes. Board and storage stand-ins are the minimum the renderer links against.
#include "sc_platform/renderer.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <deque>
#include <functional>
#include <future>
#include <csignal>
#include <chrono>
#include <atomic>
#include <cmath>
#include <thread>
#include <unistd.h>
#include <utility>
#include "display/drm_display.hpp"
#include "input/evdev_input.hpp"
#include "input/keyboard_input.hpp"
#include "input/control_mapper.hpp"
#include "src/sd_host.hpp"
#include "src/pi_interface_trial.hpp"
#include "src/pi_pack_install.hpp"
#include "src/pi_control_activation.hpp"
#include "src/machine_worker.hpp"
#include "src/audio_worker.hpp"
#include "src/aplay_sink.hpp"
#include "src/pi_audio_output.hpp"
#include "src/machine_profile.hpp"
#include "src/program_review.hpp"
#include "src/pi_program_record.hpp"
#include "src/screen_source_manifest.hpp"
#ifdef SC_PI_PLUGIN_RUNNER
#include "plugins/panel_plugin.hpp"
#endif
#include "src/operator_control_policy.hpp"
#include "src/pi_request_feedback.hpp"
#include "src/pi_touch_choices.hpp"
#include "src/pi_serial_ports.hpp"
#include "src/pi_storage.hpp"
#include "src/pi_hostname.hpp"
#include "src/pi_travel_editor.hpp"
#include "src/pi_probe_preferences.hpp"
#include "src/pi_probe_exit.hpp"
#include "src/pi_probe_prompt.hpp"
#include "src/pi_backlight.hpp"
#include "src/pi_screen_idle.hpp"
#include "src/pi_orientation.hpp"
#include <optional>
#include <smoothie_control/core.hpp>
#include <algorithm>
#include "components.hpp"
#include <mbedtls/sha256.h>
#include <esp_lcd_st77916.h>
#include <esp_timer.h>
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
std::string hex_text(const std::string& value) {
    static constexpr char hex[] = "0123456789abcdef";
    std::string encoded;
    encoded.reserve(value.size() * 2);
    for (const unsigned char c : value) { encoded += hex[c >> 4]; encoded += hex[c & 15]; }
    return encoded;
}
// Test-only, read-only view of what was actually painted. A controller command
// still needs the ordinary physical-input and authorization checks.
bool emulated_test_semantics() {
    const auto* emulated = std::getenv("SC_HOST_EMULATED");
    const auto* enabled = std::getenv("SC_PI_TEST_SEMANTICS");
    return emulated && !std::strcmp(emulated, "1") && enabled && !std::strcmp(enabled, "1");
}
void report_emulated_test_frame(const RenderFrame& frame, const RuntimeSnapshot& snapshot) {
    if (!emulated_test_semantics()) return;
    constexpr std::size_t limit = 128;
    constexpr std::size_t byte_limit = 16000;
    std::size_t count = 0;
    const auto screen = snapshot.screen_id.value_or("");
    bool truncated = screen.size() > 256;
    std::string nodes;
    for (const auto& node : frame.nodes) {
        if (truncated) break;
        const double left = std::max(node.bounds.x, node.clip.x), top = std::max(node.bounds.y, node.clip.y);
        const double right = std::min(node.bounds.x + node.bounds.width, node.clip.x + node.clip.width);
        const double bottom = std::min(node.bounds.y + node.bounds.height, node.clip.y + node.clip.height);
        if (right <= left || bottom <= top || node.id.empty()) continue;
        // Test navigation needs field positions, never the contents of an edit.
        const auto text = node.kind == PrimitiveKind::text_input ? std::string{} : node.text.value_or("");
        if (count == limit || node.id.size() > 256 || text.size() > 256) { truncated = true; break; }
        char position[192];
        std::snprintf(position, sizeof position, ",\"button\":%s,\"editable\":%s,\"toggle\":%s,\"enabled\":%s,\"x\":%.2f,\"y\":%.2f}",
                      node.kind == PrimitiveKind::button ? "true" : "false",
                      node.kind == PrimitiveKind::text_input ? "true" : "false",
                      node.kind == PrimitiveKind::toggle ? "true" : "false", node.interaction.enabled ? "true" : "false",
                      (left + right) / 2, (top + bottom) / 2);
        const auto entry = std::string(count ? "," : "") + "{\"id\":\"" + hex_text(node.id) +
            "\",\"text\":\"" + hex_text(text) + "\"" +
            (node.kind == PrimitiveKind::list ? ",\"list\":true" : "") + position;
        if (nodes.size() + entry.size() > byte_limit) { truncated = true; break; }
        nodes += entry;
        ++count;
    }
    static const std::string boot = [] {
        std::ifstream input("/proc/sys/kernel/random/boot_id");
        std::string id;
        input >> id;
        return hex_text(id);
    }();
    std::printf("SC_TEST_FRAME {\"boot\":\"%s\",\"interface\":\"%s\",\"screen\":\"%s\",\"nodes\":[%s],\"truncated\":%s}\n",
                boot.c_str(), hex_text(snapshot.interface_id.value_or("")).c_str(),
                hex_text(truncated && screen.size() > 256 ? "" : screen).c_str(), nodes.c_str(), truncated ? "true" : "false");
    std::fflush(stdout);
}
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
static bool write_png(const std::string& path, const std::vector<uint16_t>& px, unsigned w, unsigned h);

// Live mode: the real engine over an interface folder, the ESP32 Renderer as MeasurementPort and painter, folder-backed ReadContent.
static bool read_file(const std::string& path, Bytes& out) {
    std::ifstream in(path, std::ios::binary); if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()); return true;
}
static Result<std::optional<linux_host::SavedMachineProfile>> configured_machine(linux_host::SdHost& sd) {
    using ProfileResult = Result<std::optional<linux_host::SavedMachineProfile>>;
    const char* serial = std::getenv("SC_MACHINE_SERIAL");
    const char* network = std::getenv("SC_MACHINE_HTTP_ORIGIN");
    const char* generation = std::getenv("SC_MACHINE_GENERATION");
    if (serial || network || generation) {
        if (!generation || (serial != nullptr) == (network != nullptr))
            return ProfileResult::failure(sc_error("invalid_machine_profile", "Supply an explicit controller generation and one endpoint"));
        auto config = linux_host::make_read_only_machine_profile(
            generation, serial ? "serial" : "http", serial ? serial : network);
        if (!config.ok) return ProfileResult::failure(std::move(config.error));
        return ProfileResult::success(linux_host::SavedMachineProfile{std::move(config.value), std::nullopt});
    }

    return sd.machine_profile();
}
static int run_interface(const std::string& dir, const std::string& entry, const std::string& out, unsigned w, unsigned h, const std::string& theme_file,
                         const std::vector<std::string>& script, const std::string& drm_device = "", const std::string& touch_device = "",
                         linux_host::SdHost* sd = nullptr, Viewport::Shape shape = Viewport::Shape::rect) {
    linux_host::DrmDisplay drm; linux_host::EvdevInput touch;
    if (!drm_device.empty()) { if (!drm.open(drm_device)) { std::fprintf(stderr, "drm: %s\n", drm.error().c_str()); return 6; } w = drm.width(); h = drm.height(); }
    const bool live_display = !drm_device.empty();
    const char* configured_target = std::getenv("SC_HOST_TARGET");
    const bool pi_target = sd && configured_target && std::string_view(configured_target) == "pi";
    bool touch_selected = false, touch_config_replaceable = false; std::string touch_config_error;
    if (pi_target) {
        const auto saved = sd->touch_identity();
        if (!saved.ok) {
            touch_config_replaceable = saved.error.code == "touch_config_invalid";
            touch_config_error = touch_config_replaceable ?
                "Saved touchscreen selection is invalid. Choosing a device replaces it." : saved.error.message;
        }
        else if (saved.value) {
            touch_selected = touch.select_identity(*saved.value);
            if (!touch_selected) touch_config_error = "Saved touchscreen selection is invalid";
        }
    }
    const bool touch_ready = live_display && !touch_selected && touch_config_error.empty() &&
        !touch_device.empty() && touch.open(touch_device, int(w), int(h));
    if (live_display && !touch_device.empty() && !touch_selected && touch_config_error.empty()) {
        if (touch_ready) std::fprintf(stderr, "touch: %s open, display %ux%u\n", touch_device.c_str(), w, h);
        else std::fprintf(stderr, "touch: %s (continuing without input)\n", touch.error().c_str());
    }
    std::string keyboard_layout = std::getenv("SC_KEYBOARD_LAYOUT") ? std::getenv("SC_KEYBOARD_LAYOUT") : "us";
    if (keyboard_layout != "fr") keyboard_layout = "us";
    std::string keyboard_config_error;
    if (pi_target) {
        const auto saved = sd->keyboard_layout();
        if (!saved.ok) keyboard_config_error = saved.error.message;
        else if (saved.value) keyboard_layout = *saved.value;
    }
    linux_host::EvdevKeyboards keyboards(keyboard_layout);
    if (live_display) keyboards.scan();
    BoardProfile p; p.id = "linux-headless"; p.complete = true; p.emulated = true; p.width = w; p.height = h;
    surface_width = w; surface.assign(size_t(w) * h, 0);
    bool scanout_blank = false;
    if (!drm_device.empty()) flush_hook = [&](int x, int y, int fw, int fh) {
        if (!scanout_blank) drm.present(surface.data(), unsigned(x), unsigned(y), unsigned(fw), unsigned(fh));
    };
    Board board{p}; Volume store{board}; AssetCache assets{store, 4u << 20}; Diagnostics diagnostics; Renderer renderer{board, assets, diagnostics};
    if (!board.initialize(true).ok() || !renderer.initialize(8).ok()) { std::fprintf(stderr, "renderer init failed\n"); return 3; }
    renderer.entry_controls(ControlScheme::none, true);
    RuntimeConfig cfg; cfg.viewport.width = w; cfg.viewport.height = h; cfg.viewport.shape = shape; cfg.measurement_port = &renderer;
    cfg.registry = &generated_component_registry();
    cfg.capabilities["input_touch"] = touch_ready;
    cfg.capabilities["input_keyboard"] = keyboards.count() != 0;
    const char* host_target = std::getenv("SC_HOST_TARGET");
    cfg.capabilities["target_pi"] = sd && host_target && std::string_view(host_target) == "pi";
    cfg.capabilities["controller_recovery_local_setup"] = pi_target;
    const char* emulated_manifest = std::getenv("SC_PI_TEST_SOURCE_MANIFEST");
    const char* emulated_host = std::getenv("SC_HOST_EMULATED");
    const auto manifest_path = emulated_host && std::string_view(emulated_host) == "1" && emulated_manifest ?
        emulated_manifest : "/usr/share/smoothie-control/screen-sources.sha256";
    const auto screen_sources = cfg.capabilities["target_pi"] ? linux_host::ScreenSourceManifest::load(manifest_path)
        : linux_host::ScreenSourceManifest{};
    cfg.capabilities["verify_screen_sources"] = cfg.capabilities["target_pi"];
    Bytes theme_bytes; if (!theme_file.empty()) { if (!read_file(theme_file, theme_bytes)) { std::fprintf(stderr, "theme unreadable\n"); return 3; }
        auto decoded = decode_theme(theme_bytes, cfg.limits, theme_file); if (!decoded.ok) { std::fprintf(stderr, "theme: %s\n", decoded.error.message.c_str()); return 3; } cfg.theme = std::move(decoded.value); }
    // Register the initial typography before layout can measure the first screen.
    renderer.theme_tokens(cfg.theme);
    auto created = create_runtime(cfg); if (!created.ok) { std::fprintf(stderr, "runtime: %s\n", created.error.message.c_str()); return 3; }
    auto runtime = std::move(created.value);
    decltype(runtime) suspended_runtime;
    int pending_recovery_setup = 0;
    std::unique_ptr<linux_host::MachineWorker> machine;
    std::unique_ptr<linux_host::AudioWorker> audio;
    std::future<JsonValue::Object> audio_settings;
    std::optional<RequestKey> audio_test;
    std::string audio_player = "/usr/bin/aplay";
    const char* emulated = std::getenv("SC_HOST_EMULATED");
    const char* test_audio_player = std::getenv("SC_HOST_TEST_AUDIO_PLAYER");
    if (emulated && std::string_view(emulated) == "1" && test_audio_player) audio_player = test_audio_player;
    if (pi_target && sd && ::access(audio_player.c_str(), X_OK) == 0) {
        linux_host::PiAudioOutput output(sd->settings_directory());
        audio = std::make_unique<linux_host::AudioWorker>([audio_player, output](const AudioPcm& pcm, double gain,
                                                                        const std::atomic<bool>& cancelled) {
            const auto device = output.playback_device();
            if (device.empty()) return Result<void>::failure(sc_error("audio_unavailable", "Saved audio output unavailable"));
            return linux_host::play_with_aplay(pcm, gain, cancelled, audio_player, device);
        });
    }
    std::optional<ScError> machine_config_error;
    JsonValue::Object live_root;
    std::optional<linux_host::PiOrientation> orientation;
    bool rotated = false;
    if (pi_target && live_display) {
        orientation.emplace(sd->settings_directory());
        rotated = orientation->rotated();
        drm.half_turn(rotated);
        live_root["pi_orientation"] = orientation->state();
    }
    auto cancel_rotation = [&] {
        if (!orientation || !orientation->cancel()) return false;
        live_root["pi_orientation"] = orientation->state();
        return true;
    };
    std::optional<linux_host::PiBacklight> backlight;
    if (pi_target && live_display && emulated && std::string_view(emulated) == "0") {
        backlight.emplace();
        backlight->request(sd->saved_brightness());
        live_root["pi_brightness"] = "Checking display brightness…";
    } else if (pi_target) live_root["pi_brightness"] = "No physical backlight in the emulator";
    std::unique_ptr<linux_host::PiStorageWorker> storage;
    std::unique_ptr<linux_host::PiSystemSettingWorker> hostname, zone;
    std::optional<linux_host::TravelEditor> travel;
    if (pi_target && sd) travel.emplace(sd->settings_directory());
    if (pi_target) {
        storage = std::make_unique<linux_host::PiStorageWorker>();
        const bool started = storage->refresh();
        live_root["pi_storage"] = JsonValue::Object{{"type", started ? "pending" : "error"},
            {"message", started ? "Checking data storage…" : "Data storage check could not start."}};
        hostname = std::make_unique<linux_host::PiSystemSettingWorker>();
        zone = std::make_unique<linux_host::PiSystemSettingWorker>(
            linux_host::PiSystemSettingWorker::Request{}, linux_host::PiSystemSettingWorker::Field::zone);
        const bool zone_started = zone->check();
        live_root["pi_zone"] = JsonValue::Object{{"pending", zone_started}, {"observation_stale", true},
            {"error", zone_started ? "" : "Time zone check could not start."}};
        const bool hostname_started = hostname->check();
        live_root["pi_hostname"] = JsonValue::Object{{"pending", hostname_started}, {"observation_stale", true},
            {"error", hostname_started ? "" : "Hostname check could not start."}};
    }
    if (pi_target) live_root["pi_keyboard"] = JsonValue::Object{
        {"layout", keyboard_layout}, {"type", keyboard_config_error.empty() ? "ready" : "error"},
        {"message", keyboard_config_error}};
    std::future<Result<std::string>> keyboard_write;
    std::future<Result<linux_host::TouchIdentity>> touch_write;
    std::future<linux_host::TouchCandidates> touch_scan;
    std::future<std::unique_ptr<linux_host::EvdevInput>> touch_choice;
    std::vector<linux_host::TouchCandidate> touch_candidates;
    std::optional<linux_host::TouchChoiceOwner> touch_choice_owner;
    std::optional<linux_host::TouchIdentity> touch_choice_identity;
    std::string touch_message = touch_config_error;
    auto publish_touch_root = [&] {
        std::string device;
        if (touch.is_open()) if (const auto identity = touch.reconnect_identity()) {
            device = linux_host::bounded_touch_text(touch.name(), 60) + " · " +
                linux_host::bounded_touch_text(identity->physical, 80) + " · " + linux_host::bounded_touch_text(identity->unique, 32);
        }
        JsonValue::Array choices;
        for (const auto& choice : linux_host::display_touch_choices(touch_candidates)) {
            choices.emplace_back(JsonValue::Object{{"id", std::to_string(choices.size() + 1)},
                {"label", choice.label}, {"available", choice.available}});
        }
        live_root["pi_touch"] = JsonValue::Object{{"message", linux_host::touch_status_message(
                touch.is_open(), touch_selected, touch.awaiting_release(), touch.position_known(),
                touch.suppressed_contact(), touch.reconnect_identity().has_value(), touch_message)},
            {"device", std::move(device)}, {"can_save", touch.is_open() && touch.reconnect_identity().has_value() &&
                !touch_scan.valid() && !touch_choice.valid()},
            {"saving", touch_write.valid()}, {"scanning", touch_scan.valid() || touch_choice.valid()}, {"candidates", std::move(choices)}};
    };
    if (pi_target) publish_touch_root();
    U32 screen_runtime = 0;
    std::optional<MachineSnapshot> machine_snapshot;
    std::optional<linux_host::SavedMachineProfile> pending_profile;
    std::future<Result<linux_host::SavedMachineProfile>> profile_write;
    std::future<Result<void>> profile_check;
    bool applying_profile = false;
    // A failed Save may already have published a different record. Never
    // reconnect the old worker based on that record, even on a later tap.
    bool profile_save_required = false;
    std::optional<linux_host::PiProbePreferences> probe_preferences;
    linux_host::PiProbeExit probe_exit;
    std::optional<MachineProfile> probe_profile;
    std::string probe_owner;
    std::uint64_t probe_generation = 0;
    const bool environment_profile = std::getenv("SC_MACHINE_SERIAL") ||
        std::getenv("SC_MACHINE_HTTP_ORIGIN") || std::getenv("SC_MACHINE_GENERATION");
    auto activate_profile = [&](linux_host::SavedMachineProfile saved) {
        if (pi_target && sd) {
            if (!environment_profile) probe_profile = saved.config.profile;
            else probe_profile.reset();
            if (!probe_preferences) probe_preferences.emplace(sd->settings_directory());
            probe_preferences->select({});
            probe_preferences->session_only(0, nullptr);
            probe_owner.clear();
            probe_generation = 0;
            sd->probe_view(probe_exit.capture(*probe_preferences));
        }
        if (travel && !environment_profile) {
            travel->select(saved);
            live_root["pi_travel"] = travel->state();
        }
        const auto& profile = saved.config.profile;
        const bool network = profile.transport.kind == TransportConfig::Kind::http;
        std::string axes;
        for (const auto& axis : profile.axis_map) axes += axis.second;
        live_root.insert_or_assign("controller_profile", JsonValue::Object{
            {"generation", profile.firmware_generation == MachineProfile::Generation::v1 ? "v1" : "v2"},
            {"endpoint", network ? profile.transport.base_url : profile.transport.port_id.value_or("")},
            {"baud", network ? "" : std::to_string(profile.transport.baud_rate)},
            {"usb_serial", saved.expected_usb_serial.value_or("")},
            {"installation_id", saved.expected_installation_id.value_or("")},
            {"firmware_version", profile.firmware_version.value_or("")},
            {"axes", axes},
            {"observe_endstops", saved.enabled("query.endstops") ? "on" : "off"},
            {"allow_job_pause", saved.enabled("job.pause") ? "on" : "off"},
            {"allow_job_cancel", saved.enabled("job.cancel") ? "on" : "off"},
            {"allow_software_stop", saved.enabled("stop") ? "on" : "off"},
            {"transport", network ? "HTTP" : "Serial"}});
        live_root.insert_or_assign("controller_connection_enabled", true);
        machine_config_error.reset();
        live_root.erase("controller_profile_error");
        machine = std::make_unique<linux_host::MachineWorker>(
            std::move(saved.config), std::move(saved.expected_usb_serial),
            std::move(saved.expected_installation_id),
            pi_target ? std::optional<std::string>(sd->settings_directory()) : std::nullopt);
    };
    std::optional<linux_host::SavedMachineProfile> boot_profile;
    if (sd) {
        auto configured = configured_machine(*sd);
        if (configured.ok && configured.value) {
            // Opening a serial device can reset a controller. A broken screen
            // must reach storage recovery without starting the transport.
            if (pi_target) boot_profile = std::move(*configured.value);
            else activate_profile(std::move(*configured.value));
        } else if (!configured.ok) {
            machine_config_error = std::move(configured.error);
            std::fprintf(stderr, "machine configuration: %s\n", machine_config_error->code.c_str());
            machine_snapshot.emplace();
            machine_snapshot->connection_state = MachineSnapshot::ConnectionState::error;
        }
    }
    struct PreparedInterface {
        linux_host::InterfaceTrial trial;
        std::unique_ptr<AssetCache> images;
    };
    std::optional<PreparedInterface> pending_switch;
    std::uint64_t now = 1; unsigned appliance_denials = 0, frame_no = 0, reads = 0, failed_reads = 0, missing_assets = 0; std::optional<RenderFrame> last; RenderFrame current_frame;
    if (machine_config_error) {
        live_root.emplace("controller_profile_error", machine_config_error->message);
        live_root.emplace("controller_identity", JsonValue::Object{
            {"status", "unavailable"}, {"error", machine_config_error->code}});
    }
    linux_host::PanelCommand startup, panel_diagnostics;
    using ExitReview = linux_host::PanelExitReview;
    std::optional<ExitReview> exit_review;
    using ConnectionReview = linux_host::ConnectionReview;
    std::optional<ConnectionReview> connection_review;
    std::optional<ConnectionReview> approved_switch;
    auto clear_connection_review = [&] {
        connection_review.reset();
        const bool message = live_root.erase("profile_review_message") != 0;
        return live_root.erase("profile_review_action") != 0 || message;
    };
    auto clear_exit_review = [&] {
        exit_review.reset();
        const bool desktop = live_root.erase("pi_desktop_review") != 0;
        return live_root.erase("pi_power_review") != 0 || desktop;
    };
    if (pi_target) {
        const bool started = startup.startup("pi_startup.check");
        live_root["pi_startup"] = JsonValue::Object{{"pending", started},
            {"error", started ? "" : "Startup mode unavailable"}};
    }
    using ProgramRecord = linux_host::PiProgramRecord;
    std::future<std::string> storage_check;
    std::future<linux_host::SdHost::ScreenCheck> screen_check;
    linux_host::PiPackInstall pack_install;
    auto retire_pack = [&] {
        if (!live_root.count("pi_pack")) return false;
        pack_install.retire();
        live_root.erase("pi_pack");
        return true;
    };
    std::future<linux_host::SerialScanResult> serial_scan;
    std::optional<U32> serial_scan_owner;
    U32 serial_scan_runtime = 0;
    auto retire_serial_scan = [&](std::optional<U32> screen) {
        if (!serial_scan_owner || (screen_runtime == serial_scan_runtime && screen == serial_scan_owner))
            return false;
        serial_scan_owner.reset();
        live_root.erase("serial_scan_result");
        live_root.erase("serial_scan_choice");
        live_root.erase("serial_scan_busy");
        return true;
    };
    std::string unresolved_request;
    auto show_program_record = [&](std::string value) {
        unresolved_request = std::move(value);
        live_root["program_recovery"] = ProgramRecord::status(unresolved_request);
    };
    if (pi_target) show_program_record(ProgramRecord(sd->settings_directory()).read());
    linux_host::PanelCommand program_review;
    linux_host::PanelCommand media_scan;
    linux_host::PanelCommand media_import;
    // Screen instance IDs belong to one runtime. Interface switching clears this owner.
    std::optional<U32> program_review_owner;
    std::shared_ptr<std::atomic_bool> transfer_consent;
    std::optional<std::uint64_t> verified_transfer_generation;
    std::uint64_t observed_controller_generation = 0;
    const auto reviewed_media = [&](const JsonValue::Object& review)
        -> std::optional<linux_host::MachineWorker::SelectionRequest::ControllerMedia> {
        const auto imported = live_root.find("program_media_import");
        if (imported == live_root.end()) return {};
        const auto* source = get(imported->second, "mounted_source");
        const auto* imported_digest = get(imported->second, "sha256");
        const auto* imported_size = get(imported->second, "bytes");
        const auto digest = review.find("program_sha256");
        const auto size = review.find("program_bytes");
        if (!source || !imported_digest || !imported_size || digest == review.end() || size == review.end())
            return {};
        const auto* copied_sha = std::get_if<std::string>(&imported_digest->data);
        const auto* reviewed_sha = std::get_if<std::string>(&digest->second.data);
        const auto* copied_bytes = std::get_if<double>(&imported_size->data);
        const auto* reviewed_bytes = std::get_if<double>(&size->second.data);
        if (!copied_sha || !reviewed_sha || *copied_sha != *reviewed_sha ||
            !copied_bytes || !reviewed_bytes || *copied_bytes != *reviewed_bytes) return {};
        const auto* mount = get(*source, "mount");
        const auto* path = get(*source, "relative_path");
        const auto* mount_name = mount ? std::get_if<std::string>(&mount->data) : nullptr;
        const auto* relative = path ? std::get_if<std::string>(&path->data) : nullptr;
        const auto filename = review.find("filename");
        const auto* reviewed_name = filename == review.end() ? nullptr : std::get_if<std::string>(&filename->second.data);
        if (!mount_name || !relative || !reviewed_name ||
            relative->substr(relative->find_last_of('/') + 1) != *reviewed_name) return {};
        return linux_host::MachineWorker::SelectionRequest::ControllerMedia{*mount_name, *relative};
    };
    const std::string retired_transfer_message =
        "Controller connection changed. Check controller storage before retrying.";
    auto clear_program_transfer = [&] {
        if (transfer_consent) transfer_consent->store(false);
        transfer_consent.reset();
        verified_transfer_generation.reset();
        live_root.erase("program_transfer");
    };
    auto retire_program_review = [&] {
        const bool interrupted = !!transfer_consent;
        const auto previous = live_root.find("program_transfer");
        const auto* type = previous == live_root.end() ? nullptr : get(previous->second, "type");
        const auto* status = type ? std::get_if<std::string>(&type->data) : nullptr;
        const bool uncertain = status && *status == "uncertain";
        program_review_owner.reset();
        if (!uncertain || interrupted) clear_program_transfer();
        if (interrupted)
            live_root.insert_or_assign("program_transfer", JsonValue::Object{
                {"type", "uncertain"},
                {"message", "Program request interrupted. Check controller storage before another review."}});
        live_root.erase("program_review");
    };
    auto refresh_program_library = [&] {
        retire_program_review();
        auto library = sd->program_library_root();
        auto& fields = std::get<JsonValue::Object>(library.data);
        live_root.insert_or_assign("program_library", std::move(fields.at("program_library")));
    };
    linux_host::PiRequestFeedback request_feedback;
    using InputClock = std::chrono::steady_clock;
    linux_host::PiScreenActivation screen_activation;
    std::optional<RequestKey> active_dialog;
    std::optional<DialogResult> dialog_result;
    struct ProbePrompt {
        linux_host::PiProbePreferences::Review review;
        linux_host::PiProbePrompt authority;
    };
    std::optional<ProbePrompt> probe_prompt;
    std::optional<JsonValue> probe_answer;
    auto retire_probe_prompt = [&] {
        if (!probe_prompt) return;
        probe_prompt.reset();
        if (!probe_answer) renderer.cancel_dialog();
        probe_answer.reset();
        last = current_frame;
    };
    auto verified_probe_owner = [&]() -> std::string {
        if (!probe_preferences || !probe_profile || !machine || !machine_snapshot || !machine_snapshot->tool ||
            applying_profile || pending_profile || profile_write.valid() || profile_save_required ||
            suspended_runtime || machine_config_error) return {};
        const auto binding = machine->probe_binding(observed_controller_generation, *machine_snapshot);
        if (!binding) return {};
        const auto identity = linux_host::probe_preference_identity(
            *machine_snapshot, *probe_profile, *binding, observed_controller_generation);
        return identity ? sha256_hex(reinterpret_cast<const uint8_t*>(identity->data()), identity->size()) : std::string{};
    };
    auto can_change_setup_interface = [&] {
        return !machine && !machine_config_error && !pending_profile && !applying_profile &&
            !profile_write.valid() && !environment_profile && !transfer_consent && !startup.pending();
    };
    auto rotation_available = [&] {
        return !profile_write.valid() && !applying_profile && !transfer_consent && !startup.pending() &&
            !renderer.alarm_overlay_visible() && !pending_profile && !connection_review &&
            linux_host::allows_display_trial(bool(machine), live_root, machine_snapshot);
    };
    auto load_frame_assets = [&](const RenderFrame& frame, const std::string& iface, AssetCache& cache) {
        unsigned missing = 0;
        std::set<std::pair<std::string,std::string>> seen;
        std::vector<std::shared_ptr<AssetCache::Entry>> pinned;
        auto want = [&](const AssetReference& ref) {
            if (!seen.emplace(ref.interface_id, ref.path).second) return;
            if (auto cached = cache.find(ref)) { pinned.push_back(std::move(cached)); return; }
            Bytes bytes;
            std::string rel = ref.path;
            while (!rel.empty() && rel.front() == '/') rel.erase(0, 1);
            if (!(sd ? sd->read(ref.interface_id, ref.path, bytes) : read_file(dir + "/" + rel, bytes))) {
                ++missing;
                return;
            }
            std::shared_ptr<AssetCache::Entry> entry;
            const auto digest = sha256_hex(bytes.data(), bytes.size());
            const auto st = cache.ingest(ref, digest, std::move(bytes), entry);
            if (!st.ok()) {
                ++missing;
                std::fprintf(stderr, "asset %s: %s %s\n", ref.path.c_str(), st.code.c_str(), st.message.c_str());
            } else pinned.push_back(std::move(entry));
        };
        for (const auto& node : frame.nodes) {
            if (node.asset) want(*node.asset);
            for (const auto& draw : node.draw)
                if (draw.kind == DrawPrimitive::Kind::image) want({iface, draw.asset});
        }
        return missing;
    };
    std::map<std::string, linux_host::OperatorPresentations> presentations;
    auto read_screen_content = [&](const std::string& id, const std::string& path, Bytes& bytes) {
        if (!sd->read(id, path, bytes)) return false;
        if (!pi_target || (path != "job.yaml" && path != "run-cnc.yaml" &&
            path != "run-printer.yaml" && path != "run-laser.yaml" &&
            path != "shared/machine-v1/common/stop.yaml" &&
            path != "shared/machine-v1/common/cancel-confirm.yaml")) return true;
        const auto location = interface_content_path(id, path);
        if (!location || location->root != ContentRoot::sd) return true;
        const auto digest = screen_source_sha256(bytes);
        if (!presentations.count(digest) && screen_sources.matches(location->relative, digest)) {
            const auto definition = decode_screen(bytes, cfg.limits, path, cfg.registry);
            if (definition.ok) presentations.try_emplace(digest, definition.value);
        }
        return true;
    };
    auto trial_interface = [&](const linux_host::InterfaceStart& target) -> std::optional<PreparedInterface> {
#ifdef SC_PI_PLUGIN_RUNNER
        // Never replace a connected machine's controls with the diagnostic
        // guest. Initial boot may still be reading the startup service state.
        if (pi_target && target.interface_id == "sd:plugin-hello" &&
            (machine || boot_profile || machine_config_error || environment_profile || pending_profile ||
             applying_profile || profile_write.valid() || transfer_consent)) return {};
#endif
        auto candidate = cfg;
        candidate.theme = target.theme;
        renderer.theme_tokens(candidate.theme);
        auto trial = linux_host::prepare_interface(candidate, {target.interface_id, target.entry_screen, {}},
            now, [&](const std::string& path, Bytes& bytes) {
                ++reads;
                return read_screen_content(target.interface_id, path, bytes);
            }, machine_snapshot ? &*machine_snapshot : nullptr);
        renderer.theme_tokens(cfg.theme);
        if (!trial) return {};
        // Retain the checked pixels through publication even if the media changes.
        auto images = std::make_unique<AssetCache>(store, 4u << 20);
        for (const auto& effect : trial->effects) {
            const auto* render = std::get_if<Render>(&effect);
            if (render && load_frame_assets(render->frame(), target.interface_id, *images)) return {};
        }
        return PreparedInterface{std::move(*trial), std::move(images)};
    };
    struct ProfileOwner {
        U32 runtime;
        U32 screen;
        std::uint64_t generation;
        InputClock::time_point started;
        std::optional<RequestKey> retry;
        bool retired = false;
    };
    std::optional<ProfileOwner> profile_owner;
    auto check_connection_profile = [&](U32 screen, std::optional<RequestKey> retry) {
        if (!sd || applying_profile || profile_write.valid() || profile_check.valid()) return false;
        try {
            profile_check = std::async(std::launch::async,
                [host = sd] { return host->verify_saved_machine_profile(); });
        } catch (const std::system_error&) {
            return false;
        }
        profile_owner = ProfileOwner{screen_runtime, screen, observed_controller_generation, InputClock::now(), retry};
        applying_profile = true;
        live_root.insert_or_assign("controller_profile_applying", true);
        return true;
    };
#ifdef SC_PI_PLUGIN_RUNNER
    linux_host::PanelPlugin panel_plugin;
    bool plugin_canceled = false;
    std::size_t plugin_launches = 0;
    auto plugin_allowed = [&] {
        return pi_target && sd && !suspended_runtime && can_change_setup_interface() &&
               !active_dialog && !renderer.alarm_overlay_visible() && !connection_review;
    };
#endif
    auto drain = [&](std::vector<CoreEffect> effects, std::optional<U32> physical_screen = {},
                     std::optional<InputClock::time_point> activation_at = {}, bool input_dispatch = false) {
        std::deque<CoreEffect> queue(effects.begin(), effects.end());
        auto input_effects = queue.size();
        while (!queue.empty()) {
            const bool from_input_dispatch = input_dispatch && input_effects != 0;
            if (input_effects != 0) --input_effects;
            CoreEffect e = std::move(queue.front()); queue.pop_front();
            if (auto* r = std::get_if<ReadContent>(&e)) {
                ++reads; Bytes bytes; std::string rel = r->path; while (!rel.empty() && rel[0] == '/') rel.erase(0, 1);
                CoreEvent ev; ev.now_ms = ++now;
                const bool setup_content = !suspended_runtime ||
                    rel == "shared/device-v1/responsive/pi-recovery-setup.yaml" ||
                    rel == "shared/device-v1/responsive/pi-first-boot.yaml" ||
                    rel == "shared/device-v1/responsive/controller-profile.yaml" ||
                    rel == "shared/device-v1/responsive/input-capabilities.yaml" ||
                    rel == "shared/device-v1/responsive/display-settings.yaml" ||
                    rel == "shared/device-v1/responsive/pi-orientation.yaml" ||
                    rel == "shared/device-v1/responsive/wifi.yaml" ||
                    rel == "shared/device-v1/responsive/wifi-networks.yaml" ||
                    rel == "shared/device-v1/responsive/ethernet.yaml" ||
                    rel == "shared/device-v1/responsive/pi-diagnostics.yaml" ||
                    rel == "shared/device-v1/responsive/pi-audio.yaml" ||
                    rel == "shared/device-v1/responsive/pi-data-storage.yaml" ||
                    rel == "shared/device-v1/responsive/storage.yaml" ||
                    rel == "shared/device-v1/responsive/interfaces.yaml" ||
                    rel == "shared/device-v1/responsive/pi-startup.yaml" ||
                    rel == "shared/device-v1/responsive/pi-zone.yaml" ||
                    rel == "shared/device-v1/responsive/pi-hostname.yaml" ||
                    rel == "shared/device-v1/responsive/pi-travel.yaml" ||
                    rel == "shared/device-v1/responsive/raspberry-login.yaml" ||
                    rel == "stop.yaml" || rel == "shared/machine-v1/common/stop.yaml";
                if (setup_content && (sd ? read_screen_content(r->interface_id, r->path, bytes) : read_file(dir + "/" + rel, bytes))) ev.data = ContentLoaded{r->key, r->path, std::move(bytes)};
                else { ++failed_reads; ev.data = ContentFailed{r->key, sc_error("not_found", rel)}; }
                auto res = runtime->dispatch(ev); if (res.ok) for (auto& x : res.value) queue.push_back(std::move(x));
                else std::fprintf(stderr, "dispatch: %s %s\n", res.error.code.c_str(), res.error.message.c_str());
            } else if (auto* r = std::get_if<Render>(&e)) {
                if (current_frame.screen_instance_id != r->frame().screen_instance_id) {
                    retire_probe_prompt();
                    if (sd && pi_target) sd->gestures().cancel();
                    if (machine) machine->revoke_operator_requests();
                    const bool retired_pack = retire_pack();
                    const bool retired_scan = retire_serial_scan(r->frame().screen_instance_id);
                    const bool retired_read = request_feedback.leave_configuration(live_root);
                    const bool retired_connection = clear_connection_review();
                    const bool retired_rotation = cancel_rotation();
                    approved_switch.reset();
                    if (profile_owner) profile_owner->retired = true;
                    if (clear_exit_review() || retired_pack || retired_scan || retired_read || retired_connection || retired_rotation) {
                        auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (update.ok) for (auto& effect : update.value) queue.push_back(std::move(effect));
                    }
                    touch_choice_owner.reset();
                    if (travel && travel->cancel_review()) {
                        live_root["pi_travel"] = travel->state();
                        auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (update.ok) for (auto& effect : update.value) queue.push_back(std::move(effect));
                    }
                    if (sd && sd->retire_network_confirmation()) {
                        if (auto network = sd->network_root()) {
                            auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"network", std::move(*network), {}}});
                            if (update.ok) for (auto& effect : update.value) queue.push_back(std::move(effect));
                        }
                    }
                }
                current_frame = r->frame();
                last = std::move(r->frame());
            }
            else if (auto* w = std::get_if<SettingWrite>(&e)) {   // set_setting: the settings service persists it and replies with the authoritative root
                if (pi_target && (w->key == "probe" || w->key.rfind("probe.", 0) == 0)) {
                    // The core emits a draft on each field edit. Only a separate
                    // physical decision in the native dialog may publish it.
                    const auto active = runtime->get_snapshot();
                    if (w->key != "probe.save" || w->origin || w->direct_activation) {
                        // Authored set_setting effects optimistically modify the
                        // root. Never leave a fabricated owner or Saved badge.
                        auto rejected = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings",
                            sd->settings_root(active.interface_id.value_or("")), {{w->key, "probe_settings_reserved"}}}});
                        if (rejected.ok) for (auto& effect : rejected.value) queue.push_back(std::move(effect));
                        continue;
                    }
                    const auto source = active.interface_id && active.screen_path ?
                        interface_content_path(*active.interface_id, *active.screen_path) : std::nullopt;
                    if (!from_input_dispatch || !active.screen_instance_id ||
                        active.screen_instance_id != current_frame.screen_instance_id ||
                        !source || source->root != ContentRoot::sd || !active.screen_source_sha256 ||
                        !screen_sources.matches(source->relative, *active.screen_source_sha256) ||
                        active_dialog || probe_prompt || startup.pending() || renderer.alarm_overlay_visible() ||
                        probe_owner.empty() || probe_generation != observed_controller_generation ||
                        probe_owner != verified_probe_owner()) continue;
                    auto review = probe_preferences->prepare(w->value, *active.screen_path,
                        static_cast<unsigned>(*machine_snapshot->tool->value));
                    if (!review) continue;
                    auto opened = renderer.show_dialog(std::move(review->dialog),
                        [&](std::string, JsonValue answer) {
                            if (probe_prompt) probe_answer = std::move(answer);
                        });
                    if (opened.ok()) {
                        probe_prompt = ProbePrompt{std::move(*review),
                            {screen_runtime, active, probe_generation, InputClock::now()}};
                        last = current_frame;
                    }
                    continue;
                }
                const bool setup_choice = suspended_runtime && w->key == "interface.select";
                if (pi_target && !suspended_runtime && w->key == "interface.select") {
                    const auto active = runtime->get_snapshot();
                    if (!from_input_dispatch || applying_profile || profile_write.valid() || transfer_consent ||
                        !linux_host::direct_interface_choice(*w, active.session_id, current_frame, active.screen_instance_id)) {
                        auto rejected = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings",
                            sd->settings_root(active.interface_id.value_or("")), {{w->key, "operator_activation_required"}}}});
                        if (rejected.ok) for (auto& effect : rejected.value) queue.push_back(std::move(effect));
                        continue;
                    }
                }
                if (pi_target && (setup_choice || w->key == "program_library.inspected" || w->key == "program_library.cancel_upload" ||
                    w->key == "ethernet.mode" || w->key == "pi_login.disable" || w->key == "pi_login.password" ||
                    w->key == "controller_profile.confirm" || w->key == "controller_profile.keep" ||
                    w->key == "controller_profile.scan" || w->key == "controller_profile.save" || w->key == "controller_profile.connection" ||
                    w->key == "network.connect" || w->key == "network.disconnect" || w->key == "network.forget" || w->key == "wifi.enabled" ||
                    w->key == "pi_keyboard.layout" || w->key == "pi_touch.remember" || w->key == "pi_touch.scan" || w->key == "pi_touch.select" ||
                    w->key.rfind("pi_startup.", 0) == 0 || w->key.rfind("pi_orientation.", 0) == 0 ||
                    w->key == "pi_audio.refresh" || w->key == "pi_audio.apply" ||
                    w->key.rfind("pi_travel.", 0) == 0 ||
                    w->key == "pi_zone.check" || w->key == "pi_zone.apply" ||
                    w->key.rfind("pi_pack.", 0) == 0 || w->key == "storage.recheck" || w->key == "pi_diagnostics.refresh" || w->key == "pi_storage.refresh" || w->key == "pi_hostname.check" || w->key == "pi_hostname.apply")) {
                    const auto active = runtime->get_snapshot();
                    const auto source = active.interface_id && active.screen_path ?
                        interface_content_path(*active.interface_id, *active.screen_path) : std::nullopt;
                    const bool setup_row = setup_choice && source &&
                        source->relative == "data/screens/src/shared/device-v1/responsive/interfaces.yaml";
                    if ((setup_choice && (!can_change_setup_interface() || screen_check.valid() || pack_install.pending())) ||
                        !from_input_dispatch || !physical_screen || !activation_at ||
                        active.screen_instance_id != physical_screen || current_frame.screen_instance_id != physical_screen ||
                        !source || source->root != ContentRoot::sd || !active.screen_source_sha256 ||
                        !screen_sources.matches(source->relative, *active.screen_source_sha256) ||
                        (setup_row ? (!sd->matches_interface_row(*w) ||
                             !linux_host::direct_interface_choice(*w, active.session_id, current_frame, physical_screen)) :
                             !linux_host::approved_appliance_setting_control(source->relative, *w, active.session_id, current_frame))) {
                        ++appliance_denials;
                        if (from_input_dispatch && !active_dialog) {
                            const auto* name = w->key == "pi_hostname.apply" ? std::get_if<std::string>(&w->value.data) : nullptr;
                            const char* message = name && !linux_host::valid_pi_hostname(*name) ?
                                "Hostname not changed. Use 1 to 32 letters, digits or inner hyphens." :
                                "The setting was not changed. Open the device settings and try again.";
                            DialogDefinition dialog{"pi_setting_activation_error", message, {{"ok", "OK"}}, true, {}};
                            if (renderer.show_dialog(std::move(dialog), [](std::string, JsonValue) {}).ok())
                                last = current_frame;
                        }
                        auto rejected = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings",
                            sd->settings_root(active.interface_id.value_or("")), {{w->key, "operator_activation_required"}}}});
                        if (rejected.ok) for (auto& effect : rejected.value) queue.push_back(std::move(effect));
                        continue;
                    }
                }
                if (pi_target && w->key == "program_library.cancel_upload") {
                    const auto transfer = live_root.find("program_transfer");
                    const auto* upload = transfer == live_root.end() ? nullptr : get(transfer->second, "upload");
                    if (!from_input_dispatch || !transfer_consent || !upload ||
                        !std::holds_alternative<bool>(upload->data) || !std::get<bool>(upload->data) ||
                        program_review_owner != runtime->get_snapshot().screen_instance_id) continue;
                    retire_program_review();
                    auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (update.ok) for (auto& effect : update.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "program_library.inspected") {
                    if (transfer_consent || storage_check.valid() || unresolved_request.empty()) continue;
                    retire_program_review();
                    storage_check = std::async(std::launch::async,
                        [path = sd->settings_directory(), reviewed = unresolved_request] {
                            return ProgramRecord(path).inspect_or_refresh(reviewed);
                        });
                    live_root["program_recovery"] = JsonValue::Object{
                        {"blocked", true}, {"message", "Recording inspection…"}};
                    auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (update.ok) for (auto& effect : update.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "pi_recovery.setup") {
                    const bool disconnected_alarm = machine_snapshot && renderer.alarm_overlay_visible() &&
                        linux_host::disconnected_alarm_controls(current_frame, machine_snapshot->connection_state);
                    const bool recovery_setup = runtime->get_snapshot().screen_id == "system_connection_recovery" &&
                        linux_host::unique_enabled_button(current_frame, "open_controller_setup");
                    const auto* requested = std::get_if<bool>(&w->value.data);
                    if (requested && *requested && !suspended_runtime && from_input_dispatch &&
                        (recovery_setup || disconnected_alarm))
                        pending_recovery_setup = 1;
                    continue;
                }
                if (pi_target && w->key == "pi_recovery.exit") {
                    if (suspended_runtime && runtime->get_snapshot().screen_id == "pi_recovery_setup")
                        pending_recovery_setup = -1;
                    continue;
                }
                if (pi_target && w->key.rfind("pi_travel.", 0) == 0) {
                    if (travel) {
                        if (w->key == "pi_travel.refresh") travel->refresh();
                        else if (w->key == "pi_travel.cancel" || applying_profile || pending_profile || profile_write.valid())
                            travel->cancel_review();
                        else if (const auto* form = std::get_if<std::string>(&w->value.data)) {
                            if (w->key == "pi_travel.review") travel->review(*form);
                            else if (w->key == "pi_travel.save") travel->commit(*form);
                        }
                        live_root["pi_travel"] = travel->state();
                        auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    }
                    continue;
                }
                if (pi_target && w->key.rfind("pi_orientation.", 0) == 0) {
                    if (orientation && activation_at) {
                        orientation->request(w->key, *activation_at, InputClock::now(), rotation_available());
                        live_root["pi_orientation"] = orientation->state();
                        auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    }
                    continue;
                }
                if (pi_target && w->key.rfind("pi_startup.", 0) == 0) {
                    if (startup.pending()) continue;
                    const bool power = w->key == "pi_startup.power_review" || w->key == "pi_startup.poweroff";
                    const auto action = power ? ExitReview::Action::shutdown : ExitReview::Action::desktop;
                    const bool leaving = w->key == "pi_startup.exit" || w->key == "pi_startup.poweroff";
                    const bool review = w->key == "pi_startup.review" || w->key == "pi_startup.power_review";
                    const auto* probe_block = (leaving || review) ? probe_exit.warning(probe_preferences) : nullptr;
                    const bool busy = pack_install.pending() || (orientation && orientation->pending()) || profile_write.valid() || applying_profile || transfer_consent ||
                        storage_check.valid() || media_import.pending() || program_review.pending() || keyboard_write.valid() ||
                        touch_write.valid() || touch_choice.valid() || pending_switch.has_value() ||
                        (sd && sd->network_change_pending()) || (hostname && hostname->pending()) ||
                        audio_settings.valid() || (travel && travel->pending()) || (zone && zone->pending()) || probe_block;
                    const auto pressed = std::chrono::steady_clock::now();
                    const bool confirmed = exit_review && activation_at && exit_review->allows(action, *activation_at, pressed);
                    clear_exit_review();
                    const bool denied = (leaving || review) &&
                        (machine || machine_config_error || pending_profile || busy || !live_display);
                    if (review && !denied) {
                        exit_review = ExitReview{action, pressed};
                        live_root[power ? "pi_power_review" : "pi_desktop_review"] = true;
                    } else {
                        const bool expired = leaving && !confirmed;
                        const bool started = !denied && !expired && startup.startup(w->key);
                        live_root["pi_startup"] = JsonValue::Object{{"pending", started},
                            {"error", probe_block ? probe_block :
                                denied ? "Leaving requires a live panel with no controller profile or pending task." :
                                expired ? "Review again before confirming." :
                                started ? "" : "Could not start the panel request."}};
                    }
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && sd && (w->key == "pi_audio.refresh" || w->key == "pi_audio.apply")) {
                    if (audio_settings.valid() || audio_test) continue;
                    live_root.erase("pi_audio_test");
                    std::optional<std::string> requested;
                    if (w->key == "pi_audio.apply") requested = std::get<std::string>(w->value.data);
                    try {
                        audio_settings = std::async(std::launch::async, [path = sd->settings_directory(), requested] {
                            return linux_host::PiAudioOutput(path).inspect(requested);
                        });
                        live_root["pi_audio"] = JsonValue::Object{{"pending", true}, {"status", "Checking audio output…"}};
                    } catch (...) {
                        live_root["pi_audio"] = JsonValue::Object{{"status", "Audio settings unavailable."}};
                    }
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "pi_diagnostics.refresh") {
                    if (panel_diagnostics.pending()) continue;
                    const bool started = panel_diagnostics.diagnostics();
                    live_root["pi_diagnostics"] = JsonValue::Object{{"pending", started},
                        {"status", started ? "Checking panel…" : "Could not start diagnostics."}};
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && (w->key == "pi_pack.review" || w->key == "pi_pack.install" ||
                                  w->key == "pi_pack.cancel")) {
                    if (w->key == "pi_pack.cancel") {
                        pack_install.retire();
                        live_root["pi_pack"] = pack_install.state();
                    } else if (screen_check.valid() || pack_install.pending()) {
                        continue;
                    } else if (!rotation_available() || machine_config_error ||
                               pending_switch || active_dialog || (orientation && orientation->pending())) {
                        pack_install.retire();
                        live_root["pi_pack"] = JsonValue::Object{{"message", "Finish setup and disconnect the controller before installing."}};
                    } else {
                        if (!pack_install.begin(sd->content_root(), screen_runtime, *physical_screen,
                                                w->key == "pi_pack.install", *activation_at)) continue;
                        live_root["pi_pack"] = pack_install.state();
                    }
                    auto refreshed = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (refreshed.ok) for (auto& effect : refreshed.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "storage.recheck") {
                    if (screen_check.valid() || pack_install.pending()) continue;
                    retire_pack();
                    try {
                        screen_check = sd->recheck_screens(screen_sources);
                        live_root["screen_check_status"] = "Checking packaged screen files…";
                    } catch (...) {
                        live_root["screen_check_status"] = "Screen check could not start";
                    }
                    live_root["screen_check_busy"] = screen_check.valid();
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "pi_storage.refresh") {
                    const bool started = storage && storage->refresh();
                    live_root["pi_storage"] = JsonValue::Object{{"type", started ? "pending" : "error"},
                        {"message", started ? "Checking data storage…" : "Data storage check could not start."}};
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && (w->key == "pi_hostname.check" || w->key == "pi_hostname.apply" ||
                                  w->key == "pi_zone.check" || w->key == "pi_zone.apply")) {
                    const bool is_zone = w->key.rfind("pi_zone.", 0) == 0;
                    auto& worker = is_zone ? zone : hostname;
                    const bool applying = w->key == "pi_hostname.apply" || w->key == "pi_zone.apply";
                    const auto* name = std::get_if<std::string>(&w->value.data);
                    const bool started = worker && (applying ? name && worker->apply(*name) : worker->check());
                    live_root[is_zone ? "pi_zone" : "pi_hostname"] = JsonValue::Object{{"pending", started}, {"applying", applying},
                        {"observation_stale", true}, {"error", started ? "" : is_zone ? "Time zone request could not start." : "Hostname request could not start."}};
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "pi_keyboard.layout") {
                    const auto* requested = std::get_if<std::string>(&w->value.data);
                    std::string error;
                    if (!requested || (*requested != "us" && *requested != "fr")) error = "Choose a supported keyboard layout";
                    else if (keyboard_write.valid()) error = "Keyboard layout is being saved";
                    else {
                        try {
                            keyboard_write = std::async(std::launch::async,
                                [host = sd, layout = *requested] { return host->save_keyboard_layout(layout); });
                        } catch (const std::system_error&) { error = "Could not start keyboard layout save"; }
                    }
                    live_root["pi_keyboard"] = JsonValue::Object{{"layout", keyboard_layout},
                        {"type", error.empty() ? "saving" : "error"},
                        {"message", error.empty() ? "Saving keyboard layout…" : error}};
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "pi_touch.scan") {
                    if (touch_scan.valid() || touch_choice.valid() || touch_write.valid()) touch_message = "Touchscreen setup is busy.";
                    else {
                        touch_candidates.clear();
                        try {
                            touch_scan = std::async(std::launch::async, [] { return linux_host::EvdevInput::discover("/dev/input"); });
                            touch_message = "Looking for touchscreens…";
                        } catch (const std::system_error&) { touch_message = "Could not start touchscreen discovery."; }
                    }
                    publish_touch_root();
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "pi_touch.select") {
                    const auto* number = std::get_if<double>(&w->value.data);
                    const auto index = number && *number >= 0 && *number < 32 && std::trunc(*number) == *number ?
                        static_cast<std::size_t>(*number) : touch_candidates.size();
                    std::vector<linux_host::TouchIdentity> identities;
                    for (const auto& candidate : touch_candidates) identities.push_back(candidate.identity);
                    if (touch_scan.valid() || touch_choice.valid() || touch_write.valid()) touch_message = "Touchscreen setup is busy.";
                    else if (index >= touch_candidates.size() ||
                             linux_host::unique_touch_identity(touch_candidates[index].identity, identities) != static_cast<int>(index))
                        touch_message = "That touchscreen cannot be uniquely identified. Scan again.";
                    else {
                        try {
                            touch_choice_identity = touch_candidates[index].identity;
                            touch_choice_owner = linux_host::TouchChoiceOwner{screen_runtime, runtime->get_snapshot().session_id, *physical_screen};
                            touch_choice = std::async(std::launch::async, [identity = *touch_choice_identity, width = int(surface_width), height = int(h)] {
                                return linux_host::EvdevInput::find_reconnection(identity, "/dev/input", width, height);
                            });
                            touch_message = "Checking touchscreen…";
                        } catch (const std::system_error&) {
                            touch_choice_identity.reset(); touch_choice_owner.reset();
                            touch_message = "Could not check the touchscreen.";
                        }
                    }
                    publish_touch_root();
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (pi_target && w->key == "pi_touch.remember") {
                    const auto identity = touch.reconnect_identity();
                    if (!touch.is_open() || !identity) touch_message = "The touchscreen has no stable identity to save.";
                    else if (touch_write.valid() || touch_scan.valid() || touch_choice.valid()) touch_message = "Touchscreen setup is busy.";
                    else {
                        try {
                            touch_write = std::async(std::launch::async,
                                [host = sd, selected = *identity] { return host->save_touch_identity(selected); });
                            touch_message = "Saving touchscreen selection…";
                        } catch (const std::system_error&) { touch_message = "Could not start touchscreen selection save."; }
                    }
                    publish_touch_root();
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && pi_target && w->key == "controller_profile.scan") {
                    if (serial_scan.valid()) continue;
                    live_root.erase("serial_scan_choice");
                    serial_scan_owner = physical_screen;
                    serial_scan_runtime = screen_runtime;
                    try {
                        serial_scan = std::async(std::launch::async, linux_host::scan_serial_ports);
                        live_root["serial_scan_result"] = "Scanning serial ports…";
                    } catch (const std::system_error&) {
                        live_root["serial_scan_result"] = "Serial scan unavailable";
                    }
                    live_root["serial_scan_busy"] = serial_scan.valid();
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && pi_target && (w->key == "controller_profile.connection" ||
                    w->key == "controller_profile.confirm" || w->key == "controller_profile.keep")) {
                    const auto* enabled = std::get_if<bool>(&w->value.data);
                    if (!enabled || applying_profile || profile_write.valid() || !activation_at) continue;
                    const auto pressed = InputClock::now();
                    const bool confirm = w->key == "controller_profile.confirm";
                    const bool needs_review = machine && (!*enabled || pending_profile);
                    const auto reviewed = connection_review;
                    clear_connection_review();
                    if (w->key == "controller_profile.keep") {
                        // Closing the review must leave the worker and any saved draft intact.
                    } else if (needs_review && !confirm) {
                        connection_review = ConnectionReview::capture(*enabled, pressed,
                            observed_controller_generation, machine_snapshot);
                        live_root["profile_review_action"] = *enabled ? "switch" : "disconnect";
                        live_root["profile_review_message"] = "Last job state: " + connection_review->job +
                            ". Monitoring will stop. The machine may keep running.";
                    } else if (confirm && (!needs_review || !reviewed || !reviewed->allows(
                                   *enabled, *activation_at, pressed, observed_controller_generation, machine_snapshot))) {
                        live_root["profile_review_message"] = "Connection unchanged. Review again.";
                    } else if (*enabled && !environment_profile && profile_save_required) {
                        live_root["controller_profile_save"] = JsonValue::Object{
                            {"type", "error"}, {"message", "Save the controller profile before connecting."}};
                    } else if (*enabled && !environment_profile && (pending_profile || machine)) {
                        if (check_connection_profile(*physical_screen, std::nullopt)) {
                            approved_switch = confirm ? reviewed : std::nullopt;
                        } else {
                            profile_save_required = true;
                            pending_profile.reset();
                            live_root.erase("controller_profile_pending");
                            live_root["controller_profile_save"] = JsonValue::Object{
                                {"type", "error"}, {"message", "Could not check the saved profile. Save before connecting."}};
                        }
                    } else if (machine && (*enabled ? machine->set_connection_enabled(true) :
                                           reviewed && machine->apply_connection_review(*reviewed, machine_snapshot))) {
                        live_root.insert_or_assign("controller_connection_enabled", *enabled);
                        if (!*enabled) {
                            request_feedback.disconnected(live_root);
                            live_root.erase("controller_identity");
                            if (travel && travel->observe(nullptr, std::nullopt, std::chrono::steady_clock::now()))
                                live_root["pi_travel"] = travel->state();
                        }
                    } else {
                        live_root["profile_review_message"] = "Connection unchanged. Review again.";
                    }
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && cfg.capabilities["target_pi"] && w->key == "controller_profile.save") {
                    if (applying_profile || profile_write.valid()) continue;
                    clear_connection_review();
                    profile_save_required = !environment_profile;
                    pending_profile.reset();
                    live_root.erase("controller_profile_pending");
                    const auto* form = std::get_if<std::string>(&w->value.data);
                    auto document = form ? linux_host::encode_machine_profile_form(*form)
                        : Result<std::string>::failure(sc_error("invalid_machine_profile", "Expected a controller profile form"));
                    JsonValue::Object status{{"type", "saving"}, {"message", "Saving controller profile…"}};
                    if (document.ok) {
                        try {
                            profile_write = std::async(std::launch::async,
                                [host = sd, content = std::move(document.value)] { return host->save_machine_profile(content); });
                        } catch (const std::system_error&) {
                            status = {{"type", "error"}, {"message", "Could not start profile save"}};
                        }
                    } else {
                        status = {{"type", "error"}, {"message", document.error.message}, {"error", document.error.code}};
                    }
                    live_root.insert_or_assign("controller_profile_save", std::move(status));
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && cfg.capabilities["target_pi"] && w->key == "program_library.import_media") {
                    const auto latest = live_root.find("program_media_import");
                    if (latest != live_root.end()) {
                        const auto* type = get(latest->second, "type");
                        const auto* status = type ? std::get_if<std::string>(&type->data) : nullptr;
                        if (status && *status == "pending") continue;
                    }
                    const auto* selection = std::get_if<std::string>(&w->value.data);
                    const auto media = live_root.find("program_media");
                    const auto* entries = media != live_root.end() ? get(media->second, "entries") : nullptr;
                    const auto* choices = entries ? std::get_if<JsonValue::Array>(&entries->data) : nullptr;
                    const bool listed = selection && choices && std::any_of(choices->begin(), choices->end(),
                        [&](const auto& choice) {
                            const auto* key = get(choice, "key");
                            const auto* path = key ? std::get_if<std::string>(&key->data) : nullptr;
                            return path && *path == *selection;
                        });
                    JsonValue::Object feedback;
                    if (!listed) {
                        feedback = {{"type", "error"}, {"message", "Program no longer listed. Refresh and select it again."}};
                    } else if (!media_import.import_media(*selection)) {
                        feedback = {{"type", "error"}, {"message", "Could not start program import."}};
                    } else {
                        feedback = {{"type", "pending"}};
                    }
                    live_root.insert_or_assign("program_media_import", std::move(feedback));
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && cfg.capabilities["target_pi"] && w->key == "program_library.scan_media") {
                    if (media_scan.scan_media()) {
                        live_root.insert_or_assign("program_media", JsonValue::Object{{"type", "pending"}});
                        auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    }
                    continue;
                }
                if (sd && cfg.capabilities["target_pi"] &&
                    (w->key == "program_library.transfer" || w->key == "program_library.select")) {
                    const bool selecting = w->key == "program_library.select";
                    const char* control_id = selecting ? "local_programs_select" : "local_programs_transfer";
                    const auto active = runtime->get_snapshot();
                    const auto source = active.interface_id && active.screen_path ?
                        interface_content_path(*active.interface_id, *active.screen_path) : std::nullopt;
                    const auto* control = linux_host::unique_enabled_button(current_frame, control_id);
                    if (!machine || !from_input_dispatch || !physical_screen || !activation_at ||
                        !linux_host::approved_setting_origin(*w, active.session_id, *physical_screen, control_id) ||
                        active.screen_instance_id != physical_screen || program_review_owner != physical_screen ||
                        current_frame.screen_instance_id != physical_screen || !control ||
                        !source || source->root != ContentRoot::sd ||
                        source->relative != "data/screens/src/shared/device-v1/responsive/local-programs.yaml" ||
                        !active.screen_source_sha256 || !screen_sources.matches(source->relative, *active.screen_source_sha256))
                        continue;
                    const auto review = live_root.find("program_review");
                    const auto* fields = review == live_root.end() ? nullptr :
                        std::get_if<JsonValue::Object>(&review->second.data);
                    if (!fields || transfer_consent || storage_check.valid() || !unresolved_request.empty()) continue;
                    const auto value = [&](const char* key) -> const JsonValue::Storage* {
                        const auto field = fields->find(key);
                        return field == fields->end() ? nullptr : &field->second.data;
                    };
                    const auto* selection = std::get_if<std::string>(&w->value.data);
                    const auto* filename = std::get_if<std::string>(value("filename"));
                    const auto* type = std::get_if<std::string>(value("type"));
                    const auto* digest = std::get_if<std::string>(value("program_sha256"));
                    const auto* size = std::get_if<double>(value("program_bytes"));
                    if (!selection || !filename || *selection != *filename || !type || *type != "result" ||
                        !digest || !size || !(*size > 0 && *size <= linux_host::max_program_bytes) ||
                        std::trunc(*size) != *size) continue;
                    auto consent = std::make_shared<std::atomic_bool>(true);
                    if (selecting) {
                        auto media = verified_transfer_generation ? std::nullopt : reviewed_media(*fields);
                        if (!verified_transfer_generation && !media) continue;
                        const bool queued = machine->submit_selection({
                            *digest, static_cast<std::size_t>(*size), screen_runtime,
                            *w->origin, *activation_at, [consent] { return consent->load(); }, media});
                        if (queued) {
                            live_root.erase("pi_reviewed_selection");
                            transfer_consent = std::move(consent);
                            if (media) verified_transfer_generation = observed_controller_generation;
                        }
                        live_root.insert_or_assign("program_transfer", JsonValue::Object{
                            {"type", queued ? "pending" : media ? "error" : "verified"},
                            {"message", queued ? "Checking and selecting the reviewed program…" :
                                                 "Selection is unavailable. Check the controller connection."}});
                        auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                        continue;
                    }
                    const bool queued = machine->submit_transfer({
                        linux_host::MachineWorker::LibraryProgram{sd->program_library_path(), *filename,
                                                                  static_cast<std::size_t>(*size)},
                        *digest, screen_runtime, *activation_at, [consent] { return consent->load(); }});
                    if (queued) {
                        live_root.erase("pi_reviewed_selection");
                        verified_transfer_generation.reset();
                        transfer_consent = std::move(consent);
                    }
                    live_root.insert_or_assign("program_transfer", JsonValue::Object{
                        {"type", queued ? "pending" : "error"}, {"upload", queued},
                        {"message", queued ? "Sending program to controller…" : "Controller is busy or its installation ID is unverified."}});
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && cfg.capabilities["target_pi"] &&
                    (w->key == "program_library.refresh" || w->key == "program_library.review")) {
                    if (transfer_consent) continue;
                    if (w->key == "program_library.refresh") {
                        refresh_program_library();
                    } else if (auto* name = std::get_if<std::string>(&w->value.data); name && !name->empty() &&
                               name->front() != '.' && name->find('/') == std::string::npos &&
                               name->find('\0') == std::string::npos) {
                        const auto owner = runtime->get_snapshot().screen_instance_id;
                        if (owner && program_review.review(sd->program_library_path(), *name)) {
                            clear_program_transfer();
                            program_review_owner = owner;
                            live_root.insert_or_assign("program_review", JsonValue::Object{
                                {"filename", *name}, {"type", "pending"}});
                        } else if (!program_review_owner) {
                            live_root.insert_or_assign("program_review", JsonValue::Object{
                                {"filename", *name}, {"type", "error"}, {"message", "Program reviewer busy"}});
                        }
                    }
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                const bool special_press = w->key.compare(0, 9, "gestures.") == 0;
                if (sd && pi_target && (special_press || w->key.compare(0, 10, "favorites.") == 0)) {
                    const auto active = runtime->get_snapshot();
                    const auto source = active.interface_id && active.screen_path ?
                        interface_content_path(*active.interface_id, *active.screen_path) : std::nullopt;
                    if (!from_input_dispatch || suspended_runtime || !physical_screen ||
                        active.screen_instance_id != physical_screen || active.interface_id != sd->favorites().owner() ||
                        !w->origin || !linux_host::core_control_origin(*w->origin) ||
                        w->origin->session_id != active.session_id || w->origin->screen_instance_id != physical_screen ||
                        !source || source->root != ContentRoot::sd || !active.screen_source_sha256 ||
                        source->relative != (special_press ? "data/screens/src/shared/gestures-v1/settings.yaml" :
                            "data/screens/src/shared/gestures-v1/favorite-settings.yaml") ||
                        !screen_sources.matches(source->relative, *active.screen_source_sha256)) continue;
                    auto outcome = sd->write(*w, now);
                    if (outcome.rejected.empty()) {
                        auto changed = runtime->dispatch(CoreEvent{++now, CoreGesture{{}, sd->gestures().saved(), sd->favorites().saved()}});
                        if (changed.ok) for (auto& x : changed.value) queue.push_back(std::move(x));
                    }
                    auto refreshed = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings",
                        sd->settings_root(*active.interface_id), std::move(outcome.rejected)}});
                    if (refreshed.ok) for (auto& x : refreshed.value) queue.push_back(std::move(x));
                    continue;
                }
                if (sd) {
                    std::optional<PreparedInterface> trial;
                    auto outcome = sd->write(*w, now, [&](const linux_host::InterfaceStart& target) {
                        if (pending_switch) return false;
                        trial = trial_interface(target);
                        return trial.has_value();
                    });
                    if (outcome.switch_to) pending_switch = std::move(trial);
                    if (backlight && w->key == "display.brightness" && outcome.rejected.empty()) {
                        backlight->request(sd->saved_brightness());
                        live_root["pi_brightness"] = "Checking display brightness…";
                        auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (update.ok) for (auto& effect : update.value) queue.push_back(std::move(effect));
                    }
                    if (audio && w->key == "sound.enabled" && !sd->sound_enabled()) audio->retire_runtime(screen_runtime);
                    for (const auto& rejection : outcome.rejected) {
                        const char* message = rejection.message == "settings_write_failed" ?
                            "Could not save this setting. Check Pi storage." :
                            rejection.message == "settings_durability_unknown" ?
                            "The setting was written, but persistence after power loss is uncertain." :
                            rejection.message == "settings_invalid_preserved" ?
                            (rejection.key == "interface.select" ?
                                "The interface selection could not be read safely. The existing file was preserved." :
                                "Settings could not be read safely. The existing file was preserved.") :
                            rejection.message == "network_busy" && rejection.key == "wifi.enabled" ?
                            "Wi-Fi preference was saved, but the radio is busy. Retry when the current operation finishes." :
                            rejection.message == "network_busy" && rejection.key == "network.forget" ?
                            "The network service is busy. Confirm the removal again after it finishes." :
                            rejection.message == "network_forget_unavailable" ?
                            "Select a network before requesting removal." :
                            rejection.message == "pi_hostname_use_setup" ?
                            "Use Pi hostname in Device setup or Ethernet settings to change the system hostname." :
                            rejection.message == "interface_changed" ?
                            "The interface changed. Open Screen storage and choose Recheck all screens." :
                            rejection.message == "selection_changed_or_busy" ?
                            "Interface settings changed or storage is busy. Reopen the panel before retrying." :
                            rejection.message == "selection_readback_failed" ?
                            "Could not verify the saved interface. Check storage before restarting." :
                            rejection.key == "interface.select" ? "Interface unavailable. Check screen storage." : nullptr;
                        if (pi_target && message && !active_dialog) {
                            DialogDefinition dialog{"pi_settings_save_error", message, {{"ok", "OK"}}, true, {}};
                            if (renderer.show_dialog(std::move(dialog), [](std::string, JsonValue) {}).ok())
                                last = current_frame;
                            break;
                        }
                    }
                    CoreEvent ev; ev.now_ms = ++now; ev.data = HostRootChanged{"settings", sd->settings_root(runtime->get_snapshot().interface_id.value_or("")), std::move(outcome.rejected)};
                    auto res = runtime->dispatch(ev); if (res.ok) for (auto& x : res.value) queue.push_back(std::move(x));
                    if (outcome.network_changed) {
                        if (auto network = sd->network_root()) {
                            CoreEvent update; update.now_ms = ++now; update.data = HostRootChanged{"network", std::move(*network), {}};
                            auto result = runtime->dispatch(update);
                            if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                        }
                    }
                }
            } else if (auto* request = std::get_if<MachineRequestEffect>(&e)) {
                const auto active = runtime->get_snapshot();
                const bool alarm_retry = machine_snapshot && renderer.alarm_overlay_visible() &&
                    request->origin.node_id == "~alarm.reconnect" &&
                    linux_host::disconnected_alarm_controls(current_frame, machine_snapshot->connection_state);
                const bool connection_retry = active.screen_id == "system_connection_recovery" &&
                    request->origin.node_id == "retry_controller_connection" &&
                    linux_host::unique_enabled_button(current_frame, "retry_controller_connection");
                const bool recovery_retry = pi_target && !suspended_runtime && (connection_retry || alarm_retry) &&
                    request->intent.kind == MachineIntent::Kind::connect && from_input_dispatch &&
                    request->key.session_id == active.session_id &&
                    linux_host::operator_activation(*request, physical_screen);
                if (recovery_retry) {
                    const bool available = machine && !applying_profile && !pending_profile &&
                        !profile_write.valid() && !profile_save_required;
                    if (available && !environment_profile && physical_screen &&
                        check_connection_profile(*physical_screen, request->key)) continue;
                    const bool queued = available && environment_profile &&
                        machine->retry_connection(observed_controller_generation);
                    auto result = runtime->dispatch(CoreEvent{++now, CoreMachineCompleted{request->key,
                        queued ? Result<JsonValue>::success(JsonValue{}) :
                            Result<JsonValue>::failure(sc_error("machine_not_configured", "Configure a controller connection first")),
                        DeliveryState::not_sent}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                request_feedback.submitted(*request, live_root);
                bool denied = false;
                if (suspended_runtime && request->intent.kind != MachineIntent::Kind::stop &&
                    !linux_host::core_observation(request->intent.kind)) denied = true;
                const bool manual = linux_host::configuration_read(request->intent) ||
                                    !linux_host::core_observation(request->intent.kind);
                if (machine && manual) {
                    const auto active = runtime->get_snapshot();
                    const auto source = active.interface_id && active.screen_path ?
                        interface_content_path(*active.interface_id, *active.screen_path) : std::nullopt;
                    const auto approved = presentations.find(active.screen_source_sha256.value_or(""));
                    denied = denied || !from_input_dispatch || request->key.session_id != active.session_id ||
                        active.screen_instance_id != physical_screen ||
                        !linux_host::operator_activation(*request, physical_screen) ||
                        !source || source->root != ContentRoot::sd || !active.screen_source_sha256 ||
                        !screen_sources.matches(source->relative, *active.screen_source_sha256) ||
                        !linux_host::approved_operator_control(source->relative, *request, current_frame,
                            approved == presentations.end() ? nullptr : &approved->second);
                }
                if (machine && !denied && machine->submit(*request, screen_runtime,
                    manual ? activation_at : std::nullopt)) {
                    auto pending = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (pending.ok) for (auto& effect : pending.value) queue.push_back(std::move(effect));
                    continue;
                }
                auto error = denied ? sc_error("permission_denied", "Host denied operation")
                    : machine ? sc_error("machine_unavailable", "Machine session cannot accept the request")
                                     : machine_config_error.value_or(
                                           sc_error("machine_not_configured", "Configure a controller connection first"));
                CoreMachineCompleted completed{request->key,
                    Result<JsonValue>::failure(std::move(error)), DeliveryState::not_sent};
                request_feedback.completed(completed, live_root);
                auto result = runtime->dispatch(CoreEvent{++now, std::move(completed)});
                if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                auto feedback = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (feedback.ok) for (auto& effect : feedback.value) queue.push_back(std::move(effect));
#ifdef SC_PI_PLUGIN_RUNNER
            } else if (auto* input = std::get_if<CorePluginInput>(&e)) {
                if (from_input_dispatch && plugin_allowed() && !plugin_canceled &&
                    panel_plugin.current(screen_runtime, runtime->get_snapshot())) panel_plugin.input(*input);
#endif
            } else if (auto* plugin = std::get_if<CorePluginRequest>(&e)) {
#ifdef SC_PI_PLUGIN_RUNNER
                const auto snapshot = runtime->get_snapshot();
                // Each retirement consumes a core scope until this runtime is replaced.
                const bool exhausted = plugin_launches >= cfg.limits.max_pending_effects;
                if (!exhausted && from_input_dispatch && physical_screen && activation_at && plugin_allowed() &&
                    current_frame.screen_instance_id == physical_screen && snapshot.screen_instance_id == physical_screen &&
                    linux_host::unique_enabled_button(current_frame, "start") &&
                    panel_plugin.start(sd->content_root(), screen_sources, snapshot, screen_runtime, *plugin)) {
                    ++plugin_launches;
                    plugin_canceled = false;
                    continue;
                }
#endif
                auto result = runtime->dispatch(CoreEvent{++now, PluginFinished{plugin->key,
                    Result<JsonValue>::failure(sc_error("plugin_unavailable", "Plugins are not available on this panel"))}});
                if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                if (pi_target && !active_dialog) {
                    const char* reason = "This plugin is not available on this panel.";
#ifdef SC_PI_PLUGIN_RUNNER
                    if (exhausted) reason = "Plugin session limit reached. Reopen this interface from Choose interface.";
#endif
                    DialogDefinition dialog{"pi_plugin_unavailable", reason, {{"ok", "OK"}}, true, {}};
                    if (renderer.show_dialog(std::move(dialog), [](std::string, JsonValue) {}).ok())
                        last = current_frame;
                }
            } else if (auto* sound = std::get_if<SoundRequest>(&e)) {
                ScError error = sc_error("sound_unavailable", "Sound is not available on this panel");
                const auto active = runtime->get_snapshot();
                const bool testing = pi_target && active.screen_id == "pi-audio" && !audio_test;
                auto report_test = [&](const std::string& message) {
                    live_root["pi_audio_testing"] = audio_test.has_value();
                    live_root["pi_audio_test"] = message;
                    auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (update.ok) for (auto& effect : update.value) queue.push_back(std::move(effect));
                };
                if (audio && sd && active.interface_id && *active.interface_id == sound->interface_id &&
                    bool(sound->tone) != bool(sound->asset)) {
                    if (!sd->sound_enabled() || !cfg.theme.sound.enabled ||
                        (testing && (sd->sound_volume() == 0 || cfg.theme.sound.volume == 0))) {
                        error = sc_error("audio_muted", "Sound is disabled by preferences");
                    } else {
                        auto request = *sound;
                        auto loader = [sd, request = std::move(request)](const std::atomic<bool>& cancelled) {
                            if (cancelled.load()) return Result<AudioPcm>::failure(sc_error("cancelled", "Sound cancelled"));
                            if (request.tone) return make_tone_pcm(*request.tone);
                            Bytes bytes;
                            if (!request.asset || !sd->read_sound(request.interface_id, *request.asset, bytes))
                                return Result<AudioPcm>::failure(sc_error("audio_asset_invalid", "Cannot read bounded interface sound"));
                            if (cancelled.load()) return Result<AudioPcm>::failure(sc_error("cancelled", "Sound cancelled"));
                            return decode_wav_pcm(bytes);
                        };
                        auto submitted = audio->submit(sound->key, screen_runtime, std::move(loader),
                                                       std::min(0.6, cfg.theme.sound.volume) * sd->sound_volume());
                        if (submitted.ok) {
                            if (testing) {
                                audio_test = sound->key;
                                report_test("Testing saved output…");
                            }
                            continue;
                        }
                        error = std::move(submitted.error);
                    }
                }
                if (testing) report_test(error.code == "audio_muted" ?
                    "Enable sound and raise the volume in Display." : error.message);
                auto result = runtime->dispatch(CoreEvent{++now, SoundCompleted{sound->key,
                    Result<JsonValue>::failure(std::move(error))}});
                if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
            } else if (auto* modal = std::get_if<PlatformDialog>(&e)) {
                const auto key = modal->key;
                const auto id = modal->dialog.id;
                const auto status = renderer.show_dialog(std::move(modal->dialog),
                    [&, key](std::string dialog_id, JsonValue value) {
                        if (active_dialog && *active_dialog == key) {
                            active_dialog.reset();
                            dialog_result = DialogResult{key, std::move(dialog_id), std::move(value)};
                        }
                    });
                if (status.ok()) {
                    active_dialog = key;
                    last = current_frame;
                } else {
                    auto result = runtime->dispatch(CoreEvent{++now, DialogFailed{key, id,
                        sc_error(status.code, status.message)}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                }
            } else if (auto* cancel = std::get_if<smoothie_control::Cancel>(&e)) {
#ifdef SC_PI_PLUGIN_RUNNER
                if (panel_plugin.owns(cancel->key)) {
                    plugin_canceled = true;
                    continue;
                }
#endif
                if (profile_owner && profile_owner->runtime == screen_runtime && profile_owner->retry == cancel->key) {
                    profile_owner->retired = true;
                    profile_owner->retry.reset();
                }
                if (audio) audio->cancel(cancel->key, screen_runtime);
                if (active_dialog && *active_dialog == cancel->key) {
                    active_dialog.reset();
                    renderer.cancel_dialog();
                    last = current_frame;
                } else if (machine) {
                    machine->cancel(cancel->key, screen_runtime);
                    if (request_feedback.canceled(cancel->key, live_root)) {
                        auto feedback = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                        if (feedback.ok) for (auto& effect : feedback.value) queue.push_back(std::move(effect));
                    }
                }
            } else if (!std::holds_alternative<smoothie_control::Diagnostic>(e)) {
                static std::set<std::size_t> reported; if (reported.insert(e.index()).second) std::fprintf(stderr, "effect kind %zu is not handled by the Linux host\n", e.index());
            }
        }
    };
    auto program_review_events = [&] {
        if (auto imported = media_import.take_result()) {
            refresh_program_library();
            live_root.insert_or_assign("program_media_import", std::move(*imported));
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (auto media = media_scan.take_result()) {
            JsonValue::Object listed_keys, display_paths;
            const auto entries = media->find("entries");
            if (entries != media->end()) {
                if (auto* items = std::get_if<JsonValue::Array>(&entries->second.data)) {
                    for (auto& item : *items) {
                        if (auto* row = std::get_if<JsonValue::Object>(&item.data)) {
                            // Keep the scan size in the list item's supported metadata field.
                            if (const auto bytes = row->find("bytes"); bytes != row->end()) {
                                row->emplace("value", JsonValue::Object{{"bytes", bytes->second}});
                                row->erase(bytes);
                            }
                            const auto key = row->find("key");
                            if (key != row->end()) {
                                if (const auto* selection = std::get_if<std::string>(&key->second.data)) {
                                    listed_keys.emplace(*selection, true);
                                    if (const auto label = row->find("text"); label != row->end())
                                        display_paths.emplace(*selection, label->second);
                                }
                            }
                        }
                    }
                }
            }
            media->insert_or_assign("display_paths", std::move(display_paths));
            media->insert_or_assign("listed_keys", std::move(listed_keys));
            live_root.insert_or_assign("program_media", std::move(*media));
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        auto completed = program_review.take_result();
        if (!program_review_owner) return;
        if (runtime->get_snapshot().screen_instance_id != program_review_owner) {
            retire_program_review();
        } else if (completed) {
            completed->insert_or_assign("has_mounted_source", reviewed_media(*completed).has_value());
            live_root.insert_or_assign("program_review", std::move(*completed));
        } else {
            return;
        }
        auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
        if (result.ok) drain(std::move(result.value));
    };
#ifdef SC_PI_PLUGIN_RUNNER
    auto end_plugin = [&](Result<JsonValue> result, bool report) {
        const auto key = panel_plugin.request();
        const auto scope = panel_plugin.scope();
        panel_plugin.cancel();
        auto retired = runtime->dispatch(CoreEvent{++now, PluginScopeRetired{scope, "closed"}});
        if (retired.ok) drain(std::move(retired.value));
        if (!plugin_canceled) {
            auto done = runtime->dispatch(CoreEvent{++now, PluginFinished{key, std::move(result)}});
            if (done.ok) drain(std::move(done.value));
        }
        if (report && plugin_allowed()) {
            DialogDefinition dialog{"pi_plugin_stopped", "Plugin stopped. Check the installed files and try again.",
                                    {{"ok", "OK"}}, true, {}};
            if (renderer.show_dialog(std::move(dialog), [](std::string, JsonValue) {}).ok()) last = current_frame;
        }
    };
    auto plugin_events = [&] {
        if (!panel_plugin.active()) return;
        if (plugin_canceled || !plugin_allowed() || !panel_plugin.current(screen_runtime, runtime->get_snapshot()))
            return end_plugin(Result<JsonValue>::failure(sc_error("cancelled", "Plugin closed")), false);
        auto update = panel_plugin.take();
        if (!update) return;
        if (update->finished) {
            const bool failed = !update->finished->ok;
            return end_plugin(std::move(*update->finished), failed);
        }
        // The text scene has no theme load. Consume its immediate callback
        // locally, keeping worker request keys outside the host key space.
        auto& scene = *update->scene;
        const auto callback = *scene.key;
        auto result = runtime->dispatch(CoreEvent{++now, std::move(scene)});
        bool adopted = false;
        if (result.ok) {
            for (auto it = result.value.begin(); it != result.value.end(); ++it) {
                const auto* completion = std::get_if<RequestCompleted>(&*it);
                if (!completion || !(completion->key == callback)) continue;
                adopted = completion->result.ok;
                if (adopted) panel_plugin.accepted(runtime->get_snapshot(), callback, completion->result);
                result.value.erase(it);
                break;
            }
            drain(std::move(result.value));
        }
        if (!adopted) end_plugin(Result<JsonValue>::failure(sc_error("plugin_scene", "Scene rejected")), true);
    };
#endif
    auto publish_probe_preferences = [&](std::vector<SettingRejection> rejected = {}) {
        sd->probe_view(probe_exit.capture(*probe_preferences));
        if (suspended_runtime) return;
        if (exit_review && probe_exit.warning(probe_preferences) && clear_exit_review()) {
            auto retired = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (retired.ok) drain(std::move(retired.value));
        }
        auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings",
            sd->settings_root(runtime->get_snapshot().interface_id.value_or("")), std::move(rejected)}});
        if (result.ok) drain(std::move(result.value));
    };
    auto refresh_probe_preferences = [&] {
        if (!probe_preferences) return;
        const auto owner = verified_probe_owner();
        const bool changed = owner != probe_owner ||
            (!owner.empty() && probe_generation != observed_controller_generation);
        if (probe_prompt && (changed || renderer.alarm_overlay_visible() ||
            !probe_prompt->authority.current(screen_runtime, runtime->get_snapshot(),
                                             observed_controller_generation, InputClock::now()))) retire_probe_prompt();
        if (owner.empty()) {
            probe_owner.clear();
            probe_generation = 0;
            if (probe_preferences->session_only(observed_controller_generation,
                    machine && machine_snapshot ? &*machine_snapshot : nullptr) ||
                probe_exit.changed(*probe_preferences)) publish_probe_preferences();
            return;
        }
        if (changed) {
            probe_preferences->select({});
            probe_generation = observed_controller_generation;
            probe_owner = owner;
            probe_preferences->select(owner);
            // Publish the empty loading owner before consuming even a very
            // fast read, so same-tool reconnect also retires session drafts.
            publish_probe_preferences();
        } else if (probe_preferences->poll() || probe_exit.changed(*probe_preferences)) {
            // A previous owner's save may finish without a result for the
            // current selection. Retire its pending warning independently.
            publish_probe_preferences();
        }
    };
    auto machine_events = [&]() {
#ifdef SC_PI_PLUGIN_RUNNER
        plugin_events();
#endif
        if (orientation && orientation->update(InputClock::now(), rotation_available())) {
            live_root["pi_orientation"] = orientation->state();
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (serial_scan_owner && retire_serial_scan(runtime->get_snapshot().screen_instance_id)) {
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (serial_scan.valid() && serial_scan.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            linux_host::SerialScanResult ports;
            try { ports = serial_scan.get(); }
            catch (...) { ports.description = "Serial scan unavailable"; }
            if (serial_scan_owner) {
                live_root["serial_scan_result"] = std::move(ports.description);
                if (!ports.endpoint.empty() && !ports.serial.empty())
                    live_root["serial_scan_choice"] = JsonValue::Object{
                        {"endpoint", std::move(ports.endpoint)}, {"usb_serial", std::move(ports.serial)}};
                live_root["serial_scan_busy"] = false;
                auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (result.ok) drain(std::move(result.value));
            }
        }
        if (pack_install.poll()) {
            live_root["pi_pack"] = pack_install.state();
            auto refreshed = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (refreshed.ok) drain(std::move(refreshed.value));
        }
        if (screen_check.valid() && screen_check.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            try {
                const auto active = runtime->get_snapshot().interface_id.value_or("");
                live_root["screen_check_status"] = sd->apply_screen_check(screen_check.get(), active);
                auto settings = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings", sd->settings_root(active), {}}});
                if (settings.ok) drain(std::move(settings.value));
            } catch (...) { live_root["screen_check_status"] = "Screen check failed"; }
            live_root["screen_check_busy"] = false;
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (storage_check.valid() && storage_check.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            show_program_record(storage_check.get());
            if (unresolved_request.empty()) {
                clear_program_transfer();
                live_root["program_transfer"] = JsonValue::Object{{"type", "inspection"},
                    {"message", "Review the program again. No request was repeated."}};
            }
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (backlight) if (auto report = backlight->take()) {
            live_root["pi_brightness"] = *report;
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (pi_target && sd && !suspended_runtime && [&] {
            const auto page = runtime->get_snapshot().screen_id;
            return sd->poll_favorites(screen_sources, page == "favorite_settings" || page == "gesture_settings") ||
                sd->gestures().changed();
        }()) {
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings",
                sd->settings_root(sd->favorites().owner()), {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (travel && (travel->poll() || travel->expire_position(std::chrono::steady_clock::now()))) {
            live_root["pi_travel"] = travel->state();
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        for (auto* worker : {hostname.get(), zone.get()}) {
            if (!worker) continue;
            const auto observation = worker->take();
            if (!observation) continue;
            JsonValue::Object state{{"pending", false}, {"observation_stale", !observation->available},
                {"error", observation->error}};
            if (observation->available) {
                state["active"] = observation->active;
                if (observation->synchronized.has_value())
                    state["synchronized"] = *observation->synchronized;
                state["saved"] = observation->saved ? JsonValue(*observation->saved) : JsonValue(nullptr);
            }
            live_root[worker == zone.get() ? "pi_zone" : "pi_hostname"] = std::move(state);
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (connection_review && !connection_review->current(InputClock::now(),
                                                              observed_controller_generation, machine_snapshot)) {
            clear_connection_review();
            live_root["profile_review_message"] = "Connection unchanged. Review again.";
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (exit_review && exit_review->expired(std::chrono::steady_clock::now())) {
            clear_exit_review();
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (audio_settings.valid() && audio_settings.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            try { live_root["pi_audio"] = audio_settings.get(); }
            catch (...) { live_root["pi_audio"] = JsonValue::Object{{"status", "Audio settings unavailable."}}; }
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (auto outcome = panel_diagnostics.take_result()) {
            live_root["pi_diagnostics"] = std::move(*outcome);
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (auto outcome = startup.take_result()) {
            live_root["pi_startup"] = std::move(*outcome);
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (storage) if (auto observation = storage->take()) {
            JsonValue::Object state;
            if (observation->state == linux_host::PiStorageObservation::State::available) {
                state = {{"type", "ready"},
                    {"space", "At last check: " + linux_host::format_storage_bytes(observation->available_bytes) + " available of " +
                        linux_host::format_storage_bytes(observation->total_bytes)},
                    {"message", observation->read_only ? "At last check, data storage was read-only." : "At last check, data storage was mounted read-write."}};
            } else state = {{"type", "error"}, {"message", "Data storage is unavailable or could not be checked."}};
            live_root["pi_storage"] = std::move(state);
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (audio) {
            if (auto completed = audio->take_completion(); completed && completed->runtime == screen_runtime) {
                if (audio_test && *audio_test == completed->key) {
                    audio_test.reset();
                    live_root["pi_audio_testing"] = false;
                    live_root["pi_audio_test"] = completed->result.ok ?
                        "Player finished. Check that you heard the tone." : completed->result.error.message;
                    auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (update.ok) drain(std::move(update.value));
                }
                auto result = runtime->dispatch(CoreEvent{++now, SoundCompleted{completed->key, std::move(completed->result)}});
                if (result.ok) drain(std::move(result.value));
            }
        }
        if (keyboard_write.valid() && keyboard_write.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            auto saved = keyboard_write.get();
            if (saved.ok && keyboards.set_layout(saved.value)) keyboard_layout = saved.value;
            live_root["pi_keyboard"] = JsonValue::Object{{"layout", keyboard_layout},
                {"type", saved.ok ? "ready" : "error"},
                {"message", saved.ok ? "Keyboard layout saved" : saved.error.message}};
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (touch_write.valid() && touch_write.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            auto saved = touch_write.get();
            touch_selected = saved.ok || touch_selected;
            if (saved.ok) { touch_config_error.clear(); touch_config_replaceable = false; }
            touch_message = saved.ok ? "Touchscreen selection saved." : saved.error.message;
            publish_touch_root();
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (profile_write.valid() && profile_write.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            auto saved = linux_host::take_profile_result(profile_write);
            if (saved.ok) {
                const auto& transport = saved.value.config.profile.transport;
                live_root.insert_or_assign("controller_profile_save", JsonValue::Object{
                    {"endpoint", transport.kind == TransportConfig::Kind::http ?
                        transport.base_url : transport.port_id.value_or("")},
                    {"usb_serial", saved.value.expected_usb_serial.value_or("")},
                    {"installation_id", saved.value.expected_installation_id.value_or("")},
                    {"firmware_version", saved.value.config.profile.firmware_version.value_or("")},
                    {"type", "saved"}, {"message", environment_profile
                        ? "Profile saved. The service environment overrides it."
                        : "Profile saved. Choose Connect to apply it."}});
                if (!environment_profile) {
                    live_root.erase("pi_interface_change_available");
                    profile_save_required = false;
                    pending_profile = std::move(saved.value);
                    live_root.insert_or_assign("controller_profile_pending", true);
                }
            } else {
                live_root.insert_or_assign("controller_profile_save", JsonValue::Object{
                    {"type", "error"}, {"message", saved.error.message}, {"error", saved.error.code}});
            }
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (profile_check.valid() && profile_check.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            auto checked = linux_host::take_profile_result(profile_check);
            const auto owner = std::exchange(profile_owner, std::nullopt);
            const bool current = owner && !owner->retired && owner->runtime == screen_runtime &&
                owner->screen == runtime->get_snapshot().screen_instance_id &&
                owner->generation == observed_controller_generation &&
                InputClock::now() - owner->started < std::chrono::seconds(15);
            const bool stale_switch = checked.ok && (!current || (pending_profile && machine &&
                (!approved_switch || !approved_switch->current(InputClock::now(), observed_controller_generation, machine_snapshot) ||
                 !machine->apply_connection_review(*approved_switch, machine_snapshot))));
            approved_switch.reset();
            bool queued = false;
            if (stale_switch) {
                applying_profile = false;
                live_root.erase("controller_profile_applying");
                live_root["profile_review_message"] = "Connection unchanged. Review again.";
                auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (result.ok) drain(std::move(result.value));
            } else if (checked.ok && !pending_profile) {
                applying_profile = false;
                live_root.erase("controller_profile_applying");
                queued = machine && owner && machine->retry_connection(owner->generation);
                if (queued)
                    live_root["controller_connection_enabled"] = true;
                else
                    live_root["controller_profile_save"] = JsonValue::Object{
                        {"type", "error"}, {"message", "Controller connection unavailable"}};
                auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (result.ok) drain(std::move(result.value));
            } else if (!checked.ok) {
                // Keep the active connection and never substitute an unreviewed endpoint.
                applying_profile = false;
                profile_save_required = true;
                pending_profile.reset();
                live_root.erase("controller_profile_pending");
                live_root.erase("controller_profile_applying");
                live_root["controller_profile_save"] = JsonValue::Object{
                    {"type", "error"}, {"message", checked.error.message}, {"error", checked.error.code}};
                auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (result.ok) drain(std::move(result.value));
            }
            if (owner && owner->retry && owner->runtime == screen_runtime &&
                owner->retry->session_id == runtime->get_snapshot().session_id) {
                auto result = runtime->dispatch(CoreEvent{++now, CoreMachineCompleted{*owner->retry,
                    queued ? Result<JsonValue>::success(JsonValue{}) :
                        Result<JsonValue>::failure(checked.ok ?
                            sc_error("connection_changed", "Connection changed. Review controller settings.") : checked.error),
                    DeliveryState::not_sent}});
                if (result.ok) drain(std::move(result.value));
            }
        }
        if (!machine && !applying_profile) {
            refresh_probe_preferences();
            return;
        }
        auto updates = machine ? machine->take_updates() : linux_host::MachineWorker::Updates{};
        if (updates.program_recovery) show_program_record(*updates.program_recovery);
        if (updates.upload_bytes && transfer_consent && transfer_consent->load() &&
            !updates.transfer_result && !applying_profile && !updates.stopped &&
            program_review_owner == runtime->get_snapshot().screen_instance_id) {
            const auto [sent, total] = *updates.upload_bytes;
            live_root["program_transfer"] = JsonValue::Object{
                {"type", "pending"}, {"upload", true},
                {"message", sent == total ? std::string("Sent · Verification pending") :
                    "Sending · " + std::to_string(sent * 100 / total) + "%"}};
            auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (update.ok) drain(std::move(update.value));
        }
        const bool changed_connection = observed_controller_generation != updates.connection_generation;
        if (changed_connection && observed_controller_generation) request_feedback.disconnected(live_root);
        observed_controller_generation = updates.connection_generation;
        if (changed_connection && pi_target && !last) last = current_frame;
        const auto reviewed = live_root.find("pi_reviewed_selection");
        const auto* reviewed_path = reviewed == live_root.end() ? nullptr :
            std::get_if<std::string>(&reviewed->second.data);
        const bool selection_retired = reviewed != live_root.end() &&
            (changed_connection || applying_profile || updates.stopped || !reviewed_path ||
             (updates.snapshot && !linux_host::reviewed_selection_current(*updates.snapshot, *reviewed_path)));
        if (selection_retired) live_root.erase(reviewed);
        const bool transfer_retired = verified_transfer_generation &&
            (updates.connection_generation != *verified_transfer_generation || applying_profile ||
             updates.stopped || selection_retired);
        static const std::string selection_changed = "Controller selection changed. Review the file again.";
        if (transfer_retired) {
            if (transfer_consent) transfer_consent->store(false);
            transfer_consent.reset();
            verified_transfer_generation.reset();
            live_root.insert_or_assign("program_transfer", JsonValue::Object{
                {"type", "uncertain"}, {"message", selection_retired && !changed_connection ? selection_changed : retired_transfer_message}});
        }
        if (updates.controller_identity)
            live_root.insert_or_assign("controller_identity", std::move(*updates.controller_identity));
        const bool clear_position = applying_profile || updates.stopped || !updates.connection_generation;
        const bool position_changed = travel && (updates.snapshot || changed_connection ||
            updates.controller_identity || updates.stopped) &&
            travel->observe(!clear_position && updates.snapshot ? &*updates.snapshot : nullptr,
                            updates.status_time, std::chrono::steady_clock::now());
        if (position_changed) live_root["pi_travel"] = travel->state();
        if (changed_connection || updates.controller_identity || updates.program_recovery || transfer_retired || position_changed || selection_retired) {
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (updates.snapshot) {
            machine_snapshot = std::move(updates.snapshot);
            const bool alarm = machine_snapshot->connection_state == MachineSnapshot::ConnectionState::connected &&
                (machine_snapshot->machine_state == "Alarm" || machine_snapshot->machine_state.rfind("Alarm:", 0) == 0);
            if (suspended_runtime && alarm) pending_recovery_setup = -1;
            else {
                auto result = runtime->dispatch(CoreEvent{++now, CoreMachineSnapshot{*machine_snapshot}});
                if (result.ok) drain(std::move(result.value));
            }
        }
        refresh_probe_preferences();
        for (auto& completion : updates.completions) {
            if (completion.screen_runtime != screen_runtime) continue;
            request_feedback.completed(completion.event, live_root);
            auto result = runtime->dispatch(CoreEvent{++now, std::move(completion.event)});
            if (result.ok) drain(std::move(result.value));
            auto feedback = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (feedback.ok) drain(std::move(feedback.value));
        }
        if (updates.transfer_result && transfer_consent) {
            const auto& completed = *updates.transfer_result;
            const bool same_screen = completed.screen_runtime == screen_runtime && program_review_owner &&
                runtime->get_snapshot().screen_instance_id == program_review_owner;
            const auto review = live_root.find("program_review");
            const auto* reviewed = review == live_root.end() ? nullptr :
                std::get_if<JsonValue::Object>(&review->second.data);
            const auto matches_review = [&] {
                if (!reviewed) return false;
                const auto digest = reviewed->find("program_sha256");
                const auto size = reviewed->find("program_bytes");
                if (digest == reviewed->end() || size == reviewed->end()) return false;
                const auto* sha256 = std::get_if<std::string>(&digest->second.data);
                const auto* bytes = std::get_if<double>(&size->second.data);
                return sha256 && bytes && *sha256 == completed.reviewed_sha256 &&
                    *bytes == static_cast<double>(completed.reviewed_bytes);
            };
            clear_program_transfer();
            if (same_screen) {
                const bool current = !applying_profile && !updates.stopped &&
                    completed.connection_generation == updates.connection_generation;
                if (completed.result.verified && current && matches_review()) {
                    verified_transfer_generation = completed.connection_generation;
                    live_root.insert_or_assign("program_transfer", JsonValue::Object{
                        {"type", "verified"}, {"message", "Verified on controller at " + completed.result.remote_path}});
                } else if (completed.result.verified) {
                    live_root.insert_or_assign("program_transfer", JsonValue::Object{
                        {"type", "uncertain"}, {"message", current ? "Program review changed. Check " +
                            completed.result.remote_path + " before retrying." : retired_transfer_message}});
                } else {
                    const bool uncertain = !completed.result.remote_path.empty();
                    live_root.insert_or_assign("program_transfer", JsonValue::Object{
                        {"type", uncertain ? "uncertain" : "error"},
                        {"message", uncertain ? completed.result.error + ". Check " + completed.result.remote_path + " before retrying." :
                                                completed.result.error}});
                }
            }
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (updates.selection_result && transfer_consent) {
            const bool current = verified_transfer_generation && !applying_profile && !updates.stopped &&
                *verified_transfer_generation == updates.connection_generation && program_review_owner &&
                runtime->get_snapshot().screen_instance_id == program_review_owner;
            const auto& selection = *updates.selection_result;
            clear_program_transfer();
            if (current) {
                const bool confirmed = selection.result.ok && selection.delivery_state == DeliveryState::acknowledged &&
                    updates.reviewed_selection_path && machine_snapshot &&
                    linux_host::reviewed_selection_current(*machine_snapshot, *updates.reviewed_selection_path);
                live_root.insert_or_assign("program_transfer", JsonValue::Object{
                    {"type", confirmed ? "selected" : "uncertain"},
                    {"message", !selection.result.ok ? selection.result.error.message :
                        confirmed ? "Reviewed program selected on controller." : selection_changed}});
                if (confirmed) {
                    verified_transfer_generation = updates.connection_generation;
                    live_root["pi_reviewed_selection"] = *updates.reviewed_selection_path;
                }
            }
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (applying_profile && !profile_check.valid() && (!machine || updates.stopped)) {
            machine.reset();
            // Generation counters are local to a worker. A replacement can
            // reuse the previous number while the same screen remains open.
            screen_activation = {};
            observed_controller_generation = 0;
            clear_connection_review();
            clear_exit_review();
            retire_pack();
            request_feedback.reset(live_root);
            activate_profile(std::move(*pending_profile));
            pending_profile.reset();
            applying_profile = false;
            live_root.erase("controller_profile_pending");
            live_root.erase("controller_profile_applying");
            live_root.erase("controller_profile_save");
            live_root.insert_or_assign("controller_identity", JsonValue::Object{{"status", "verifying"}});
            machine_snapshot = MachineSnapshot{};
            machine_snapshot->connection_state = MachineSnapshot::ConnectionState::connecting;
            auto snapshot_result = runtime->dispatch(CoreEvent{++now, CoreMachineSnapshot{*machine_snapshot}});
            if (snapshot_result.ok) drain(std::move(snapshot_result.value));
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
    };
    auto tick = [&]() {
        auto result = runtime->dispatch(CoreEvent{++now, Tick{}});
        if (result.ok) drain(std::move(result.value));
    };
    auto advance_clock = [&](std::uint64_t offset, std::chrono::steady_clock::time_point start) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start).count();
        now = std::max(now, offset + static_cast<std::uint64_t>(elapsed));
    };
    bool capture_failed = false;
    auto snapshot = [&](const char* what) {
        if (!last) { std::fprintf(stderr, "%s: no frame\n", what); return; }
        const auto iface = runtime->get_snapshot().interface_id.value_or("");
        renderer.interface_id(iface);
        missing_assets += load_frame_assets(*last, iface, assets);
        if (!renderer.present(*last).ok()) {
            // The runtime has already adopted this frame. A press on the
            // previous pixels cannot authorize a control in the new frame.
            screen_activation = {};
            retire_probe_prompt();
            if (drm_device.empty()) capture_failed = true;
            std::fprintf(stderr, "%s: present failed\n", what);
            return;
        }
        for (int i = 0; i < (drm_device.empty() ? 20 : 1); ++i) renderer.tick();
        if (probe_prompt && !renderer.alarm_overlay_visible()) probe_prompt->authority.presented(InputClock::now());
        if (pack_install.reviewing() && !renderer.alarm_overlay_visible())
            pack_install.presented(screen_runtime, *last, InputClock::now());
        if (pi_target)
            screen_activation.presented(screen_runtime, last->screen_instance_id,
                                        observed_controller_generation, InputClock::now(),
                                        renderer.alarm_overlay_visible());
        report_emulated_test_frame(*last, runtime->get_snapshot());
        if (!drm_device.empty()) { last.reset(); return; }  // live scanout: no PNG, hash or log line per frame
        std::set<uint16_t> distinct(surface.begin(), surface.end()); char name[64]; std::snprintf(name, sizeof name, "/frame-%02u.png", frame_no++);
        if (!out.empty() && !write_png(out + name, surface, w, h)) {
            capture_failed = true;
            return;
        }
        // Hex keeps content-supplied screen IDs valid in the diagnostic JSON.
        const auto runtime_snapshot = runtime->get_snapshot();
        const auto screen_id_hex = hex_text(runtime_snapshot.screen_id.value_or(""));
        std::string recovery_status, recovery_error, setup_error;
        for (const auto& node : last->nodes) {
            if (node.clip.width <= 0 || node.clip.height <= 0) continue;
            if (node.id == "connection_status") recovery_status = node.text.value_or("");
            if (node.id == "connection_error") recovery_error = node.text.value_or("");
            if (node.id == "connection_setup_error") setup_error = node.text.value_or("");
        }
        const auto recovery_error_hex = hex_text(recovery_error);
        const auto setup_error_hex = hex_text(setup_error);
        const auto recovery_status_hex = hex_text(recovery_status);
        std::printf("{\"type\":\"frame\",\"step\":\"%s\",\"file\":\"%s\",\"screen_id_hex\":\"%s\",\"recovery_status_hex\":\"%s\",\"recovery_error_hex\":\"%s\",\"setup_error_hex\":\"%s\",\"appliance_denials\":%u,\"pending_count\":%zu,\"nodes\":%zu,\"colors\":%zu,\"fnv\":\"%08x\",\"reads\":%u,\"failed_reads\":%u,\"missing_assets\":%u}\n", what, name + 1, screen_id_hex.c_str(), recovery_status_hex.c_str(), recovery_error_hex.c_str(), setup_error_hex.c_str(), appliance_denials, runtime_snapshot.pending_count, last->nodes.size(), distinct.size(), fnv(surface), reads, failed_reads, missing_assets);
        last.reset();
    };
    auto run_gesture = [&](GestureAction action) {
        CoreEvent ev; ev.now_ms = ++now; ev.data = CoreGesture{std::move(action)};
        auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); else std::fprintf(stderr, "gesture: %s\n", res.error.message.c_str());
    };
    auto dispatch_input = [&](InputEvent input, linux_host::InputStamp observed_at = {}) {
        pack_install.observe(input, observed_at);
        const bool back = input.kind == InputEvent::Kind::back;
        const bool current_press = !pi_target || screen_activation.activate(
            input, observed_at, screen_runtime, current_frame.screen_instance_id,
            observed_controller_generation, renderer.alarm_overlay_visible());
        const bool activation_edge = current_press && observed_at && !input.repeat &&
            linux_host::remaining_operator_time(*observed_at, InputClock::now()).count() > 0 &&
            (input.kind == InputEvent::Kind::activate || input.kind == InputEvent::Kind::pointer_up);
        const auto physical_screen = activation_edge ? runtime->get_snapshot().screen_instance_id : std::nullopt;
        CoreEvent event;
        event.now_ms = ++now;
        input.timestamp = now;
        event.data = CoreInput{std::move(input)};
        auto result = runtime->dispatch(event);
        if (result.ok) drain(std::move(result.value), physical_screen,
                             physical_screen ? observed_at : std::nullopt, true);
        else if (back && result.error.code == "at_root") {
            // A replace route can leave no history. Never synthesize a touch
            // on a caption, especially after a modal or permission rejection.
            run_gesture(linux_host::gesture_of(GestureAction::Kind::home));
            return true;
        }
        else std::fprintf(stderr, "input dispatch: %s\n", result.error.message.c_str());
        return result.ok;
    };
    auto route_input = [&](const InputEvent& input, linux_host::InputStamp observed_at = {}) {
        const bool direct_probe_input = probe_prompt &&
            probe_prompt->authority.activation(input, observed_at, InputClock::now());
        if (renderer.dialog_input(input)) {
            last = current_frame;
            if (probe_prompt && probe_answer) {
                auto prompt = std::move(*probe_prompt);
                auto answer = std::move(*probe_answer);
                probe_prompt.reset();
                probe_answer.reset();
                const auto* fields = std::get_if<JsonValue::Object>(&answer.data);
                const auto* choice = fields && fields->count("choice") ?
                    std::get_if<std::string>(&fields->at("choice").data) : nullptr;
                if (choice && (*choice == "save" || *choice == "discard") && direct_probe_input &&
                    prompt.authority.current(screen_runtime, runtime->get_snapshot(),
                                             observed_controller_generation, InputClock::now()) &&
                    !renderer.alarm_overlay_visible() && !startup.pending() &&
                    !probe_owner.empty() && prompt.review.owner == probe_owner &&
                    probe_owner == verified_probe_owner()) {
                    auto decision = probe_preferences->confirm(prompt.review, *choice);
                    if (decision.ok && prompt.review.recovery) {
                        // The core restores session fields only on an owner transition.
                        // Retire the draft that opened review before showing the decision.
                        sd->probe_view(JsonValue::Object{});
                        auto reset = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings",
                            sd->settings_root(runtime->get_snapshot().interface_id.value_or("")), {}}});
                        if (reset.ok) drain(std::move(reset.value));
                    }
                    if (decision.ok) publish_probe_preferences();
                    else publish_probe_preferences({{"probe.save", decision.error.code}});
                }
            }
            if (dialog_result) {
                auto result = runtime->dispatch(CoreEvent{++now, std::move(*dialog_result)});
                dialog_result.reset();
                if (result.ok) drain(std::move(result.value));
                else std::fprintf(stderr, "dialog result: %s\n", result.error.message.c_str());
            }
            return true;
        }
        const auto instance = runtime->get_snapshot().screen_instance_id;
        if (!renderer.alarm_overlay_visible() && !renderer.input_owner(instance, std::nullopt)) return true;
        const bool editing = renderer.text_entry_active();
        const bool consumed = renderer.content_input(input, [&, instance](InputEvent editor_input) {
                if (runtime->get_snapshot().screen_instance_id == instance) dispatch_input(std::move(editor_input));
            });
        if (editing != renderer.text_entry_active() && emulated_test_semantics()) {
            std::puts(renderer.text_entry_active() ? "SC_TEST_ENTRY open" : "SC_TEST_ENTRY closed");
            std::fflush(stdout);
        }
        if (consumed) return true;
        return dispatch_input(input, observed_at);
    };
    // Physical keyboard = the "arrow keys" (cross) control scheme, as on the panels and in the browser host.
    ControlScheme scheme = ControlScheme::none;
    auto set_scheme = [&](ControlScheme next) {
        if (next == scheme) return; scheme = next; cfg.controls = next; renderer.entry_controls(next, true);
        CoreEvent ev; ev.now_ms = ++now; ev.data = ControlsChanged{next}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value));
    };
    std::optional<std::pair<bool, bool>> reported_inputs = {{touch_ready, keyboards.count() != 0}};
    std::uint64_t next_input_retry = 0;
    auto publish_input_availability = [&](bool force = false) {
        const auto current = std::make_pair(touch.is_open(), keyboards.count() != 0);
        cfg.capabilities["input_touch"] = current.first;
        cfg.capabilities["input_keyboard"] = current.second;
        if (!force && reported_inputs && *reported_inputs == current) return;
        if (!force && now < next_input_retry) return;
        auto result = runtime->dispatch(CoreEvent{++now, InputAvailabilityChanged{current.first, current.second}});
        if (result.ok) { reported_inputs = current; next_input_retry = 0; drain(std::move(result.value)); }
        else {
            if (next_input_retry == 0) std::fprintf(stderr, "input availability: %s\n", result.error.message.c_str());
            reported_inputs.reset();
            next_input_retry = now + 1000;
        }
    };
    auto focus_info = [&]() {
        linux_host::FocusInfo info; if (!current_frame.focus_id) return info; info.id = *current_frame.focus_id; info.kind = linux_host::FocusInfo::Kind::other;
        for (const auto& n : current_frame.nodes) if (n.id == info.id) {
            switch (n.kind) {
                case PrimitiveKind::text_input: info.kind = linux_host::FocusInfo::Kind::text; break;
                case PrimitiveKind::number_input: info.kind = linux_host::FocusInfo::Kind::number; break;
                case PrimitiveKind::toggle: case PrimitiveKind::list: info.kind = linux_host::FocusInfo::Kind::adjustable; break;
                case PrimitiveKind::canvas: case PrimitiveKind::svg: info.kind = linux_host::FocusInfo::Kind::surface; break;
                default: break;
            }
            break;
        }
        return info;
    };
    auto handle_key = [&](const linux_host::HostKey& key) {
        const auto focus = !renderer.alarm_overlay_visible() && renderer.text_entry_active()
            ? linux_host::FocusInfo{linux_host::FocusInfo::Kind::modal_entry, {}}
            : focus_info();
        auto mapped = linux_host::map_key(key, focus, now, double(h));
        for (auto& input : mapped.inputs) {
            route_input(input, key.observed_at);
        }
        if (mapped.gesture) run_gesture(*mapped.gesture);
    };
    // The mouse wheel scrolls the scrollable container under the pointer (the engine walks up from the node it is given).
    auto handle_wheel = [&](int x, int y, int wheel_x, int wheel_y) {
        const RenderNode* under = nullptr;
        for (auto i = current_frame.nodes.rbegin(); i != current_frame.nodes.rend(); ++i)
            if (i->clip.width > 0 && i->clip.height > 0 && x >= i->clip.x && x < i->clip.x + i->clip.width && y >= i->clip.y && y < i->clip.y + i->clip.height &&
                x >= i->bounds.x && x < i->bounds.x + i->bounds.width && y >= i->bounds.y && y < i->bounds.y + i->bounds.height) { under = &*i; break; }
        if (!under && !active_dialog) return;
        constexpr double step = 48;   // pixels per wheel detent
        InputEvent in;
        in.kind = InputEvent::Kind::scroll;
        in.source = InputEvent::Source::pointer;
        in.x = x;
        in.y = y;
        if (under) in.node_id = under->id;
        in.dx = double(wheel_x) * step;
        in.dy = -double(wheel_y) * step;
        route_input(in);
    };
    auto retire_operator_review = [&](bool notify_current) {
        screen_activation = {};
        if (notify_current && pi_target && !last) last = current_frame;
        retire_probe_prompt();
#ifdef SC_PI_PLUGIN_RUNNER
        if (panel_plugin.active()) {
            if (notify_current) end_plugin(Result<JsonValue>::failure(sc_error("cancelled", "Input lost")), false);
            else panel_plugin.cancel();
        }
#endif
        if (sd && pi_target) sd->gestures().cancel();
        approved_switch.reset();
        if (profile_owner) profile_owner->retired = true;
        bool changed = clear_connection_review();
        changed = retire_pack() || changed;
        changed = cancel_rotation() || changed;
        changed = clear_exit_review() || changed;
        if (live_root.erase("pi_reviewed_selection")) changed = true;
        if (!notify_current) {
            audio_test.reset();
            live_root.erase("pi_audio_test");
            live_root.erase("pi_audio_testing");
        }
        if (notify_current && machine) machine->revoke_operator_requests();
        if (!notify_current) {
            retire_program_review();
        } else if (transfer_consent || verified_transfer_generation) {
            // A completion already queued by the worker must not restore
            // selection permission after the operator loses the input device.
            clear_program_transfer();
            if (notify_current)
                live_root.insert_or_assign("program_transfer", JsonValue::Object{
                    {"type", "uncertain"},
                    {"message", "Input changed. Check controller storage and review the program again."}});
            changed = true;
        }
        if (travel && travel->cancel_review()) {
            live_root["pi_travel"] = travel->state();
            changed = true;
        }
        if (!notify_current || !changed) return;
        auto update = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
        if (update.ok) drain(std::move(update.value));
    };
    auto activate_interface = [&](const std::string& id, PreparedInterface prepared) {
        auto& trial = prepared.trial;
        cfg.theme = std::move(trial.theme);
        active_dialog.reset();
        dialog_result.reset();
        renderer.cancel_dialog();
        renderer.cancel_editor();
        if (machine) machine->retire_runtime(screen_runtime);
        if (audio) audio->retire_runtime(screen_runtime);
        ++screen_runtime; touch_choice_owner.reset(); retire_operator_review(false);
        request_feedback.disconnected(live_root);
        // Switching away from Device setup retires the disconnected interface too.
        suspended_runtime.reset();
        live_root.erase("pi_interface_change_available");
        assets.swap_contents(*prepared.images);
        runtime = std::move(trial.runtime);
#ifdef SC_PI_PLUGIN_RUNNER
        plugin_launches = 0;
#endif
        last.reset();
        renderer.theme_tokens(cfg.theme);
        drain(std::move(trial.effects));
        if (pi_target) {
            sd->load_shortcuts(id);
            auto changed = runtime->dispatch(CoreEvent{++now, CoreGesture{{}, sd->gestures().saved(), sd->favorites().saved()}});
            if (changed.ok) drain(std::move(changed.value));
        }
        { CoreEvent ev; ev.now_ms = ++now; ev.data = HostRootChanged{"settings", sd->settings_root(id), {}}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); }
        if (cfg.capabilities["target_pi"]) refresh_program_library();
        if (!live_root.empty()) {
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (machine_snapshot) {
            auto result = runtime->dispatch(CoreEvent{++now, CoreMachineSnapshot{*machine_snapshot}});
            if (result.ok) drain(std::move(result.value));
        }
        if (auto network = sd->network_root()) {
            CoreEvent ev; ev.now_ms = ++now; ev.data = HostRootChanged{"network", std::move(*network), {}};
            auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value));
        }
        std::fprintf(stderr, "interface: %s\n", id.c_str());
    };
    auto repaint_runtime_frame = [&]() {
        // Independent runtimes can reuse screen IDs and frame revisions.
        // Their incremental damage is invalid against one another's frames.
        if (last) {
            last->dirty_regions = {{0, 0, last->viewport.width, last->viewport.height}};
            current_frame.dirty_regions = last->dirty_regions;
        }
    };
    auto apply_recovery_setup = [&]() {
        const int requested = std::exchange(pending_recovery_setup, 0);
        if (!requested || !sd) return;
        auto report_setup_error = [&](const char* message) {
            live_root["pi_recovery"] = JsonValue::Object{{"message", message}};
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        };
        const auto id = runtime->get_snapshot().interface_id.value_or("");
        if (requested > 0 && !suspended_runtime) {
            if (runtime->get_snapshot().pending_count != 0) {
                report_setup_error("Waiting for outstanding requests to settle. Check the controller before continuing.");
                return;
            }
            constexpr auto setup_path = "shared/device-v1/responsive/pi-recovery-setup.yaml";
            Bytes content;
            if (id.empty() || !sd->read(id, setup_path, content)) {
                std::fprintf(stderr, "device setup is missing from this interface\n");
                report_setup_error("Device setup is missing from this interface.");
                return;
            }
            auto fresh = create_runtime(cfg);
            if (!fresh.ok) { std::fprintf(stderr, "device setup runtime: %s\n", fresh.error.message.c_str()); report_setup_error("Device setup could not be opened."); return; }
            if (machine) machine->retire_runtime(screen_runtime);
            if (audio) audio->retire_runtime(screen_runtime);
            ++screen_runtime; touch_choice_owner.reset(); retire_operator_review(false);
            suspended_runtime = std::move(runtime);
            runtime = std::move(fresh.value);
            active_dialog.reset(); dialog_result.reset(); renderer.cancel_dialog(); renderer.cancel_editor();
            auto started = runtime->dispatch(CoreEvent{++now, CoreStart{id, setup_path}});
            if (started.ok) drain(std::move(started.value));
            if (!started.ok || runtime->get_snapshot().screen_id != "pi_recovery_setup") {
                std::fprintf(stderr, "device setup could not be opened\n");
                runtime = std::move(suspended_runtime);
                report_setup_error("Device setup could not be opened.");
                repaint_runtime_frame();
                return;
            }
            live_root.erase("pi_recovery");
            live_root["pi_interface_change_available"] = can_change_setup_interface();
        } else if (requested < 0 && suspended_runtime) {
            if (machine) machine->retire_runtime(screen_runtime);
            if (audio) audio->retire_runtime(screen_runtime);
            ++screen_runtime; touch_choice_owner.reset(); retire_operator_review(false);
            runtime = std::move(suspended_runtime);
            live_root.erase("pi_interface_change_available");
        } else return;
        // A suspended runtime may have missed keyboard hot-plug changes while setup was open.
        auto controls = runtime->dispatch(CoreEvent{++now, ControlsChanged{scheme}});
        if (controls.ok) drain(std::move(controls.value));
        else std::fprintf(stderr, "input controls: %s\n", controls.error.message.c_str());
        publish_input_availability(true);
        const auto current_id = runtime->get_snapshot().interface_id.value_or(id);
        auto settings = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings", sd->settings_root(current_id), {}}});
        if (settings.ok) drain(std::move(settings.value));
        auto live = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
        if (live.ok) drain(std::move(live.value));
        if (machine_snapshot) {
            auto state = runtime->dispatch(CoreEvent{++now, CoreMachineSnapshot{*machine_snapshot}});
            if (state.ok) drain(std::move(state.value));
        }
        if (auto network = sd->network_root()) {
            auto state = runtime->dispatch(CoreEvent{++now, HostRootChanged{"network", std::move(*network), {}}});
            if (state.ok) drain(std::move(state.value));
        }
        repaint_runtime_frame();
    };
    auto apply_pending_switch = [&]() {
        if (!pending_switch) return;
        auto trial = std::exchange(pending_switch, std::nullopt);
        const auto id = trial->trial.runtime->get_snapshot().interface_id.value();
        activate_interface(id, std::move(*trial));
        repaint_runtime_frame();
    };
    if (sd) {
        bool started = false;
        for (const auto& id : sd->candidates()) {
            auto loaded = sd->load(id);
            if (!loaded.ok) continue;
            auto trial = trial_interface(loaded.value);
            if (!trial) continue;
            if (boot_profile) {
                activate_profile(std::move(*boot_profile));
                boot_profile.reset();
            }
            activate_interface(id, std::move(*trial));
            started = true;
            break;
        }
        if (!started) {
            std::fprintf(stderr, "no interface could be started\n");
            return pi_target && live_display ? 78 : 4;
        }
    } else {
    { CoreEvent ev; ev.now_ms = now; ev.data = CoreStart{"linux-host", entry}; auto res = runtime->dispatch(ev); if (!res.ok) { std::fprintf(stderr, "start: %s\n", res.error.message.c_str()); return 4; } drain(std::move(res.value)); }
    }
    snapshot("start");
    for (const auto& step : script) {   // "tap:X,Y" | "key:Name" (e.g. Enter, ArrowDown) | "text:abc" | "wheel:X,Y,DETENTS" | "menu:X,Y" (right click)
        for (int i = 0; i < 4; ++i) { CoreEvent ev; ev.now_ms = now += 20; ev.data = Tick{}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); }   // let pending navigation settle
        const auto colon = step.find(':'); const std::string verb = step.substr(0, colon), arg = colon == std::string::npos ? "" : step.substr(colon + 1);
        if (verb == "tap" || verb == "tap-id") {
            double x = 0, y = 0;
            if (verb == "tap-id") {
                const RenderNode* found = nullptr;
                for (const auto& node : current_frame.nodes) if (node.id == arg && node.interaction.enabled) {
                    if (found) { std::fprintf(stderr, "script target is ambiguous: %s\n", arg.c_str()); return 4; }
                    found = &node;
                }
                if (!found) { std::fprintf(stderr, "script target is unavailable: %s\n", arg.c_str()); return 4; }
                const double left = std::max(found->bounds.x, found->clip.x);
                const double top = std::max(found->bounds.y, found->clip.y);
                const double right = std::min(found->bounds.x + found->bounds.width, found->clip.x + found->clip.width);
                const double bottom = std::min(found->bounds.y + found->bounds.height, found->clip.y + found->clip.height);
                if (right <= left || bottom <= top) { std::fprintf(stderr, "script target is clipped: %s\n", arg.c_str()); return 4; }
                x = (left + right) / 2; y = (top + bottom) / 2;
            } else std::sscanf(arg.c_str(), "%lf,%lf", &x, &y);
            for (bool down : {true, false}) { InputEvent in; in.kind = down ? InputEvent::Kind::pointer_down : InputEvent::Kind::pointer_up; in.source = InputEvent::Source::touch; in.x = x; in.y = y; in.pressed = down; in.timestamp = now;
                if (!route_input(in)) return 4; }
        } else if (verb == "key" || verb == "text") {
            set_scheme(ControlScheme::cross);
            std::vector<std::string> keys; if (verb == "key") keys.push_back(arg); else for (char c : arg) keys.emplace_back(1, c);
            for (const auto& k : keys) { linux_host::HostKey key; key.name = k; if (k.size() == 1) key.text = k; handle_key(key); }
        } else if (verb == "wheel") {
            int x = 0, y = 0, d = 0; std::sscanf(arg.c_str(), "%d,%d,%d", &x, &y, &d); handle_wheel(x, y, 0, d);
        } else if (verb == "wait") {
            char* end = nullptr;
            const bool wait_for_result = arg == "profile-save" || arg == "keyboard-save" || arg == "mounted-scan" ||
                arg == "pack-check" || arg == "screen-check" || arg == "mounted-import" || arg == "program-review" || arg == "audio" || arg == "serial-scan";
            const auto result_pending = [&]() {
                if (arg == "pack-check") return pack_install.pending();
                if (arg == "screen-check") return screen_check.valid();
                if (arg == "profile-save") return profile_write.valid();
                if (arg == "keyboard-save") return keyboard_write.valid();
                if (arg == "serial-scan") return serial_scan.valid();
                if (arg == "mounted-scan") return media_scan.pending();
                if (arg == "program-review") return program_review.pending();
                if (arg == "audio") return audio && audio->pending();
                return media_import.pending();
            };
            const auto milliseconds = wait_for_result ? 45000 : std::strtol(arg.c_str(), &end, 10);
            if (!wait_for_result && (!end || *end || milliseconds <= 0 || milliseconds > 10000)) {
                std::fprintf(stderr, "script wait requires milliseconds or a supported operation name\n");
                return 2;
            }
            const auto start = std::chrono::steady_clock::now();
            const auto deadline = start + std::chrono::milliseconds(milliseconds);
            const auto offset = now;
            do {
                advance_clock(offset, start);
                machine_events();
                apply_recovery_setup();
                program_review_events();
                tick();
                if (wait_for_result && !result_pending()) break;
                std::this_thread::sleep_until(std::min(deadline, std::chrono::steady_clock::now() +
                    std::chrono::milliseconds(10)));
            } while (std::chrono::steady_clock::now() < deadline);
            advance_clock(offset, start);
            machine_events();
            apply_recovery_setup();
            program_review_events();
            tick();
            if (wait_for_result && result_pending()) {
                std::fprintf(stderr, "operation %s did not finish in the script wait\n", arg.c_str());
                return 4;
            }
        } else if (verb == "menu") {
            run_gesture(linux_host::gesture_of(GestureAction::Kind::screen_context_menu));
        }
        apply_recovery_setup();
        apply_pending_switch();
        snapshot(step.c_str());
    }
    if (!drm_device.empty()) { // live: scanout every painted strip, feed touch, tick the engine until SIGTERM/SIGINT
        std::signal(SIGTERM, on_signal); std::signal(SIGINT, on_signal);
        std::vector<linux_host::PointerEvent> events; std::vector<linux_host::HostKey> keys;
        std::future<std::unique_ptr<linux_host::EvdevInput>> touch_reconnect;
        bool reported_touch_release = touch.awaiting_release(), reported_touch_open = touch.is_open();
        bool reported_touch_position = touch.position_known();
        bool reported_touch_suppressed = touch.suppressed_contact();
        std::uint64_t next_scan = 0, next_touch_scan = 0; int pointer_x = int(w / 2), pointer_y = int(h / 2);
        const auto clock_start = std::chrono::steady_clock::now();
        linux_host::PiScreenIdle idle(clock_start);
        bool timeout_inhibited = false;
        const auto clock_offset = now;
        while (!stop_requested) {
            advance_clock(clock_offset, clock_start);
            machine_events();
            apply_recovery_setup();
            program_review_events();
            const auto elapsed = std::chrono::steady_clock::now() - clock_start;
            host_time_us.store(1000000 + std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count());
            if (sd) {
                const auto update = sd->poll_network();
                if (update.settings_changed) {
                    auto settings = runtime->dispatch(CoreEvent{++now, HostRootChanged{"settings", sd->settings_root(runtime->get_snapshot().interface_id.value_or("")), {}}});
                    if (settings.ok) drain(std::move(settings.value));
                }
                if (update.network_changed) {
                    if (auto network = sd->network_root()) {
                        CoreEvent ev; ev.now_ms = ++now; ev.data = HostRootChanged{"network", std::move(*network), {}};
                        auto result = runtime->dispatch(ev);
                        if (result.ok) drain(std::move(result.value));
                    }
                }
            }
            if (now >= next_scan) {   // hot-plug: look for keyboards every two seconds; the arrow-key scheme is on while one is present
                next_scan = now + 2000;
                if (keyboards.scan() || scheme == ControlScheme::none) { if (keyboards.count()) { std::fprintf(stderr, "keyboard: %zu present\n", keyboards.count()); set_scheme(ControlScheme::cross); } else set_scheme(ControlScheme::none); }
            }
            keys.clear();
            // A removed device or lost evdev synchronization retires operator consent.
            if (keyboards.poll(keys)) {
                retire_operator_review(true);
                touch_choice_owner.reset();
                if (keyboards.count() == 0) set_scheme(ControlScheme::none);
            }
            auto* gestures = pi_target && sd ? &sd->gestures() : nullptr;
            if (gestures) gestures->keyboard(keyboards.supports_shortcuts());
            auto special_key = [&](std::optional<ButtonTransition> edge) {
                if (!gestures) return;
                if (suspended_runtime || idle.blank() || active_dialog || renderer.alarm_overlay_visible() ||
                    renderer.text_entry_active()) { gestures->cancel(); return; }
                if (auto action = gestures->input(current_frame.screen_instance_id.value_or(0), now, edge))
                    run_gesture(std::move(*action));
            };
            for (const auto& key : keys) {
                if (idle.key(InputClock::now(), key.pressed, key.repeat)) {
                    if (gestures) gestures->cancel();
                    continue;
                }
                if (gestures && (key.name == "F2" || key.name == "F3")) {
                    if (key.control || key.alt || key.shift) gestures->cancel();
                    else special_key(ButtonTransition{key.name == "F2" ? PressButton::enter : PressButton::back,
                                                      key.pressed, double(now), key.repeat});
                    continue;
                }
                handle_key(key);
            }
            special_key({});
            events.clear(); touch.poll(events);
            for (const auto& raw : events) {
                const auto pe = rotated ? linux_host::half_turn_pointer(raw, int(w), int(h)) : raw;
                using Pointer = linux_host::PointerEvent::Kind;
                const bool wake = idle.pointer(InputClock::now(), pe.kind == Pointer::down,
                                              pe.kind == Pointer::up || pe.kind == Pointer::cancel);
                if (pe.kind == linux_host::PointerEvent::Kind::cancel) {
                    retire_operator_review(true);
                    touch_choice_owner.reset();
                    InputEvent cancel;
                    cancel.kind = InputEvent::Kind::pointer_cancel;
                    cancel.source = InputEvent::Source::touch;
                    // Clear renderer-owned presses as well as the runtime's capture.
                    if (!renderer.dialog_input(cancel)) renderer.content_input(cancel, [](InputEvent) {});
                    dispatch_input(cancel);
                    continue;
                }
                if (wake) continue;
                if (pe.kind == linux_host::PointerEvent::Kind::wheel) { handle_wheel(int(pe.x), int(pe.y), pe.wheel_x, pe.wheel_y); continue; }
                if (pe.kind == linux_host::PointerEvent::Kind::secondary) { run_gesture(linux_host::gesture_of(GestureAction::Kind::screen_context_menu)); continue; }
                std::fprintf(stderr, "touch: %s %d,%d\n", pe.kind == linux_host::PointerEvent::Kind::down ? "down" : pe.kind == linux_host::PointerEvent::Kind::up ? "up" : "move", int(pe.x), int(pe.y)); InputEvent in; in.source = InputEvent::Source::touch; in.x = pe.x; in.y = pe.y; in.timestamp = now;
                in.kind = pe.kind == linux_host::PointerEvent::Kind::down ? InputEvent::Kind::pointer_down : pe.kind == linux_host::PointerEvent::Kind::up ? InputEvent::Kind::pointer_up : InputEvent::Kind::pointer_move;
                in.pressed = pe.kind != linux_host::PointerEvent::Kind::up;
                route_input(in, pe.observed_at);
            }
            if (touch_scan.valid() && touch_scan.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                try {
                    auto scanned = touch_scan.get();
                    touch_candidates.clear();
                    if (!scanned.complete) touch_message = "Could not read all input devices. Check permissions and scan again.";
                    else if (scanned.devices.size() > 32) touch_message = "More than 32 touchscreens found. Disconnect extras and scan again.";
                    else {
                        touch_candidates = std::move(scanned.devices);
                        touch_message = touch_candidates.empty() ? "No touchscreens found." : touch_config_replaceable ?
                            "Choosing a touchscreen replaces the invalid saved selection." : "Choose a touchscreen.";
                    }
                } catch (const std::exception&) { touch_message = "Touchscreen discovery failed."; }
                publish_touch_root();
                auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (result.ok) drain(std::move(result.value));
            }
            if (touch_choice.valid() && touch_choice.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                try {
                    auto candidate = touch_choice.get();
                    const auto identity = candidate ? candidate->reconnect_identity() : std::nullopt;
                    const auto active = runtime->get_snapshot();
                    const bool same_owner = linux_host::touch_choice_current(touch_choice_owner, screen_runtime,
                                                                             active.session_id, active.screen_instance_id);
                    if (!same_owner) touch_message = "Touchscreen selection canceled. Choose it again.";
                    else if (!candidate || !identity || !touch_choice_identity ||
                             linux_host::unique_touch_identity(*touch_choice_identity, {*identity}) != 0)
                        touch_message = "Touchscreen changed or is unavailable. Scan again.";
                    else {
                        retire_operator_review(true);
                        InputEvent cancel; cancel.kind = InputEvent::Kind::pointer_cancel; cancel.source = InputEvent::Source::touch;
                        if (!renderer.dialog_input(cancel)) renderer.content_input(cancel, [](InputEvent) {});
                        dispatch_input(cancel);
                        touch.close();
                        if (!touch.select_identity(*identity) || !touch.adopt_reconnection(*candidate))
                            touch_message = "Could not activate touchscreen. Scan again.";
                        else {
                            touch_candidates.clear(); touch_selected = false;
                            if (!touch_config_error.empty() && !touch_config_replaceable)
                                touch_message = "Touchscreen active for this session. Saved selection needs repair.";
                            else {
                                try {
                                    touch_write = std::async(std::launch::async,
                                        [host = sd, selected = *identity, replace_invalid = touch_config_replaceable] {
                                            return host->save_touch_identity(selected, replace_invalid);
                                        });
                                    touch_message = "Saving touchscreen selection…";
                                } catch (const std::system_error&) { touch_message = "Touchscreen active, but selection could not be saved."; }
                            }
                        }
                    }
                } catch (const std::exception&) { touch_message = "Could not select touchscreen."; }
                touch_choice_owner.reset(); touch_choice_identity.reset();
                publish_touch_root();
                auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (result.ok) drain(std::move(result.value));
            }
            if (touch_reconnect.valid() && touch_reconnect.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                try {
                    auto candidate = touch_reconnect.get();
                    if (candidate && touch.adopt_reconnection(*candidate))
                        std::fprintf(stderr, "touch: original device reconnected; release before next touch\n");
                } catch (const std::exception&) { std::fprintf(stderr, "touch: reconnect scan failed\n"); }
            }
            if (!touch.is_open() && !touch_reconnect.valid() && !touch_choice.valid() && now >= next_touch_scan) {
                next_touch_scan = now + 2000;
                if (auto identity = touch.reconnect_identity()) {
                    try {
                        touch_reconnect = std::async(std::launch::async, [identity = std::move(*identity), w, h] {
                            return linux_host::EvdevInput::find_reconnection(identity, "/dev/input", int(w), int(h));
                        });
                    } catch (const std::system_error&) { std::fprintf(stderr, "touch: could not start reconnect scan\n"); }
                }
            }
            if (pi_target && (touch.awaiting_release() != reported_touch_release || touch.is_open() != reported_touch_open ||
                              touch.position_known() != reported_touch_position ||
                              touch.suppressed_contact() != reported_touch_suppressed)) {
                const bool awaiting_release = touch.awaiting_release();
                publish_touch_root();
                auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (result.ok) { reported_touch_release = awaiting_release; reported_touch_open = touch.is_open();
                    reported_touch_position = touch.position_known(); reported_touch_suppressed = touch.suppressed_contact();
                    drain(std::move(result.value)); }
            }
            publish_input_availability();
            tick();
            apply_recovery_setup();
            apply_pending_switch();
            if (last) snapshot("live");
            if (pi_target && sd) {
                if (orientation && orientation->rotated() != rotated) {
                    // Retire any contact begun against the previous pixel map.
                    InputEvent cancel;
                    cancel.kind = InputEvent::Kind::pointer_cancel;
                    cancel.source = InputEvent::Source::touch;
                    route_input(cancel);
                    rotated = orientation->rotated();
                    drm.half_turn(rotated);
                    if (!scanout_blank) drm.present(surface.data(), 0, 0, w, h);
                }
                const bool inhibit = (orientation && (orientation->reviewing() || orientation->pending())) ||
                    machine || machine_config_error || applying_profile || pending_profile ||
                    profile_write.valid() || transfer_consent || exit_review || active_dialog || renderer.alarm_overlay_visible() ||
                    (!touch.is_open() && !keyboards.count());
                if (timeout_inhibited != inhibit) {
                    timeout_inhibited = inhibit;
                    live_root["pi_timeout_inhibited"] = inhibit;
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) drain(std::move(result.value));
                }
                idle.update(InputClock::now(), sd->screen_timeout_seconds(), !inhibit);
                if (scanout_blank != idle.blank()) {
                    scanout_blank = idle.blank();
                    if (scanout_blank) drm.blank();
                    else drm.present(surface.data(), 0, 0, w, h);
                }
            }
            renderer.tick(); std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        flush_hook = nullptr;
    }
    renderer.shutdown();
    return !capture_failed && (frame_no || !drm_device.empty()) ? 0 : 5;
}
static std::optional<Viewport::Shape> replay_shape(std::string_view value) {
    if (value == "round") return Viewport::Shape::round;
    if (value == "rect") return Viewport::Shape::rect;
    std::fprintf(stderr, "Replay shape must be rect or round\n");
    return std::nullopt;
}

int main(int argc, char** argv) {
    if (argc > 6 && std::string(argv[1]) == "--run") { // --run DIR ENTRY OUTDIR W H [--shape rect|round] [--theme FILE] [--tap X,Y]...
        std::vector<std::string> taps; std::string theme, drm, touch;
        auto shape = Viewport::Shape::rect;
        if ((argc - 7) % 2 != 0) {
            std::fprintf(stderr, "Replay options require a value\n");
            return 2;
        }
        for (int a = 7; a + 1 < argc; a += 2) {
            const std::string_view option = argv[a], value = argv[a + 1];
            if (option == "--shape") {
                const auto parsed = replay_shape(value);
                if (!parsed) return 2;
                shape = *parsed;
            } else if (option == "--theme") theme = value;
            else if (option == "--drm") drm = value;
            else if (option == "--touch") touch = value;
            else if (option == "--menu") taps.push_back("menu:0");
            else if (option == "--tap" || option == "--tap-id" || option == "--key" || option == "--text" || option == "--wheel" || option == "--wait")
                taps.push_back(std::string(option.substr(2)) + ":" + std::string(value));
        }
        return run_interface(argv[2], argv[3], argv[4], unsigned(std::atoi(argv[5])), unsigned(std::atoi(argv[6])), theme, taps, drm, touch, nullptr, shape);
    }
    if (argc > 7 && std::string(argv[1]) == "--sd") { // Installed SD layout with optional --shape rect|round.
        std::vector<std::string> taps; std::string theme, drm, touch;
        auto shape = Viewport::Shape::rect;
        for (int a = 7; a + 1 < argc; a += 2) {
            const std::string_view option = argv[a], value = argv[a + 1];
            if (option == "--shape") {
                const auto parsed = replay_shape(value);
                if (!parsed) return 2;
                shape = *parsed;
            } else if (option == "--theme") theme = value;
            else if (option == "--drm") drm = value;
            else if (option == "--touch") touch = value;
            else if (option == "--menu") taps.push_back("menu:0");
            else if (option == "--tap" || option == "--tap-id" || option == "--key" || option == "--text" || option == "--wheel" || option == "--wait")
                taps.push_back(std::string(option.substr(2)) + ":" + std::string(value));
        }
        const char* target = std::getenv("SC_HOST_TARGET");
        const bool packaged = !drm.empty() && target && std::string_view(target) == "pi";
        int status = 3;
        {
            linux_host::SdHost sd;
            std::string error;
            if (!sd.open(argv[2], argv[3], theme, error)) {
                std::fprintf(stderr, "sd: %s\n", error.c_str());
                if (packaged) status = 78;
            } else {
                status = run_interface("", "", argv[4], unsigned(std::atoi(argv[5])),
                                       unsigned(std::atoi(argv[6])), theme, taps, drm, touch, &sd, shape);
            }
        }
        // Only a storage or entry-screen failure enters the isolated display.
        // Destroy the machine owner and release DRM before replacing the
        // process. The recovery launcher uses --run, so it cannot recurse.
        if (packaged && status == 78) {
            constexpr auto launcher = "/usr/libexec/smoothie-control-start";
            ::execl(launcher, launcher, "--storage-unavailable", static_cast<char*>(nullptr));
            std::perror("storage recovery launcher");
        }
        return status;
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
            if (!write_png(std::string(argv[2]) + "/" + name + ".png", px, w, h)) {
                std::printf("{\"fixture\":\"%s\",\"status\":\"error\",\"error\":\"capture failed\"}\n", name.c_str());
                ++failures;
                continue;
            }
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
    FILE* f = std::fopen(out, "wb");
    if (!f) return 5;
    const bool complete = std::fwrite(px.data(), 2, px.size(), f) == px.size();
    return std::fclose(f) == 0 && complete ? 0 : 5;
}
static uint32_t crc32_of(const uint8_t* d, size_t n, uint32_t c = 0xffffffffu) { for (size_t i = 0; i < n; ++i) { c ^= d[i]; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1))); } return c; }
static void put32(std::string& s, uint32_t v) { for (int i = 3; i >= 0; --i) s += char(v >> (8 * i)); }
static void chunk(std::string& png, const char* type, const std::string& body) {
    put32(png, uint32_t(body.size())); std::string tb = std::string(type) + body; png += tb; put32(png, ~crc32_of(reinterpret_cast<const uint8_t*>(tb.data()), tb.size()));
}
static bool write_png(const std::string& path, const std::vector<uint16_t>& px, unsigned w, unsigned h) {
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
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool complete = std::fwrite(png.data(), 1, png.size(), f) == png.size();
    return std::fclose(f) == 0 && complete;
}
