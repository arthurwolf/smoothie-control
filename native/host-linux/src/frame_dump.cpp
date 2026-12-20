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
#include "display/drm_display.hpp"
#include "input/evdev_input.hpp"
#include "input/keyboard_input.hpp"
#include "input/control_mapper.hpp"
#include "src/sd_host.hpp"
#include "src/machine_worker.hpp"
#include "src/machine_profile.hpp"
#include "src/program_review.hpp"
#include "src/screen_source_manifest.hpp"
#include "src/operator_control_policy.hpp"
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
static Result<std::optional<linux_host::SavedMachineProfile>> configured_machine(const linux_host::SdHost& sd) {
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
    const bool touch_ready = live_display && !touch_device.empty() && touch.open(touch_device, int(w), int(h));
    if (live_display && !touch_device.empty()) {
        if (touch_ready) std::fprintf(stderr, "touch: %s open, display %ux%u\n", touch_device.c_str(), w, h);
        else std::fprintf(stderr, "touch: %s (continuing without input)\n", touch.error().c_str());
    }
    linux_host::EvdevKeyboards keyboards(std::getenv("SC_KEYBOARD_LAYOUT") ? std::getenv("SC_KEYBOARD_LAYOUT") : "us");
    if (live_display) keyboards.scan();
    BoardProfile p; p.id = "linux-headless"; p.complete = true; p.emulated = true; p.width = w; p.height = h;
    surface_width = w; surface.assign(size_t(w) * h, 0);
    if (!drm_device.empty()) flush_hook = [&](int x, int y, int fw, int fh) { drm.present(surface.data(), unsigned(x), unsigned(y), unsigned(fw), unsigned(fh)); };
    Board board{p}; Volume store{board}; AssetCache assets{store, 4u << 20}; Diagnostics diagnostics; Renderer renderer{board, assets, diagnostics};
    if (!board.initialize(true).ok() || !renderer.initialize(8).ok()) { std::fprintf(stderr, "renderer init failed\n"); return 3; }
    renderer.entry_controls(ControlScheme::none, true);
    RuntimeConfig cfg; cfg.viewport.width = w; cfg.viewport.height = h; cfg.viewport.shape = shape; cfg.measurement_port = &renderer;
    cfg.registry = &generated_component_registry();
    cfg.capabilities["input_touch"] = touch_ready;
    cfg.capabilities["input_keyboard"] = keyboards.count() != 0;
    const char* host_target = std::getenv("SC_HOST_TARGET");
    cfg.capabilities["target_pi"] = sd && host_target && std::string_view(host_target) == "pi";
    const auto screen_sources = cfg.capabilities["target_pi"] ? linux_host::ScreenSourceManifest::load(
        "/usr/share/smoothie-control/screen-sources.sha256") : linux_host::ScreenSourceManifest{};
    cfg.capabilities["verify_screen_sources"] = cfg.capabilities["target_pi"];
    Bytes theme_bytes; if (!theme_file.empty()) { if (!read_file(theme_file, theme_bytes)) { std::fprintf(stderr, "theme unreadable\n"); return 3; }
        auto decoded = decode_theme(theme_bytes, cfg.limits, theme_file); if (!decoded.ok) { std::fprintf(stderr, "theme: %s\n", decoded.error.message.c_str()); return 3; } cfg.theme = std::move(decoded.value); }
    // Register the initial typography before layout can measure the first screen.
    renderer.theme_tokens(cfg.theme);
    auto created = create_runtime(cfg); if (!created.ok) { std::fprintf(stderr, "runtime: %s\n", created.error.message.c_str()); return 3; }
    auto runtime = std::move(created.value);
    std::unique_ptr<linux_host::MachineWorker> machine;
    std::optional<ScError> machine_config_error;
    JsonValue::Object live_root;
    U32 screen_runtime = 0;
    std::optional<MachineSnapshot> machine_snapshot;
    std::optional<linux_host::SavedMachineProfile> pending_profile;
    std::future<Result<linux_host::SavedMachineProfile>> profile_write;
    bool applying_profile = false;
    const bool environment_profile = std::getenv("SC_MACHINE_SERIAL") ||
        std::getenv("SC_MACHINE_HTTP_ORIGIN") || std::getenv("SC_MACHINE_GENERATION");
    auto activate_profile = [&](linux_host::SavedMachineProfile saved) {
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
            {"axes", axes},
            {"observe_endstops", profile.capabilities.count("query.endstops") != 0 ? "on" : "off"},
            {"allow_job_pause", profile.capabilities.count("job.pause") != 0 ? "on" : "off"},
            {"transport", network ? "HTTP" : "Serial"}});
        live_root.insert_or_assign("controller_connection_enabled", true);
        machine_config_error.reset();
        live_root.erase("controller_profile_error");
        machine = std::make_unique<linux_host::MachineWorker>(
            std::move(saved.config), std::move(saved.expected_usb_serial),
            std::move(saved.expected_installation_id));
    };
    if (sd) {
        auto configured = configured_machine(*sd);
        if (configured.ok && configured.value) {
            activate_profile(std::move(*configured.value));
        } else if (!configured.ok) {
            machine_config_error = std::move(configured.error);
            std::fprintf(stderr, "machine configuration: %s\n", machine_config_error->code.c_str());
            machine_snapshot.emplace();
            machine_snapshot->connection_state = MachineSnapshot::ConnectionState::error;
        }
    }
    std::string pending_switch; std::uint64_t now = 1; unsigned frame_no = 0, reads = 0, failed_reads = 0, missing_assets = 0; std::optional<RenderFrame> last; RenderFrame current_frame;
    if (machine_config_error) {
        live_root.emplace("controller_profile_error", machine_config_error->message);
        live_root.emplace("controller_identity", JsonValue::Object{
            {"status", "unavailable"}, {"error", machine_config_error->code}});
    }
    linux_host::ProgramCommand program_review;
    linux_host::ProgramCommand media_scan;
    linux_host::ProgramCommand media_import;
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
    auto refresh_program_library = [&] {
        program_review_owner.reset();
        clear_program_transfer();
        live_root.erase("program_review");
        auto library = sd->program_library_root();
        auto& fields = std::get<JsonValue::Object>(library.data);
        live_root.insert_or_assign("program_library", std::move(fields.at("program_library")));
    };
    std::optional<RequestKey> pending_pause_feedback;
    auto clear_pause_feedback = [&] {
        pending_pause_feedback.reset();
        live_root.erase("pause_request_result");
    };
    auto record_machine_result = [&](const CoreMachineCompleted& completed) {
        using Delivery = DeliveryState;
        const char* delivery;
        switch (completed.delivery_state) {
        case Delivery::not_sent: delivery = "not_sent"; break;
        case Delivery::acknowledged: delivery = "acknowledged"; break;
        case Delivery::partially_sent:
        case Delivery::sent_unacknowledged:
        case Delivery::outcome_unknown:
        default: delivery = "outcome_unknown"; break;
        }
        JsonValue::Object feedback{{"ok", completed.result.ok}, {"delivery", delivery}};
        if (!completed.result.ok) {
            feedback.emplace("code", completed.result.error.code);
            feedback.emplace("message", completed.result.error.message);
        }
        if (pending_pause_feedback && *pending_pause_feedback == completed.key) {
            live_root.insert_or_assign("pause_request_result", feedback);
            pending_pause_feedback.reset();
        }
        live_root.insert_or_assign("machine_request_result", std::move(feedback));
    };
    using InputClock = std::chrono::steady_clock;
    std::optional<RequestKey> active_dialog;
    std::optional<DialogResult> dialog_result;
    auto drain = [&](std::vector<CoreEffect> effects, std::optional<U32> physical_screen = {},
                     std::optional<InputClock::time_point> activation_at = {}) {
        std::deque<CoreEffect> queue(effects.begin(), effects.end());
        auto input_effects = queue.size();
        while (!queue.empty()) {
            const bool from_input_dispatch = input_effects != 0;
            if (from_input_dispatch) --input_effects;
            CoreEffect e = std::move(queue.front()); queue.pop_front();
            if (auto* r = std::get_if<ReadContent>(&e)) {
                ++reads; Bytes bytes; std::string rel = r->path; while (!rel.empty() && rel[0] == '/') rel.erase(0, 1);
                CoreEvent ev; ev.now_ms = ++now;
                if (sd ? sd->read(r->interface_id, r->path, bytes) : read_file(dir + "/" + rel, bytes)) ev.data = ContentLoaded{r->key, r->path, std::move(bytes)};
                else { ++failed_reads; ev.data = ContentFailed{r->key, sc_error("not_found", rel)}; }
                auto res = runtime->dispatch(ev); if (res.ok) for (auto& x : res.value) queue.push_back(std::move(x));
                else std::fprintf(stderr, "dispatch: %s %s\n", res.error.code.c_str(), res.error.message.c_str());
            } else if (auto* r = std::get_if<Render>(&e)) {
                if (machine && current_frame.screen_instance_id != r->frame().screen_instance_id)
                    machine->revoke_operator_requests();
                current_frame = r->frame();
                last = std::move(r->frame());
            }
            else if (auto* w = std::get_if<SettingWrite>(&e)) {   // set_setting: the settings service persists it and replies with the authoritative root
                if (sd && cfg.capabilities["target_pi"] && w->key == "controller_profile.connection") {
                    const auto* enabled = std::get_if<bool>(&w->value.data);
                    if (enabled && *enabled && profile_write.valid()) continue;
                    if (enabled && *enabled && pending_profile && !applying_profile && !profile_write.valid()) {
                        applying_profile = true;
                        live_root.insert_or_assign("controller_profile_applying", true);
                        if (machine) machine->request_stop();
                    } else if (enabled && machine && !applying_profile && machine->set_connection_enabled(*enabled)) {
                        live_root.insert_or_assign("controller_connection_enabled", *enabled);
                    }
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && cfg.capabilities["target_pi"] && w->key == "controller_profile.save") {
                    if (applying_profile || profile_write.valid()) continue;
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
                    const auto control = std::find_if(current_frame.nodes.begin(), current_frame.nodes.end(),
                        [control_id](const RenderNode& node) {
                            return node.id == control_id && node.kind == PrimitiveKind::button &&
                                   node.interaction.enabled && node.clip.width > 0 && node.clip.height > 0;
                        });
                    if (!machine || !from_input_dispatch || !physical_screen || !activation_at ||
                        active.screen_instance_id != physical_screen || program_review_owner != physical_screen ||
                        current_frame.screen_instance_id != physical_screen || control == current_frame.nodes.end() ||
                        !source || source->root != ContentRoot::sd ||
                        source->relative != "data/screens/src/shared/device-v1/responsive/local-programs.yaml" ||
                        !active.screen_source_sha256 || !screen_sources.matches(source->relative, *active.screen_source_sha256))
                        continue;
                    const auto review = live_root.find("program_review");
                    const auto* fields = review == live_root.end() ? nullptr :
                        std::get_if<JsonValue::Object>(&review->second.data);
                    if (!fields || transfer_consent) continue;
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
                        Origin origin;
                        origin.service = Origin::Service::core;
                        origin.screen_instance_id = physical_screen;
                        origin.node_id = control_id;
                        const bool queued = machine->submit_selection({
                            *digest, static_cast<std::size_t>(*size), screen_runtime,
                            std::move(origin), *activation_at, [consent] { return consent->load(); }, media});
                        if (queued) {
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
                    if (queued) transfer_consent = std::move(consent);
                    live_root.insert_or_assign("program_transfer", JsonValue::Object{
                        {"type", queued ? "pending" : "error"},
                        {"message", queued ? "Sending program to controller…" : "Controller is busy or its installation ID is unverified."}});
                    auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                    if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                    continue;
                }
                if (sd && cfg.capabilities["target_pi"] &&
                    (w->key == "program_library.refresh" || w->key == "program_library.review")) {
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
                if (sd) { auto outcome = sd->write(*w); if (outcome.switch_to) pending_switch = *outcome.switch_to;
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
                if (request->intent.kind == MachineIntent::Kind::job_pause)
                    pending_pause_feedback = request->key;
                bool denied = false;
                if (machine && !linux_host::core_observation(request->intent.kind)) {
                    const auto active = runtime->get_snapshot();
                    const auto source = active.interface_id && active.screen_path ?
                        interface_content_path(*active.interface_id, *active.screen_path) : std::nullopt;
                    denied = !from_input_dispatch || active.screen_instance_id != physical_screen ||
                        !linux_host::operator_activation(*request, physical_screen) ||
                        !source || source->root != ContentRoot::sd || !active.screen_source_sha256 ||
                        !screen_sources.matches(source->relative, *active.screen_source_sha256) ||
                        !linux_host::approved_operator_control(source->relative, *request, current_frame);
                }
                if (machine && !denied && machine->submit(*request, screen_runtime,
                    linux_host::core_observation(request->intent.kind) ? std::nullopt : activation_at)) continue;
                auto error = denied ? sc_error("permission_denied", "Host denied operation")
                    : machine ? sc_error("machine_unavailable", "Machine session cannot accept the request")
                                     : machine_config_error.value_or(
                                           sc_error("machine_not_configured", "Configure a controller connection first"));
                CoreMachineCompleted completed{request->key,
                    Result<JsonValue>::failure(std::move(error)), DeliveryState::not_sent};
                record_machine_result(completed);
                auto result = runtime->dispatch(CoreEvent{++now, std::move(completed)});
                if (result.ok) for (auto& effect : result.value) queue.push_back(std::move(effect));
                auto feedback = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
                if (feedback.ok) for (auto& effect : feedback.value) queue.push_back(std::move(effect));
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
                if (active_dialog && *active_dialog == cancel->key) {
                    active_dialog.reset();
                    renderer.cancel_dialog();
                    last = current_frame;
                } else if (machine) machine->cancel(cancel->key, screen_runtime);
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
            JsonValue::Object listed_keys;
            const auto entries = media->find("entries");
            if (entries != media->end()) {
                if (auto* items = std::get_if<JsonValue::Array>(&entries->second.data)) {
                    for (auto& item : *items) {
                        if (auto* row = std::get_if<JsonValue::Object>(&item.data)) {
                            row->erase("bytes");
                            const auto key = row->find("key");
                            if (key != row->end()) {
                                if (const auto* selection = std::get_if<std::string>(&key->second.data))
                                    listed_keys.emplace(*selection, true);
                            }
                        }
                    }
                }
            }
            media->insert_or_assign("listed_keys", std::move(listed_keys));
            live_root.insert_or_assign("program_media", std::move(*media));
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        auto completed = program_review.take_result();
        if (!program_review_owner) return;
        if (runtime->get_snapshot().screen_instance_id != program_review_owner) {
            program_review_owner.reset();
            clear_program_transfer();
            live_root.erase("program_review");
        } else if (completed) {
            completed->insert_or_assign("has_mounted_source", reviewed_media(*completed).has_value());
            live_root.insert_or_assign("program_review", std::move(*completed));
        } else {
            return;
        }
        auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
        if (result.ok) drain(std::move(result.value));
    };
    auto machine_events = [&]() {
        if (profile_write.valid() && profile_write.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            auto saved = profile_write.get();
            if (saved.ok) {
                live_root.insert_or_assign("controller_profile_save", JsonValue::Object{
                    {"type", "saved"}, {"message", environment_profile
                        ? "Profile saved. The service environment overrides it."
                        : "Profile saved. Choose Connect to apply it."}});
                if (!environment_profile) {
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
        if (!machine && !applying_profile) return;
        auto updates = machine ? machine->take_updates() : linux_host::MachineWorker::Updates{};
        observed_controller_generation = updates.connection_generation;
        const bool transfer_retired = verified_transfer_generation &&
            (updates.connection_generation != *verified_transfer_generation || applying_profile || updates.stopped);
        if (transfer_retired) {
            if (transfer_consent) transfer_consent->store(false);
            transfer_consent.reset();
            verified_transfer_generation.reset();
            live_root.insert_or_assign("program_transfer", JsonValue::Object{
                {"type", "uncertain"}, {"message", retired_transfer_message}});
        }
        if (updates.controller_identity)
            live_root.insert_or_assign("controller_identity", std::move(*updates.controller_identity));
        if (updates.controller_identity || transfer_retired) {
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (updates.snapshot) {
            machine_snapshot = std::move(updates.snapshot);
            auto result = runtime->dispatch(CoreEvent{++now, CoreMachineSnapshot{*machine_snapshot}});
            if (result.ok) drain(std::move(result.value));
        }
        for (auto& completion : updates.completions) {
            if (completion.screen_runtime != screen_runtime) continue;
            record_machine_result(completion.event);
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
                live_root.insert_or_assign("program_transfer", JsonValue::Object{
                    {"type", selection.result.ok ? "selected" : "uncertain"},
                    {"message", selection.result.ok ? "Reviewed program selected on controller." :
                        selection.result.error.message}});
                if (selection.result.ok) verified_transfer_generation = updates.connection_generation;
            }
            auto result = runtime->dispatch(CoreEvent{++now, HostRootChanged{"live", live_root, {}}});
            if (result.ok) drain(std::move(result.value));
        }
        if (applying_profile && (!machine || updates.stopped)) {
            machine.reset();
            clear_pause_feedback();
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
    auto snapshot = [&](const char* what) {
        if (!last) { std::fprintf(stderr, "%s: no frame\n", what); return; }
        { // serve the assets this frame references from the interface folder, as the ESP32 composition does from the SD card
            const auto iface = runtime->get_snapshot().interface_id.value_or(""); renderer.interface_id(iface);
            std::set<std::string> seen; auto want = [&](AssetReference ref) {
                if (!seen.insert(ref.path).second || assets.find(ref)) return;
                Bytes bytes; std::string rel = ref.path; while (!rel.empty() && rel[0] == '/') rel.erase(0, 1);
                if (!(sd ? sd->read(ref.interface_id, ref.path, bytes) : read_file(dir + "/" + rel, bytes))) { ++missing_assets; return; }
                std::shared_ptr<AssetCache::Entry> entry; const auto digest = sha256_hex(bytes.data(), bytes.size());
                auto st = assets.ingest(ref, digest, std::move(bytes), entry); if (!st.ok()) { ++missing_assets; std::fprintf(stderr, "asset %s: %s %s\n", ref.path.c_str(), st.code.c_str(), st.message.c_str()); } };
            for (const auto& n : last->nodes) { if (n.asset) want(*n.asset); for (const auto& d : n.draw) if (d.kind == DrawPrimitive::Kind::image) want({iface, d.asset}); }
        }
        if (!renderer.present(*last).ok()) { std::fprintf(stderr, "%s: present failed\n", what); return; }
        for (int i = 0; i < (drm_device.empty() ? 20 : 1); ++i) renderer.tick();
        if (!drm_device.empty()) { last.reset(); return; }  // live scanout: no PNG, hash or log line per frame
        std::set<uint16_t> distinct(surface.begin(), surface.end()); char name[64]; std::snprintf(name, sizeof name, "/frame-%02u.png", frame_no++);
        if (!out.empty()) write_png(out + name, surface, w, h);
        std::printf("{\"type\":\"frame\",\"step\":\"%s\",\"file\":\"%s\",\"nodes\":%zu,\"colors\":%zu,\"fnv\":\"%08x\",\"reads\":%u,\"failed_reads\":%u,\"missing_assets\":%u}\n", what, name + 1, last->nodes.size(), distinct.size(), fnv(surface), reads, failed_reads, missing_assets);
        last.reset();
    };
    auto dispatch_input = [&](InputEvent input, bool live_evdev = false) {
        const auto dispatched_at = InputClock::now();
        const bool activation_edge = live_evdev && !input.repeat &&
            (input.kind == InputEvent::Kind::activate || input.kind == InputEvent::Kind::pointer_up);
        const auto physical_screen = activation_edge ? runtime->get_snapshot().screen_instance_id : std::nullopt;
        CoreEvent event;
        event.now_ms = ++now;
        input.timestamp = now;
        event.data = CoreInput{std::move(input)};
        auto result = runtime->dispatch(event);
        if (result.ok) drain(std::move(result.value), physical_screen,
                             physical_screen ? std::optional{dispatched_at} : std::nullopt);
        else std::fprintf(stderr, "input dispatch: %s\n", result.error.message.c_str());
        return result.ok;
    };
    auto route_input = [&](const InputEvent& input, bool live_evdev = false) {
        if (renderer.dialog_input(input)) {
            last = current_frame;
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
        if (renderer.content_input(input, [&, instance](InputEvent editor_input) {
                if (runtime->get_snapshot().screen_instance_id == instance) dispatch_input(std::move(editor_input));
            })) return true;
        return dispatch_input(input, live_evdev);
    };
    // Physical keyboard = the "arrow keys" (cross) control scheme, as on the panels and in the browser host.
    ControlScheme scheme = ControlScheme::none;
    auto set_scheme = [&](ControlScheme next) {
        if (next == scheme) return; scheme = next; cfg.controls = next; renderer.entry_controls(next, true);
        CoreEvent ev; ev.now_ms = ++now; ev.data = ControlsChanged{next}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value));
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
    auto run_gesture = [&](GestureAction action) {
        CoreEvent ev; ev.now_ms = ++now; ev.data = CoreGesture{std::move(action)};
        auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); else std::fprintf(stderr, "gesture: %s\n", res.error.message.c_str());
    };
    // Back once: the engine's history first; screens that navigate by "replace" have no history, so press their own "Back" button instead.
    auto press_back = [&](const InputEvent& input) {
        if (route_input(input)) return;
        for (const auto& n : current_frame.nodes) {
            if (n.kind != PrimitiveKind::button || !n.interaction.enabled || n.bounds.width <= 0) continue;
            const bool is_back = (n.a11y.label && *n.a11y.label == "Back") || (n.text && *n.text == "Back");
            if (!is_back) continue;
            for (bool down : {true, false}) { InputEvent in; in.kind = down ? InputEvent::Kind::pointer_down : InputEvent::Kind::pointer_up; in.source = InputEvent::Source::pointer; in.x = n.bounds.x + n.bounds.width / 2; in.y = n.bounds.y + n.bounds.height / 2; in.pressed = down; in.timestamp = now; route_input(in); }
            return;
        }
    };
    auto handle_key = [&](const linux_host::HostKey& key, bool live_evdev = false) {
        const auto focus = !renderer.alarm_overlay_visible() && renderer.dialog_entry_active()
            ? linux_host::FocusInfo{linux_host::FocusInfo::Kind::modal_entry, {}}
            : focus_info();
        auto mapped = linux_host::map_key(key, focus, now, double(h));
        for (auto& input : mapped.inputs) {
            if (input.kind == InputEvent::Kind::back) { press_back(input); continue; }
            route_input(input, live_evdev);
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
    // Starts an interface on a fresh runtime: theme first, then the entry screen, then the authoritative settings root (what the panel does on every interface start).
    auto start_interface = [&](const std::string& id) -> bool {
        auto loaded = sd->load(id); if (!loaded.ok) { std::fprintf(stderr, "interface %s: %s\n", id.c_str(), loaded.error.message.c_str()); return false; }
        cfg.theme = loaded.value.theme; cfg.controls = scheme;
        auto fresh = create_runtime(cfg); if (!fresh.ok) { std::fprintf(stderr, "runtime: %s\n", fresh.error.message.c_str()); return false; }
        active_dialog.reset();
        dialog_result.reset();
        renderer.cancel_dialog();
        renderer.cancel_editor();
        if (machine) machine->retire_runtime(screen_runtime);
        ++screen_runtime;
        clear_pause_feedback();
        runtime = std::move(fresh.value); last.reset(); renderer.theme_tokens(loaded.value.theme);
        { CoreEvent ev; ev.now_ms = ++now; ev.data = ThemeChanged{loaded.value.theme}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); }
        { CoreEvent ev; ev.now_ms = ++now; ev.data = CoreStart{id, loaded.value.entry_screen}; auto res = runtime->dispatch(ev); if (!res.ok) { std::fprintf(stderr, "start: %s\n", res.error.message.c_str()); return false; } drain(std::move(res.value)); }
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
        std::fprintf(stderr, "interface: %s\n", id.c_str()); return true;
    };
    // The interface chooser persists the choice and asks for a restart on the new interface (as the panel does); applied here, in the live loop and after each scripted tap.
    auto apply_pending_switch = [&]() {
        if (pending_switch.empty() || !sd) return;
        const auto id = std::move(pending_switch); pending_switch.clear(); sd->rescan();
        if (!start_interface(id)) std::fprintf(stderr, "switch to %s failed; staying on the current interface\n", id.c_str());
    };
    if (sd) {
        bool started = false; for (const auto& id : sd->candidates()) if ((started = start_interface(id))) break;
        if (!started) { std::fprintf(stderr, "no interface could be started\n"); return 4; }
    } else {
    { CoreEvent ev; ev.now_ms = now; ev.data = CoreStart{"linux-host", entry}; auto res = runtime->dispatch(ev); if (!res.ok) { std::fprintf(stderr, "start: %s\n", res.error.message.c_str()); return 4; } drain(std::move(res.value)); }
    }
    snapshot("start");
    for (const auto& step : script) {   // "tap:X,Y" | "key:Name" (e.g. Enter, ArrowDown) | "text:abc" | "wheel:X,Y,DETENTS" | "menu:X,Y" (right click)
        for (int i = 0; i < 4; ++i) { CoreEvent ev; ev.now_ms = now += 20; ev.data = Tick{}; auto res = runtime->dispatch(ev); if (res.ok) drain(std::move(res.value)); }   // let pending navigation settle
        const auto colon = step.find(':'); const std::string verb = step.substr(0, colon), arg = colon == std::string::npos ? "" : step.substr(colon + 1);
        if (verb == "tap") {
            double x = 0, y = 0; std::sscanf(arg.c_str(), "%lf,%lf", &x, &y);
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
            const bool wait_for_result = arg == "profile-save" || arg == "mounted-scan" ||
                arg == "mounted-import" || arg == "program-review";
            const auto result_pending = [&]() {
                if (arg == "profile-save") return profile_write.valid();
                if (arg == "mounted-scan") return media_scan.pending();
                if (arg == "program-review") return program_review.pending();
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
                program_review_events();
                tick();
                if (wait_for_result && !result_pending()) break;
                std::this_thread::sleep_until(std::min(deadline, std::chrono::steady_clock::now() +
                    std::chrono::milliseconds(10)));
            } while (std::chrono::steady_clock::now() < deadline);
            advance_clock(offset, start);
            machine_events();
            program_review_events();
            tick();
            if (wait_for_result && result_pending()) {
                std::fprintf(stderr, "operation %s did not finish in the script wait\n", arg.c_str());
                return 4;
            }
        } else if (verb == "menu") {
            run_gesture(linux_host::gesture_of(GestureAction::Kind::screen_context_menu));
        }
        apply_pending_switch();
        snapshot(step.c_str());
    }
    if (!drm_device.empty()) { // live: scanout every painted strip, feed touch, tick the engine until SIGTERM/SIGINT
        std::signal(SIGTERM, on_signal); std::signal(SIGINT, on_signal);
        std::vector<linux_host::PointerEvent> events; std::vector<linux_host::HostKey> keys;
        std::uint64_t next_scan = 0; int pointer_x = int(w / 2), pointer_y = int(h / 2);
        const auto clock_start = std::chrono::steady_clock::now();
        const auto clock_offset = now;
        while (!stop_requested) {
            advance_clock(clock_offset, clock_start);
            machine_events();
            program_review_events();
            const auto elapsed = std::chrono::steady_clock::now() - clock_start;
            host_time_us.store(1000000 + std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count());
            if (sd && sd->poll_network()) {
                if (auto network = sd->network_root()) {
                    CoreEvent ev; ev.now_ms = ++now; ev.data = HostRootChanged{"network", std::move(*network), {}};
                    auto result = runtime->dispatch(ev);
                    if (result.ok) drain(std::move(result.value));
                }
            }
            if (now >= next_scan) {   // hot-plug: look for keyboards every two seconds; the arrow-key scheme is on while one is present
                next_scan = now + 2000;
                if (keyboards.scan() || scheme == ControlScheme::none) { if (keyboards.count()) { std::fprintf(stderr, "keyboard: %zu present\n", keyboards.count()); set_scheme(ControlScheme::cross); } else set_scheme(ControlScheme::none); }
            }
            keys.clear();
            if (keyboards.poll(keys)) {
                if (machine) machine->revoke_operator_requests();
                if (keyboards.count() == 0) set_scheme(ControlScheme::none);
            }
            for (const auto& key : keys) handle_key(key, true);
            events.clear(); touch.poll(events);
            for (const auto& pe : events) {
                if (pe.kind == linux_host::PointerEvent::Kind::cancel) {
                    if (machine) machine->revoke_operator_requests();
                    InputEvent cancel;
                    cancel.kind = InputEvent::Kind::pointer_cancel;
                    cancel.source = InputEvent::Source::touch;
                    dispatch_input(cancel);
                    continue;
                }
                if (pe.kind == linux_host::PointerEvent::Kind::wheel) { handle_wheel(int(pe.x), int(pe.y), pe.wheel_x, pe.wheel_y); continue; }
                if (pe.kind == linux_host::PointerEvent::Kind::secondary) { run_gesture(linux_host::gesture_of(GestureAction::Kind::screen_context_menu)); continue; }
                std::fprintf(stderr, "touch: %s %d,%d\n", pe.kind == linux_host::PointerEvent::Kind::down ? "down" : pe.kind == linux_host::PointerEvent::Kind::up ? "up" : "move", int(pe.x), int(pe.y)); InputEvent in; in.source = InputEvent::Source::touch; in.x = pe.x; in.y = pe.y; in.timestamp = now;
                in.kind = pe.kind == linux_host::PointerEvent::Kind::down ? InputEvent::Kind::pointer_down : pe.kind == linux_host::PointerEvent::Kind::up ? InputEvent::Kind::pointer_up : InputEvent::Kind::pointer_move;
                in.pressed = pe.kind != linux_host::PointerEvent::Kind::up;
                route_input(in, true);
            }
            tick();
            apply_pending_switch();
            if (last) snapshot("live");
            renderer.tick(); std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        flush_hook = nullptr;
    }
    renderer.shutdown(); return frame_no || !drm_device.empty() ? 0 : 5;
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
            else if (option == "--tap" || option == "--key" || option == "--text" || option == "--wheel" || option == "--wait")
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
            else if (option == "--tap" || option == "--key" || option == "--text" || option == "--wheel" || option == "--wait")
                taps.push_back(std::string(option.substr(2)) + ":" + std::string(value));
        }
        linux_host::SdHost sd; std::string error;
        if (!sd.open(argv[2], argv[3], theme, error)) { std::fprintf(stderr, "sd: %s\n", error.c_str()); return 3; }
        return run_interface("", "", argv[4], unsigned(std::atoi(argv[5])), unsigned(std::atoi(argv[6])), theme, taps, drm, touch, &sd, shape);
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
