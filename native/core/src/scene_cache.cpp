#include "scene_cache.hpp"
#include "draw.hpp"

#include <algorithm>
#include <utility>

namespace smoothie_control::detail {
namespace {

// ---- Time dependence --------------------------------------------------------------------------

bool is_identifier_char(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

/**
 * True when `text` may read the `time` binding root: the word appears as a whole identifier that is
 * not the tail of a path (`screen.time`). Deliberately lexical and conservative: a false positive
 * only costs a full rebuild, a false negative would freeze a clock.
 */
bool names_time_root(const std::string& text) {
    for (std::size_t at = text.find("time"); at != std::string::npos; at = text.find("time", at + 1)) {
        const bool starts_identifier = at == 0 || !(is_identifier_char(text[at - 1]) || text[at - 1] == '.');
        const bool ends_identifier = at + 4 >= text.size() || !is_identifier_char(text[at + 4]);
        if (starts_identifier && ends_identifier) return true;
    }
    return false;
}

bool expression_names_time(const JsonValue& value) {
    if (const auto* text = std::get_if<std::string>(&value.data)) {
        return !text->empty() && (*text)[0] == '=' && names_time_root(text->substr(1));
    }
    if (const auto* items = std::get_if<JsonValue::Array>(&value.data)) {
        return std::any_of(items->begin(), items->end(), expression_names_time);
    }
    if (const auto* fields = std::get_if<JsonValue::Object>(&value.data)) {
        return std::any_of(fields->begin(), fields->end(), [](const auto& field) { return expression_names_time(field.second); });
    }
    return false;
}

/** Draw expression fields use the same leading-equals syntax as the draw evaluator. */
bool draw_names_time(const JsonValue& value) {
    if (const auto* items = array(value)) {
        return std::any_of(items->begin(), items->end(), draw_names_time);
    }
    const auto* fields = object(value);
    if (!fields) return false;
    static const std::set<std::string> expression_fields = {
        "x", "y", "width", "height", "radius", "rx", "ry", "start_angle", "end_angle",
        "thickness", "stroke_width", "opacity", "count", "color", "fill", "stroke", "from",
        "to", "text", "transform", "clip", "d", "if"
    };
    for (const auto& entry : *fields) {
        if (expression_fields.count(entry.first) && expression_names_time(entry.second)) return true;
        if ((entry.first == "draw" || entry.first == "items") && draw_names_time(entry.second)) return true;
        if (entry.first == "points" && expression_names_time(entry.second)) return true;
    }
    return false;
}

/** Looks at every authored string a layout pass evaluates as an expression. */
bool node_names_time(const NodeDefinition& node) {
    if (node.visible_when && names_time_root(*node.visible_when)) return true;
    if (node.enabled_when && names_time_root(*node.enabled_when)) return true;
    for (const auto& binding : node.bindings) {
        if (names_time_root(binding.second)) return true;
    }
    if (node.widget->draw && draw_names_time(*node.widget->draw)) return true;
    return std::any_of(node.children.begin(), node.children.end(), node_names_time);
}

bool definition_names_time(const ScreenDefinition& definition) {
    if (node_names_time(definition.root)) return true;
    for (const auto& variant : definition.variants) {
        if (variant.when && names_time_root(*variant.when)) return true;
        if (node_names_time(variant.root)) return true;
    }
    return false;
}

// ---- Input comparison -------------------------------------------------------------------------

bool same_theme(const std::shared_ptr<const ThemeTokens>& kept, const std::shared_ptr<const ThemeTokens>& current) {
    if (!kept || !current) return false;
    return kept == current || same_theme_tokens(*kept, *current);
}

bool is_zero(const ScrollOffset& offset) { return offset.x == 0 && offset.y == 0; }

/** `kept` holds the non-zero offsets only; `current` is the session's map, which also holds zeros. */
bool same_scroll(const std::map<std::string, ScrollOffset>& kept, const std::map<std::string, ScrollOffset>& current) {
    std::size_t non_zero = 0;
    for (const auto& entry : current) {
        if (is_zero(entry.second)) continue;
        ++non_zero;
        const auto match = kept.find(entry.first);
        if (match == kept.end() || match->second.x != entry.second.x || match->second.y != entry.second.y) return false;
    }
    return non_zero == kept.size();
}

bool same_text_draft(const TextDraft& a, const TextDraft& b) {
    return a.committed == b.committed && a.draft == b.draft && a.composition == b.composition && a.is_composing == b.is_composing && a.rejected == b.rejected;
}

bool same_text_edits(const std::map<std::string, TextDraft>& a, const std::map<std::string, TextDraft>& b) {
    if (a.size() != b.size()) return false;
    for (auto left = a.begin(), right = b.begin(); left != a.end(); ++left, ++right) {
        if (left->first != right->first || !same_text_draft(left->second, right->second)) return false;
    }
    return true;
}

// ---- Scene production -------------------------------------------------------------------------

/** The retained scene of `screen` when it still describes the screen's current frame. */
const SceneArtifacts* retained_scene(const ScreenSession& screen) {
    const SceneArtifacts* kept = screen.scene.get();
    if (!kept || !screen.frame || kept->frame != screen.frame || kept->definitions != screen.definitions) return nullptr;
    return kept;
}

bool reveal_focus(ScreenSession& screen, const SceneEnvironment& environment, const RenderFrame& frame,
                  const NodeDefinitions& definitions, const ScrollMetricsMap& metrics) {
    if (!screen.reveal_id || metrics.empty()) return false;
    const auto& id = *screen.reveal_id;
    auto list = std::find_if(frame.nodes.begin(), frame.nodes.end(), [&](const RenderNode& node) {
        return node.id == id && node.kind == PrimitiveKind::list;
    });
    std::optional<Rect> row;
    if (list != frame.nodes.end() && list->selected_key && !list->list_keys.empty()) {
        const auto selected = std::find(list->list_keys.begin(), list->list_keys.end(), *list->selected_key);
        if (selected != list->list_keys.end()) {
            TextMeasureRequest request{"M", list->style.text_role.value_or("body"), list->bounds.width,
                                       frame.theme_tokens ? frame.theme_tokens->id : std::string{},
                                       environment.generation, {}, {}};
            const auto measured = environment.config.measurement_port->measure_text(request);
            if (measured.ok && measured.value.height > 0) {
                const auto definition=definitions.find(id);
                const bool equal_rows=definition!=definitions.end() &&
                    definition->second->widget->extensions.count("smoothie-control:equal-rows");
                const double height = equal_rows ? list->bounds.height / list->list_keys.size() : measured.value.height + 6;
                const double offset = double(selected - list->list_keys.begin()) * height;
                if (offset + height <= list->bounds.height)
                    row = Rect{list->bounds.x, list->bounds.y + offset, list->bounds.width, height};
            }
        }
    }
    return reveal_node(frame.nodes, definitions, metrics, screen.scroll, id, row);
}

// A setting row disables its selected value. Keep navigation in that row by
// returning to the previously selected value when it becomes available.
std::optional<std::string> setting_peer(const ScreenSession& screen, const RenderFrame& next,
                                        const NodeDefinitions& definitions) {
    if (!screen.frame || !screen.input.focus_id) return {};
    const auto& id = *screen.input.focus_id;
    const auto target = definitions.find(id);
    if (target == definitions.end() || target->second->kind != PrimitiveKind::button) return {};
    const auto context = [](const NodeDefinition& button) -> const std::string* {
        const auto& ext = button.widget->extensions;
        const auto entry = ext.find("smoothie-control:focus-context");
        return entry == ext.end() ? nullptr : std::get_if<std::string>(&entry->second.data);
    };
    const auto choice = [](const NodeDefinition& button) -> const Action* {
        const auto actions = button.events.find("activate");
        if (actions == button.events.end() || actions->second.size() != 1) return nullptr;
        const auto& action = actions->second.front();
        return action.kind == Action::Kind::set_setting && !action.condition ? &action : nullptr;
    };
    const auto* group = context(*target->second);
    const auto* setting = choice(*target->second);
    if (!group || !setting) return {};
    const auto enabled = [](const RenderFrame& frame, const std::string& key, bool expected) {
        return std::any_of(frame.nodes.begin(), frame.nodes.end(), [&](const RenderNode& n) {
            return n.id == key && n.interaction.enabled == expected;
        });
    };
    if (!enabled(next, id, false) || !enabled(*screen.frame, id, true)) return {};
    for (const auto& peer : focus_order(next, definitions)) {
        const auto node = definitions.find(peer);
        if (node == definitions.end() || node->second->kind != PrimitiveKind::button) continue;
        const auto* other = context(*node->second);
        const auto* action = choice(*node->second);
        if (other && *other == *group && action && action->key == setting->key &&
            enabled(*screen.frame, peer, false)) return peer;
    }
    return {};
}

/** The full layout pass, plus everything needed to re-stamp its result later. */
Result<ProducedScene> build_full(ScreenSession& screen, const SceneEnvironment& environment) {
    const BindingSnapshot snapshot = environment.snapshot();
    SceneRecord record;
    const auto layout = [&] {
        record = SceneRecord{};
        return build_scene(screen, environment.config, snapshot, environment.revision, environment.generation, environment.busy,
                           screen.resolved_theme.get(), &record, environment.text_memo);
    };
    auto built = layout();
    if (!built.ok) return Result<ProducedScene>::failure(built.error);
    const auto peer = setting_peer(screen, built.value.frame, built.value.definitions);
    if (peer) {
        screen.input.focus_id = peer;
        screen.reveal_id = peer;
    }
    // Focus reveal (controls-and-indicators-v0.1 section 7): offsets are exact, so one more layout pass settles them.
    if (reveal_focus(screen, environment, built.value.frame, built.value.definitions, record.scroll_metrics) || peer) {
        built = layout();
        if (!built.ok) return Result<ProducedScene>::failure(built.error);
    }
    if (screen.follow_scroll && screen.input.focus_id) {
        if (auto next = follow_scroll_target(built.value.frame.nodes, built.value.definitions, *screen.input.focus_id)) {
            screen.input.focus_id = std::move(next);
            built = layout();
            if (!built.ok) return Result<ProducedScene>::failure(built.error);
        }
    }

    ProducedScene scene;
    scene.frame = std::move(built.value.frame);
    scene.definitions = std::make_shared<const NodeDefinitions>(std::move(built.value.definitions));
    scene.diagnostics = std::move(built.value.diagnostics);

    auto geometry = std::make_shared<SceneGeometry>();
    geometry->content_count = record.content_count;
    geometry->hidden = std::move(record.hidden);
    geometry->draw_sites = std::move(record.draw_sites);
    geometry->style_sites = std::move(record.style_sites);
    geometry->scroll_metrics = std::move(record.scroll_metrics);
    if (!geometry->scroll_metrics.empty())
        geometry->scroll_index.build(scene.frame.nodes, geometry->content_count, *scene.definitions);
    geometry->focus_order = focus_order(scene.frame, *scene.definitions);
    geometry->diagnostics = scene.diagnostics;

    scene.artifacts = std::make_shared<SceneArtifacts>();
    scene.artifacts->inputs = std::make_shared<const SceneInputs>(SceneInputs::capture(screen, environment));
    scene.artifacts->geometry = std::move(geometry);
    scene.artifacts->draw_stamps = std::move(record.draw_stamps);
    scene.artifacts->definitions = scene.definitions;
    return Result<ProducedScene>::success(std::move(scene));
}

/**
 * Re-stamps the retained scene for the current interaction state. Returns nullopt when the cheap
 * path cannot guarantee a result identical to a full build (the caller then runs the full pass).
 */
std::optional<ProducedScene> restamp_scene(ScreenSession& screen, const SceneEnvironment& environment, const SceneArtifacts& kept) {
    const SceneGeometry& geometry = *kept.geometry;
    const RenderFrame& previous = *kept.frame;

    ProducedScene scene;
    RenderFrame& frame = scene.frame;
    frame.revision = environment.revision;
    frame.viewport = environment.config.viewport;
    frame.theme_tokens = screen.resolved_theme;
    frame.screen_instance_id = screen.id;
    frame.plugin_session_id = screen.plugin_session_id;
    frame.focus_id = screen.input.focus_id;
    frame.nodes.reserve(previous.nodes.size());
    frame.nodes.assign(previous.nodes.begin(), previous.nodes.begin() + std::ptrdiff_t(geometry.content_count));

    // Stamp the interaction flags; remember which nodes changed so damage is computed only for them.
    std::vector<std::size_t> touched;
    for (std::size_t index = 0; index < geometry.content_count; ++index) {
        InteractionState& flags = frame.nodes[index].interaction;
        const std::string& id = frame.nodes[index].id;
        const bool focused = screen.input.focus_id == id;
        const bool pressed = screen.input.pressed_id == id;
        const bool busy = environment.busy.count(id) > 0;
        if (flags.focused == focused && flags.pressed == pressed && flags.busy == busy) continue;
        flags.focused = focused;
        flags.pressed = pressed;
        flags.busy = busy;
        touched.push_back(index);
    }

    // Theme styles that follow pressed/focused are resolved again from the base style the layout pass kept.
    for (const StyleSite& site : geometry.style_sites) {
        RenderNode& node = frame.nodes[site.index];
        if (!std::binary_search(touched.begin(), touched.end(), site.index)) continue;
        const auto authored = screen.definitions->find(node.id);
        if (authored == screen.definitions->end()) return std::nullopt;
        node.style = site.base;
        finish_node_style(node.style, *authored->second, *screen.resolved_theme,
                          StyleStates{node.interaction.pressed, node.interaction.focused, !node.interaction.enabled}, node.bounds,
                          site.chosen_background);
        place_shadow_clip(node, site.parent_clip);
    }

    // Drawings that read their node's flags are evaluated again, but only when those flags changed
    // since the drawing was last evaluated (which can differ from the node's retained flags).
    std::vector<DrawStamp> draw_stamps = kept.draw_stamps;
    std::optional<BindingSnapshot> snapshot;
    std::uint64_t redrawn = 0;
    for (std::size_t site = 0; site < geometry.draw_sites.size(); ++site) {
        RenderNode& node = frame.nodes[geometry.draw_sites[site].index];
        const DrawStamp stamp{node.interaction.focused, node.interaction.pressed, node.interaction.busy};
        if (stamp == draw_stamps[site]) continue;
        // Stored diagnostics may include this drawing's: only a full pass can reproduce their order and cap.
        if (!geometry.diagnostics.empty()) return std::nullopt;
        const auto authored = screen.definitions->find(node.id);
        if (authored == screen.definitions->end()) return std::nullopt;
        if (!snapshot) snapshot = environment.snapshot();
        InteractionState flags = node.interaction;
        flags.unknown = geometry.draw_sites[site].base_unknown;
        auto drawn = evaluate_node_draw(*authored->second, node.bounds, *node.style.foreground, flags, *screen.resolved_theme, *snapshot, screen,
                                        environment.config.limits);
        if (!drawn.diagnostics.empty()) return std::nullopt;
        node.draw = std::move(drawn.primitives);
        node.interaction.unknown = geometry.draw_sites[site].base_unknown || drawn.unknown;
        draw_stamps[site] = stamp;
        touched.push_back(geometry.draw_sites[site].index);
        ++redrawn;
    }
    std::sort(touched.begin(), touched.end());
    touched.erase(std::unique(touched.begin(), touched.end()), touched.end());

    // Hint geometry and glyphs depend on retained layout, focus and owner style.
    // Append these after computing scroll indicators to keep the content prefix intact.
    const bool keep_hints = frame.focus_id == previous.focus_id && touched.empty();
    const auto controls = keep_hints ? ControlScheme::none : environment.config.controls;
    auto decorations = build_decorations(frame.nodes, geometry.hidden, *screen.definitions, controls, environment.now_ms,
                                         screen.input.focus_id, &geometry.focus_order);
    if (keep_hints) {
        for (auto i = geometry.content_count; i < previous.nodes.size(); ++i) {
            if (previous.nodes[i].id.rfind("~hint.", 0) == 0) frame.nodes.push_back(previous.nodes[i]);
        }
    }
    for (auto& decoration : decorations) {
        frame.nodes.push_back(std::move(decoration));
    }
    frame.dirty_regions = restamp_dirty_regions(previous, frame, geometry.content_count, touched, environment.config.limits);

    scene.definitions = kept.definitions;
    scene.diagnostics = geometry.diagnostics;
    scene.artifacts = std::make_shared<SceneArtifacts>();
    scene.artifacts->inputs = kept.inputs;
    scene.artifacts->geometry = kept.geometry;
    scene.artifacts->draw_stamps = std::move(draw_stamps);
    scene.artifacts->definitions = kept.definitions;

    ++scene_statistics.restamps;
    scene_statistics.draw_reevaluations += redrawn;
    return scene;
}

}  // namespace

// ---- SceneInputs ------------------------------------------------------------------------------

SceneInputs SceneInputs::capture(const ScreenSession& screen, const SceneEnvironment& environment) {
    SceneInputs inputs;
    inputs.definition = screen.definition;
    inputs.screen_id = screen.id;
    inputs.plugin_session_id = screen.plugin_session_id;
    inputs.scene_revision = screen.scene_revision;
    inputs.interface_id = screen.interface_id;
    inputs.viewport = environment.config.viewport;
    inputs.controls = environment.config.controls;
    inputs.theme = screen.resolved_theme;
    inputs.generation = environment.generation;
    inputs.state_revision = screen.state_revision;
    inputs.session_epoch = environment.session_epoch;
    inputs.session_revision = environment.session_revision;
    inputs.machine_revision = environment.machine_revision;
    inputs.host_revision = environment.host_revision;
    inputs.time_dependent = definition_names_time(*screen.definition);
    for (const auto& entry : screen.scroll) {
        if (!is_zero(entry.second)) inputs.scroll.emplace(entry.first, entry.second);
    }
    inputs.drafts = screen.drafts;
    inputs.text_edits = screen.text_edits;
    return inputs;
}

const char* SceneInputs::difference(const ScreenSession& screen, const SceneEnvironment& environment) const {
    if (time_dependent) return "time-bound content";
    if (definition != screen.definition) return "screen definition";
    if (screen_id != screen.id) return "screen instance";
    if (plugin_session_id != screen.plugin_session_id || scene_revision != screen.scene_revision) return "plugin scene";
    if (interface_id != screen.interface_id) return "package revision";
    if (!same_viewport(viewport, environment.config.viewport)) return "viewport";
    if (controls != environment.config.controls) return "control scheme";
    if (!same_theme(theme, screen.resolved_theme)) return "theme";
    if (generation != environment.generation) return "text measurements";
    if (state_revision != screen.state_revision) return "screen state";
    if (session_epoch != environment.session_epoch || session_revision != environment.session_revision) return "session state";
    if (machine_revision != environment.machine_revision) return "machine snapshot";
    if (host_revision != environment.host_revision) return "host data";
    if (!same_scroll(scroll, screen.scroll)) return "scroll offsets";
    if (drafts != screen.drafts) return "drafts";
    if (!same_text_edits(text_edits, screen.text_edits)) return "text edits";
    return nullptr;
}

// ---- Production and commit --------------------------------------------------------------------

DrawEvalResult evaluate_node_draw(const NodeDefinition& node, const Rect& bounds, const std::string& foreground, const InteractionState& flags,
                                  const ThemeTokens& theme, const BindingSnapshot& snapshot, ScreenSession& screen, const Limits& limits) {
    JsonValue component_state(Object{{"focused", flags.focused}, {"pressed", flags.pressed}, {"enabled", flags.enabled}, {"busy", flags.busy}, {"unknown", flags.unknown}});
    DrawEnv env;
    env.limits = &limits;
    env.theme = &theme;
    env.snapshot = &snapshot;
    env.width = bounds.width;
    env.height = bounds.height;
    env.view_box = node.widget->view_box;
    env.fit = node.widget->fit ? parse_fit(*node.widget->fit) : FitMode::meet;
    env.foreground = foreground;
    env.component = node.component.get();
    env.component_state = &component_state;
    env.node_id = node.id;
    env.parse = [&screen, &limits](const std::string& text) { return screen.cache.parse_draw(text, limits); };
    return evaluate_draw(*node.widget->draw, env);
}

bool PrelaidScenes::prepare(ScreenSession& fresh, const SceneEnvironment& environment) {
    // A package theme is resolved per instance and a clock reader is never reusable: neither can be laid out ahead.
    if (!scene_cache_enabled || fresh.definition->theme || definition_names_time(*fresh.definition)) return false;
    const auto same_screen = [&](const Entry& entry) {
        return entry.artifacts->inputs->definition == fresh.definition && entry.artifacts->inputs->interface_id == fresh.interface_id;
    };
    // Asking again for a scene that is still current costs a comparison, not a layout pass.
    const auto current = std::find_if(entries_.begin(), entries_.end(), same_screen);
    if (current != entries_.end() && current->artifacts->inputs->difference(fresh, environment) == nullptr) return true;
    auto built = build_full(fresh, environment);
    if (!built.ok) return false;
    built.value.artifacts->frame = std::make_shared<const RenderFrame>(std::move(built.value.frame));
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(), same_screen), entries_.end());
    if (entries_.size() >= capacity) entries_.erase(entries_.begin());
    entries_.push_back(Entry{std::move(built.value.artifacts), std::move(fresh.scroll)});
    ++scene_statistics.prelaid_scenes;
    return true;
}

