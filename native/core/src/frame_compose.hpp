#pragma once
// Frames (docs/plan/2026-11-20-screen-frames-and-embedded-screens.md, section 3).
//
// A frame is a screen-shaped document with exactly one outlet container in every root a viewport can select.
// Composition puts the selected screen root inside the selected frame root's outlet BEFORE layout, so measuring,
// placing (including the exact-chord round layout, which works from the absolute viewport), focus and painting see
// one ordinary node tree. Header-only on purpose: no source list (CMake, firmware, Wasm) needs to change.
#include <smoothie_control/core.hpp>
#include <set>
#include <string>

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
    for (const auto &variant : frame.variants)
        if (count_outlets(variant.root) != 1)
            return Result<void>::failure(sc_error("frame_invalid", "A frame needs exactly one outlet in every variant root"));
    return Result<void>::success();
}

/** A screen that is displayed (not a frame) must not contain an outlet. */
inline Result<void> validate_screen_document_has_no_outlet(const ScreenDefinition &screen) {
    if (screen_has_outlet(screen))
        return Result<void>::failure(sc_error("frame_invalid", "An outlet is only allowed in a frame document"));
    return Result<void>::success();
}

namespace frame_detail {

inline NodeDefinition *find_outlet(NodeDefinition &node) {
    if (node.widget->outlet)
        return &node;
    for (auto &child : node.children)
        if (auto *found = find_outlet(child))
            return found;
    return nullptr;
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
 * Copies `frame_root` and places `screen_root` as the only child of its outlet. The outlet keeps its own layout and
 * style; the screen root keeps its own. Node ids must be unique across both trees (`frame_conflict`).
 */
inline Result<NodeDefinition> compose_frame_root(const NodeDefinition &frame_root, const NodeDefinition &screen_root) {
    std::set<std::string> ids;
    std::string duplicate;
    if (!frame_detail::collect_ids(frame_root, ids, duplicate) || !frame_detail::collect_ids(screen_root, ids, duplicate))
        return Result<NodeDefinition>::failure(sc_error("frame_conflict", "Node id used by both the frame and the screen: " + duplicate));
    NodeDefinition composed = frame_root;
    NodeDefinition *outlet = frame_detail::find_outlet(composed);
    if (!outlet)
        return Result<NodeDefinition>::failure(sc_error("frame_invalid", "The selected frame root has no outlet"));
    outlet->children.clear();
    outlet->children.push_back(screen_root);
    return Result<NodeDefinition>::success(std::move(composed));
}

} // namespace smoothie_control::detail
