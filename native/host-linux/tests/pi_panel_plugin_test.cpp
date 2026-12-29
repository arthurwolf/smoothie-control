// Real service, interpreter and core, no machine connection.
#include "../plugins/panel_plugin.hpp"
#include <cerrno>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace {
using namespace smoothie_control;
using linux_host::PanelPlugin;
using linux_host::ScreenSourceManifest;
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr U32 runtime = 9;
constexpr U32 session = 23;
constexpr char home_path[] = "data/screens/src/plugin-hello/home.yaml";

void require(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

void require_success(bool success, const ScError& error, const char* phase) {
    if (success) return;
    const auto code = error.code.find_first_not_of("abcdefghijklmnopqrstuvwxyz_0123456789") == std::string::npos
        ? error.code : "invalid_error_code";
    throw std::runtime_error(std::string(phase) + " " + code);
}

RuntimeSnapshot home(const ScreenSourceManifest& sources) {
    RuntimeSnapshot screen;
    screen.interface_id = "sd:plugin-hello";
    screen.screen_id = "home";
    screen.screen_instance_id = 12;
    screen.screen_path = "home.yaml";
    screen.session_id = session;
    screen.screen_source_sha256 = sources.entries().at(home_path);
    return screen;
}

CorePluginRequest launch(U32 id) {
    return {{session, id}, PluginStart{"hello", "main", JsonValue::Object{}}};
}

PanelPlugin::Update next(PanelPlugin& panel) {
    const auto cutoff = Clock::now() + 6s;
    do {
        if (auto result = panel.take()) return std::move(*result);
        std::this_thread::sleep_for(2ms);
    } while (Clock::now() < cutoff);
    throw std::runtime_error("missing panel update");
}

void retire(PanelPlugin& panel) {
    panel.cancel();
    require(!panel.active() && !panel.take(), "cancel retained a scene");
    const auto cutoff = Clock::now() + 3s;
    while (!PanelPlugin::idle_for_test() && Clock::now() < cutoff)
        std::this_thread::sleep_for(2ms);
    require(PanelPlugin::idle_for_test(), "worker did not retire");
    siginfo_t status{};
    require(::waitid(P_ALL, 0, &status, WEXITED | WNOHANG | WNOWAIT) == -1 && errno == ECHILD,
            "guest survived cancellation");
}

void admission(PanelPlugin& panel, const std::string& root, const ScreenSourceManifest& sources) {
    auto screen = home(sources);
    const auto request = launch(1);
    require(!panel.start(root, {}, screen, runtime, request), "empty manifest");
    std::string changed;
    for (const auto& [path, digest] : sources.entries())
        changed += (path == "data/screens/src/plugin-hello/plugins/hello.wasm" ?
                    std::string(64, '0') : digest) + "  " + path + "\n";
    const auto unpinned = ScreenSourceManifest::parse(changed);
    require(unpinned.entries().size() == sources.entries().size() &&
            !panel.start(root, unpinned, screen, runtime, request), "unpinned guest digest");
    screen.screen_source_sha256 = std::string(64, '0');
    require(!panel.start(root, sources, screen, runtime, request), "stale home digest");
    screen = home(sources);
    screen.session_id++;
    require(!panel.start(root, sources, screen, runtime, request), "foreign runtime session");
    screen = home(sources);
    screen.screen_path = "other.yaml";
    require(!panel.start(root, sources, screen, runtime, request), "foreign source");
    screen = home(sources);
    screen.shutdown = true;
    require(!panel.start(root, sources, screen, runtime, request), "shutdown");
    screen = home(sources);
    auto invalid = launch(2);
    std::get<PluginStart>(invalid.request).payload = JsonValue::Object{{"output", true}};
    require(!panel.start(root, sources, screen, runtime, invalid), "extra payload");
    invalid = launch(2);
    std::get<PluginStart>(invalid.request).entry = "other";
    require(!panel.start(root, sources, screen, runtime, invalid), "foreign entry");
    require(!panel.active(), "failure left an active guest");
}

void integrity(PanelPlugin& panel, const std::string& root, const ScreenSourceManifest& sources, U32 id) {
    require(panel.start(root, sources, home(sources), runtime, launch(id)), "fixture admission");
    auto result = next(panel);
    require(!result.scene && result.finished && !result.finished->ok &&
            result.finished->error.code == "plugin_integrity", "changed source reached the guest");
    retire(panel);
}

PluginScene scene(PanelPlugin& panel, std::uint64_t revision) {
    auto result = next(panel);
    if (result.finished) require_success(result.finished->ok, result.finished->error, "guest completion");
    require(result.scene && !result.finished, "expected a scene");
    auto& candidate = *result.scene;
    require(candidate.session_id == panel.scope() && candidate.key &&
            candidate.key->session_id == panel.scope() && candidate.scene_revision == revision &&
            candidate.screen.id == "hello", "scene identity");
    const auto& nodes = candidate.screen.root.children;
    require(nodes.size() == 2 && nodes[0].kind == PrimitiveKind::text && nodes[0].text &&
            nodes[0].events.empty() && nodes[0].text->find("sound:e4 machine:e4") != std::string::npos,
            "unexpected scene effects or permissions");
    const auto& back = nodes[1];
    require(back.id == "plugin-back" && back.kind == PrimitiveKind::button &&
            back.events.size() == 1 && back.events.count("activate") &&
            back.events.at("activate").size() == 1 &&
            back.events.at("activate").front().kind == Action::Kind::back, "host Back control");
    return std::move(candidate);
}

CorePluginInput input(U32 scope, std::uint64_t revision, InputEvent::Kind kind) {
    InputEvent event;
    event.kind = kind;
    return {scope, revision, std::move(event)};
}

U32 interact(PanelPlugin& panel, const std::string& root, const ScreenSourceManifest& sources,
             U32 serial, U32 previous) {
    const auto screen = home(sources);
    const auto request = launch(serial);
    require(panel.start(root, sources, screen, runtime, request), "valid launch");
    const auto scope = panel.scope();
    require(scope && scope != previous && panel.owns(request.key) && panel.current(runtime, screen) &&
            !panel.current(runtime + 1, screen), "runtime ownership");
    require(!panel.start(root, sources, screen, runtime, launch(serial + 1)), "duplicate launch");
    auto initial = scene(panel, 1);
    auto shown = screen;
    shown.screen_instance_id = 13;
    shown.screen_id = "hello";
    auto wrong = *initial.key;
    ++wrong.request_id;
    panel.accepted(shown, wrong, Result<JsonValue>::success(nullptr));
    require(panel.current(runtime, screen), "unrelated acknowledgement adopted");
    panel.accepted(shown, RequestKey{previous, initial.key->request_id}, Result<JsonValue>::success(nullptr));
    require(panel.current(runtime, screen), "previous scope acknowledgement adopted");
    panel.accepted(shown, *initial.key, Result<JsonValue>::success(nullptr));
    require(panel.current(runtime, shown) && !panel.current(runtime, screen), "scene not adopted");
    auto replaced = shown;
    replaced.screen_instance_id = 200;
    require(!panel.current(runtime, replaced), "foreign screen instance");
    replaced = shown;
    replaced.interface_id = "sd:another-interface";
    require(!panel.current(runtime, replaced), "foreign interface");

    // The pinned guest spins on focus_previous. A stale input reaching the
    // worker must fail this redraw instead of looking like an extra activation.
    using Kind = InputEvent::Kind;
    panel.input(input(previous, 1, Kind::focus_previous));
    panel.input(input(scope, 0, Kind::focus_previous));
    auto activation = input(scope, 1, Kind::activate);
    // The sample scans the entire envelope for its test commands. Leaking
    // any of these unrelated fields would hang it or suppress the redraw.
    activation.event.key = "focus_previous";
    activation.event.text = "back";
    activation.event.node_id = "focus_previous";
    activation.event.item_key = "back";
    activation.event.modifiers = {"focus_previous"};
    panel.input(activation);
    auto redraw = scene(panel, 2);
    require(redraw.key->request_id > initial.key->request_id &&
            redraw.screen.root.children.front().text != initial.screen.root.children.front().text,
            "activation did not redraw");
    replaced = shown;
    replaced.screen_instance_id = 14;
    panel.accepted(replaced, *redraw.key, Result<JsonValue>::success(nullptr));
    require(panel.current(runtime, shown), "redraw acknowledged on a replacement screen");
    panel.accepted(shown, *redraw.key, Result<JsonValue>::success(nullptr));
    panel.input(input(scope, 1, Kind::focus_previous));
    panel.input(input(scope, 2, Kind::activate));
    auto final = scene(panel, 3);
    require(final.key->request_id > redraw.key->request_id, "stale revision accepted");
    if (previous) {
        // First run cancels with a scene in flight. Second run reaches the
        // deliberate loop after adoption and must return the real timeout.
        panel.accepted(shown, *final.key, Result<JsonValue>::success(nullptr));
        panel.input(input(scope, 3, Kind::focus_previous));
        const auto timed_out = next(panel);
        require(!timed_out.scene && timed_out.finished && !timed_out.finished->ok &&
                timed_out.finished->error.code == "plugin_timeout", "worker timeout not reported");
    }
    retire(panel);
    require(!panel.owns(request.key) && !panel.current(runtime, shown), "retired request retained");
    return scope;
}

struct TestMeasurements final : MeasurementPort {
    Result<TextMetrics> measure_text(const TextMeasureRequest& request) override {
        return Result<TextMetrics>::success({double(request.text.size() * 8), 16, 12});
    }
    Result<AssetMetrics> measure_asset(const AssetReference&) override {
        return Result<AssetMetrics>::success({32, 32});
    }
};

Bytes fixture(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    require(bool(file), "missing runtime fixture");
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

template<typename T>
T effect(const std::vector<CoreEffect>& effects) {
    for (const auto& item : effects)
        if (const auto* found = std::get_if<T>(&item)) return *found;
    for (const auto& item : effects)
        if (const auto* diagnostic = std::get_if<Diagnostic>(&item))
            require_success(false, diagnostic->error, "core diagnostic");
    throw std::runtime_error("missing runtime effect");
}

Rect button(const std::vector<CoreEffect>& effects, const std::string& id) {
    auto rendered = effect<Render>(effects);
    for (const auto& node : rendered.frame().nodes) {
        if (node.id != id) continue;
        const auto bounds = node.bounds;
        require(node.kind == PrimitiveKind::button && bounds.width > 0 && bounds.height > 0 &&
                bounds.x >= 0 && bounds.y >= 0 && bounds.x + bounds.width <= 800 &&
                bounds.y + bounds.height <= 480, "unreachable touch target");
        return bounds;
    }
    throw std::runtime_error("missing touch target");
}

void touch_route(PanelPlugin& panel, const std::string& root, const ScreenSourceManifest& sources) {
    TestMeasurements metrics;
    RuntimeConfig config;
    config.measurement_port = &metrics;
    config.viewport.width = 800;
    config.viewport.height = 480;
    config.registry = &generated_component_registry();
    config.capabilities["verify_screen_sources"] = true;
    auto theme = decode_theme(fixture("themes/light.yaml"), config.limits);
    require(theme.ok, "fixture theme");
    config.theme = std::move(theme.value);
    auto created = create_runtime(config);
    require_success(created.ok, created.error, "core runtime");
    auto& core = *created.value;
    std::uint64_t clock = 0;
    auto send = [&](auto event) {
        auto effects = core.dispatch({++clock, std::move(event)});
        require_success(effects.ok, effects.error, "core dispatch");
        for (const auto& item : effects.value) {
            require(!std::holds_alternative<MachineRequestEffect>(item) &&
                    !std::holds_alternative<SoundRequest>(item), "ungranted effect");
            if (const auto* routed = std::get_if<CorePluginInput>(&item)) panel.input(*routed);
        }
        return std::move(effects.value);
    };
    auto tap = [&](Rect bounds) {
        InputEvent pointer;
        pointer.kind = InputEvent::Kind::pointer_down;
        pointer.source = InputEvent::Source::touch;
        pointer.id = 1;
        pointer.timestamp = clock + 1;
        pointer.x = bounds.x + bounds.width / 2;
        pointer.y = bounds.y + bounds.height / 2;
        send(CoreInput{pointer});
        pointer.kind = InputEvent::Kind::pointer_up;
        pointer.timestamp = clock + 1;
        return send(CoreInput{pointer});
    };
    const auto read = effect<ReadContent>(send(CoreStart{"sd:plugin-hello", "home.yaml"}));
    auto home_frame = send(ContentLoaded{read.key, read.path, fixture(root + "/" + home_path)});
    const auto original = core.get_snapshot();
    require(original.screen_id == "home" && original.screen_source_sha256 == sources.entries().at(home_path),
            "runtime source digest");
    const auto start = button(home_frame, "start");
    const auto launch_request = effect<CorePluginRequest>(tap(start));
    require(panel.start(root, sources, core.get_snapshot(), runtime, launch_request), "touch launch");
    auto candidate = scene(panel, 1);
    const auto callback = *candidate.key;
    auto displayed = send(std::move(candidate));
    const auto adopted = effect<RequestCompleted>(displayed);
    require(adopted.key == callback, "core mixed up plugin acknowledgement");
    require_success(adopted.result.ok, adopted.result.error, "core scene adoption");
    panel.accepted(core.get_snapshot(), adopted.key, adopted.result);
    require(panel.current(runtime, core.get_snapshot()), "core did not select guest");
    const auto scope = panel.scope();
    const auto back = button(displayed, "plugin-back");
    tap(back);
    require(!panel.current(runtime, core.get_snapshot()) &&
            core.get_snapshot().screen_instance_id == original.screen_instance_id, "Back did not restore home");
    retire(panel);
    send(PluginScopeRetired{scope, "closed"});
    send(PluginFinished{launch_request.key, Result<JsonValue>::success(nullptr)});
    require(core.get_snapshot().screen_id == "home" && !core.get_snapshot().pending_count,
            "guest request left pending");
    std::cout << R"({"type":"result","case":"core-plugin-touch","viewport":[800,480],"start":[)"
              << start.x + start.width / 2 << ',' << start.y + start.height / 2
              << R"(],"back":[)" << back.x + back.width / 2 << ',' << back.y + back.height / 2
              << R"(],"restored":"home","pending":)" << core.get_snapshot().pending_count << "}\n";
    core.dispose();
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3 || ::geteuid() == 0) return 64;
    PanelPlugin panel(argv[1]);
    try {
        const std::string work = argv[2];
        const auto sources = ScreenSourceManifest::load((work + "/sources").c_str());
        require(sources.entries().count(home_path), "missing home digest");
        const auto valid = work + "/valid";
        admission(panel, valid, sources);
        integrity(panel, work + "/changed", sources, 3);
        integrity(panel, work + "/symlink", sources, 4);
        integrity(panel, work + "/module", sources, 5);
        const auto broader = ScreenSourceManifest::load((work + "/broader-sources").c_str());
        require(broader.entries().size() == sources.entries().size() && broader.entries() != sources.entries(),
                "missing changed declaration");
        integrity(panel, work + "/broader", broader, 6);
        const auto previous = interact(panel, valid, sources, 7, 0);
        interact(panel, valid, sources, 9, previous);
        touch_route(panel, valid, sources);
        std::cout << R"({"type":"summary","suite":"pi-panel-plugin","result":"passed"})" << '\n';
        return 0;
    } catch (const std::runtime_error& error) {
        std::cerr << R"({"type":"error","suite":"pi-panel-plugin","failure":")"
                  << error.what() << "\"}\n";
        try { retire(panel); } catch (...) { return 2; }
        return 1;
    }
}
