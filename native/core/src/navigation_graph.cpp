#include "navigation_graph.hpp"
#include <set>

namespace smoothie_control::detail {
namespace {

/** Walks one screen; a small class so each step has a name and the visitor is not threaded through every call. */
class ScreenWalker {
  public:
    explicit ScreenWalker(const ScreenVisitor &visitor) : visitor_(visitor) {}

    void walk(const ScreenDefinition &screen) {
        visit_node(screen.root);
        for (const auto &variant : screen.variants)
            visit_node(variant.root);
        visit_actions(screen.on_enter);
        visit_actions(screen.on_leave);
        visit_triggers(screen.on_change);
    }

  private:
    const ScreenVisitor &visitor_;

    void visit_node(const NodeDefinition &node) {
        if (visitor_.on_node)
            visitor_.on_node(node);
        for (const auto &event : node.events)
            visit_actions(event.second);
        visit_triggers(node.on_change);
        for (const auto &child : node.children)
            visit_node(child);
    }

    void visit_triggers(const std::vector<ChangeTrigger> &triggers) {
        for (const auto &trigger : triggers)
            visit_actions(trigger.then);
    }

    void visit_actions(const std::vector<Action> &actions) {
        for (const auto &action : actions) {
            if (visitor_.on_action)
                visitor_.on_action(action);
            visit_actions(action.then);
        }
    }
};

} // namespace

void walk_screen(const ScreenDefinition &screen, const ScreenVisitor &visitor) {
    ScreenWalker(visitor).walk(screen);
}

std::vector<ContentPath> reachable_targets(const ScreenDefinition &screen) {
    std::vector<ContentPath> targets;
    std::set<ContentPath> seen;
    ScreenVisitor visitor;
    visitor.on_action = [&](const Action &action) {
        if (action.kind != Action::Kind::navigate)
            return;
        auto normalised = normalize_content_path(action.target);
        if (normalised.ok && seen.insert(normalised.value).second)
            targets.push_back(std::move(normalised.value));
    };
    walk_screen(screen, visitor);
    return targets;
}

} // namespace smoothie_control::detail
