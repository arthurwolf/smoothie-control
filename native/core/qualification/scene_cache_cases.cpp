// Qualification of the retained scene (src/scene_cache.hpp) and of the text-measurement memo
// (src/text_memo.hpp).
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
#include "text_memo.hpp"
#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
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
    std::size_t text_requests = 0;  // what the memo did not answer

    Result<TextMetrics> measure_text(const TextMeasureRequest &request) override {
        ++text_requests;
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

/** A literal draw label that mentions time is not a clock expression. */
const std::string static_draw_time_screen = R"JSON({
 "schema_version":"0.1","id":"draw-static-time","initial_focus":"a",
 "root":{"id":"root","kind":"container","layout":{"direction":"column"},"children":[
  {"id":"label","kind":"canvas","layout":{"height":24,"shrink":0},"draw":[{"kind":"text","x":"=0","y":"=12","text":"Estimated time"}]},
  {"id":"a","kind":"button","text":"A"},
  {"id":"b","kind":"button","text":"B"}]}})JSON";

const std::string other_screen = R"JSON({
 "schema_version":"0.1","id":"other","initial_focus":"home",
 "root":{"id":"root","kind":"container","layout":{"direction":"column"},"children":[
  {"id":"title","kind":"text","text":"Other"},
  {"id":"home","kind":"button","text":"Home","events":{"activate":[{"kind":"navigate","target":"dashboard.yaml","mode":"replace"}]}}]}})JSON";

/** Five 30 px buttons in a 60 px scroll window: only two fit, so focus has to scroll the rest into view. */
const std::string reveal_screen = R"JSON({
 "schema_version":"0.1","id":"reveal","initial_focus":"a",
 "root":{"id":"root","kind":"container","layout":{"direction":"column"},"children":[
  {"id":"sc","kind":"container","layout":{"overflow":"scroll","height":60,"direction":"column"},"children":[
   {"id":"a","kind":"button","text":"a","layout":{"height":30}},
   {"id":"b","kind":"button","text":"b","layout":{"height":30}},
   {"id":"c","kind":"button","text":"c","layout":{"height":30}},
   {"id":"d","kind":"button","text":"d","layout":{"height":30}},
   {"id":"e","kind":"button","text":"e","layout":{"height":30}}]}]}})JSON";

/** The restricted YAML reader accepts a flow collection only on one line, so the raw JSON is joined. */
std::string one_line(std::string text) {
    std::replace(text.begin(), text.end(), '\n', ' ');
    return text;
}

Library fixture_library() {
    return {{"dashboard.yaml", one_line(dashboard_screen)},
            {"visibility.yaml", one_line(R"JSON({
              "schema_version":"0.1","id":"visibility","root":{"kind":"container","id":"root","children":[
                {"kind":"text","id":"hidden","visible_when":"false","bindings":{"text":"screen.missing"}},
                {"kind":"text","id":"unknown","visible_when":"screen.missing","text":"Unknown"},
                {"kind":"text","id":"override","visible_when":"false","bindings":{"visible":"true"},"text":"Shown"},
                {"kind":"text","id":"bound_hidden","bindings":{"visible":"false","text":"screen.missing"}},
                {"kind":"text","id":"bound_unknown","bindings":{"visible":"screen.missing"},"text":"Hidden"}
              ]}})JSON")},
            {"clock.yaml", one_line(clock_screen)},
            {"draw-static-time.yaml", one_line(static_draw_time_screen)},
            {"other.yaml", one_line(other_screen)},
            {"reveal.yaml", one_line(reveal_screen)}};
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
        {"rect-retro-encoder", rectangular(320, 240), "retro.yaml", ControlScheme::encoder},
        {"round-chord-roobot-none", round_display(240, Viewport::RoundLayout::chord), "roobot.yaml", ControlScheme::none},
        {"rect-roobot-dark-encoder", rectangular(320, 240), "roobot-dark.yaml", ControlScheme::encoder},
        {"rect-botify-none", rectangular(320, 240), "botify.yaml", ControlScheme::none},
    };
}

ThemeTokens load_theme(const std::string &root, const std::string &file) {
    return require(decode_theme(encode(file_text(root + "/themes/" + file)), Limits{}));
}

// ---------------------------------------------------------------------------------------------
// Host: one runtime, its clock, and the content library that answers its reads
// ---------------------------------------------------------------------------------------------

