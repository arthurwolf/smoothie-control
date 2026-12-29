// Host tests for ScreenSource (plan Task 4.6): the core runtime opening screens through compiled packs, the compiling
// placeholder and error screens, theme routing, and live reload of the displayed screen. The real runtime is driven
// the way the firmware's scheduler drives it: every ReadContent effect becomes a ScreenSource::load on the "storage
// worker" (inline here), the compile worker runs explicitly, and emitted events are dispatched in order.
#include "sc_platform/screen_source.hpp"
#include "content_store_fakes.hpp"
#include <smoothie_control/core.hpp>

using namespace sc_test;
using namespace smoothie_control;
using smoothie_control::platform::ScreenSource;
namespace {
Viewport round360() {
    Viewport v;
    v.shape = Viewport::Shape::round;
    v.width = v.height = 360;
    return v;
}
struct Port final : MeasurementPort {
    Result<TextMetrics> measure_text(const TextMeasureRequest& r) override {
        return Result<TextMetrics>::success({double(r.text.size() * 8), 16, 12, std::nullopt, std::nullopt});
    }
    Result<AssetMetrics> measure_asset(const AssetReference&) override { return Result<AssetMetrics>::success({32, 32}); }
};
template <class T> T require(Result<T> r) {
    if (!r.ok) {
        std::cerr << r.error.code << ": " << r.error.message << "\n";
        std::exit(1);
    }
    return std::move(r.value);
}
std::string screen_yaml(const std::string& id, const std::string& label, const std::string& target = "a.yaml") {
    return "schema_version: \"0.1\"\nid: \"" + id + "\"\nroot:\n  kind: \"container\"\n  id: \"" + id + "-root\"\n  children:\n"
           "    - {kind: \"button\", id: \"go\", text: \"" + label + "\", events: {activate: [{kind: navigate, target: \"" + target + "\"}]}}\n";
}
// Stand-ins for firmware/content/system/*.yaml, bound to the screen.* state the host fills.
const char* kCompiling =
    "schema_version: \"0.1\"\nid: \"system_compiling\"\nstate_defaults: {screen_name: \"\"}\nroot:\n  kind: \"text\"\n"
    "  id: \"compiling_name\"\n  text: \"\"\n  bindings: {text: 'screen.screen_name ?? \"\"'}\n";
const char* kCompileError =
    "schema_version: \"0.1\"\nid: \"system_compile_error\"\nstate_defaults: {screen_name: \"\", diagnostic_path: \"\", "
    "diagnostic_line: 0, diagnostic_column: 0, diagnostic_message: \"\"}\nroot:\n  kind: \"text\"\n  id: \"error_message\"\n"
    "  text: \"\"\n  bindings: {text: 'screen.diagnostic_path ?? \"\"'}\n";
// A complete theme (validate_theme requires every core token): the repository's light theme under another id.
std::string theme_yaml(const std::string& id) {
    std::ifstream file("themes/light.yaml");
    std::string text{std::istreambuf_iterator<char>(file), {}};
    constexpr std::string_view marker = "\nid: light\n";
    const auto at = text.find(marker);
    if (at == std::string::npos) {
        std::cerr << "Expected themes/light.yaml with id: light in the host test snapshot\n";
        std::abort();
    }
    return text.replace(at, marker.size(), "\nid: " + id + "\n");
}
// A screen whose only edit in the live-reload test is a plain text readout (an in-place reload keeps the instance).
std::string note_yaml(const std::string& note) {
    return "schema_version: \"0.1\"\nid: \"a\"\nroot:\n  kind: \"container\"\n  id: \"a-root\"\n  children:\n"
           "    - {kind: \"text\", id: \"note\", text: \"" + note + "\"}\n"
           "    - {kind: \"button\", id: \"go\", text: \"Back home\", events: {activate: [{kind: navigate, target: \"home.yaml\"}]}}\n";
}
const char* kPackage =
    "schema_version: \"0.1\"\npackage_id: \"test.cnc\"\npackage_version: \"0.1.0\"\nentry_screen: \"home.yaml\"\n"
    "theme: \"theme.yaml\"\nrequired_capabilities: []\nplugins: []\n";

std::map<std::string, Bytes> builtin_packs() {
    std::map<std::string, std::string> sources{{"system/compiling.yaml", kCompiling}, {"system/compile-error.yaml", kCompileError}};
    std::map<std::string, Bytes> out;
    for (const auto& [path, text] : sources) {
        CompileInput input;
        input.source_path = path;
        input.target = round360();
        const auto bytes = bytes_of(text);
        input.read = [&](std::string_view p) -> std::optional<SourceFile> {
            if (p != path) return std::nullopt;
            return SourceFile{path, bytes, {bytes.size(), 1}};
        };
        input.registry = &generated_component_registry();
        input.registry_sha256 = generated_registry_sha256_bytes();
        auto result = compile_source(input);
        if (!result.ok) std::abort();
        out[path] = result.pack;
    }
    return out;
}

struct Fixture {
    fs::path root = make_root("screen-source");
    platform::ContentFiles files{root.string(), ""};
    CountingStore store{files};
    platform::CheckedSet checked;
    platform::NativeCompilerBackend backend;
    ManualWorker worker;
    platform::CompileService service{store, checked, backend, worker.poster(), run_inline};
    std::map<std::string, Bytes> builtin = builtin_packs();
    platform::PackLoader loader{store, checked, service, round360(), Limits{}, generated_registry_sha256_bytes(),
                                [this](std::string_view path) -> std::optional<Bytes> {
                                    auto at = builtin.find(std::string(path));
                                    if (at == builtin.end()) return std::nullopt;
                                    return at->second;
                                }};
    ScreenSource source{store, loader};
    Port port;
    std::unique_ptr<Runtime> runtime;
    uint64_t now = 1000;
    std::deque<ScreenSource::CoreEventData> queue;  // the scheduler's event queue
    std::vector<CoreEffect> effects;                // of the last dispatch
    std::vector<std::string> diagnostics;
    int legacy_reads = 0;
    const std::string interface_id = "sd:cnc";

