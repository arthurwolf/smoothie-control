#pragma once
// Retained scene: what the core keeps between two frames of one screen so that a frame whose
// geometry cannot have changed skips the layout pass.
//
// A frame has two kinds of content. The geometry (which nodes exist, where they sit, what text they
// carry) is expensive to compute and depends on the SceneInputs listed below. The interaction
// stamps (focused, pressed, busy, the canvas drawings that depend on them, and the key-hint and
// scroll-more decorations) are cheap and change on every button press. The retained scene keeps the
// first kind and re-stamps the second, producing exactly the frame a full rebuild would produce.
#include "draw.hpp"
#include "internal.hpp"

namespace smoothie_control::detail {

/** How much of the retained scene a state change can have invalidated. Ordered by strength. */
enum class Invalidation { none, interaction, scene };

/** The stronger of two invalidation levels. */
constexpr Invalidation stronger(Invalidation a, Invalidation b) { return a > b ? a : b; }

/**
 * Counters of the scene cache. They exist so tests and the latency probe can prove that a frame
 * skipped the layout pass; they carry no behaviour. Single-threaded, like the rest of the core.
 */
struct SceneStatistics {
    std::uint64_t geometry_builds = 0;     // full layout passes (build_scene calls)
    std::uint64_t restamps = 0;            // frames produced from a retained scene
    std::uint64_t draw_reevaluations = 0;  // canvas/svg nodes redrawn because their state flags changed
    std::uint64_t interaction_misses = 0;  // interaction-level frames whose scene inputs had changed
    std::uint64_t fallbacks = 0;           // restamps abandoned for a full build
    std::uint64_t prelaid_scenes = 0;      // scenes laid out ahead of time (PrelaidScenes::prepare)
    std::uint64_t prelaid_adoptions = 0;   // first frames of a screen produced from such a scene
};
inline SceneStatistics scene_statistics;

/** Test hook: false makes every frame a full rebuild, the reference the cache must match. */
inline bool scene_cache_enabled = true;

class PrelaidScenes;

/** Everything the runtime hands to the scene producer besides the screen itself. */
struct SceneEnvironment {
    const RuntimeConfig& config;
    std::uint64_t revision;     // frame revision of this frame
    std::uint64_t generation;   // host measurement generation
    double now_ms;              // clock of this dispatch
    std::uint64_t session_epoch;      // bumped when the session store is replaced wholesale
    std::uint64_t session_revision;   // bumped on every session-state write
    std::uint64_t machine_revision;   // bumped on every machine snapshot
    std::uint64_t host_revision;      // bumped on every settings/network/live write
    const std::set<std::string>& busy;  // node ids with a pending request
    /** Builds the binding snapshot. Called only when a pass needs it: building copies all state. */
    std::function<BindingSnapshot()> snapshot;
    /** Memo of text measurements shared by every layout pass of the runtime; absent means every text is measured. */
    TextMeasureMemo* text_memo = nullptr;
    /** Scenes laid out ahead of time; the first frame of a screen adopts its entry when one still matches. */
    PrelaidScenes* prelaid = nullptr;
};

/**
 * The value a retained scene is valid for: every input of the layout pass that is not interaction
 * (focus, pressed, busy). Compared by value so that no mutation site has to remember to invalidate.
 *
 * RuntimeConfig::capabilities and limits are fixed when the runtime is created and are not listed.
 * The host state roots (machine, settings, network, live, session) are tracked by revision counters
 * that the runtime bumps where it replaces them.
 */
struct SceneInputs {
    std::shared_ptr<const ScreenDefinition> definition;  // held so its address cannot be reused
    U32 screen_id = 0;
    std::optional<U32> plugin_session_id;
    std::optional<std::uint64_t> scene_revision;
    std::string interface_id;
    Viewport viewport;
    ControlScheme controls = ControlScheme::none;
    std::shared_ptr<const ThemeTokens> theme;
    std::uint64_t generation = 0;
    std::uint64_t state_revision = 0;
    std::uint64_t session_epoch = 0, session_revision = 0;
    std::uint64_t machine_revision = 0, host_revision = 0;
    bool time_dependent = false;  // some expression may read the clock: never reuse
    std::map<std::string, ScrollOffset> scroll;  // non-zero offsets only; absent means zero
    std::map<std::string, JsonValue> drafts;
    std::map<std::string, TextDraft> text_edits;

    /** Inputs of `screen` right after a layout pass (the pass clamps scroll offsets). */
    static SceneInputs capture(const ScreenSession& screen, const SceneEnvironment& environment);

