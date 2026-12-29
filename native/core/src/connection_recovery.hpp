#pragma once

#include "scene_cache.hpp"

namespace smoothie_control::detail {

inline constexpr char connection_recovery_id[] = "system_connection_recovery";
inline constexpr char reconnect_control_id[] = "retry_controller_connection";
inline constexpr char recovery_setup_control_id[] = "open_controller_setup";

inline bool requires_controller_connection(const ScreenDefinition& definition) {
    const auto found = definition.extensions.find("smoothie:requires-controller");
    if (found == definition.extensions.end()) return false;
    const auto* required = std::get_if<bool>(&found->second.data);
    return required && *required;
}

// Display only. Never copy a lost job back into a live machine snapshot.
struct LostPlayback {
    bool motion_unknown = false;
    std::string file;
    bool reported_only = false;
};

inline LostPlayback lost_playback(const std::string& state, const JsonValue* previous_job,
                                  const JsonValue* previous_capabilities) {
    const auto* job = previous_job ? object(*previous_job) : nullptr;
    const auto playback = job ? string(field(*job,"state")) : std::string();
    const bool active = playback == "running" || playback == "paused" || playback == "suspended" ||
        playback == "starting" || playback == "pause_requested" || playback == "resume_requested" ||
        playback == "cancelling";
    const auto* capabilities = previous_capabilities ? object(*previous_capabilities) : nullptr;
    const bool disputed = capabilities && boolean(field(*capabilities,"job.playback_disputed"));
    const auto path = active ? string(field(*job,"path")) : std::string{};
    const auto reported = job && (active || disputed) ? string(field(*job,"reported_name")) : std::string{};
    return {active || disputed || state != "Idle", path.empty() ? reported : path, path.empty() && !reported.empty()};
}

inline std::shared_ptr<const ScreenDefinition> connection_recovery_screen(bool host_setup, bool local_setup, const LostPlayback& lost) {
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
    root.layout.overflow = LayoutDefinition::Overflow::scroll;
    if (lost.motion_unknown)
        add_text("connection_title", "Connection lost · motion unknown", "body");
    else add_text("connection_title", "Controller connection", "title");
    add_text("connection_status", "Controller disconnected", "body");
    root.children.back().bindings["text"] =
        "(machine.connection_state ?? \"disconnected\") == \"connecting\" ? \"Connecting…\" : "
        "(machine.connection_state ?? \"disconnected\") == \"closing\" ? \"Disconnecting…\" : "
        "(machine.connection_state ?? \"disconnected\") == \"error\" ? \"Connection failed\" : \"Controller disconnected\"";
    if (!lost.file.empty()) {
        add_text("connection_job", "", "caption");
        root.children.back().text = (lost.reported_only ? "Last reported · " : "Last job · ") + lost.file;
    }
    if (host_setup) return definition;

    NodeDefinition retry;
    retry.id = reconnect_control_id;
    retry.kind = PrimitiveKind::button;
    retry.text = "Connect";
    retry.bindings["text"] =
        "(machine.connection_epoch ?? 0) > 0 || (screen.failure ?? \"\") != \"\" || "
        "(machine.connection_state ?? \"\") == \"error\" ? \"Retry connection\" : \"Connect\"";
    retry.layout.min_height = 30;
    retry.style.background = "accent";
    retry.style.foreground = "on_accent";
    retry.style.text_role = "button";
    retry.enabled_when = "(machine.connection_state ?? \"disconnected\") != \"connecting\" && (machine.connection_state ?? \"disconnected\") != \"closing\"";
    root.children.push_back(std::move(retry));
    definition->initial_focus = reconnect_control_id;
    if (local_setup) {
        NodeDefinition setup;
        setup.id = recovery_setup_control_id;
        setup.kind = PrimitiveKind::button;
        setup.text = "Device setup";
        setup.a11y.label = setup.text;
        setup.layout.min_height = 30;
        setup.style.background = "accent";
        setup.style.foreground = "on_accent";
        setup.style.text_role = "button";
        setup.enabled_when = "(machine.connection_state ?? \"disconnected\") != \"connecting\" && (machine.connection_state ?? \"disconnected\") != \"closing\"";
        root.children.push_back(std::move(setup));
        add_text("connection_setup_error", "", "caption");
        root.children.back().visible_when = "(live.pi_recovery.message ?? \"\") != \"\"";
        root.children.back().bindings["text"] = "live.pi_recovery.message ?? \"\"";
    }
    add_text("connection_guidance", "Check the cable or controller profile in device setup.", "caption");
    add_text("connection_error", "", "caption");
    root.children.back().visible_when = "(screen.failure ?? \"\") != \"\"";
    root.children.back().bindings["text"] = "screen.failure ?? \"\"";
    return definition;
}

/** Shown in place of a screen whose `requires` expression is false or whose interface profile is not ready.
 *  Unlike the connection placeholder it stays interactive: the user can open discovery or the available tools. */
inline std::shared_ptr<const ScreenDefinition> capability_placeholder_screen() {
    auto definition = std::make_shared<ScreenDefinition>();
    definition->id = "system_capability_placeholder";
    auto& root = definition->root;
    root.id = "capability_placeholder";
    root.layout.width = Length::percent(100);
    root.layout.height = Length::percent(100);
    root.layout.padding = {6, 6, 6, 6};
    root.layout.gap = 4;
    root.layout.justify = LayoutDefinition::Justify::center;
    NodeDefinition text;
    text.id = "capability_text";
    text.kind = PrimitiveKind::text;
    text.text = "This screen is outside the current interface.";
    text.style.text_role = "body";
    text.style.foreground = "foreground";
    text.text_align = "center";
    text.text_wrap = "word";
    root.children.push_back(std::move(text));
    const auto add_link = [&](const char* id, const char* label, const char* target) {
        NodeDefinition button;
        button.id = id;
        button.kind = PrimitiveKind::button;
        button.text = label;
        button.a11y.label = label;
        button.layout.min_height = 30;
        button.style.background = "accent";
        button.style.foreground = "on_accent";
        button.style.text_role = "button";
        Action action;
        action.kind = Action::Kind::navigate;
        action.target = target;
        button.events["activate"].push_back(std::move(action));
        root.children.push_back(std::move(button));
    };
    add_link("capability_discovery", "Discovery", "discovery.yaml");
    add_link("capability_tools", "Available tools", "extensions.yaml");
    definition->initial_focus = "capability_discovery";
    return definition;
}

} // namespace smoothie_control::detail