    Fixture() {
        files.subscribe([this](const platform::ChangeEvent& event) {
            checked.invalidate(event);
            source.on_change(event, now);
        });
        put(root / "data/screens/src/cnc/package.yaml", kPackage);
        put(root / "data/screens/src/cnc/theme.yaml", theme_yaml("cnc-theme"));
        put(root / "data/screens/src/cnc/home.yaml", screen_yaml("home", "Open A"));
        put(root / "data/screens/src/cnc/a.yaml", screen_yaml("a", "Back home", "home.yaml"));
        source.set_interface(interface_id, src("cnc/theme.yaml"));
        RuntimeConfig config;
        config.measurement_port = &port;
        config.viewport = round360();
        config.registry = &generated_component_registry();
        const auto text = theme_yaml("light");
        config.theme = require(decode_theme(Bytes(text.begin(), text.end()), config.limits));
        runtime = require(create_runtime(config));
    }
    ~Fixture() { fs::remove_all(root); }

    void serve(const ReadContent& read) {
        ScreenSource::Read request;
        request.key = read.key;
        request.core_path = read.path;
        request.interface_id = read.interface_id;
        request.source = src("cnc/" + read.path);
        request.theme = read.theme;
        request.no_placeholder = read.screen_arguments && !read.screen_arguments->empty();
        source.load(request, [this](ScreenSource::CoreEventData data) { queue.push_back(std::move(data)); },
                    [this, read] {
                        ++legacy_reads;
                        Bytes bytes;
                        const auto status = store.read(src("cnc/" + read.path), read.max_bytes, bytes);
                        if (status.ok()) queue.push_back(ContentLoaded{read.key, read.path, std::move(bytes)});
                        else queue.push_back(ContentFailed{read.key, sc_error(status.code, status.message)});
                    });
    }
    void dispatch(ScreenSource::CoreEventData data) {
        auto result = runtime->dispatch(CoreEvent{++now, std::move(data)});
        if (!result.ok) {
            diagnostics.push_back(result.error.code);
            return;
        }
        effects = result.value;
        for (const auto& effect : effects) {
            if (const auto* read = std::get_if<ReadContent>(&effect)) serve(*read);
            if (const auto* diagnostic = std::get_if<smoothie_control::Diagnostic>(&effect)) diagnostics.push_back(diagnostic->error.code);
        }
    }
    // Scheduler loop: dispatch queued events, run the compile worker, dispatch due reloads; until nothing is left.
    void settle() {
        for (int round = 0; round < 64; ++round) {
            if (!queue.empty()) {
                auto next = std::move(queue.front());
                queue.pop_front();
                dispatch(std::move(next));
                continue;
            }
            if (worker.run_one()) continue;
            if (const auto reload = source.due(runtime->get_snapshot(), now)) {
                dispatch(CoreReloadScreen{reload->session_id, reload->screen_instance_id});
                continue;
            }
            return;
        }
        CHECK(!"settle did not converge");
    }
    void start() {
        dispatch(CoreStart{interface_id, "home.yaml", std::nullopt});
        settle();
    }
    void navigate(const std::string& path, Action::NavigationMode mode = Action::NavigationMode::push) {
        dispatch(CoreNavigate{path, mode, std::nullopt});
        settle();
    }
    std::optional<std::string> screen() const { return runtime->get_snapshot().screen_id; }
    std::optional<std::string> text_of(const std::string& node) const {
        for (auto it = effects.rbegin(); it != effects.rend(); ++it)
            if (const auto* render = std::get_if<Render>(&*it))
                for (const auto& n : render->frame().nodes)
                    if (n.id == node) return n.text;
        return std::nullopt;
    }
};

void first_open_shows_placeholder_then_screen() {
    Fixture f;
    f.dispatch(CoreStart{f.interface_id, "home.yaml", std::nullopt});
    // The compile is queued: the placeholder is displayed, named after the screen.
    while (!f.queue.empty()) {
        auto next = std::move(f.queue.front());
        f.queue.pop_front();
        f.dispatch(std::move(next));
    }
    CHECK(f.screen() == std::optional<std::string>("system_compiling"));
    CHECK(f.text_of("compiling_name") == std::optional<std::string>("home.yaml"));
    f.settle();
    CHECK(f.screen() == std::optional<std::string>("home"));
    CHECK(f.source.counters().placeholders == 1 && f.source.counters().kept_results_used == 1);
    CHECK(f.runtime->get_snapshot().stack_depth == 1);
    CHECK(f.diagnostics.empty());
}

void missing_placeholder_delivers_the_original_request() {
    Fixture f;
    f.builtin.erase(platform::PackLoader::kCompilingScreen);
    f.start();
    CHECK(f.screen() == std::optional<std::string>("home"));
    CHECK(f.source.counters().placeholders == 0 && f.source.counters().kept_results_used == 0);
    CHECK(!f.source.any_due(f.now));
}

void no_placeholder_and_theme_misses_skip_builtin_reads() {
    Fixture f;
    unsigned reads = 0;
    platform::PackLoader loader(f.store, f.checked, f.service, round360(), Limits{}, generated_registry_sha256_bytes(),
                               [&](std::string_view) -> std::optional<Bytes> { ++reads; return std::nullopt; });
    ScreenSource source(f.store, loader);
    source.set_interface(f.interface_id, src("cnc/theme.yaml"));
    ScreenSource::Read request{};
    request.interface_id = f.interface_id;
    request.core_path = "home.yaml";
    request.source = src("cnc/home.yaml");
    request.no_placeholder = true;
    unsigned ready = 0, legacy = 0;
    auto emit = [&](ScreenSource::CoreEventData event) {
        CHECK(std::holds_alternative<ScreenReady>(event));
        ++ready;
    };
    source.load(request, emit, [&] { ++legacy; });
    CHECK(ready == 0 && reads == 0);
    f.worker.run_all();
    CHECK(ready == 1 && reads == 0 && legacy == 0);
    request.theme = true;
    request.core_path = "theme.yaml";
    request.source = src("cnc/theme.yaml");
    source.load(request, emit, [&] { ++legacy; });
    CHECK(!f.service.foreground_active() && f.service.queued() == 1);
    f.worker.run_all();
    CHECK(legacy == 1 && ready == 1 && reads == 0);
}

void edit_between_compile_and_reload_discards_kept_result() {
    Fixture f;
    f.dispatch(CoreStart{f.interface_id, "home.yaml", std::nullopt});
    while (!f.queue.empty()) {
        auto event = std::move(f.queue.front());
        f.queue.pop_front();
        f.dispatch(std::move(event));
    }
    CHECK(f.screen() == std::optional<std::string>("system_compiling"));
    f.worker.run_all();
    CHECK(f.source.any_due(f.now));
    CHECK(f.files.write_atomic(src("cnc/home.yaml"), bytes_of(screen_yaml("home", "Latest")),
                               platform::ChangeOrigin::web).ok());
    f.settle();
    CHECK(f.screen() == std::optional<std::string>("home"));
    CHECK(f.text_of("go") == std::optional<std::string>("Latest"));
}

void second_open_after_mount_reads_no_source() {
    Fixture f;
    f.start();
    f.navigate("a.yaml");
    CHECK(f.screen() == std::optional<std::string>("a"));
    CHECK(f.store.reads["data/screens/src/cnc/a.yaml"] == 1);  // the compile
    f.store.reset_counts();
    f.navigate("home.yaml", Action::NavigationMode::replace);
    f.navigate("a.yaml", Action::NavigationMode::replace);
    f.navigate("home.yaml", Action::NavigationMode::replace);
    f.navigate("a.yaml", Action::NavigationMode::replace);
    CHECK(f.screen() == std::optional<std::string>("a"));
    CHECK(f.store.reads_under("data/screens/src/") == 0);
    CHECK(f.store.total_stats() == 0);
    CHECK(f.loader.counters().bit_hits == 4);
    CHECK(f.source.counters().placeholders == 2);  // home and a, once each
    CHECK(f.legacy_reads == 0);
    CHECK(f.diagnostics.empty());
}

void edit_of_displayed_screen_reloads_within_debounce() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/a.yaml", note_yaml("First"));
    f.start();
    f.navigate("a.yaml");
    const auto before = f.runtime->get_snapshot();
    CHECK(f.text_of("note") == std::optional<std::string>("First"));
    // A text edit arriving over MTP (any origin but the compiler's, sweeper's and editor's own writes).
    const auto text = note_yaml("Second");
    CHECK(f.files.write_atomic(src("cnc/a.yaml"), bytes_of(text), platform::ChangeOrigin::mtp).ok());
    CHECK(!f.source.any_due(f.now + 299) && f.source.any_due(f.now + 300));
    CHECK(!f.source.due(f.runtime->get_snapshot(), f.now + 299));
    // A second change restarts the debounce.
    f.now += 200;
    CHECK(f.files.write_atomic(src("cnc/a.yaml"), bytes_of(text), platform::ChangeOrigin::mtp).ok());
    CHECK(!f.source.due(f.runtime->get_snapshot(), f.now + 299));
    f.now += 300;
    f.settle();
    const auto after = f.runtime->get_snapshot();
    CHECK(f.screen() == std::optional<std::string>("a"));
    CHECK(f.text_of("note") == std::optional<std::string>("Second"));
    CHECK(after.screen_instance_id == before.screen_instance_id);  // a text readout edit reloads in place
    CHECK(f.source.counters().reloads >= 2);                    // the placeholder reloads, then this one
    CHECK(f.source.counters().placeholders == 2);               // the reload waited for its compile
    // The compiler's own pack writes never reload.
    const auto reloads = f.source.counters().reloads;
    f.now += 1000;
    f.settle();
    CHECK(f.source.counters().reloads == reloads);
    // A screen that is not displayed is not reloaded; its next open reads the edit.
    f.navigate("home.yaml");
    CHECK(f.files.write_atomic(src("cnc/a.yaml"), bytes_of(screen_yaml("a", "Third", "home.yaml")), platform::ChangeOrigin::mtp).ok());
    f.now += 1000;
    f.settle();
    CHECK(f.source.counters().reloads == reloads);
    CHECK(f.diagnostics.empty());
}

