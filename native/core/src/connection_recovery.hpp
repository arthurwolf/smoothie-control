#pragma once

#include "scene_cache.hpp"

namespace smoothie_control::detail {

inline constexpr char connection_recovery_id[] = "system_connection_recovery";
inline constexpr char reconnect_control_id[] = "retry_controller_connection";

inline bool requires_controller_connection(const ScreenDefinition& definition) {
    const auto found = definition.extensions.find("smoothie:requires-controller");
    if (found == definition.extensions.end()) return false;
    const auto* required = std::get_if<bool>(&found->second.data);
    return required && *required;
}

inline std::shared_ptr<const ScreenDefinition> connection_recovery_screen(bool host_setup) {
    auto definition = std::make_shared<ScreenDefinition>();
    definition->id = connection_recovery_id;
    auto& root = definition->root;
    root.id = "connection_recovery";
    root.layout.width = Length::percent(100);
    root.layout.height = Length::percent(100);
    root.layout.padding = {6, 6, 6, 6};
    root.layout.gap = 4;
    root.layout.justify = LayoutDefinition::Justify::center;
    const auto add_text = [&](const char* id, const char* text, const char* role) {
        NodeDefinition node;
        node.id = id;
        node.kind = PrimitiveKind::text;
        node.text = text;
        node.style.text_role = role;
        node.style.foreground = "foreground";
        node.text_align = "center";
        node.text_wrap = "word";
        root.children.push_back(std::move(node));
    };
    add_text("connection_title", "Controller connection", "title");
    add_text("connection_status", "Controller disconnected", "body");
    root.children.back().bindings["text"] =
        "machine.connection_state == \"connecting\" ? \"Connecting…\" : "
        "machine.connection_state == \"closing\" ? \"Disconnecting…\" : "
        "machine.connection_state == \"error\" ? \"Connection failed\" : \"Controller disconnected\"";
    if (host_setup) return definition;

    NodeDefinition retry;
    retry.id = reconnect_control_id;
    retry.kind = PrimitiveKind::button;
    retry.text = "Retry connection";
    retry.a11y.label = retry.text;
    retry.layout.min_height = 30;
    retry.style.background = "accent";
    retry.style.foreground = "on_accent";
    retry.style.text_role = "button";
    retry.enabled_when = "(machine.connection_state ?? \"disconnected\") != \"connecting\" && (machine.connection_state ?? \"disconnected\") != \"closing\"";
    root.children.push_back(std::move(retry));
    definition->initial_focus = reconnect_control_id;
    add_text("connection_guidance", "Check the cable or controller profile in device setup.", "caption");
    add_text("connection_error", "", "caption");
    root.children.back().visible_when = "(screen.failure ?? \"\") != \"\"";
    root.children.back().bindings["text"] = "screen.failure ?? \"\"";
    return definition;
}

} // namespace smoothie_control::detail
