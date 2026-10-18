#pragma once
// Static navigation structure of one decoded screen.
//
// One walker visits every node and every action a screen can ever run, so the
// package validator (cross-file references) and the idle-time prefetcher (which
// screens can the user reach next) agree on what "reachable" means. Keeping a
// single traversal is deliberate: two hand-written copies drifted apart before
// and silently skipped `on_change` actions and actions nested in timers.
#include <smoothie_control/core.hpp>
#include <functional>
#include <vector>

namespace smoothie_control::detail {

/**
 * Callbacks for walk_screen. Either callback may be empty.
 *
 * Order of calls is stable and part of the contract: package validation reports
 * the first failing reference, so reordering changes which error a broken
 * package reports.
 */
struct ScreenVisitor {
    /** Called once per node: the screen root, each variant root, then every descendant (pre-order). */
    std::function<void(const NodeDefinition &)> on_node;
    /** Called once per action, parents before the actions nested in their `then` list. */
    std::function<void(const Action &)> on_action;
};

/**
 * Visits every node and action of `screen`.
 *
 * Covered action sources: node events, node `on_change` triggers, screen
 * `on_enter` / `on_leave` lists, screen `on_change` triggers, and the `then`
 * lists nested inside any of those actions (for example `start_timer`).
 * Actions guarded by a `condition` are visited like any other: the walk is a
 * static superset of what can run, never an evaluation.
 */
void walk_screen(const ScreenDefinition &screen, const ScreenVisitor &visitor);

/**
 * Normalised paths of every screen a `navigate` action of `screen` names.
 *
 * Properties: first-seen order, no duplicates, targets that do not normalise
 * are dropped (navigating to them fails at run time anyway), `back` is not a
 * target. The result is a superset of what the user can actually reach:
 * conditions and push-versus-replace mode are not evaluated.
 */
std::vector<ContentPath> reachable_targets(const ScreenDefinition &screen);

} // namespace smoothie_control::detail