/**
 * Selects the caches (retained scene and text-measurement memo) for the duration of one dispatch
 * and restores the previous settings. The reference runtime has both off.
 */
class CacheSwitch {
  public:
    explicit CacheSwitch(bool enabled) : previous_scene_(scene_cache_enabled), previous_memo_(text_memo_enabled) {
        scene_cache_enabled = enabled;
        text_memo_enabled = enabled;
    }
    ~CacheSwitch() {
        scene_cache_enabled = previous_scene_;
        text_memo_enabled = previous_memo_;
    }
    CacheSwitch(const CacheSwitch &) = delete;
    CacheSwitch &operator=(const CacheSwitch &) = delete;

  private:
    bool previous_scene_, previous_memo_;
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
    std::size_t text_requests() const { return port_.text_requests; }

    /** Decodes `path` ahead of time as the prefetcher does. Returns whether the runtime accepted it. */
    bool prefetch_screen(const std::string &path) {
        const auto content = library_.find(path);
        check(content != library_.end(), "unexpected prefetch of " + path);
        return runtime_->prepare_screen(path, encode(content->second)).ok;
    }
    /** Lays out a decoded screen ahead of time (ScreenPreparation::prepare_scene). */
    Result<void> prefetch_layout(const std::string &path) { return runtime_->prepare_scene(path); }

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
                last_frame_ = render->frame();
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
    if (x.edges.size() != y.edges.size()) return "style.edges";
    for (std::size_t i = 0; i < x.edges.size(); ++i)
        if (x.edges[i].top_left != y.edges[i].top_left || x.edges[i].bottom_right != y.edges[i].bottom_right || x.edges[i].width != y.edges[i].width)
            return "style.edges";
    if (x.shadows.size() != y.shadows.size()) return "style.shadows";
    for (std::size_t i = 0; i < x.shadows.size(); ++i) {
        const BoxShadow &p = x.shadows[i], &q = y.shadows[i];
        if (p.x != q.x || p.y != q.y || p.blur != q.blur || p.spread != q.spread || p.color != q.color) return "style.shadows";
    }
    if (x.backdrop_blur != y.backdrop_blur) return "style.backdrop_blur";
    if (x.text_shadows.size() != y.text_shadows.size()) return "style.text_shadows";
    for (std::size_t i = 0; i < x.text_shadows.size(); ++i)
        if (x.text_shadows[i].color != y.text_shadows[i].color || x.text_shadows[i].blur != y.text_shadows[i].blur || x.text_shadows[i].x != y.text_shadows[i].x || x.text_shadows[i].y != y.text_shadows[i].y) return "style.text_shadows";
    if (bool(x.brackets) != bool(y.brackets) || (x.brackets && (x.brackets->color != y.brackets->color || x.brackets->size != y.brackets->size || x.brackets->width != y.brackets->width || x.brackets->inset != y.brackets->inset))) return "style.brackets";
    if (bool(a.shadow_clip) != bool(b.shadow_clip) || (a.shadow_clip && !same_rect_value(*a.shadow_clip, *b.shadow_clip))) return "shadow_clip";
    if (a.text != b.text) return "text";
    if (a.value != b.value) return "value";
    if (bool(a.asset) != bool(b.asset) || (a.asset && (a.asset->path != b.asset->path || a.asset->interface_id != b.asset->interface_id)))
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
    if (a.label_box.has_value() != b.label_box.has_value() || a.icon_box.has_value() != b.icon_box.has_value()) return "content_boxes";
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
            const std::string difference = frame_difference(render->frame(), std::get<Render>(reference[i]).frame());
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
    /**
     * Moves focus with the same keys on both runtimes until the cached one shows it on `node_id`.
     * Returns false when it is unreachable: on a very small viewport the flex column shrinks the
     * unprotected buttons away, so only the nodes with `shrink: 0` can take focus.
     */
    bool try_focus(const std::string &node_id) {
        for (int step = 0; step < 12 && cached_.frame()->focus_id != std::optional<std::string>(node_id); ++step)
            key(InputEvent::Kind::focus_next, "focus_next towards " + node_id);
        return cached_.frame()->focus_id == std::optional<std::string>(node_id);
    }
    void focus(const std::string &node_id) {
        check(try_focus(node_id), scenario_.name + ": could not focus '" + node_id + "'");
    }
    void change_theme(const std::string &file) { send("theme " + file, ThemeChanged{load_theme(root_, file)}); }
    /** Both runtimes decode `path` ahead; only the cached one also lays it out, the reference never adopts a scene. */
    void prefetch(const std::string &path) {
        check(cached_.prefetch_screen(path) && reference_.prefetch_screen(path), "a screen could not be decoded ahead");
        const auto laid_out = cached_.prefetch_layout(path);
        check(laid_out.ok, "a decoded screen could not be laid out ahead: " + laid_out.error.message);
    }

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
    std::uint64_t prelaid_scenes() const { return scene_statistics.prelaid_scenes - start_.prelaid_scenes; }
    std::uint64_t prelaid_adoptions() const { return scene_statistics.prelaid_adoptions - start_.prelaid_adoptions; }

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
            return render->frame();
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

