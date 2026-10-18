// Qualification of the retained scene (src/scene_cache.hpp).
//
// The retained scene is a native-only optimization: a frame whose geometry cannot have changed
// (focus move, press, release, animation tick, back navigation) is produced from the previous
// layout instead of a new layout pass. The TypeScript core has no such cache, so equivalence is
// proven here, in two parts:
//
//   1. Statistics tests: the cheap path really is taken (zero layout passes), and every input
//      that can change geometry still forces a layout pass.
//   2. Differential tests: two runtimes receive identical events, one with the cache disabled
//      (a full rebuild on every frame, the reference). Every effect they emit must be equal,
//      field by field, including damage rectangles and diagnostics.
#include "scene_cache.hpp"
#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>

using namespace smoothie_control;
using namespace smoothie_control::detail;

namespace {

using Effects = std::vector<CoreEffect>;
using Library = std::map<std::string, std::string>;

void check(bool condition, const std::string &message) {
    if (!condition)
        throw std::runtime_error(message);
}

Bytes encode(const std::string &text) { return {text.begin(), text.end()}; }

std::string file_text(const std::string &path) {
    std::ifstream input(path);
    check(bool(input), "Missing fixture " + path);
    return {std::istreambuf_iterator<char>(input), {}};
}

template <class T> T require(Result<T> value) {
    if (!value.ok)
        throw std::runtime_error(value.error.code + ": " + value.error.message);
    return std::move(value.value);
}

template <class E> const E *find_effect(const Effects &effects) {
    for (const auto &effect : effects)
        if (const auto *found = std::get_if<E>(&effect))
            return found;
    return nullptr;
}

const RenderNode *find_node(const RenderFrame &frame, const std::string &id) {
    for (const auto &node : frame.nodes)
        if (node.id == id)
            return &node;
    return nullptr;
}

struct Port final : MeasurementPort {
    Result<TextMetrics> measure_text(const TextMeasureRequest &request) override {
        TextMetrics metrics;
        metrics.width = double(request.text.size() * 8);
        metrics.height = 16;
        metrics.baseline = 12;
        return Result<TextMetrics>::success(std::move(metrics));
    }
    Result<AssetMetrics> measure_asset(const AssetReference &) override {
        return Result<AssetMetrics>::success({32, 32});
    }
};

// ---------------------------------------------------------------------------------------------
// Fixture screens
// ---------------------------------------------------------------------------------------------

/**
 * One screen holding every construct the retained scene has to treat correctly:
 * buttons (focus order, key hints), a canvas whose drawing reads `component.focused`, a windowed
 * list, a scroll container with hidden content (scroll-more indicators, 20 fps animation),
 * a state-bound readout and a node that appears with a machine capability.
 */
const std::string dashboard_screen = R"JSON({
 "schema_version":"0.1","id":"dashboard","state_defaults":{"count":1},"initial_focus":"first",
 "root":{"id":"root","kind":"container","layout":{"direction":"column","padding":6,"gap":4},"children":[
  {"id":"readout","kind":"value","bindings":{"value":"screen.count"}},
  {"id":"laser_note","kind":"text","text":"Laser ready","visible_when":"at(machine.capabilities, 'laser')"},
  {"id":"first","kind":"button","text":"First","events":{"activate":[{"kind":"set_state","scope":"screen","key":"count","value":2}]}},
  {"id":"second","kind":"button","text":"Second","events":{"activate":[{"kind":"set_state","scope":"screen","key":"count","value":3}]}},
  {"id":"gauge","kind":"canvas","layout":{"height":24,"shrink":0},
   "draw":[
    {"kind":"rect","if":"=component.focused","x":0,"y":0,"width":20,"height":20,"color":"#ff0000"},
    {"kind":"rect","if":"=!component.focused","x":0,"y":0,"width":20,"height":20,"color":"#00ff00"},
    {"kind":"rect","if":"=component.pressed","x":22,"y":0,"width":8,"height":20,"color":"#0000ff"}],
   "events":{"activate":[{"kind":"set_state","scope":"screen","key":"count","value":4}]}},
  {"id":"files","kind":"list","layout":{"height":60,"shrink":0},"window_start":0,"window_size":3,
   "items":[{"key":"k0","text":"Zero"},{"key":"k1","text":"One"},{"key":"k2","text":"Two"},{"key":"k3","text":"Three"},
            {"key":"k4","text":"Four"},{"key":"k5","text":"Five"},{"key":"k6","text":"Six"},{"key":"k7","text":"Seven"}]},
  {"id":"panel","kind":"container","layout":{"direction":"column","height":60,"shrink":0,"overflow":"scroll"},"children":[
   {"id":"p1","kind":"container","layout":{"height":40,"shrink":0}},
   {"id":"p2","kind":"container","layout":{"height":40,"shrink":0}},
   {"id":"p3","kind":"container","layout":{"height":40,"shrink":0}}]},
  {"id":"open","kind":"button","text":"Open","events":{"activate":[{"kind":"navigate","target":"other.yaml","mode":"push"}]}}]}})JSON";

