#pragma once

#include "internal.hpp"

namespace smoothie_control::detail {
namespace short_display {
constexpr std::string_view extension = "smoothie-control:short-display-rail";
constexpr double width = 480;
constexpr double height = 220;

enum class StopAction { none, review, send };

inline const Action* activation(const NodeDefinition& button) {
    const auto found = button.events.find("activate");
    return button.kind == PrimitiveKind::button && found != button.events.end() &&
           found->second.size() == 1 ? &found->second.front() : nullptr;
}

inline bool back_button(const NodeDefinition& button) {
    const auto* action = activation(button);
    if (action) return action->kind == Action::Kind::back;
    // A parameterized return replaces the menu or pops the caller's history.
    // Keep the authored actions together when the footer moves to the rail.
    const auto found = button.events.find("activate");
    if (button.kind != PrimitiveKind::button || found == button.events.end() ||
        found->second.size() < 2) return false;
    const auto& choices = found->second;
    return choices.back().kind == Action::Kind::back && choices.back().condition &&
           std::all_of(choices.begin(), choices.end()-1, [](const Action& choice) {
               return choice.kind == Action::Kind::navigate &&
                      choice.mode == Action::NavigationMode::replace && choice.condition;
           });
}

inline bool home_button(const NodeDefinition& button, const std::string& home) {
    const auto* action = activation(button);
    return action && !home.empty() && action->kind == Action::Kind::navigate && action->target == home;
}

inline bool reorder_button(const NodeDefinition& button, GestureAction::ReorderOperation operation) {
    const auto* action = activation(button);
    return action && action->kind == Action::Kind::gesture &&
           action->gesture.kind == GestureAction::Kind::reorder && action->gesture.reorder_operation == operation;
}

inline bool demo_review(const Action& action) {
    if (action.kind != Action::Kind::navigate || action.mode != Action::NavigationMode::replace ||
        action.target != "stop-confirm.yaml" || action.condition) return false;
    const auto origin = action.arguments.find("job_screen");
    return origin != action.arguments.end() && (origin->second == "printing" || origin->second == "paused");
}

inline StopAction stop_action(const NodeDefinition& button, bool simulated = false) {
    const auto found = button.events.find("activate");
    if (found == button.events.end() || found->second.size() != 1) return StopAction::none;
    const auto& action = found->second.front();
    if (action.kind == Action::Kind::machine_request && action.intent.kind == MachineIntent::Kind::stop)
        return StopAction::send;
    if (action.kind == Action::Kind::navigate &&
        (action.target == "stop.yaml" || action.target == "shared/machine-v1/common/stop.yaml" ||
         (simulated && demo_review(action))))
        return StopAction::review;
    return StopAction::none;
}

inline bool matches(const Viewport& viewport) {
    return viewport.shape == Viewport::Shape::rect && viewport.width == width && viewport.height == height;
}

inline const NodeDefinition* stale_warning(const NodeDefinition& root) {
    if (root.visible_when && root.id == "position_stale") return &root;
    for (const auto& child : root.children) {
        if (auto warning = stale_warning(child)) return warning;
    }
    return nullptr;
}

inline NodeDefinition named_node(std::string id, PrimitiveKind kind = PrimitiveKind::container) {
    NodeDefinition node;
    node.id = std::move(id);
    node.kind = kind;
    return node;
}

inline void flexible_column(NodeDefinition& node) {
    node.layout.basis = Length::fixed(0);
    node.layout.grow = 1;
    node.layout.gap = 4;
}

inline NodeDefinition control(std::string label, const char* icon, std::optional<NodeDefinition> original,
                              const Object& options, std::optional<Action> default_action = {}, bool stop_control = false) {
    auto node = original ? std::move(*original) : named_node("short-rail-" + label, PrimitiveKind::button);
    if (!original) {
        node.text = label;
        node.a11y.label = label;
        if (default_action) node.events["activate"] = {std::move(*default_action)};
        else node.enabled_when = "false";
    }
    node.layout = {};
    node.layout.width = Length::fixed(44);
    node.layout.height = Length::fixed(68);
    node.layout.shrink = 0;
    node.layout.shrink_explicit = true;
    node.text_rotation = -90;
    node.icon_stack = false;
    node.text_wrap = "none";
    node.max_lines = 1;
    if (auto icons = field(options, "icons")) {
        const auto prefix = string(icons);
        if (!prefix.empty() && icon) node.asset = prefix + icon + ".png";
    }
    node.style.text_role = "caption";
    node.style.radius = 7;
    node.style.border_width = 1;
    node.style.border_color = stop_control ? "error" : "outline";
    node.style.background = stop_control ? "danger_surface" : "raised";
    node.style.foreground = stop_control ? "error" : "foreground";
    return node;
}

inline NodeDefinition transform(NodeDefinition content, const ScreenDefinition& screen, const Object& options) {
    const auto home_target = string(field(options, "home"));
    auto header = named_node("short-rail-header");
    auto& children = content.children;
    // The generated screen family starts with a title row of text and icons.
    if (!children.empty()) {
        auto& first = children.front();
        if (first.kind == PrimitiveKind::text && first.text && first.events.empty()) {
            header.children.push_back(std::move(first));
            children.erase(children.begin());
        } else if (first.kind == PrimitiveKind::container && first.events.empty() &&
                   !first.children.empty() &&
                   std::all_of(first.children.begin(), first.children.end(), [](const auto& item) {
                       return item.kind == PrimitiveKind::text || item.kind == PrimitiveKind::icon;
                   }) &&
                   std::any_of(first.children.begin(), first.children.end(), [](const auto& item) {
                       return item.kind == PrimitiveKind::text;
                   })) {
            header = std::move(first);
            children.erase(children.begin());
        }
    }
    if (header.children.empty()) {
        auto title = named_node("short-rail-title", PrimitiveKind::text);
        title.text = screen.title.value_or("Smoothie Control");
        header.children.push_back(std::move(title));
    }
    header.layout = {};
    header.layout.direction = LayoutDefinition::Direction::row;
    header.layout.align = LayoutDefinition::Align::center;
    header.layout.height = Length::fixed(28);
    header.layout.shrink = 0;
    header.layout.shrink_explicit = true;
    header.layout.gap = 6;
    // Keep the leading icon and the trailing machine state off the panel edges.
    header.layout.padding = {0, 8, 0, 8};
    auto title = std::find_if(header.children.rbegin(), header.children.rend(),
                              [](const auto& item) { return item.kind == PrimitiveKind::text; });
    // A 172 pixel rail holds about eighteen letters: prefer the authored short name over an ellipsis.
    if (title->short_text && !title->bindings.count("text")) title->text = title->short_text;
    title->layout = {};
    title->layout.basis = Length::fixed(0);
    title->layout.grow = 1;
    title->style.text_role = "tiny_title";
    title->style.background = "transparent";
    title->text_wrap = "none";
    title->overflow = "ellipsis";
    title->max_lines = 1;
    if (const auto status = field(options, "machine_status"); status && std::get_if<bool>(&status->data) &&
        std::get<bool>(status->data)) {
        auto badge = named_node("short-rail-status", PrimitiveKind::text);
        badge.text = "Unknown";
        badge.style.text_role = "caption";
        badge.style.foreground = "accent";
        badge.style.background = "transparent";
        badge.layout.shrink = 0;
        badge.layout.shrink_explicit = true;
        std::string state = "machine.machine_state ?? \"Unknown\"";
        if (auto warning = stale_warning(content)) {
            state = "machine.machine_state == \"Alarm\" ? \"Alarm\" : ((" + *warning->visible_when +
                    ") ?? false) ? \"Stale\" : (" + state + ")";
        }
        badge.bindings.emplace("text", std::move(state));
        header.children.push_back(std::move(badge));
    }

    const auto flag = field(screen.extensions, "smoothie-control:simulated-print");
    const bool simulated = flag && std::get_if<bool>(&flag->data) && std::get<bool>(flag->data);
    std::optional<NodeDefinition> back, home, stop;
    auto extract = [&](NodeDefinition& button) {
        if (button.kind != PrimitiveKind::button) return false;
        if (back_button(button) && !back) { back = std::move(button); return true; }
        if (!stop && stop_action(button, simulated) != StopAction::none) { stop = std::move(button); return true; }
        if (home || !home_button(button, home_target)) return false;
        home = std::move(button);
        return true;
    };
    if (!children.empty()) {
        auto& footer = children.back();
        if (extract(footer)) children.pop_back();
        else if (footer.kind == PrimitiveKind::container && !footer.children.empty() &&
                 std::all_of(footer.children.begin(), footer.children.end(), [](const auto& item) {
                     return item.kind == PrimitiveKind::button;
                 })) {
            auto& actions = footer.children;
            const bool paired_home = simulated && actions.size() == 3 &&
                home_button(actions[0], home_target) && home_button(actions[1], home_target) &&
                stop_action(actions[2], simulated) != StopAction::none;
            if (paired_home) {
                // Demo navigation can make both Back and Home replace the current
                // screen with the dashboard. Preserve their order and actions.
                back = std::move(actions[0]);
                home = std::move(actions[1]);
                stop = std::move(actions[2]);
                actions.clear();
            } else {
                actions.erase(std::remove_if(actions.begin(), actions.end(), extract), actions.end());
            }
            if (actions.empty()) children.pop_back();
        }
    }

    auto rail = named_node("short-rail-controls");
    rail.layout.width = Length::fixed(48);
    rail.layout.shrink = 0;
    rail.layout.shrink_explicit = true;
    rail.layout.align = LayoutDefinition::Align::center;
    rail.layout.justify = LayoutDefinition::Justify::center;
    rail.layout.gap = 4;
    Action back_action;
    std::optional<Action> home_action;
    if (!home_target.empty()) {
        home_action.emplace();
        home_action->kind = Action::Kind::navigate;
        home_action->target = home_target;
        home_action->mode = Action::NavigationMode::replace;
    }
    // The root screen of an interface has nowhere to go back to: its own footer
    // actions (at most two) take the rail places of Back and Home.
    bool root_screen = false;
    if (const auto flag = field(options, "root"); flag && std::get_if<bool>(&flag->data)) root_screen = std::get<bool>(flag->data);
    if (root_screen && !back) {
        if (!children.empty()) {
            auto& footer = children.back();
            if (footer.kind == PrimitiveKind::container && !footer.children.empty() && footer.children.size() <= 2 &&
                std::all_of(footer.children.begin(), footer.children.end(), [](const auto& item) {
                    return item.kind == PrimitiveKind::button && item.text;
                })) {
                for (auto& action : footer.children) {
                    const auto label = *action.text;
                    rail.children.push_back(control(label, nullptr, std::move(action), options));
                }
                children.pop_back();
            }
        }
    } else {
        rail.children.push_back(control("Back", "arrow-left", std::move(back), options, back_action));
        rail.children.push_back(control("Home", "home", std::move(home), options, std::move(home_action)));
    }
    rail.children.push_back(control("Stop", "player-stop", std::move(stop), options, {}, true));

    if (content.kind != PrimitiveKind::container || content.widget->outlet) {
        auto scroll = named_node("short-rail-scroll");
        scroll.children.push_back(std::move(content));
        content = std::move(scroll);
    }
    // Preserve screen-level event identity while clearing only the old outer
    // chrome sizing. Nested authored content keeps its original layout.
    content.layout = {};
    flexible_column(content);
    content.layout.overflow = LayoutDefinition::Overflow::scroll;
    auto body = named_node("short-rail-content");
    flexible_column(body);
    body.children.push_back(std::move(header));
    body.children.push_back(std::move(content));

    auto root = named_node("short-rail-frame");
    root.layout.direction = LayoutDefinition::Direction::row;
    root.layout.width = Length::percent(100);
    root.layout.height = Length::percent(100);
    root.layout.padding = {4, 4, 4, 4};
    root.layout.gap = 4;
    root.style.background = "background";
    root.children.push_back(std::move(body));
    root.children.push_back(std::move(rail));
    return root;
}

/** Materialize only eligible 480 × 220 trees. The YAML stays small, even for
 * screens with large motion editors. A viewport-pruned load at any other
 * size never allocates the extra trees. */
inline Result<void> materialize(ScreenDefinition& screen, const Viewport* prune) {
    const auto it = screen.extensions.find(std::string(extension));
    if (it == screen.extensions.end()) return Result<void>::success();
    if (prune && !matches(*prune)) return Result<void>::success();
    const auto options = object(it->second);
    if (!options) return Result<void>::failure(sc_error("invalid_content", "Short display rail needs a mapping"));
    for (const auto& [key, value] : *options) {
        if ((key == "home" || key == "icons") && std::holds_alternative<std::string>(value.data)) continue;
        if ((key == "machine_status" || key == "root") && std::holds_alternative<bool>(value.data)) continue;
        return Result<void>::failure(sc_error("invalid_content", "Invalid short display rail option: " + key));
    }
    if (const auto home = field(*options, "home"); home && !string(home).empty() && !normalize_content_path(string(home)).ok)
        return Result<void>::failure(sc_error("invalid_content", "Invalid short display Home path"));
    if (const auto icons = field(*options, "icons"); icons && !string(icons).empty() &&
        (string(icons).back() != '/' || !normalize_content_path(string(icons) + "home.png").ok))
        return Result<void>::failure(sc_error("invalid_content", "Invalid short display icon directory"));

    std::vector<const ScreenVariant*> candidates;
    for (const auto& variant : screen.variants) {
        if (variant.root.id == "short-rail-frame") return Result<void>::success();
        if (variant.root.id.empty()) continue;
        Viewport target;
        target.width = width;
        target.height = height;
        target.shape = Viewport::Shape::rect;
        target.density = variant.density.value_or(1);
        if (variant_fits(variant, target)) candidates.push_back(&variant);
    }
    std::stable_sort(candidates.begin(), candidates.end(),
                     [](auto lhs, auto rhs) { return lhs->priority > rhs->priority; });
    candidates.push_back(nullptr);
    int priority = 0;
    for (const auto& variant : screen.variants) priority = std::max(priority, variant.priority);
    if (candidates.size() > std::size_t(std::numeric_limits<int>::max() - priority))
        return Result<void>::failure(sc_error("invalid_content", "Short display rail priority overflow"));
    priority += int(candidates.size());
    std::set<std::pair<std::optional<std::string>, std::optional<double>>> seen;
    std::vector<ScreenVariant> adapted;
    for (const auto* candidate : candidates) {
        ScreenVariant variant;
        if (candidate) {
            variant.when = candidate->when;
            variant.density = candidate->density;
        }
        if (!seen.emplace(variant.when, variant.density).second) continue;
        variant.priority = priority--;
        variant.shape = Viewport::Shape::rect;
        variant.min_width = variant.max_width = width;
        variant.min_height = variant.max_height = height;
        variant.root = transform(candidate ? candidate->root : screen.root, screen, *options);
        const bool fallback = !variant.when && !variant.density;
        adapted.push_back(std::move(variant));
        if (fallback) break;
    }
    screen.variants.insert(screen.variants.end(), std::make_move_iterator(adapted.begin()),
                           std::make_move_iterator(adapted.end()));
    return Result<void>::success();
}
} // namespace short_display
} // namespace smoothie_control::detail
