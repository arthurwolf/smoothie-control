#include "../src/pi_favorites.hpp"
#include "../src/pi_gestures.hpp"
#include "../src/pi_interface_trial.hpp"
#include "../src/pi_interface_offer.hpp"
#include "../src/operator_control_policy.hpp"
#include "../src/pi_operator_presentations.hpp"
#include "../src/pi_screen_check.hpp"
#include "internal.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <thread>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
namespace fs = std::filesystem;

static void check_presses(const std::string& root, const platform::PreferenceTargetCatalogue* targets) {
    PiGestures profile;
    profile.load(root, "sd:printer");
    auto write = [&](const std::string& key, JsonValue value) {
        return profile.write(root, {"gestures." + key, value}, targets, 0).ok();
    };
    assert(!write("test", true));
    profile.keyboard(true);
    assert(write("slot", "enter-long"));
    assert(write("action", "open_screen"));
    assert(!write("parameter.path", "edited.yaml"));
    assert(write("parameter.path", "job.yaml"));
    assert(!write("gap_ms", 20.0));
    assert(write("long_ms", 500.0));
    profile.load(root, "sd:printer");
    assert(profile.saved().timing.long_ms == 500);
    auto down = [&](double now) {
        assert(!profile.input(1, now, ButtonTransition{PressButton::enter, true, now, false}));
    };
    assert(write("test", true));
    down(100);
    assert(!profile.input(1, 600));
    assert(profile.changed());
    down(700);
    assert(!profile.input(2, 1200));
    down(1300);
    profile.keyboard(false);
    profile.keyboard(true);
    assert(!profile.input(1, 1800));
    down(1900);
    assert(!profile.input(1, 2399));
    auto action = profile.input(1, 2400);
    assert(action && action->kind == GestureAction::Kind::open_screen && action->path == "job.yaml");
    assert(!profile.input(1, 2450));
    assert(write("defaults", true));
    assert(profile.saved().timing.long_ms == 650);
}

static unsigned check_control_labels(const NodeDefinition& node, const OperatorPresentations& approved) {
    unsigned count = 0;
    for (const auto& child : node.children) count += check_control_labels(child, approved);
    const auto activation = node.events.find("activate");
    if (activation == node.events.end()) return count;
    for (const auto& action : activation->second) {
        if (action.kind != Action::Kind::machine_request) continue;
        const auto kind = action.intent.kind;
        if (kind != MachineIntent::Kind::job_pause && kind != MachineIntent::Kind::job_cancel &&
            kind != MachineIntent::Kind::stop) continue;
        RenderNode button;
        button.id = node.id;
        button.text = node.text;
        button.a11y.label = node.a11y.label.value_or(node.text.value_or(""));
        assert(approved.matches(button, kind));
        button.text = "Unrelated action";
        assert(!approved.matches(button, kind));
        ++count;
    }
    return count;
}

static void check_control_source(const fs::path& file, unsigned expected) {
    std::ifstream input(file, std::ios::binary);
    assert(input);
    const Bytes source(std::istreambuf_iterator<char>(input), {});
    const auto screen = decode_screen(source, {}, file.filename().string(), &generated_component_registry());
    assert(screen.ok);
    const OperatorPresentations approved(screen.value);
    unsigned count = check_control_labels(screen.value.root, approved);
    for (const auto& variant : screen.value.variants) {
        const unsigned controls = check_control_labels(variant.root, approved);
        // The engine derives an extra layout for the short display.
        if (variant.root.id == "short-rail-frame") assert(controls == (expected == 14 ? 2u : 1u));
        else count += controls;
    }
    if (count != expected)
        std::fprintf(stderr, "%s decoded %u controls across %zu roots, expected %u\n",
                     file.c_str(), count, screen.value.variants.size() + 1, expected);
    assert(count == expected);
}