/** A screen whose content depends on the clock: a retained scene would show a stale time. */
const std::string clock_screen = R"JSON({
 "schema_version":"0.1","id":"clock","initial_focus":"a",
 "root":{"id":"root","kind":"container","layout":{"direction":"column"},"children":[
  {"id":"seconds","kind":"value","bindings":{"value":"time.s"}},
  {"id":"a","kind":"button","text":"A","events":{"activate":[{"kind":"set_state","scope":"screen","key":"x","value":1}]}},
  {"id":"b","kind":"button","text":"B","events":{"activate":[{"kind":"set_state","scope":"screen","key":"x","value":2}]}}]}})JSON";

const std::string other_screen = R"JSON({
 "schema_version":"0.1","id":"other","initial_focus":"home",
 "root":{"id":"root","kind":"container","layout":{"direction":"column"},"children":[
  {"id":"title","kind":"text","text":"Other"},
  {"id":"home","kind":"button","text":"Home","events":{"activate":[{"kind":"navigate","target":"dashboard.yaml","mode":"replace"}]}}]}})JSON";

/** The restricted YAML reader accepts a flow collection only on one line, so the raw JSON is joined. */
std::string one_line(std::string text) {
    std::replace(text.begin(), text.end(), '\n', ' ');
    return text;
}

Library fixture_library() {
    return {{"dashboard.yaml", one_line(dashboard_screen)},
            {"clock.yaml", one_line(clock_screen)},
            {"other.yaml", one_line(other_screen)}};
}

// ---------------------------------------------------------------------------------------------
// Scenarios: viewport, theme and control scheme combinations the scene must be equal under
// ---------------------------------------------------------------------------------------------

struct Scenario {
    std::string name;
    Viewport viewport;
    std::string theme_file;
    ControlScheme controls = ControlScheme::none;
};

Viewport rectangular(double width, double height) {
    Viewport viewport;
    viewport.width = width;
    viewport.height = height;
    return viewport;
}

Viewport round_display(double diameter, Viewport::RoundLayout layout) {
    Viewport viewport = rectangular(diameter, diameter);
    viewport.shape = Viewport::Shape::round;
    viewport.round_layout = layout;
    return viewport;
}

std::vector<Scenario> scenarios() {
    return {
        {"rect-light-none", rectangular(320, 240), "light.yaml", ControlScheme::none},
        {"rect-material-encoder", rectangular(320, 240), "material-dark.yaml", ControlScheme::encoder},
        {"rect-blueprint-two-button", rectangular(160, 120), "blueprint-dark.yaml", ControlScheme::two_button},
        {"round-chord-cyberpunk-cross", round_display(240, Viewport::RoundLayout::chord), "cyberpunk-dark.yaml", ControlScheme::cross},
        {"round-safe-square-light-encoder", round_display(240, Viewport::RoundLayout::safe_square), "light.yaml", ControlScheme::encoder},
    };
}

ThemeTokens load_theme(const std::string &root, const std::string &file) {
    return require(decode_theme(encode(file_text(root + "/themes/" + file)), Limits{}));
}

// ---------------------------------------------------------------------------------------------
// Host: one runtime, its clock, and the content library that answers its reads
// ---------------------------------------------------------------------------------------------

/** Selects the cache for the duration of one dispatch and restores the previous setting. */
class CacheSwitch {
  public:
    explicit CacheSwitch(bool enabled) : previous_(scene_cache_enabled) { scene_cache_enabled = enabled; }
    ~CacheSwitch() { scene_cache_enabled = previous_; }
    CacheSwitch(const CacheSwitch &) = delete;
    CacheSwitch &operator=(const CacheSwitch &) = delete;

  private:
    bool previous_;
};

class Host {
  public:
    Host(const std::string &root, const Scenario &scenario, const Library &library, bool cache_enabled)
        : library_(library), cache_enabled_(cache_enabled) {
        RuntimeConfig config;
        config.measurement_port = &port_;
        config.viewport = scenario.viewport;
        config.controls = scenario.controls;
        config.theme = load_theme(root, scenario.theme_file);
        config.capabilities = {{"motion", true}};
        runtime_ = require(create_runtime(config));
    }
    Host(const Host &) = delete;
    Host &operator=(const Host &) = delete;