void background_change_restarts_pending_reload_only_for_matching_source() {
    Fixture f;
    f.start();
    f.navigate("a.yaml");
    const auto displayed = f.runtime->get_snapshot();
    f.source.touch(src("cnc/unrelated.yaml"), f.now);
    CHECK(!f.source.any_due(f.now + 300));
    f.source.touch(src("cnc/a.yaml"), f.now);
    f.source.touch(src("cnc/a.yaml"), f.now + 100);
    CHECK(!f.source.any_due(f.now + 399));
    CHECK(f.source.due(displayed, f.now + 400).has_value());
    CHECK(!f.source.any_due(f.now + 400));
}

void compile_error_shows_diagnostic_and_fix_reloads() {
    Fixture f;
    f.start();
    put(f.root / "data/screens/src/cnc/a.yaml", "schema_version: \"0.1\"\nid: a\nroot: [unclosed\n");
    f.navigate("a.yaml");
    CHECK(f.screen() == std::optional<std::string>("system_compile_error"));
    CHECK(f.text_of("error_message") == std::optional<std::string>("cnc/a.yaml"));
    CHECK(f.source.counters().compile_errors == 1);
    CHECK(f.runtime->get_snapshot().stack_depth == 2);  // Back returns to home
    CHECK(f.files.write_atomic(src("cnc/a.yaml"), bytes_of(screen_yaml("a", "Fixed", "home.yaml")), platform::ChangeOrigin::web).ok());
    f.now += 300;
    f.settle();
    CHECK(f.screen() == std::optional<std::string>("a"));
    CHECK(f.text_of("go") == std::optional<std::string>("Fixed"));
    CHECK(f.runtime->get_snapshot().stack_depth == 2);
}