static void check_interface_offer() {
    platform::InterfaceEntry offer;
    offer.interface_id = "sd:mill";
    offer.folder = "mill";
    offer.info = {"mill", "Mill", "Workshop"};
    offer.metadata.package_id = "mill";
    offer.metadata.package_version = "1.0.0";
    offer.metadata.entry_screen = "home.yaml";
    offer.metadata.plugins.push_back({"preview", "preview.wasm", {"scene"}, {{"instances", 1}}});
    auto copy = offer;
    copy.metadata.required_content = {"checked-by-inspect.yaml"};
    assert(same_interface_offer(offer, copy));
    auto reject = [&](auto change) {
        auto other = offer;
        change(other);
        assert(!same_interface_offer(offer, other));
    };
    reject([](auto& e) { e.interface_id = "sd:laser"; });
    reject([](auto& e) { e.folder = "replacement"; });
    reject([](auto& e) { e.info.title = "Replacement"; });
    reject([](auto& e) { e.info.description.clear(); });
    reject([](auto& e) { e.metadata.package_id = "different"; });
    reject([](auto& e) { e.metadata.package_version = "2.0.0"; });
    reject([](auto& e) { e.metadata.entry_screen = "other.yaml"; });
    reject([](auto& e) { e.metadata.theme = "other.yaml"; });
    reject([](auto& e) { e.metadata.frame = "frame.yaml"; });
    reject([](auto& e) { e.metadata.required_capabilities.push_back("machine"); });
    reject([](auto& e) { e.metadata.plugins[0].permissions.push_back("machine"); });
    reject([](auto& e) { e.metadata.plugins[0].wasm_path = "changed.wasm"; });
    reject([](auto& e) { e.metadata.plugins[0].limits.clear(); });
    reject([](auto& e) { e.metadata.plugins.clear(); });
}