    /** Dispatches one event, then answers every content read it raises. Returns one batch per dispatch. */
    template <class Event> std::vector<Effects> send(Event event, std::uint64_t elapsed_ms = 1) {
        std::vector<Effects> batches;
        batches.push_back(dispatch(std::move(event), elapsed_ms));
        for (int answered = 0;; ++answered) {
            const ReadContent *read = find_effect<ReadContent>(batches.back());
            if (!read)
                break;
            check(answered < 4, "content read did not settle");
            const RequestKey key = read->key;
            const std::string path = read->path;
            const auto content = library_.find(path);
            check(content != library_.end(), "unexpected content read of " + path);
            batches.push_back(dispatch(ContentLoaded{key, path, encode(content->second)}, 1));
        }
        return batches;
    }

    std::vector<Effects> start(const std::string &entry) { return send(CoreStart{"fixture-revision", entry}); }

    std::vector<Effects> press_key(InputEvent::Kind kind) {
        InputEvent event;
        event.kind = kind;
        event.timestamp = now_ + 1;
        return send(CoreInput{event});
    }

    std::vector<Effects> focus_move(InputEvent::Direction direction) {
        InputEvent event;
        event.kind = InputEvent::Kind::focus_move;
        event.direction = direction;
        event.timestamp = now_ + 1;
        return send(CoreInput{event});
    }

    std::vector<Effects> pointer(InputEvent::Kind kind, double x, double y) {
        InputEvent event;
        event.kind = kind;
        event.source = InputEvent::Source::pointer;
        event.id = 1;
        event.x = x;
        event.y = y;
        event.timestamp = now_ + 1;
        return send(CoreInput{event});
    }

    std::vector<Effects> scroll(const std::string &node_id, double dy) {
        InputEvent event;
        event.kind = InputEvent::Kind::scroll;
        event.node_id = node_id;
        event.dy = dy;
        event.timestamp = now_ + 1;
        return send(CoreInput{event});
    }

    /** The latest frame the runtime rendered; null before the first render. */
    const RenderFrame *frame() const { return last_frame_ ? &*last_frame_ : nullptr; }
    Runtime &runtime() { return *runtime_; }
    std::uint64_t now() const { return now_; }

  private:
    template <class Event> Effects dispatch(Event event, std::uint64_t elapsed_ms) {
        now_ += elapsed_ms;
        const CacheSwitch selection(cache_enabled_);
        // A refused event (for example Back at the root) is part of the behaviour both runtimes must share,
        // so it is compared as a diagnostic instead of aborting the session.
        auto result = runtime_->dispatch(CoreEvent{now_, std::move(event)});
        if (!result.ok)
            return Effects{Diagnostic{result.error}};
        Effects effects = std::move(result.value);
        for (const auto &effect : effects)
            if (const auto *render = std::get_if<Render>(&effect))
                last_frame_ = render->frame;
        return effects;
    }

    Port port_;
    Library library_;
    bool cache_enabled_;
    std::unique_ptr<Runtime> runtime_;
    std::uint64_t now_ = 0;
    std::optional<RenderFrame> last_frame_;
};

// ---------------------------------------------------------------------------------------------
// Field-by-field comparison of what the runtime emits. Deliberately stricter than the damage
// comparison the core itself uses: every RenderNode member is compared.
// ---------------------------------------------------------------------------------------------

