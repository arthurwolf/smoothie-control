#pragma once
// Frames (docs/plan/2026-11-20-screen-frames-and-embedded-screens.md, section 3).
//
// A frame is a screen-shaped document with exactly one outlet container in every root a viewport can select.
// Composition puts the selected screen root inside the selected frame root's outlet BEFORE layout, so measuring,
// placing (including the exact-chord round layout, which works from the absolute viewport), focus and painting see
// one ordinary node tree. Header-only on purpose: no source list (CMake, firmware, Wasm) needs to change.
#include <smoothie_control/core.hpp>
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace smoothie_control::detail {

/** Number of outlet containers in a tree. */
inline std::size_t count_outlets(const NodeDefinition &node) {
    std::size_t count = node.widget->outlet ? 1 : 0;
    for (const auto &child : node.children)
        count += count_outlets(child);
    return count;
}

/** True when any root a viewport can select contains an outlet (a normal screen must not). */
inline bool screen_has_outlet(const ScreenDefinition &screen) {
    if (count_outlets(screen.root) != 0)
        return true;
    for (const auto &variant : screen.variants)
        if (count_outlets(variant.root) != 0)
            return true;
    return false;
}

/** A frame has exactly one outlet in its root and in every variant root, and does not name another frame. */
inline Result<void> validate_frame_document(const ScreenDefinition &frame) {
    if (frame.frame)
        return Result<void>::failure(sc_error("frame_invalid", "A frame cannot name another frame"));
    if (count_outlets(frame.root) != 1)
        return Result<void>::failure(sc_error("frame_invalid", "A frame needs exactly one outlet in its root"));
    for (const auto &variant : frame.variants) {
        if (count_outlets(variant.root) != 1)
            return Result<void>::failure(sc_error("frame_invalid", "A frame needs exactly one outlet in every variant root"));
        if (variant.when)
            return Result<void>::failure(sc_error("frame_invalid", "Frame variants select by viewport only (no `when`)"));
    }
    return Result<void>::success();
}

/** A screen that is displayed (not a frame) must not contain an outlet. */
inline Result<void> validate_screen_document_has_no_outlet(const ScreenDefinition &screen) {
    if (screen_has_outlet(screen))
        return Result<void>::failure(sc_error("frame_invalid", "An outlet is only allowed in a frame document"));
    return Result<void>::success();
}

namespace frame_detail {

/** Replaces the one outlet node below `node` (never `node` itself) with a copy of `replacement`. */
inline bool replace_outlet(NodeDefinition &node, const NodeDefinition &replacement) {
    for (auto &child : node.children) {
        if (child.widget->outlet) {
            child = replacement;
            return true;
        }
        if (replace_outlet(child, replacement)) return true;
    }
    return false;
}

inline bool collect_ids(const NodeDefinition &node, std::set<std::string> &ids, std::string &duplicate) {
    if (!ids.insert(node.id).second) {
        duplicate = node.id;
        return false;
    }
    for (const auto &child : node.children)
        if (!collect_ids(child, ids, duplicate))
            return false;
    return true;
}

} // namespace frame_detail

/**
 * Copies `frame_root` and puts `screen_root` where its outlet stands: the screen root REPLACES the outlet node, so the
 * composed tree equals one authored by hand (header, content, footer as siblings) and the round chord layout keeps
 * placing each of them as its own row. Node ids must be unique across both trees (`frame_conflict`).
 */
inline Result<NodeDefinition> compose_frame_root(const NodeDefinition &frame_root, const NodeDefinition &screen_root) {
    std::set<std::string> ids;
    std::string duplicate;
    if (!frame_detail::collect_ids(frame_root, ids, duplicate) || !frame_detail::collect_ids(screen_root, ids, duplicate))
        return Result<NodeDefinition>::failure(sc_error("frame_conflict", "Node id used by both the frame and the screen: " + duplicate));
    if (frame_root.widget->outlet)
        return Result<NodeDefinition>::success(NodeDefinition(screen_root));
    NodeDefinition composed = frame_root;
    if (!frame_detail::replace_outlet(composed, screen_root))
        return Result<NodeDefinition>::failure(sc_error("frame_invalid", "The selected frame root has no outlet"));
    return Result<NodeDefinition>::success(std::move(composed));
}

namespace frame_detail {

/** Merges two optional lower bounds (the larger wins) or upper bounds (the smaller wins). */
inline std::optional<double> tighter(const std::optional<double> &a, const std::optional<double> &b, bool larger) {
    if (!a) return b;
    if (!b) return a;
    return larger ? std::max(*a, *b) : std::min(*a, *b);
}

/** Dense rank of each distinct priority (ascending); the unconditioned base root ranks below every variant. */
inline std::map<int, int> priority_ranks(const std::vector<ScreenVariant> &variants) {
    std::map<int, int> ranks;
    for (const auto &variant : variants) ranks[variant.priority] = 0;
    int next = 1;
    for (auto &entry : ranks) entry.second = next++;
    return ranks;
}

/** One selectable root of a screen or frame: the base root (no conditions) or a variant. */
struct Candidate {
    const NodeDefinition *root;
    const ScreenVariant *variant; // null for the base root
    int rank;                     // 0 for the base root
};

inline std::vector<Candidate> candidates_of(const ScreenDefinition &document) {
    std::vector<Candidate> list;
    list.push_back({&document.root, nullptr, 0});
    const auto ranks = priority_ranks(document.variants);
    for (const auto &variant : document.variants) list.push_back({&variant.root, &variant, ranks.at(variant.priority)});
    return list;
}

inline Result<void> merge_state(JsonValue::Object &into, const JsonValue::Object &from, const char *what) {
    for (const auto &entry : from)
        if (!into.emplace(entry.first, entry.second).second)
            return Result<void>::failure(sc_error("frame_conflict", std::string(what) + " key used by both the frame and the screen: " + entry.first));
    return Result<void>::success();
}

} // namespace frame_detail

/**
 * Builds the screen the runtime actually shows: a copy of `screen` whose root and variant roots hold the frame.
 * Selecting a variant happens later, per viewport, exactly as for any screen, so the result must select the same
 * (screen root, frame root) pair the two documents would select separately. That is done with one composed variant
 * per compatible pair: its conditions are the intersection of both, and its priority orders pairs by the screen's
 * rank first, the frame's second (ties resolve to the earlier declaration, as in `select_screen_variant`).
 * State defaults, session defaults, enter, leave and change triggers merge; the frame's run first on enter.
 */
inline Result<ScreenDefinition> compose_screen_with_frame(const ScreenDefinition &screen, const ScreenDefinition &frame) {
    using namespace frame_detail;
    ScreenDefinition composed = screen;
    composed.frame.reset();
    composed.variants.clear();
    const auto screen_candidates = candidates_of(screen);
    const auto frame_candidates = candidates_of(frame);
    const int frame_levels = int(frame_candidates.size());
    for (const auto &screen_candidate : screen_candidates) {
        for (const auto &frame_candidate : frame_candidates) {
            auto root = compose_frame_root(*frame_candidate.root, *screen_candidate.root);
            if (!root.ok) return Result<ScreenDefinition>::failure(root.error);
            const ScreenVariant *a = screen_candidate.variant;
            const ScreenVariant *b = frame_candidate.variant;
            if (!a && !b) { composed.root = std::move(root.value); continue; }
            ScreenVariant variant;
            variant.root = std::move(root.value);
            variant.priority = screen_candidate.rank * frame_levels + frame_candidate.rank;
            if (a && b && a->shape && b->shape && *a->shape != *b->shape) continue;
            if (a && b && a->density && b->density && *a->density != *b->density) continue;
            for (const ScreenVariant *source : {a, b}) {
                if (!source) continue;
                variant.min_width = tighter(variant.min_width, source->min_width, true);
                variant.max_width = tighter(variant.max_width, source->max_width, false);
                variant.min_height = tighter(variant.min_height, source->min_height, true);
                variant.max_height = tighter(variant.max_height, source->max_height, false);
                if (source->density) variant.density = source->density;
                if (source->shape) variant.shape = source->shape;
                if (source->when) variant.when = source->when;
            }
            if (variant.min_width && variant.max_width && *variant.min_width > *variant.max_width) continue;
            if (variant.min_height && variant.max_height && *variant.min_height > *variant.max_height) continue;
            composed.variants.push_back(std::move(variant));
        }
    }
    JsonValue::Object state = frame.state_defaults;
    if (auto merged = merge_state(state, screen.state_defaults, "State"); !merged.ok) return Result<ScreenDefinition>::failure(merged.error);
    composed.state_defaults = std::move(state);
    JsonValue::Object session = frame.session_defaults;
    if (auto merged = merge_state(session, screen.session_defaults, "Session"); !merged.ok) return Result<ScreenDefinition>::failure(merged.error);
    composed.session_defaults = std::move(session);
    composed.on_enter = frame.on_enter;
    composed.on_enter.insert(composed.on_enter.end(), screen.on_enter.begin(), screen.on_enter.end());
    composed.on_leave = screen.on_leave;
    composed.on_leave.insert(composed.on_leave.end(), frame.on_leave.begin(), frame.on_leave.end());
    composed.on_change = frame.on_change;
    for (const auto &trigger : screen.on_change) {
        for (const auto &existing : composed.on_change)
            if (existing.id == trigger.id)
                return Result<ScreenDefinition>::failure(sc_error("frame_conflict", "Change trigger id used by both the frame and the screen: " + trigger.id));
        composed.on_change.push_back(trigger);
    }
    if (frame.animate_fps && (!composed.animate_fps || *frame.animate_fps > *composed.animate_fps)) composed.animate_fps = frame.animate_fps;
    if (!composed.initial_focus) composed.initial_focus = frame.initial_focus;
    return Result<ScreenDefinition>::success(std::move(composed));
}

} // namespace smoothie_control::detail