static void check_interface_trial(const char* theme_path, const fs::path& screens, const fs::path& shared) {
    struct Metrics final : MeasurementPort {
        Result<TextMetrics> measure_text(const TextMeasureRequest&) override {
            return Result<TextMetrics>::success({40, 16, 12, 1, 16});
        }
        Result<AssetMetrics> measure_asset(const AssetReference&) override {
            return Result<AssetMetrics>::success({24, 24});
        }
    } metrics;
    RuntimeConfig config;
    config.registry = &generated_component_registry();
    config.viewport.width = 320;
    config.viewport.height = 240;
    config.measurement_port = &metrics;
    std::ifstream input(theme_path, std::ios::binary);
    assert(input);
    const Bytes theme_bytes(std::istreambuf_iterator<char>(input), {});
    const auto theme = decode_theme(theme_bytes, config.limits, "material-dark.yaml");
    assert(theme.ok);
    config.theme = theme.value;
    std::uint64_t clock = 0;
    const CoreStart target{"sd:target", "home.yaml", {}};
    const std::string home = "schema_version: '0.1'\nid: trial-home\nroot: {kind: text, id: name, text: Ready}\n";
    auto attempt = [&](const std::string& document) {
        return prepare_interface(config, target, clock, [&](const std::string& path, Bytes& bytes) {
            if (path != "home.yaml") return false;
            bytes.assign(document.begin(), document.end());
            return true;
        });
    };
    assert(!attempt("invalid"));
    assert(!attempt(home + "on_enter: [{kind: set_setting, key: interface.select, value: 'sd:demo'}]\n"));
    for (const std::string action : {
            "{kind: set_setting, key: display.brightness, value: 5}",
            "{kind: run_plugin, plugin_id: hello, entry: main, payload: {}}"}) {
        const auto document = home + "on_enter: [" + action + "]\n";
        // An invalid fixture would give a false positive for rejection.
        assert(decode_screen(Bytes(document.begin(), document.end()), config.limits,
                             "home.yaml", config.registry).ok);
        assert(!attempt(document));
    }
    std::ifstream chooser(shared / "device-v1/responsive/pi-first-boot.yaml", std::ios::binary);
    assert(chooser);
    const std::string source(std::istreambuf_iterator<char>(chooser), {});
    for (const std::string family : {"cnc", "printer", "laser", "demo"}) {
        auto setup = attempt(source);
        assert(setup);
        const auto snapshot = setup->runtime->get_snapshot();
        InputEvent focus;
        focus.kind = InputEvent::Kind::focus;
        focus.source = InputEvent::Source::button;
        focus.node_id = "pi_first_" + family;
        focus.timestamp = ++clock;
        auto focused = setup->runtime->dispatch({clock, CoreInput{focus}});
        assert(focused.ok && setup->runtime->get_snapshot().focus_id == focus.node_id);
        const RenderFrame* shown = nullptr;
        for (const auto* effects : {&setup->effects, &focused.value})
            for (const auto& effect : *effects)
                if (const auto* render = std::get_if<Render>(&effect)) shown = &render->frame();
        assert(shown);
        InputEvent press;
        press.kind = InputEvent::Kind::activate;
        press.source = InputEvent::Source::button;
        press.timestamp = ++clock;
        auto activated = setup->runtime->dispatch({clock, CoreInput{press}});
        assert(activated.ok);
        int writes = 0;
        for (const auto& effect : activated.value) {
            assert(!std::holds_alternative<MachineRequestEffect>(effect));
            if (const auto* write = std::get_if<SettingWrite>(&effect)) {
                assert(direct_interface_choice(*write, snapshot.session_id, *shown, snapshot.screen_instance_id));
                assert(std::get<std::string>(write->value.data) == "sd:" + family);
                ++writes;
            }
        }
        assert(writes == 1);
    }
    assert(!attempt(home + "theme: missing.yaml\n"));
    auto accepted = attempt(home);
    assert(accepted && accepted->runtime->get_snapshot().screen_id == "trial-home");
    assert(!accepted->effects.empty());
    assert(!attempt(home + "requires: 'false'\n"));
    auto offline = attempt(home + "extensions: {'smoothie:requires-controller': true}\n");
    assert(offline && offline->runtime->get_snapshot().screen_id == "system_connection_recovery");
    assert(accepted->runtime->get_snapshot().screen_id == "trial-home");
    MachineSnapshot connected;
    connected.session_id = 1;
    connected.connection_state = MachineSnapshot::ConnectionState::connected;
    connected.machine_state = "idle";
    for (const std::string family : {"cnc", "printer", "laser"}) {
        check_control_source(screens / family / "job.yaml", 7);
        check_control_source(screens / family / ("run-" + family + ".yaml"), 14);
        const CoreStart start{"sd:" + family, "home.yaml", {}};
        auto read_home = [&](const std::string& path, Bytes& bytes) {
            if (path != "home.yaml") return false;
            std::ifstream file(screens / family / path, std::ios::binary);
            if (!file) return false;
            bytes.assign(std::istreambuf_iterator<char>(file), {});
            return !file.bad();
        };
        auto recovery = prepare_interface(config, start, clock, read_home);
        assert(recovery && recovery->runtime->get_snapshot().screen_id == "system_connection_recovery");
        auto dashboard = prepare_interface(config, start, clock, read_home, &connected);
        assert(dashboard && dashboard->runtime->get_snapshot().screen_id == family + "-home");
    }
}

