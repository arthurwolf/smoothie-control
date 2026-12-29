#pragma once

#include "internal.hpp"

namespace smoothie_control::detail::output_drafts {

// The authored setpoint editors share session values with their preset pages.
// Track only edits from those controls. Unrelated packages can reuse the keys.
struct Target {
    const char* key;
    const char* output;
    const char* unit;
    const char* present;
};
inline constexpr Target targets[] = {
    {"operator_hotend_value", "hotend_output", "hotend_unit", "extruder"},
    {"operator_bed_value", "bed_output", "bed_unit", "heated_bed"},
    {"operator_fan_value", "fan_output", "fan_unit", "fan"},
    {"operator_spindle_value", "spindle_output", "spindle_unit", "spindle"},
    {"operator_spindle_normalized_value", "spindle_output", "spindle_unit", "spindle"},
};

inline bool editor(const ScreenSession& screen) {
    return screen.state.count("output_setpoint_delivery") && screen.state.count("output_zero_delivery")
        && screen.parameters.count("output");
}

inline void remember(unsigned& owners, const ScreenSession& screen, const std::string& key) {
    if (!editor(screen)) return;
    unsigned bit = 1;
    for (const auto& target : targets) {
        if (key == target.key) owners |= bit;
        bit <<= 1;
    }
}

// Presets can send directly, without opening the numeric editor first.
inline bool pressing_output(const ScreenSession& screen) {
    if (!screen.input.capture) return false;
    const auto node = screen.definitions->find(screen.input.capture->node_id);
    if (node == screen.definitions->end()) return false;
    const auto& events = node->second->events;
    const auto activate = events.find("activate");
    if (activate == events.end()) return false;
    for (const auto& action : activate->second) {
        if (action.kind == Action::Kind::machine_request && action.intent.kind == MachineIntent::Kind::set_output)
            return true;
    }
    return false;
}

inline bool changed(const Target& target, const Object* before, const Object* after) {
    if (!before || !after) return before != after;
    for (const auto* key : {"source", "status", target.output, target.unit, target.present}) {
        const auto* old = field(*before, key);
        const auto* next = field(*after, key);
        if (!old || !next || !(*old == *next)) return true;
    }
    return false;
}

inline void clear_editor(ScreenSession& screen, const std::string& key) {
    for (const auto& id : {key, "range_" + key}) {
        screen.drafts.erase(id);
        screen.text_edits.erase(id);
        screen.state.erase("draft_" + id);
        screen.state.erase(id);
    }
    ++screen.state_revision;
    screen.cache.invalidate({"screen"});
}

} // namespace smoothie_control::detail::output_drafts