    test("focus reveal keeps a fitting readback with its button", [&] {
        NodeDefinition text;
        text.id = "readback";
        text.kind = PrimitiveKind::text;
        NodeDefinition button;
        button.id = "review";
        button.kind = PrimitiveKind::button;
        button.widget.edit().extensions["smoothie-control:focus-context"] = text.id;
        NodeDefinition scroller;
        scroller.id = "scroll";
        scroller.children = {text, button};
        const NodeDefinitions definitions = {
            {text.id, std::make_shared<NodeDefinition>(text)},
            {button.id, std::make_shared<NodeDefinition>(button)},
            {scroller.id, std::make_shared<NodeDefinition>(scroller)},
        };
        RenderNode readback;
        readback.id = text.id;
        readback.kind = text.kind;
        readback.bounds = {0, -30, 80, 20};
        RenderNode review;
        review.id = button.id;
        review.kind = button.kind;
        review.bounds = {0, -6, 80, 28};
        const ScrollMetricsMap metrics = {{scroller.id, {{0, 0, 80, 60}, 80, 300}}};
        const auto reveal = [&](const std::vector<RenderNode>& nodes) {
            std::map<std::string, ScrollOffset> scroll = {{scroller.id, {0, 100}}};
            check(reveal_node(nodes, definitions, metrics, scroll, review.id), "focus did not scroll");
            return scroll.at(scroller.id).y;
        };
        check(reveal({readback, review}) == 66, "fitting readback was clipped");
        readback.bounds.y = -70;
        readback.bounds.height = 60;
        check(reveal({readback, review}) == 86, "oversized readback displaced the button");
        check(reveal({review}) == 86, "absent readback changed the button reveal");
    });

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