int main(int argc, char** argv) {
    check_interface_offer();
    const fs::path shared = argc > 3 ? argv[3] : "/data/sd/data/screens/src/shared";
    check_interface_trial(argc > 1 ? argv[1] : "/usr/share/smoothie-control/themes/material-dark.yaml",
                          argc > 2 ? argv[2] : "/data/sd/data/screens/src", shared);
    check_control_source(shared / "machine-v1/common/stop.yaml", 8);
    check_control_source(shared / "machine-v1/common/cancel-confirm.yaml", 8);
    char name[] = "host-output/favorites-XXXXXX";
    assert(::mkdtemp(name));
    const fs::path root(name);
    const auto screens = root / "data/screens/src/printer";
    fs::create_directories(screens);
    const std::string source = "schema_version: '0.1'\nid: prepare\ntitle: Preparation\nroot: {id: root, kind: container}\n";
    const auto digest = detail::sha256(Bytes(source.begin(), source.end()));
    std::string manifest;
    for (const std::string file : {"home.yaml", "job.yaml", "edited.yaml"}) {
        std::ofstream(screens / file) << source << (file == "edited.yaml" ? "# changed\n" : "");
        manifest += digest + "  data/screens/src/printer/" + file + "\n";
    }
    const auto sources = ScreenSourceManifest::parse(manifest);
    assert(check_packaged_screens(name, {}).find("unavailable") != std::string::npos);
    assert(check_packaged_screens(name, sources).find("printer/edited.yaml") != std::string::npos);
    const auto one = ScreenSourceManifest::parse(digest + "  data/screens/src/printer/home.yaml\n");
    assert(check_packaged_screens(name, one).find("1 packaged") == 0);
    fs::rename(screens, root / "moved");
    assert(check_packaged_screens(name, one).find("1 missing") == 0);
    fs::create_directory_symlink(root / "moved", screens);
    assert(check_packaged_screens(name, one).find("1 missing") == 0);
    fs::remove(screens);
    fs::rename(root / "moved", screens);
    auto open = [&](PiFavorites& favorites) {
        favorites.load(name, "sd:printer");
        assert(!favorites.poll(name, sources, false));
        assert(favorites.poll(name, sources, true));
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!favorites.poll(name, sources, true)) {
            assert(std::chrono::steady_clock::now() < deadline);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        auto view = favorites.view();
        auto& fields = std::get<JsonValue::Object>(view.data);
        assert(std::get<JsonValue::Array>(fields.at("destinations").data).size() == 2);
    };
    PiFavorites favorites, stale;
    open(favorites);
    open(stale);
    check_presses(name, favorites.targets());
    assert(favorites.write(name, {"favorites.add", true}).ok());
    assert(favorites.write(name, {"favorites.label", "Printing"}).ok());
    assert(favorites.saved().entries.empty());
    assert(!favorites.write(name, {"favorites.path", "edited.yaml"}).ok());
    assert(!favorites.write(name, {"favorites.path", "unknown.yaml"}).ok());
    assert(favorites.write(name, {"favorites.path", "job.yaml"}).ok());
    assert(favorites.saved().entries.at(0).label == "Printing");
    assert(stale.write(name, {"favorites.add", true}).ok());
    assert(!stale.write(name, {"favorites.path", "home.yaml"}).ok());
    assert(favorites.write(name, {"favorites.add", true}).ok());
    assert(favorites.write(name, {"favorites.path", "home.yaml"}).ok());
    assert(favorites.write(name, {"favorites.up", true}).ok());
    favorites.load(name, "sd:cnc");
    assert(favorites.saved().entries.empty());
    open(favorites);
    assert(favorites.saved().entries.size() == 2);
    assert(favorites.saved().entries.at(0).action.path == "home.yaml");
    assert(favorites.write(name, {"favorites.select", "favorite-2"}).ok());
    assert(favorites.write(name, {"favorites.remove", true}).ok());
    open(favorites);
    assert(favorites.saved().entries.size() == 1 && favorites.saved().entries.at(0).label == "Printing");
    const auto file = root / ("favorites-" + detail::sha256(Bytes{'s','d',':','p','r','i','n','t','e','r'}) + ".json");
    const auto replacement = root / "replacement";
    fs::create_directory(replacement);
    assert(fs::copy_file(file, replacement / file.filename()));
    assert(favorites.write(name, {"favorites.select", "favorite-1"}).ok());
    assert(!favorites.write(replacement.string(), {"favorites.remove", true}).ok());
    assert(favorites.saved().entries.size() == 1);
    PiGestures presses;
    presses.load(name, "sd:printer");
    presses.keyboard(true);
    const auto gesture = root / ("gestures-" + detail::sha256(Bytes{'s','d',':','p','r','i','n','t','e','r'}) + ".json");
    assert(fs::copy_file(gesture, replacement / gesture.filename()));
    assert(!presses.write(replacement.string(), {"gestures.long_ms", 500.0}, favorites.targets(), 0).ok());
    assert(presses.saved().timing.long_ms == 650);
    assert(presses.write(name, {"gestures.long_ms", 500.0}, favorites.targets(), 0).ok());
    assert(favorites.write(name, {"favorites.remove", true}).ok());
    assert(favorites.saved().entries.empty());
    std::ofstream(file) << "invalid";
    favorites.load(name, "sd:printer");
    assert(!favorites.write(name, {"favorites.add", true}).ok());
    assert(fs::file_size(file) == 7);
}