std::optional<ProducedScene> PrelaidScenes::adopt(ScreenSession& screen, const SceneEnvironment& environment) {
    const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return entry.artifacts->inputs->definition == screen.definition && entry.artifacts->inputs->interface_id == screen.interface_id;
    });
    if (found == entries_.end()) return std::nullopt;
    // Consumed whatever the outcome: an entry that mismatches now would mismatch again.
    Entry entry = std::move(*found);
    entries_.erase(found);
    if (!screen.scroll.empty()) return std::nullopt;
    // The prelaid instance had no identity yet; everything else must be what it was laid out for.
    SceneInputs inputs = *entry.artifacts->inputs;
    inputs.screen_id = screen.id;
    if (inputs.difference(screen, environment) != nullptr) return std::nullopt;
    // The re-stamp reads the authored nodes of the scene it starts from through the screen.
    auto previous_definitions = std::exchange(screen.definitions, entry.artifacts->definitions);
    auto adopted = restamp_scene(screen, environment, *entry.artifacts);
    if (!adopted) {
        screen.definitions = std::move(previous_definitions);
        return std::nullopt;
    }
    // Nothing of this screen was ever shown, so the whole surface is damaged, as for any first frame.
    adopted->frame.dirty_regions = dirty_regions(nullptr, adopted->frame, environment.config.limits);
    adopted->artifacts->inputs = std::make_shared<const SceneInputs>(std::move(inputs));
    screen.scroll = std::move(entry.scroll);
    ++scene_statistics.prelaid_adoptions;
    return adopted;
}