    /** Name of the first input that differs from the current state of `screen`; nullptr when equal. */
    const char* difference(const ScreenSession& screen, const SceneEnvironment& environment) const;
};

/** A canvas or svg node whose drawing depends on its interaction flags. */
struct DrawSite {
    std::size_t index;   // position among the content nodes
    bool base_unknown;   // `unknown` before the drawing was evaluated
};
/** The interaction flags a drawing was evaluated with. */
struct DrawStamp {
    bool focused, pressed, busy;
    bool operator==(const DrawStamp& other) const { return focused == other.focused && pressed == other.pressed && busy == other.busy; }
};

/** A node whose theme style depends on pressed or focused: its style before states, edges and corners were applied. */
struct StyleSite {
    std::size_t index;   // position among the content nodes
    NodeStyle base;
    bool chosen_background;  // the screen or theme chose the fill (see finish_node_style)
    Rect parent_clip;        // the overflow limit the node was placed in: a state that changes its shadows needs it for shadow_clip
};

/** Filled by the layout pass for the scene cache. */
struct SceneRecord {
    std::size_t content_count = 0;       // nodes before the decoration layer
    std::vector<HiddenSides> hidden;     // per content node, for scroll-more indicators
    std::vector<DrawSite> draw_sites;
    std::vector<DrawStamp> draw_stamps;  // parallel to draw_sites
    std::vector<StyleSite> style_sites;
    ScrollMetricsMap scroll_metrics;     // window and extent per scroll container, for focus reveal
};

/** The parts of a retained scene that only a layout pass changes; shared between restamps. */
struct SceneGeometry {
    std::size_t content_count = 0;
    std::vector<HiddenSides> hidden;
    std::vector<DrawSite> draw_sites;
    std::vector<StyleSite> style_sites;
    ScrollIndex scroll_index;
    std::vector<std::string> focus_order;  // identical for the content nodes of every restamp
    std::vector<ScError> diagnostics;      // measurement and drawing diagnostics, already capped
    ScrollMetricsMap scroll_metrics;       // window and extent per scroll container, for focus reveal
};

/**
 * The retained scene of one screen. Valid only while `frame` and `definitions` are still the ones
 * the screen holds (anything else that replaces them invalidates it implicitly).
 */
struct SceneArtifacts {
    std::shared_ptr<const SceneInputs> inputs;
    std::shared_ptr<const SceneGeometry> geometry;
    std::vector<DrawStamp> draw_stamps;
    std::shared_ptr<const RenderFrame> frame;
    std::shared_ptr<const NodeDefinitions> definitions;
};

struct ProducedScene {
    RenderFrame frame;
    std::shared_ptr<const NodeDefinitions> definitions;
    std::vector<ScError> diagnostics;
    std::shared_ptr<SceneArtifacts> artifacts;
};

/**
 * Scenes laid out ahead of time for screens that are not visible yet (see ScreenPreparation::prepare_scene).
 * A prelaid scene is the scene a fresh instance of its screen would build. The first frame of a real
 * instance adopts it only when every SceneInputs value still matches, and then re-stamps it like any
 * retained scene, so the frame is the one a full pass would produce. Any mismatch, such as an enter
 * action that wrote state or a font that finished loading, discards the entry and runs the full pass.
 * Bounded: the oldest entry makes room.
 */
class PrelaidScenes {
public:
    static constexpr std::size_t capacity = 4;

    /**
     * Lays out `fresh`, an instance that was never shown, and keeps the result. False when the screen
     * cannot be prepared ahead (it names the clock or loads a package theme) or the layout pass failed.
     */
    bool prepare(ScreenSession& fresh, const SceneEnvironment& environment);

    /** The first frame of `screen` from the entry prepared for its definition; nullopt when there is none or it no longer matches. */
    std::optional<ProducedScene> adopt(ScreenSession& screen, const SceneEnvironment& environment);

    void clear() { entries_.clear(); }
    std::size_t size() const { return entries_.size(); }

private:
    struct Entry {
        std::shared_ptr<const SceneArtifacts> artifacts;
        std::map<std::string, ScrollOffset> scroll;  // the offsets the layout pass left on the fresh instance
    };
    std::vector<Entry> entries_;  // oldest first
};

/**
 * Produces the next frame of `screen`: re-stamps the retained scene when its inputs are unchanged,
 * otherwise runs the full layout pass. The result is identical either way.
 */
Result<ProducedScene> produce_scene(ScreenSession& screen, const SceneEnvironment& environment, Invalidation level);

/** Makes `scene` the screen's current frame: stale-focus correction, freezing, retention. */
void commit_scene(ScreenSession& screen, ProducedScene& scene);

/** Draw primitives of one canvas/svg node for the given interaction flags; shared by the layout pass and the re-stamp. */
DrawEvalResult evaluate_node_draw(const NodeDefinition& node, const Rect& bounds, const std::string& foreground, const InteractionState& flags,
                                  const ThemeTokens& theme, const BindingSnapshot& snapshot, ScreenSession& screen, const Limits& limits);

/**
 * dirty_regions() for a frame that differs from `previous` only in the interaction stamps of the
 * `touched` content nodes (ascending indices) and in its decoration layer. Same regions, same order.
 */
std::vector<Rect> restamp_dirty_regions(const RenderFrame& previous, const RenderFrame& next, std::size_t content_count,
                                        const std::vector<std::size_t>& touched, const Limits& limits);

}  // namespace smoothie_control::detail