bool same_rect_value(const Rect &a, const Rect &b) {
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

bool same_primitive(const DrawPrimitive &a, const DrawPrimitive &b) {
    if (a.kind != b.kind || a.x != b.x || a.y != b.y || a.width != b.width || a.height != b.height ||
        a.radius != b.radius || a.start_angle != b.start_angle || a.end_angle != b.end_angle ||
        a.thickness != b.thickness || a.rx != b.rx || a.ry != b.ry || a.color != b.color || a.text != b.text ||
        a.text_role != b.text_role || a.asset != b.asset || a.closed != b.closed || a.has_angles != b.has_angles ||
        a.anchor != b.anchor || a.baseline != b.baseline || a.from != b.from || a.to != b.to ||
        a.direction != b.direction || a.points.size() != b.points.size())
        return false;
    for (std::size_t i = 0; i < a.points.size(); ++i)
        if (a.points[i].x != b.points[i].x || a.points[i].y != b.points[i].y)
            return false;
    return true;
}

/** Names the first member in which two nodes differ; empty when they are equal. */
std::string node_difference(const RenderNode &a, const RenderNode &b) {
    if (a.id != b.id) return "id";
    if (a.kind != b.kind) return "kind";
    if (!same_rect_value(a.bounds, b.bounds)) return "bounds";
    if (!same_rect_value(a.clip, b.clip)) return "clip";
    const NodeStyle &x = a.style, &y = b.style;
    if (x.foreground != y.foreground) return "style.foreground";
    if (x.background != y.background) return "style.background";
    if (x.border_color != y.border_color) return "style.border_color";
    if (x.text_role != y.text_role) return "style.text_role";
    if (x.border_width != y.border_width) return "style.border_width";
    if (x.radius != y.radius) return "style.radius";
    if (x.opacity != y.opacity) return "style.opacity";
    if (a.text != b.text) return "text";
    if (a.value != b.value) return "value";
    if (bool(a.asset) != bool(b.asset) || (a.asset && (a.asset->path != b.asset->path || a.asset->package_revision != b.asset->package_revision)))
        return "asset";
    if (a.draw.size() != b.draw.size()) return "draw.size";
    for (std::size_t i = 0; i < a.draw.size(); ++i)
        if (!same_primitive(a.draw[i], b.draw[i])) return "draw[" + std::to_string(i) + "]";
    const InteractionState &i = a.interaction, &j = b.interaction;
    if (i.enabled != j.enabled) return "interaction.enabled";
    if (i.focused != j.focused) return "interaction.focused";
    if (i.pressed != j.pressed) return "interaction.pressed";
    if (i.busy != j.busy) return "interaction.busy";
    if (i.unknown != j.unknown) return "interaction.unknown";
    if (i.disabled_reason != j.disabled_reason) return "interaction.disabled_reason";
    if (i.error_reason != j.error_reason) return "interaction.error_reason";
    if (a.a11y.label != b.a11y.label || a.a11y.description != b.a11y.description ||
        a.a11y.disabled_reason != b.a11y.disabled_reason || a.a11y.role != b.a11y.role)
        return "a11y";
    if (a.list_keys != b.list_keys) return "list_keys";
    if (a.list_items.size() != b.list_items.size()) return "list_items.size";
    for (std::size_t k = 0; k < a.list_items.size(); ++k)
        if (a.list_items[k].key != b.list_items[k].key || a.list_items[k].text != b.list_items[k].text ||
            a.list_items[k].value != b.list_items[k].value)
            return "list_items[" + std::to_string(k) + "]";
    if (a.selected_key != b.selected_key) return "selected_key";
    if (a.placeholder != b.placeholder) return "placeholder";
    if (a.min != b.min || a.max != b.max || a.step != b.step) return "min/max/step";
    if (a.max_length != b.max_length) return "max_length";
    if (a.secret != b.secret || a.charset != b.charset) return "secret/charset";
    if (a.text_wrap != b.text_wrap || a.text_overflow != b.text_overflow || a.text_align != b.text_align ||
        a.text_max_lines != b.text_max_lines)
        return "text layout";
    if (a.interactive != b.interactive) return "interactive";
    if (a.decoration != b.decoration) return "decoration";
    if (a.content_inset_right != b.content_inset_right) return "content_inset_right";
    return {};
}

bool same_viewport_value(const Viewport &a, const Viewport &b) {
    return a.width == b.width && a.height == b.height && a.scale == b.scale && a.shape == b.shape &&
           a.round_layout == b.round_layout && a.density == b.density && a.orientation == b.orientation &&
           a.safe_insets.top == b.safe_insets.top && a.safe_insets.right == b.safe_insets.right &&
           a.safe_insets.bottom == b.safe_insets.bottom && a.safe_insets.left == b.safe_insets.left;
}

std::string frame_difference(const RenderFrame &cached, const RenderFrame &reference) {
    if (cached.revision != reference.revision) return "revision";
    if (!same_viewport_value(cached.viewport, reference.viewport)) return "viewport";
    if (cached.focus_id != reference.focus_id) return "focus_id";
    if (cached.screen_instance_id != reference.screen_instance_id) return "screen_instance_id";
    if (cached.plugin_session_id != reference.plugin_session_id) return "plugin_session_id";
    if (cached.scene_revision != reference.scene_revision) return "scene_revision";
    if (bool(cached.theme_tokens) != bool(reference.theme_tokens) ||
        (cached.theme_tokens && !same_theme_tokens(*cached.theme_tokens, *reference.theme_tokens)))
        return "theme_tokens";
    if (cached.nodes.size() != reference.nodes.size())
        return "node count " + std::to_string(cached.nodes.size()) + " vs " + std::to_string(reference.nodes.size());
    for (std::size_t i = 0; i < cached.nodes.size(); ++i) {
        const std::string difference = node_difference(cached.nodes[i], reference.nodes[i]);
        if (!difference.empty())
            return "node " + cached.nodes[i].id + " (index " + std::to_string(i) + ") member " + difference;
    }
    if (cached.dirty_regions.size() != reference.dirty_regions.size())
        return "dirty region count " + std::to_string(cached.dirty_regions.size()) + " vs " +
               std::to_string(reference.dirty_regions.size());
    for (std::size_t i = 0; i < cached.dirty_regions.size(); ++i)
        if (!same_rect_value(cached.dirty_regions[i], reference.dirty_regions[i]))
            return "dirty region " + std::to_string(i);
    return {};
}

std::string effects_difference(const Effects &cached, const Effects &reference) {
    if (cached.size() != reference.size())
        return "effect count " + std::to_string(cached.size()) + " vs " + std::to_string(reference.size());
    for (std::size_t i = 0; i < cached.size(); ++i) {
        if (cached[i].index() != reference[i].index())
            return "effect " + std::to_string(i) + " has a different kind";
        if (const auto *render = std::get_if<Render>(&cached[i])) {
            const std::string difference = frame_difference(render->frame, std::get<Render>(reference[i]).frame);
            if (!difference.empty())
                return "render frame: " + difference;
        } else if (const auto *diagnostic = std::get_if<Diagnostic>(&cached[i])) {
            const auto &other = std::get<Diagnostic>(reference[i]);
            if (diagnostic->error.code != other.error.code || diagnostic->error.message != other.error.message)
                return "diagnostic " + diagnostic->error.code + " vs " + other.error.code;
        }
    }
    return {};
}

std::string batches_difference(const std::vector<Effects> &cached, const std::vector<Effects> &reference) {
    if (cached.size() != reference.size())
        return "dispatch count " + std::to_string(cached.size()) + " vs " + std::to_string(reference.size());
    for (std::size_t i = 0; i < cached.size(); ++i) {
        const std::string difference = effects_difference(cached[i], reference[i]);
        if (!difference.empty())
            return "dispatch " + std::to_string(i) + ": " + difference;
    }
    return {};
}

// ---------------------------------------------------------------------------------------------
// Twin: the cached runtime and the full-rebuild reference, driven in lockstep
// ---------------------------------------------------------------------------------------------

class Twin {
  public:
    Twin(const std::string &root, const Scenario &scenario, const Library &library)
        : root_(root), scenario_(scenario), cached_(root, scenario, library, true),
          reference_(root, scenario, library, false) {}

    /** Sends the same event to both runtimes and requires identical output. */
    template <class Event> void send(const std::string &label, Event event, std::uint64_t elapsed_ms = 1) {
        compare(label, cached_.send(event, elapsed_ms), reference_.send(event, elapsed_ms));
    }
    void start(const std::string &entry) {
        compare("start " + entry, cached_.start(entry), reference_.start(entry));
    }
    void key(InputEvent::Kind kind, const std::string &label) {
        compare(label, cached_.press_key(kind), reference_.press_key(kind));
    }
    void focus_move(InputEvent::Direction direction, const std::string &label) {
        compare(label, cached_.focus_move(direction), reference_.focus_move(direction));
    }
    void scroll(const std::string &node_id, double dy) {
        compare("scroll " + node_id, cached_.scroll(node_id, dy), reference_.scroll(node_id, dy));
    }
    /** Presses and releases the pointer over the centre of a node, when the current frame shows it. */
    void tap(const std::string &node_id) {
        const RenderFrame *frame = cached_.frame();
        const RenderNode *node = frame ? find_node(*frame, node_id) : nullptr;
        if (!node)
            return;
        const double x = node->bounds.x + node->bounds.width / 2, y = node->bounds.y + node->bounds.height / 2;
        compare("pointer_down " + node_id, cached_.pointer(InputEvent::Kind::pointer_down, x, y),
                reference_.pointer(InputEvent::Kind::pointer_down, x, y));
        compare("pointer_up " + node_id, cached_.pointer(InputEvent::Kind::pointer_up, x, y),
                reference_.pointer(InputEvent::Kind::pointer_up, x, y));
    }
    void change_theme(const std::string &file) { send("theme " + file, ThemeChanged{load_theme(root_, file)}); }

    Host &cached() { return cached_; }
    const Scenario &scenario() const { return scenario_; }

  private:
    void compare(const std::string &label, const std::vector<Effects> &cached, const std::vector<Effects> &reference) {
        ++step_;
        const std::string difference = batches_difference(cached, reference);
        check(difference.empty(), scenario_.name + ", step " + std::to_string(step_) + " (" + label + "): " + difference);
    }

    std::string root_;
    Scenario scenario_;
    Host cached_, reference_;
    std::size_t step_ = 0;
};

/** Small deterministic generator so a failing step number reproduces. */
class Sequence {
  public:
    explicit Sequence(std::uint64_t seed) : state_(seed) {}
    std::size_t below(std::size_t bound) {
        state_ = state_ * 6364136223846793005ULL + 1442695040888963407ULL;
        return std::size_t((state_ >> 33) % bound);
    }

  private:
    std::uint64_t state_;
};

// ---------------------------------------------------------------------------------------------
// Statistics helpers
// ---------------------------------------------------------------------------------------------

/** Layout passes between construction and the call to `layout_passes()`. */
class PassCounter {
  public:
    PassCounter() : start_(scene_statistics) {}
    std::uint64_t layout_passes() const { return scene_statistics.geometry_builds - start_.geometry_builds; }
    std::uint64_t restamps() const { return scene_statistics.restamps - start_.restamps; }
    std::uint64_t draw_reevaluations() const { return scene_statistics.draw_reevaluations - start_.draw_reevaluations; }

  private:
    SceneStatistics start_;
};

const Scenario &first_scenario() {
    static const Scenario scenario = scenarios().front();
    return scenario;
}

std::string passes_message(const PassCounter &counter, const std::string &what) {
    return what + ": expected no layout pass, saw " + std::to_string(counter.layout_passes());
}

const RenderFrame &rendered(const std::vector<Effects> &batches) {
    for (auto batch = batches.rbegin(); batch != batches.rend(); ++batch)
        if (const Render *render = find_effect<Render>(*batch))
            return render->frame;
    throw std::runtime_error("the dispatch produced no Render effect");
}

}  // namespace