Result<ProducedScene> produce_scene(ScreenSession& screen, const SceneEnvironment& environment, Invalidation level) {
    if (scene_cache_enabled) {
        if (!screen.frame && environment.prelaid) {
            if (auto adopted = environment.prelaid->adopt(screen, environment)) return Result<ProducedScene>::success(std::move(*adopted));
        }
        // A focus move may need the list scrolled (section 7): offsets are scene inputs, so a change falls through to the layout pass.
        if (screen.follow_scroll) return build_full(screen, environment);
        if (screen.reveal_id) {
            if (const SceneArtifacts* shown = retained_scene(screen)) {
                const auto definition = shown->definitions->find(*screen.reveal_id);
                if (definition != shown->definitions->end() && definition->second->kind == PrimitiveKind::list)
                    return build_full(screen, environment);
                reveal_focus(screen, environment, *shown->frame, *shown->definitions, shown->geometry->scroll_metrics);
            }
        }
        if (const SceneArtifacts* kept = retained_scene(screen)) {
            const bool animated = std::any_of(screen.definitions->begin(), screen.definitions->end(), [](const auto& entry) {
                return entry.second->widget->animate_fps.value_or(0) > 0;
            });
            // Animation ticks use interaction invalidation, but a restamp does not reevaluate
            // clock-based draw expressions. Match the TypeScript runtime by rebuilding the scene.
            if (level == Invalidation::interaction && animated) return build_full(screen, environment);
            // Both levels compare by value: a scene-level change (back navigation, a state write that
            // changed nothing the layout reads) may still leave the retained scene valid.
            if (kept->inputs->difference(screen, environment) == nullptr) {
                if (auto restamped = restamp_scene(screen, environment, *kept)) return Result<ProducedScene>::success(std::move(*restamped));
                ++scene_statistics.fallbacks;
            } else if (level == Invalidation::interaction) {
                ++scene_statistics.interaction_misses;
            }
        }
    }
    return build_full(screen, environment);
}

void commit_scene(ScreenSession& screen, ProducedScene& scene) {
    RenderFrame& frame = scene.frame;
    frame.scene_revision = screen.scene_revision;
    screen.definitions = scene.definitions;
    // A focus target that is no longer reachable is dropped here, after damage was computed against
    // the previous frame, exactly like a freshly built frame.
    const auto& order = scene.artifacts->geometry->focus_order;
    if (screen.input.focus_id && std::find(order.begin(), order.end(), *screen.input.focus_id) == order.end()) {
        screen.input.focus_id.reset();
        frame.focus_id.reset();
        for (auto& node : frame.nodes) node.interaction.focused = false;
    }
    screen.has_more = std::any_of(frame.nodes.begin(), frame.nodes.end(), [](const auto& node) {
        return node.decoration && node.id.rfind("~more.", 0) == 0;
    });
    apply_focus_contrast(frame);
    screen.frame = std::make_shared<const RenderFrame>(std::move(frame));
    if (scene_cache_enabled) {
        scene.artifacts->frame = screen.frame;
        screen.scene = scene.artifacts;
    } else {
        screen.scene.reset();
    }
}

}  // namespace smoothie_control::detail