    test("focus steps scroll the list so every entry can be reached", [&] {
        auto host = cached_host(first_scenario());
        host->start("reveal.yaml");
        auto top = [&](const char *id) {
            return find_node(*host->frame(), id)->bounds.y - find_node(*host->frame(), "sc")->bounds.y;
        };
        auto clip = [&](const char *id) { return find_node(*host->frame(), id)->clip.height; };
        // Same numbers the TypeScript core produces (packages/core/src/test/093-focus-reveal.test.ts).
        host->press_key(InputEvent::Kind::focus_next);
        check(host->frame()->focus_id == std::optional<std::string>("b"), "focus did not reach b");
        check(top("a") == -14 && top("b") == 16 && clip("b") == 30 && clip("c") == 8, "step to b did not reveal it");
        host->press_key(InputEvent::Kind::focus_next);
        host->press_key(InputEvent::Kind::focus_next);
        host->press_key(InputEvent::Kind::focus_next);
        check(host->frame()->focus_id == std::optional<std::string>("e"), "focus did not reach e");
        check(top("d") == -6 && top("e") == 24 && clip("e") == 30, "last entry not fully revealed");
        host->press_key(InputEvent::Kind::focus_next);
        check(host->frame()->focus_id == std::optional<std::string>("a") && top("a") == 6, "wrap did not scroll back to the top");
        host->press_key(InputEvent::Kind::focus_previous);
        host->press_key(InputEvent::Kind::focus_previous);
        check(host->frame()->focus_id == std::optional<std::string>("d") && top("d") == 14 && clip("d") == 30 && clip("e") == 10,
              "stepping back did not reveal d with its margin");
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

    test("a theme pressed state restyles the pressed button without a layout pass", [&] {
        const Scenario retro{"rect-retro-press", rectangular(320, 240), "retro.yaml", ControlScheme::none};
        auto host = cached_host(retro);
        host->start("dashboard.yaml");
        const RenderNode *button = nullptr;
        for (const RenderNode &node : host->frame()->nodes)
            if (node.kind == PrimitiveKind::button && node.style.edges.size() == 2) { button = &node; break; }
        check(button != nullptr, "retro theme gave no button its two bevel rings");
        if (!button) return;
        const std::string id = button->id;
        const EdgeRing raised = button->style.edges.front();
        check(raised.top_left == "#ffffff" && raised.bottom_right == "#000000", "outer ring is not raised: " + raised.top_left + " / " + raised.bottom_right);
        check(!button->style.radius || *button->style.radius == 0, "square corner policy left a radius");
        const double x = button->bounds.x + button->bounds.width / 2, y = button->bounds.y + button->bounds.height / 2;
        const PassCounter counter;
        const auto down = host->pointer(InputEvent::Kind::pointer_down, x, y);
        const RenderNode *pressed = find_node(rendered(down), id);
        check(pressed && pressed->interaction.pressed, "pressed flag not stamped");
        check(pressed && pressed->style.edges.size() == 2 && pressed->style.edges.front().top_left == "#000000" &&
                  pressed->style.edges.front().bottom_right == "#ffffff",
              "pressed button did not sink");
        check(counter.layout_passes() == 0, passes_message(counter, "pointer_down"));
        const auto up = host->pointer(InputEvent::Kind::pointer_up, x, y);
        const RenderNode *released = find_node(*host->frame(), id);
        check(released && !released->interaction.pressed && released->style.edges.front().top_left == "#ffffff", "released button did not rise again");
        (void)up;
    });

    test("a theme pressed state changes a button's drop shadow and redraws the shadow area", [&] {
        const Scenario botify{"rect-botify-press", rectangular(320, 240), "botify.yaml", ControlScheme::none};
        auto host = cached_host(botify);
        host->start("dashboard.yaml");
        const RenderNode *button = nullptr;
        for (const RenderNode &node : host->frame()->nodes)
            if (node.kind == PrimitiveKind::button && node.style.shadows.size() == 3) { button = &node; break; }
        check(button != nullptr, "botify theme gave no button its three elevation shadows");
        if (!button) return;
        const std::string id = button->id;
        const auto contains = [](const Rect &outer, const Rect &inner) {
            return outer.x <= inner.x && outer.y <= inner.y && outer.x + outer.width >= inner.x + inner.width &&
                   outer.y + outer.height >= inner.y + inner.height;
        };
        check(button->shadow_clip.has_value(), "shadowed button has no shadow clip");
        if (button->shadow_clip) {
            check(button->shadow_clip->y + button->shadow_clip->height > button->bounds.y + button->bounds.height, "shadow clip does not reach below the button");
            check(contains(Rect{0, 0, 320, 240}, *button->shadow_clip), "shadow clip escaped the display");
        }
        const double rest_y = button->style.shadows[1].y;
        const double x = button->bounds.x + button->bounds.width / 2, y = button->bounds.y + button->bounds.height / 2;
        const PassCounter counter;
        const auto down = host->pointer(InputEvent::Kind::pointer_down, x, y);
        const RenderFrame &frame = rendered(down);
        const RenderNode *pressed = find_node(frame, id);
        check(pressed && pressed->interaction.pressed, "pressed flag not stamped");
        check(pressed && pressed->style.shadows.size() == 3 && pressed->style.shadows[1].y > rest_y,
              "pressed button did not rise to a deeper shadow");
        check(counter.layout_passes() == 0, passes_message(counter, "pointer_down"));
        if (pressed && pressed->shadow_clip) {
            bool covered = false;
            for (const Rect &region : frame.dirty_regions)
                if (contains(region, *pressed->shadow_clip)) covered = true;
            check(covered, "no dirty region covers the pressed button's shadow area");
        }
        const auto up = host->pointer(InputEvent::Kind::pointer_up, x, y);
        const RenderNode *released = find_node(*host->frame(), id);
        check(released && released->style.shadows.size() == 3 && released->style.shadows[1].y == rest_y, "released button did not settle back");
        (void)up;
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
        host->press_key(InputEvent::Kind::focus_previous);  // second: leave the canvas without changing list selection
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
        for (int step = 0; step < 16 && host->frame()->focus_id != std::optional<std::string>("open"); ++step)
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

    test("hidden rows are skipped but an explicit visibility binding wins", [&] {
        auto host = cached_host(first_scenario());
        host->start("visibility.yaml");
        check(find_node(*host->frame(), "hidden") == nullptr, "false condition should hide the row");
        check(find_node(*host->frame(), "unknown") == nullptr, "missing condition should hide the row");
        check(find_node(*host->frame(), "override") != nullptr, "bound visibility should override the condition");
        check(find_node(*host->frame(), "bound_hidden") == nullptr, "false bound visibility should hide the node");
        check(find_node(*host->frame(), "bound_unknown") == nullptr, "unknown bound visibility should hide the node");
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

    test("literal drawing labels containing time still use the retained layout", [&] {
        auto host = cached_host(first_scenario());
        host->start("draw-static-time.yaml");
        const PassCounter counter;
        host->press_key(InputEvent::Kind::focus_next);
        check(counter.layout_passes() == 0, passes_message(counter, "focus move beside a static draw label"));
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
            const std::vector<std::string> themes = {"light.yaml", "material-dark.yaml", "cyberpunk-dark.yaml", "blueprint-dark.yaml", "retro.yaml", "roobot.yaml", "roobot-dark.yaml", "botify.yaml"};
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

    for (const Scenario &scenario : scenarios()) {
        test("cached frames equal full rebuilds: focus reveal and scroll following in " + scenario.name, [&] {
            Twin twin(root, scenario, library);
            twin.start("reveal.yaml");
            Sequence random(0x7e5e0000ULL + std::hash<std::string>{}(scenario.name) % 1000);
            for (int step = 0; step < 200; ++step) {
                switch (random.below(8)) {
                case 0: case 1: case 2: twin.key(InputEvent::Kind::focus_next, "focus_next"); break;
                case 3: case 4: twin.key(InputEvent::Kind::focus_previous, "focus_previous"); break;
                case 5: case 6: twin.scroll("sc", double(random.below(121)) - 60); break;
                default: twin.send("tick", Tick{}, 20 + random.below(100)); break;
                }
            }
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

    test("text layout changes invalidate once even with one damage slot", [&] {
        RenderFrame before;
        before.viewport.width = before.viewport.height = 100;
        RenderNode node;
        node.id = "label";
        node.bounds = node.clip = {4, 5, 60, 25};
        before.nodes.push_back(node);
        Limits limits;
        limits.max_dirty_regions = 1;
        auto changed = [&](auto mutate) {
            auto after = before;
            mutate(after.nodes.front());
            auto damage = dirty_regions(&before, after, limits);
            check(damage.size() == 1 && damage.front().width == 60, "wrong damage for same bounds");
        };
        changed([](auto& n){n.text_wrap="word";});
        changed([](auto& n){n.text_overflow="clip";});
        changed([](auto& n){n.text_align="center";});
        changed([](auto& n){n.text_max_lines=1;});
        changed([](auto& n){n.text_rotation=90;});
        changed([](auto& n){n.icon_stack=true;});
    });

    // ---- text-measurement memo (src/text_memo.hpp) ----

    test("the memo answers a repeated request without asking the port", [&] {
        Port port;
        TextMeasureMemo memo;
        ThemeTokens theme;
        theme.text["body"] = TextToken{16, 400, 1.25};
        const TextMeasureRequest request{"Hello", "body", 120, "theme", 1, std::nullopt, std::nullopt};
        const auto first = require(memo.measure(port, request, theme));
        const auto second = require(memo.measure(port, request, theme));
        check(port.text_requests == 1, "the repeated request reached the port");
        check(first.width == second.width && first.height == second.height && first.baseline == second.baseline,
              "the memoized metrics differ from the measured ones");
    });

    test("every part of the key keeps its own answer", [&] {
        Port port;
        TextMeasureMemo memo;
        ThemeTokens theme;
        theme.text["body"] = TextToken{16, 400, 1.25};
        theme.text["title"] = TextToken{24, 700, 1.1};
        const TextMeasureRequest base{"Hello", "body", 120, "theme", 1, std::nullopt, std::nullopt};
        std::vector<TextMeasureRequest> variants(8, base);
        variants[1].text = "Hullo";
        variants[2].text_role = "title";
        variants[3].max_width = 121;
        variants[4].generation = 2;
        variants[5].wrap = "word";
        variants[6].max_lines = 2;
        variants[7].theme_id = "other";
        for (const auto &request : variants)
            require(memo.measure(port, request, theme));
        check(port.text_requests == variants.size(), "two requests that differ in one field shared an answer");
        for (const auto &request : variants)
            require(memo.measure(port, request, theme));
        check(port.text_requests == variants.size(), "a repeated variant reached the port");
        // The host keeps its own copy of the theme under the id: a replaced token must not reuse an old answer.
        theme.text["body"] = TextToken{20, 400, 1.25};
        require(memo.measure(port, base, theme));
        check(port.text_requests == variants.size() + 1, "a changed text token reused an old answer");
        theme.text["body"] = TextToken{20, 400, 1.5};
        require(memo.measure(port, base, theme));
        theme.text["body"].letter_spacing = 2;
        require(memo.measure(port, base, theme));
        theme.text["body"].uppercase = true;
        require(memo.measure(port, base, theme));
        theme.text["body"].mono = true;
        require(memo.measure(port, base, theme));
        theme.text.erase("body");
        require(memo.measure(port, base, theme));
        check(port.text_requests == variants.size() + 6, "a changed line height or a missing token reused an old answer");
    });

    test("the memo never remembers a failure and bypasses long text", [&] {
        struct Failing final : MeasurementPort {
            std::size_t calls = 0;
            Result<TextMetrics> measure_text(const TextMeasureRequest &) override {
                ++calls;
                return Result<TextMetrics>::failure(sc_error("resource_limit", "Text measurement bound"));
            }
            Result<AssetMetrics> measure_asset(const AssetReference &) override { return Result<AssetMetrics>::success({32, 32}); }
        } failing;
        TextMeasureMemo memo;
        const ThemeTokens theme{};
        const TextMeasureRequest request{"Hello", "body", 120, "theme", 1, std::nullopt, std::nullopt};
        check(!memo.measure(failing, request, theme).ok && !memo.measure(failing, request, theme).ok, "a failing port reported success");
        check(failing.calls == 2 && memo.size() == 0, "a failure was remembered");
        Port port;
        TextMeasureRequest long_text = request;
        long_text.text.assign(TextMeasureMemo::max_text_bytes + 1, 'x');
        require(memo.measure(port, long_text, theme));
        require(memo.measure(port, long_text, theme));
        check(port.text_requests == 2 && memo.size() == 0, "long text was remembered");
        TextMeasureRequest unbounded = request;
        unbounded.max_width = std::numeric_limits<double>::quiet_NaN();
        require(memo.measure(port, unbounded, theme));
        check(memo.size() == 0, "a request with no finite width was remembered");
    });

    test("the memo is bounded and forgets its oldest answer first", [&] {
        Port port;
        TextMeasureMemo memo;
        const ThemeTokens theme{};
        auto request = [](std::size_t index) {
            return TextMeasureRequest{"text " + std::to_string(index), "body", 120, "theme", 1, std::nullopt, std::nullopt};
        };
        for (std::size_t index = 0; index < TextMeasureMemo::capacity + 10; ++index)
            require(memo.measure(port, request(index), theme));
        check(memo.size() == TextMeasureMemo::capacity, "the memo outgrew its capacity");
        const std::size_t before = port.text_requests;
        require(memo.measure(port, request(TextMeasureMemo::capacity + 9), theme));
        check(port.text_requests == before, "the newest answer was evicted");
        require(memo.measure(port, request(0), theme));
        check(port.text_requests == before + 1, "the oldest answer survived a full memo");
        memo.clear();
        check(memo.size() == 0, "clear left answers behind");
    });

    test("a disabled memo sends every request to the port", [&] {
        Port port;
        TextMeasureMemo memo;
        const ThemeTokens theme{};
        const TextMeasureRequest request{"Hello", "body", 120, "theme", 1, std::nullopt, std::nullopt};
        const bool previous = text_memo_enabled;
        text_memo_enabled = false;
        require(memo.measure(port, request, theme));
        require(memo.measure(port, request, theme));
        text_memo_enabled = previous;
        check(port.text_requests == 2 && memo.size() == 0, "the disabled memo kept an answer");
    });

    test("a rebuilt scene reuses measurements until the host measures differently", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        const std::size_t after_start = host->text_requests();
        check(after_start > 0, "the first layout measured nothing");
        host->press_key(InputEvent::Kind::focus_next);
        const PassCounter counter;
        host->press_key(InputEvent::Kind::activate);  // second: count 1 -> 3 changes only the readout text
        check(counter.layout_passes() == 1, "a state change did not rebuild the layout");
        check(host->text_requests() - after_start <= 2, "a rebuilt layout asked the port for texts it had already measured");
        const std::size_t before_generation = host->text_requests();
        host->send(MeasurementsChanged{2});
        check(host->text_requests() > before_generation, "a new measurement generation reused old measurements");
        const std::size_t after_generation = host->text_requests();
        host->send(ThemeChanged{load_theme(root, "material-dark.yaml")});
        check(host->text_requests() > after_generation, "a new theme reused old measurements");
    });

    // A navigation from the dashboard to `other.yaml`: focus 'open', then activate.
    auto focus_open = [](Host &host) {
        for (int step = 0; step < 16 && host.frame()->focus_id != std::optional<std::string>("open"); ++step)
            host.press_key(InputEvent::Kind::focus_next);
        check(host.frame()->focus_id == std::optional<std::string>("open"), "could not focus 'open'");
    };

    test("a neighbour laid out ahead opens without a layout pass", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        focus_open(*host);
        check(host->prefetch_screen("other.yaml"), "other.yaml could not be decoded ahead");
        const PassCounter counter;
        check(host->prefetch_layout("other.yaml").ok, "other.yaml could not be laid out ahead");
        check(counter.prelaid_scenes() == 1 && counter.layout_passes() == 1, "preparing the scene did not lay it out once");
        const PassCounter opening;
        const auto opened = host->press_key(InputEvent::Kind::activate);
        check(host->runtime().get_snapshot().stack_depth == 2, "navigation did not push 'other'");
        check(opening.layout_passes() == 0, passes_message(opening, "opening a prelaid screen"));
        check(opening.prelaid_adoptions() == 1, "the prelaid scene was not adopted");
        check(find_node(rendered(opened), "title") != nullptr, "the opened frame does not show the screen");
        // The adopted scene is the screen's retained scene from now on.
        const PassCounter after;
        host->press_key(InputEvent::Kind::focus_next);
        check(after.layout_passes() == 0 && after.prelaid_adoptions() == 0, "a later input did not reuse the adopted scene");
    });

    test("a screen that cannot be laid out ahead is a no-op or a refusal", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        check(!host->prefetch_layout("other.yaml").ok, "a screen that was never decoded was laid out");
        check(host->prefetch_screen("clock.yaml"), "clock.yaml could not be decoded ahead");
        const PassCounter counter;
        check(host->prefetch_layout("clock.yaml").ok, "a clock-reading screen must be a successful no-op");
        check(counter.prelaid_scenes() == 0 && counter.layout_passes() == 0, "a clock-reading screen was laid out ahead");
    });

    test("a scene laid out ahead is dropped when the layout inputs change", [&] {
        auto stale = [&](const std::string &what, const std::function<void(Host &)> &change) {
            auto host = cached_host(first_scenario());
            host->start("dashboard.yaml");
            focus_open(*host);
            check(host->prefetch_screen("other.yaml") && host->prefetch_layout("other.yaml").ok, what + ": could not prepare");
            change(*host);
            focus_open(*host);
            const PassCounter counter;
            host->press_key(InputEvent::Kind::activate);
            check(counter.prelaid_adoptions() == 0, what + ": a stale scene was adopted");
            check(counter.layout_passes() == 1, what + ": the screen was not laid out when opened");
        };
        stale("font generation", [](Host &host) { host.send(MeasurementsChanged{2}); });
        stale("theme", [&](Host &host) { host.send(ThemeChanged{load_theme(root, "material-dark.yaml")}); });
        stale("machine snapshot", [](Host &host) {
            MachineSnapshot machine;
            machine.session_id = 1;
            machine.connection_state = MachineSnapshot::ConnectionState::connected;
            machine.timestamp = 1;
            host.send(CoreMachineSnapshot{machine});
        });
        stale("viewport", [](Host &host) {
            Viewport viewport = first_scenario().viewport;
            viewport.width -= 10;
            viewport.height -= 10;
            host.send(ViewportChanged{viewport});
        });
    });

    test("preparing a current screen again keeps its scene and an adopted scene is consumed", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        focus_open(*host);
        check(host->prefetch_screen("other.yaml") && host->prefetch_layout("other.yaml").ok, "could not prepare other.yaml");
        const PassCounter counter;
        check(host->prefetch_layout("other.yaml").ok, "preparing the same screen again failed");
        check(counter.prelaid_scenes() == 0 && counter.layout_passes() == 0, "a current scene was laid out a second time");
        host->press_key(InputEvent::Kind::activate);  // adopts it
        check(counter.prelaid_adoptions() == 1, "the kept scene was not adopted");
        host->press_key(InputEvent::Kind::focus_next);
        host->press_key(InputEvent::Kind::activate);  // 'home' replaces 'other' with the dashboard
        host->press_key(InputEvent::Kind::back);
        check(counter.prelaid_adoptions() == 1, "a consumed scene was adopted a second time");
    });

    test("preparing again replaces a scene whose inputs changed without clearing it", [&] {
        auto host = cached_host(first_scenario());
        host->start("dashboard.yaml");
        focus_open(*host);
        check(host->prefetch_screen("other.yaml") && host->prefetch_layout("other.yaml").ok, "could not prepare other.yaml");
        MachineSnapshot machine;
        machine.session_id = 1;
        machine.connection_state = MachineSnapshot::ConnectionState::connected;
        machine.timestamp = 1;
        host->send(CoreMachineSnapshot{machine});
        focus_open(*host);
        const PassCounter counter;
        check(host->prefetch_layout("other.yaml").ok, "preparing again after a snapshot failed");
        check(counter.prelaid_scenes() == 1 && counter.layout_passes() == 1, "the outdated scene was kept");
        const PassCounter opening;
        host->press_key(InputEvent::Kind::activate);
        check(opening.layout_passes() == 0 && opening.prelaid_adoptions() == 1, "the replacement was not adopted");
    });

    test("at most four screens stay laid out ahead", [&] {
        constexpr int screens = int(PrelaidScenes::capacity) + 1;
        Library extended = library;
        for (int index = 0; index < screens; ++index) {
            std::string text = one_line(other_screen);
            const std::string id = "\"id\":\"other\"";
            text.replace(text.find(id), id.size(), "\"id\":\"extra" + std::to_string(index) + "\"");
            extended["extra" + std::to_string(index) + ".yaml"] = text;
        }
        Host host(root, first_scenario(), extended, true);
        host.start("dashboard.yaml");
        for (int index = 0; index < screens; ++index) {
            const std::string path = "extra" + std::to_string(index) + ".yaml";
            check(host.prefetch_screen(path) && host.prefetch_layout(path).ok, "could not prepare " + path);
        }
        // The oldest was forgotten to make room, so it is the only one that needs a layout pass.
        for (int index = 0; index < screens; ++index) {
            const PassCounter counter;
            host.send(CoreNavigate{"extra" + std::to_string(index) + ".yaml"});
            const bool evicted = index == 0;
            check(counter.layout_passes() == (evicted ? 1u : 0u) && counter.prelaid_adoptions() == (evicted ? 0u : 1u),
                  "extra" + std::to_string(index) + ".yaml: expected " + (evicted ? "a full layout" : "an adopted scene") +
                      ", saw " + std::to_string(counter.layout_passes()) + " layout passes");
        }
    });

    test("opening a screen laid out ahead gives the output of a full build", [&] {
        for (const Scenario &scenario : scenarios()) {
            Twin twin(root, scenario, library);
            twin.start("dashboard.yaml");
            twin.prefetch("other.yaml");
            if (twin.try_focus("open"))
                twin.key(InputEvent::Kind::activate, "activate (navigate to the prelaid other)");
            else
                twin.send("navigate to the prelaid other", CoreNavigate{"other.yaml"});
            twin.key(InputEvent::Kind::focus_next, "focus_next on other");
            twin.key(InputEvent::Kind::back, "back");
            twin.key(InputEvent::Kind::activate, "activate again (no prelaid scene left)");
            twin.send("tick", Tick{}, 55);
        }
    });

    std::cout << "Native scene cache: " << passed << " passed, " << failed << " failed\n";
    return int(failed);
}