void package_theme_is_a_theme_pack_other_themes_stay_yaml() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/themed.yaml",
        "schema_version: \"0.1\"\nid: \"themed\"\ntheme: \"theme.yaml\"\nroot: {kind: container, id: themed-root}\n");
    put(f.root / "data/screens/src/cnc/other-theme.yaml", theme_yaml("other-theme"));
    put(f.root / "data/screens/src/cnc/themed2.yaml",
        "schema_version: \"0.1\"\nid: \"themed2\"\ntheme: \"other-theme.yaml\"\nroot: {kind: container, id: themed2-root}\n");
    f.start();
    // First open: the theme compile is queued, so its read takes the YAML route; the pack is there for the next open.
    f.navigate("themed.yaml");
    CHECK(f.screen() == std::optional<std::string>("themed"));
    const auto first_legacy = f.legacy_reads;
    CHECK(first_legacy == 1);
    f.navigate("home.yaml", Action::NavigationMode::replace);
    f.navigate("themed.yaml", Action::NavigationMode::replace);
    CHECK(f.screen() == std::optional<std::string>("themed"));
    CHECK(f.legacy_reads == first_legacy);
    CHECK(f.source.counters().pack_themes == 1);
    // A theme that is not the package theme is read as YAML every time.
    f.navigate("themed2.yaml", Action::NavigationMode::replace);
    CHECK(f.screen() == std::optional<std::string>("themed2"));
    CHECK(f.legacy_reads == first_legacy + 1);
    CHECK(f.diagnostics.empty());
}