int run_scene_cache_cases(const std::string &root) {
    std::size_t passed = 0, failed = 0;
    auto test = [&](const std::string &name, const std::function<void()> &body) {
        try {
            body();
            ++passed;
        } catch (const std::exception &error) {
            ++failed;
            std::cerr << "FAIL native scene cache " << name << ": " << error.what() << "\n";
        }
    };
    const Library library = fixture_library();
    auto cached_host = [&](const Scenario &scenario) { return std::make_unique<Host>(root, scenario, library, true); };

    test("focus moves reuse the retained layout", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        const PassCounter counter;
        const auto next = host->press_key(InputEvent::Kind::focus_next);
        const RenderFrame &after_next = rendered(next);
        check(after_next.focus_id == std::optional<std::string>("second"), "focus_next did not reach 'second'");
        check(find_node(after_next, "second")->interaction.focused, "focused flag not stamped");
        check(!find_node(after_next, "first")->interaction.focused, "old focus flag not cleared");
        host->press_key(InputEvent::Kind::focus_previous);
        check(counter.layout_passes() == 0, passes_message(counter, "focus_next + focus_previous"));
        check(counter.restamps() == 2, "expected two restamped frames, saw " + std::to_string(counter.restamps()));
    });

    test("pointer press and release without a state change reuse the retained layout", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        host->press_key(InputEvent::Kind::focus_next);
        host->press_key(InputEvent::Kind::activate);  // second: count 1 -> 3, a real state change
        const RenderNode &second = *find_node(*host->frame(), "second");
        const double x = second.bounds.x + second.bounds.width / 2, y = second.bounds.y + second.bounds.height / 2;
        const PassCounter counter;
        const auto down = host->pointer(InputEvent::Kind::pointer_down, x, y);
        check(find_node(rendered(down), "second")->interaction.pressed, "pressed flag not stamped on pointer_down");
        check(counter.layout_passes() == 0, passes_message(counter, "pointer_down"));
        const auto up = host->pointer(InputEvent::Kind::pointer_up, x, y);  // activate sets the same value again
        check(!find_node(rendered(up), "second")->interaction.pressed, "pressed flag not cleared on pointer_up");
        check(counter.layout_passes() == 0, passes_message(counter, "pointer_down + pointer_up"));
    });

    test("a canvas drawing that reads component.focused is redrawn on a focus change only", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        host->press_key(InputEvent::Kind::focus_next);  // second
        const PassCounter counter;
        const auto onto_gauge = host->press_key(InputEvent::Kind::focus_next);  // gauge
        const RenderNode &gauge = *find_node(rendered(onto_gauge), "gauge");
        check(gauge.interaction.focused, "gauge not focused");
        check(!gauge.draw.empty() && gauge.draw.front().color == "#ff0000", "focused drawing not selected");
        check(counter.draw_reevaluations() == 1, "expected one canvas redraw, saw " + std::to_string(counter.draw_reevaluations()));
        host->press_key(InputEvent::Kind::focus_next);  // files: the canvas loses focus
        host->press_key(InputEvent::Kind::focus_next);  // open: no canvas involved
        check(counter.layout_passes() == 0, passes_message(counter, "focus walk across the canvas"));
        check(counter.draw_reevaluations() == 2, "a focus change away from the canvas must redraw it once more");
    });

    test("animation ticks of the scroll-more indicator reuse the retained layout", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        check(find_node(*host->frame(), "~more.panel.bottom") != nullptr, "fixture must show a scroll-more indicator");
        const PassCounter counter;
        std::size_t frames = 0;
        for (int tick = 0; tick < 12; ++tick) {
            const auto batches = host->send(Tick{}, 60);
            if (find_effect<Render>(batches.front()))
                ++frames;
        }
        check(frames >= 6, "the indicator should animate, saw " + std::to_string(frames) + " frames");
        check(counter.layout_passes() == 0, passes_message(counter, "animation ticks"));
    });

    test("returning to a screen reuses its retained layout", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        const auto instance = host->frame()->screen_instance_id;
        for (int step = 0; step < 8 && host->frame()->focus_id != std::optional<std::string>("open"); ++step)
            host->press_key(InputEvent::Kind::focus_next);
        check(host->frame()->focus_id == std::optional<std::string>("open"), "could not focus 'open'");
        host->press_key(InputEvent::Kind::activate);
        check(host->runtime().get_snapshot().stack_depth == 2, "navigation did not push 'other'");
        const PassCounter counter;
        const auto back = host->press_key(InputEvent::Kind::back);
        check(rendered(back).screen_instance_id == instance, "back did not restore the dashboard");
        check(host->runtime().get_snapshot().stack_depth == 1, "back did not pop the stack");
        check(counter.layout_passes() == 0, passes_message(counter, "back navigation"));
        check(counter.restamps() == 1, "back navigation must still emit one restamped Render");
    });

    test("inputs that change geometry still force a layout pass", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        auto expect_layout_pass = [&](const std::string &what, const std::function<void()> &change) {
            const PassCounter counter;
            change();
            check(counter.layout_passes() == 1, what + ": expected exactly one layout pass, saw " + std::to_string(counter.layout_passes()));
        };
        expect_layout_pass("state change", [&] { host->press_key(InputEvent::Kind::activate); });  // count 1 -> 2
        expect_layout_pass("scroll offset", [&] { host->scroll("panel", 20); });
        expect_layout_pass("viewport", [&] { host->send(ViewportChanged{rectangular(300, 200)}); });
        expect_layout_pass("theme", [&] { host->send(ThemeChanged{load_theme(root, "material-dark.yaml")}); });
        expect_layout_pass("control scheme", [&] { host->send(ControlsChanged{ControlScheme::cross}); });
        expect_layout_pass("machine capabilities", [&] {
            MachineSnapshot machine;
            machine.session_id = 1;
            machine.connection_state = MachineSnapshot::ConnectionState::connected;
            machine.capabilities = {{"laser", true}};
            machine.timestamp = 1;
            host->send(CoreMachineSnapshot{machine});
        });
        check(find_node(*host->frame(), "laser_note") != nullptr, "the capability must reveal 'laser_note'");
    });

    test("a screen that reads the clock is never served from the retained layout", [&] {
        auto host = cached_host(first_scenario());
        host->start("clock.yaml");
        const PassCounter counter;
        host->send(Tick{}, 1000);
        const auto moved = host->press_key(InputEvent::Kind::focus_next);
        check(counter.layout_passes() >= 1, "a focus move on a time-bound screen must lay out again");
        const RenderNode &seconds = *find_node(rendered(moved), "seconds");
        check(seconds.value.has_value() && std::get<double>(seconds.value->data) >= 1, "clock value must follow the clock");
    });

    for (const Scenario &scenario : scenarios()) {
        test("cached frames equal full rebuilds: scripted session in " + scenario.name, [&] {
            Twin twin(root, scenario, library);
            const PassCounter counter;
            twin.start("dashboard.yaml");
            for (int step = 0; step < 8; ++step)
                twin.key(InputEvent::Kind::focus_next, "focus_next");
            twin.focus_move(InputEvent::Direction::down, "focus_move down");
            twin.focus_move(InputEvent::Direction::up, "focus_move up");
            twin.focus_move(InputEvent::Direction::right, "focus_move right");
            twin.focus_move(InputEvent::Direction::left, "focus_move left");
            twin.key(InputEvent::Kind::focus_previous, "focus_previous");
            twin.tap("gauge");
            twin.tap("second");
            twin.scroll("panel", 25);
            for (int tick = 0; tick < 10; ++tick)
                twin.send("tick", Tick{}, 55);
            twin.scroll("panel", 500);  // to the end: the bottom indicator disappears, the top one appears
            for (int tick = 0; tick < 4; ++tick)
                twin.send("tick", Tick{}, 55);
            for (int step = 0; step < 3; ++step)
                twin.key(InputEvent::Kind::focus_next, "focus_next");
            twin.key(InputEvent::Kind::activate, "activate (navigate to other)");
            twin.key(InputEvent::Kind::focus_next, "focus_next on other");
            twin.key(InputEvent::Kind::back, "back");
            twin.key(InputEvent::Kind::focus_previous, "focus_previous after back");
            check(counter.restamps() > 0, "the cached runtime never used the retained scene");
        });
    }

    for (const Scenario &scenario : scenarios()) {
        test("cached frames equal full rebuilds: random session in " + scenario.name, [&] {
            Twin twin(root, scenario, library);
            const PassCounter counter;
            twin.start("dashboard.yaml");
            const std::vector<std::string> themes = {"light.yaml", "material-dark.yaml", "cyberpunk-dark.yaml", "blueprint-dark.yaml"};
            const std::vector<std::string> tappable = {"first", "second", "gauge", "files", "open", "panel", "home"};
            const ControlScheme schemes[] = {ControlScheme::none, ControlScheme::encoder, ControlScheme::cross, ControlScheme::two_button};
            Sequence random(0x5eed0000ULL + std::hash<std::string>{}(scenario.name) % 1000);
            std::uint64_t machine_clock = 0;
            for (int step = 0; step < 400; ++step) {
                switch (random.below(24)) {
                case 0: case 1: case 2: case 3: twin.key(InputEvent::Kind::focus_next, "focus_next"); break;
                case 4: case 5: twin.key(InputEvent::Kind::focus_previous, "focus_previous"); break;
                case 6: case 7: twin.key(InputEvent::Kind::activate, "activate"); break;
                case 8: twin.key(InputEvent::Kind::back, "back"); break;
                case 9: case 10: twin.tap(tappable[random.below(tappable.size())]); break;
                case 11: case 12: twin.scroll("panel", double(random.below(81)) - 40); break;
                case 13: case 14: case 15: case 16: case 17: twin.send("tick", Tick{}, 20 + random.below(100)); break;
                case 18: twin.focus_move(static_cast<InputEvent::Direction>(random.below(4)), "focus_move"); break;
                case 19: {
                    InputEvent event;
                    event.kind = InputEvent::Kind::adjust;
                    event.delta = random.below(2) ? 1 : -1;
                    event.timestamp = twin.cached().now() + 1;
                    twin.send("adjust", CoreInput{event});
                    break;
                }
                case 20: twin.send("controls", ControlsChanged{schemes[random.below(4)]}); break;
                case 21: twin.change_theme(themes[random.below(themes.size())]); break;
                case 22: {
                    MachineSnapshot machine;
                    machine.session_id = 1;
                    machine.connection_state = MachineSnapshot::ConnectionState::connected;
                    machine.capabilities = {{"laser", random.below(2) == 0}};
                    machine.timestamp = ++machine_clock;
                    twin.send("machine", CoreMachineSnapshot{machine});
                    break;
                }
                default: twin.send("viewport", ViewportChanged{random.below(2) ? scenario.viewport : rectangular(300, 220)}); break;
                }
            }
            check(counter.restamps() > 50, "the cached runtime rarely used the retained scene: " + std::to_string(counter.restamps()));
        });
    }

    test("a time-bound screen stays equal to a full rebuild", [&] {
        Twin twin(root, first_scenario(), library);
        twin.start("clock.yaml");
        for (int step = 0; step < 30; ++step) {
            twin.key(step % 3 == 2 ? InputEvent::Kind::activate : InputEvent::Kind::focus_next, "focus or activate");
            twin.send("tick", Tick{}, 400);
        }
    });

    std::cout << "Native scene cache: " << passed << " passed, " << failed << " failed\n";
    return int(failed);
}