void missing_screen_and_overrides_take_the_yaml_route() {
    Fixture f;
    f.start();
    f.navigate("missing.yaml");
    CHECK(f.screen() == std::optional<std::string>("home"));
    CHECK(f.legacy_reads == 1);
    CHECK(!f.diagnostics.empty());
    // A saved per-argument override of a.yaml: the YAML route applies it (ContentEditService::read_override).
    fs::create_directories(f.root / "data/screens/overrides/cnc/a.yaml");
    CHECK(f.files.write_atomic(platform::ContentPath{platform::ContentRoot::sd, "data/screens/overrides/cnc/a.yaml/x.sco"},
                               bytes_of("SCO1"), platform::ChangeOrigin::editor).ok());
    f.navigate("a.yaml");
    CHECK(f.screen() == std::optional<std::string>("a"));
    CHECK(f.legacy_reads == 2);
    CHECK(f.source.counters().placeholders == 1);  // home only
}
}  // namespace

int main() {
    first_open_shows_placeholder_then_screen();
    missing_placeholder_delivers_the_original_request();
    no_placeholder_and_theme_misses_skip_builtin_reads();
    edit_between_compile_and_reload_discards_kept_result();
    second_open_after_mount_reads_no_source();
    edit_of_displayed_screen_reloads_within_debounce();
    background_change_restarts_pending_reload_only_for_matching_source();
    compile_error_shows_diagnostic_and_fix_reloads();
    package_theme_is_a_theme_pack_other_themes_stay_yaml();
    missing_screen_and_overrides_take_the_yaml_route();
    return finish("screen-source");
}
