#pragma once
#include "pi_operator_presentations.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <smoothie_control/contracts.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace smoothie_control::linux_host {

struct PanelExitReview {
    enum class Action { desktop, shutdown };
    using Clock = std::chrono::steady_clock;
    Action action;
    Clock::time_point opened;

    bool expired(Clock::time_point now) const {
        return now < opened || now - opened >= std::chrono::seconds(15);
    }

    bool allows(Action requested, Clock::time_point activation, Clock::time_point now) const {
        if (requested != action || expired(now) || activation < opened || activation > now)
            return false;
        // A second touch from a double tap must not power down the panel.
        return action != Action::shutdown || activation - opened >= std::chrono::seconds(1);
    }
};

inline bool controller_alarm_active(const MachineSnapshot& snapshot) {
    return !snapshot.alarms.empty() || snapshot.machine_state == "Alarm" ||
           snapshot.machine_state.rfind("Alarm:", 0) == 0;
}

// A transient transport error still permits automatic reconnection. Only
// rotate after an operator disconnect or before a worker has been configured.
inline bool allows_display_trial(bool configured, const JsonValue::Object& live,
                                 const std::optional<MachineSnapshot>& snapshot) {
    if (!configured) return true;
    const auto flag = live.find("controller_connection_enabled");
    if (flag == live.end() || flag->second != JsonValue(false) || !snapshot) return false;
    // A failed open has no transport to close. Disconnect disables retries
    // but leaves the last observation in the error state.
    using Link = MachineSnapshot::ConnectionState;
    return (snapshot->connection_state == Link::disconnected || snapshot->connection_state == Link::error) &&
           !controller_alarm_active(*snapshot) && !snapshot->job.path && !snapshot->job.reported_name &&
           (snapshot->job.state == "idle" || snapshot->job.state == "unknown");
}

struct ConnectionReview {
    using Clock = std::chrono::steady_clock;
    bool connect;
    Clock::time_point opened;
    std::uint64_t generation;
    std::string job;
    std::optional<std::string> path;
    std::optional<std::string> reported_name;
    std::optional<std::string> machine_state;
    std::vector<MachineAlarm> alarms;

    static ConnectionReview capture(bool connect, Clock::time_point now, std::uint64_t generation,
                                    const std::optional<MachineSnapshot>& snapshot) {
        return {connect, now, generation, snapshot ? snapshot->job.state : "unknown",
                snapshot ? snapshot->job.path : std::nullopt,
                snapshot ? snapshot->job.reported_name : std::nullopt,
                snapshot ? std::optional{snapshot->machine_state} : std::nullopt,
                snapshot ? snapshot->alarms : std::vector<MachineAlarm>{}};
    }

    bool current(Clock::time_point now, std::uint64_t active,
                 const std::optional<MachineSnapshot>& snapshot) const {
        if (now < opened || now - opened >= std::chrono::seconds(15) || generation != active) return false;
        if (!snapshot) return !machine_state;
        return job == snapshot->job.state && path == snapshot->job.path &&
               reported_name == snapshot->job.reported_name && machine_state == snapshot->machine_state &&
               std::equal(alarms.begin(), alarms.end(), snapshot->alarms.begin(), snapshot->alarms.end(),
                   [](const MachineAlarm& a, const MachineAlarm& b) {
                       return a.code == b.code && a.message == b.message;
                   });
    }

    bool allows(bool requested, Clock::time_point press, Clock::time_point now, std::uint64_t active,
                const std::optional<MachineSnapshot>& snapshot) const {
        return requested == connect && press >= opened + std::chrono::seconds(1) && press <= now &&
               current(now, active, snapshot);
    }
};

inline bool reviewed_selection_current(const MachineSnapshot& snapshot, std::string_view path) {
    return snapshot.connection_state == MachineSnapshot::ConnectionState::connected &&
           !controller_alarm_active(snapshot) &&
           snapshot.job.state == "selected" && snapshot.job.path &&
           path.size() > 4 && path.substr(0, 4) == "/sd/" && *snapshot.job.path == path;
}

struct TransferIdleQuery {
    RequestKey key;
    std::uint64_t submitted_at;
    const MachineRequestCompleted& completion;
};

// Timestamps use the portable machine service's monotonic clock.
// The caller must also enforce controller identity and exclusive access.
inline bool fresh_transfer_idle(const TransferIdleQuery& motion, const TransferIdleQuery& playback,
                                std::uint64_t now, std::uint64_t freshness_ms) {
    if (motion.key.session_id == 0 || motion.key.session_id != playback.key.session_id ||
        motion.key.request_id == 0 || playback.key.request_id == 0 || motion.key == playback.key ||
        !motion.submitted_at || motion.submitted_at > playback.submitted_at ||
        playback.submitted_at > now || freshness_ms == 0 || now - motion.submitted_at >= freshness_ms)
        return false;

    const auto evidence = [now, freshness_ms](const TransferIdleQuery& query, const char* timestamp) {
        if (!(query.key == query.completion.key) || !query.completion.result.ok ||
            query.completion.delivery_state != DeliveryState::acknowledged) return false;
        const auto* fields = std::get_if<JsonValue::Object>(&query.completion.result.value.data);
        if (!fields) return false;
        const auto field = fields->find(timestamp);
        if (field == fields->end()) return false;
        const auto* observed = std::get_if<double>(&field->second.data);
        return observed && std::isfinite(*observed) && std::trunc(*observed) == *observed &&
            *observed >= static_cast<double>(query.submitted_at) && *observed <= static_cast<double>(now) &&
            static_cast<double>(now) - *observed < static_cast<double>(freshness_ms);
    };
    if (!evidence(motion, "observed_at") || !evidence(playback, "idle_observed_at")) return false;

    const auto& fields = std::get<JsonValue::Object>(motion.completion.result.value.data);
    const auto state = fields.find("machine_state");
    const auto* value = state == fields.end() ? nullptr : std::get_if<std::string>(&state->second.data);
    if (!value || *value != "Idle" ||
        std::get<double>(fields.at("observed_at").data) > static_cast<double>(playback.submitted_at))
        return false;

    // The portable service retains a completed job for display. It reports
    // an empty player as unknown with no path and an explicit idle timestamp.
    const auto& player = std::get<JsonValue::Object>(playback.completion.result.value.data);
    const auto phase = player.find("state");
    if (phase == player.end()) return false;
    const auto* name = std::get_if<std::string>(&phase->second.data);
    if (!name) return false;
    if (*name == "complete") return true;
    const auto path = player.find("path");
    return *name == "unknown" && path != player.end() && std::holds_alternative<std::nullptr_t>(path->second.data);
}

inline bool operator_parameters_match(const MachineIntent& intent, std::string_view expected_path = {}) {
    return
           intent.query_kind.empty() && intent.axis.empty() && intent.output_id.empty() &&
           intent.unit.empty() && intent.path == expected_path && intent.text.empty() && intent.target.empty() &&
           intent.prefix.empty() && !intent.probe_sample && !intent.selection &&
           intent.axes.empty() && intent.zero_axes.empty() && !intent.zero_axes_present && !intent.absolute_target &&
           intent.delta == 0 && intent.feed_rate == 0 && intent.value == 0 &&
           intent.percent == 0 && intent.tool == 0 && intent.index == 1;
}
inline bool configuration_read(const MachineIntent& intent) {
    return intent.kind == MachineIntent::Kind::query && intent.query_kind == "machine_config";
}
inline bool approved_configuration_read(const MachineIntent& intent) {
    if (!configuration_read(intent)) return false;
    auto parameters = intent;
    parameters.query_kind.clear();
    return operator_parameters_match(parameters);
}
inline bool approved_pause_intent(const MachineIntent& intent) {
    return intent.kind == MachineIntent::Kind::job_pause && operator_parameters_match(intent);
}
inline bool approved_cancel_intent(const MachineIntent& intent) {
    if (intent.kind != MachineIntent::Kind::job_cancel || !operator_parameters_match(intent, intent.path) ||
        intent.path.compare(0, 4, "/sd/") != 0 || intent.path.size() <= 4 || intent.path.size() > 124)
        return false;
    // The machine service compares this exact path to its acknowledged selection.
    // A selected file may live below the card root or contain spaces.
    auto rest = std::string_view(intent.path).substr(4);
    if (rest.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_./ ") !=
        std::string_view::npos) return false;
    for (;;) {
        const auto slash = rest.find('/');
        const auto component = rest.substr(0, slash);
        if (component.empty() || component == "." || component == "..") return false;
        if (slash == std::string_view::npos) return true;
        rest.remove_prefix(slash + 1);
    }
}
inline bool approved_stop_intent(const MachineIntent& intent) {
    return intent.kind == MachineIntent::Kind::stop && operator_parameters_match(intent);
}

// This is an origin check only. The caller must independently verify a physical
// input edge, the active packaged screen and its enabled control.
inline bool approved_setting_origin(const SettingWrite& write, U32 session, U32 screen, std::string_view node) {
    return session != 0 && screen != 0 && !node.empty() && write.direct_activation && write.origin &&
        write.origin->service == Origin::Service::core && !write.origin->plugin_id &&
        write.origin->session_id == session && write.origin->screen_instance_id == screen &&
        write.origin->node_id && std::string_view(*write.origin->node_id) == node;
}

inline bool visible_enabled_button(const RenderNode& control, std::string_view node) {
    return std::string_view(control.id) == node && control.kind == PrimitiveKind::button && control.interaction.enabled &&
        control.clip.width > 0 && control.clip.height > 0 && control.bounds.width > 0 && control.bounds.height > 0 &&
        control.bounds.x < control.clip.x + control.clip.width && control.clip.x < control.bounds.x + control.bounds.width &&
        control.bounds.y < control.clip.y + control.clip.height && control.clip.y < control.bounds.y + control.bounds.height;
}

inline const RenderNode* unique_enabled_button(const RenderFrame& frame, std::string_view id) {
    const RenderNode* match = nullptr;
    for (const auto& node : frame.nodes) {
        if (std::string_view(node.id) != id) continue;
        if (match || !visible_enabled_button(node, id)) return nullptr;
        match = &node;
    }
    return match;
}

// Installed interfaces can offer local interface navigation. This does
// not authorize machine commands or access to privileged setup settings.
inline bool direct_interface_choice(const SettingWrite& write, U32 session,
                                    const RenderFrame& frame, std::optional<U32> active) {
    if (write.key != "interface.select" || !write.origin || !write.origin->node_id ||
        !active || frame.screen_instance_id != active) return false;
    const auto& id = *write.origin->node_id;
    return approved_setting_origin(write, session, *active, id) && unique_enabled_button(frame, id);
}

// Only the disconnected Pi alarm offers Setup in place of Unlock.
// The reconnect effect names the action, while the frame retains the Home slot.
inline bool disconnected_alarm_controls(const RenderFrame& frame, MachineSnapshot::ConnectionState state) {
    return state != MachineSnapshot::ConnectionState::connected &&
        unique_enabled_button(frame, "~alarm.setup") && unique_enabled_button(frame, "~alarm.home") &&
        std::none_of(frame.nodes.begin(), frame.nodes.end(), [](const RenderNode& node) {
            return node.id == "~alarm.unlock";
        });
}

inline bool valid_pi_hostname(std::string_view name) {
    return !name.empty() && name.size() <= 32 && name.front() != '-' && name.back() != '-' &&
        std::all_of(name.begin(), name.end(), [](unsigned char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                (ch >= '0' && ch <= '9') || ch == '-';
        });
}

// The caller verifies the packaged source digest and the physical input edge.
inline bool approved_appliance_setting_control(std::string_view source, const SettingWrite& write,
                                               U32 session, const RenderFrame& frame) {
    std::string_view node;
    std::string repeated_node;
    if (write.key == "program_library.inspected" || write.key == "program_library.cancel_upload") {
        const auto* checked = std::get_if<bool>(&write.value.data);
        if (!checked || !*checked || source != "data/screens/src/shared/device-v1/responsive/local-programs.yaml")
            return false;
        node = write.key == "program_library.inspected" ? "local_programs_inspected" : "local_programs_cancel_upload";
    } else if (write.key == "interface.select") {
        const auto* id = std::get_if<std::string>(&write.value.data);
        if (!id || source != "data/screens/src/shared/device-v1/responsive/pi-first-boot.yaml") return false;
        if (*id == "sd:cnc") node = "pi_first_cnc";
        else if (*id == "sd:printer") node = "pi_first_printer";
        else if (*id == "sd:laser") node = "pi_first_laser";
        else if (*id == "sd:demo") node = "pi_first_demo";
        else return false;
    } else if (write.key == "ethernet.mode") {
        const auto* mode = std::get_if<std::string>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/ethernet.yaml" ||
            !mode || (*mode != "client" && *mode != "router")) return false;
        node = "ethernet_mode";
    } else if (write.key == "pi_login.disable") {
        const auto* disable = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/raspberry-login.yaml" ||
            !disable || !*disable) return false;
        node = "disable_login";
    } else if (write.key == "pi_login.password") {
        if (source != "data/screens/src/shared/device-v1/responsive/raspberry-login.yaml" ||
            !std::holds_alternative<std::string>(write.value.data)) return false;
        node = "save_login_password";
    } else if (write.key == "wifi.enabled") {
        if (source != "data/screens/src/shared/device-v1/responsive/wifi.yaml" ||
            !std::holds_alternative<bool>(write.value.data)) return false;
        // The authored switch expands to a button whose activation emits change.
        node = "wifi_enabled.hit";
    } else if (write.key == "network.connect" || write.key == "network.disconnect" || write.key == "network.forget") {
        const auto* requested = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/wifi.yaml" ||
            !requested || !*requested) return false;
        node = write.key == "network.connect" ? "wifi_connect" :
            write.key == "network.disconnect" ? "wifi_disconnect" : "wifi_forget_saved";
    } else if (write.key == "controller_profile.scan") {
        const auto* scan = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/controller-profile.yaml" || !scan || !*scan)
            return false;
        node = "profile_scan";
    } else if (write.key == "controller_profile.save") {
        if (source != "data/screens/src/shared/device-v1/responsive/controller-profile.yaml" ||
            !std::holds_alternative<std::string>(write.value.data)) return false;
        node = "profile_save";
    } else if (write.key == "controller_profile.confirm" || write.key == "controller_profile.keep") {
        const auto* value = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/controller-profile.yaml" || !value) return false;
        if (write.key == "controller_profile.keep") {
            if (!*value) return false;
            node = "profile_keep_connection";
        } else {
            node = *value ? "profile_confirm_connect" : "profile_confirm_disconnect";
        }
    } else if (write.key == "controller_profile.connection") {
        const auto* connect = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/controller-profile.yaml" || !connect) return false;
        node = *connect ? "profile_connect" : "profile_disconnect";
    } else if (write.key == "pi_travel.review" || write.key == "pi_travel.save") {
        const auto* form = std::get_if<std::string>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-travel.yaml" ||
            !form || form->empty() || form->size() > 400) return false;
        node = write.key == "pi_travel.review" ? "pi_travel_review" : "pi_travel_save";
    } else if (write.key == "pi_travel.cancel") {
        const auto* cancel = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-travel.yaml" || !cancel || !*cancel) return false;
        node = "pi_travel_cancel";
    } else if (write.key == "pi_travel.refresh") {
        const auto* refresh = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-travel.yaml" || !refresh || !*refresh) return false;
        node = "pi_travel_refresh";
    } else if (write.key == "pi_audio.refresh" || write.key == "pi_audio.apply") {
        if (source != "data/screens/src/shared/device-v1/responsive/pi-audio.yaml") return false;
        if (write.key == "pi_audio.refresh") {
            const auto* refresh = std::get_if<bool>(&write.value.data);
            if (!refresh || !*refresh) return false;
            node = "pi_audio_refresh";
        } else {
            const auto* key = std::get_if<std::string>(&write.value.data);
            if (!key || key->empty() || key->size() > 19) return false;
            node = "pi_audio_apply";
        }
    } else if (write.key == "pi_diagnostics.refresh") {
        const auto* refresh = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-diagnostics.yaml" || !refresh || !*refresh) return false;
        node = "pi_diagnostics_refresh";
    } else if (write.key == "pi_pack.review" || write.key == "pi_pack.install" ||
               write.key == "pi_pack.cancel") {
        const auto* pressed = std::get_if<bool>(&write.value.data);
        if (!pressed || !*pressed || source != "data/screens/src/shared/device-v1/responsive/storage.yaml")
            return false;
        node = write.key == "pi_pack.review" ? "pi_pack_review" :
               write.key == "pi_pack.install" ? "pi_pack_install" : "pi_pack_cancel";
    } else if (write.key == "storage.recheck") {
        const auto* refresh = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/storage.yaml" || !refresh || !*refresh) return false;
        node = "shared_storage_recheck";
    } else if (write.key == "pi_storage.refresh") {
        const auto* refresh = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-data-storage.yaml" || !refresh || !*refresh) return false;
        node = "pi_storage_refresh";
    } else if (write.key.rfind("pi_startup.", 0) == 0) {
        const auto* pressed = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-startup.yaml" ||
            !pressed || !*pressed) return false;
        if (write.key == "pi_startup.panel") node = "pi_startup_panel";
        else if (write.key == "pi_startup.desktop") node = "pi_startup_desktop";
        else if (write.key == "pi_startup.check") node = "pi_startup_check";
        else if (write.key == "pi_startup.review") node = "pi_startup_review";
        else if (write.key == "pi_startup.exit") node = "pi_startup_exit";
        else if (write.key == "pi_startup.power_review") node = "pi_startup_power_review";
        else if (write.key == "pi_startup.poweroff") node = "pi_startup_poweroff";
        else return false;
    } else if (write.key.rfind("pi_orientation.", 0) == 0) {
        const auto* pressed = std::get_if<bool>(&write.value.data);
        if (!pressed || !*pressed || source != "data/screens/src/shared/device-v1/responsive/pi-orientation.yaml")
            return false;
        if (write.key == "pi_orientation.preview") node = "pi_orientation_preview";
        else if (write.key == "pi_orientation.keep") node = "pi_orientation_keep";
        else if (write.key == "pi_orientation.cancel") node = "pi_orientation_cancel";
        else return false;
    } else if (write.key == "pi_zone.check" || write.key == "pi_zone.apply") {
        if (source != "data/screens/src/shared/device-v1/responsive/pi-zone.yaml") return false;
        if (write.key == "pi_zone.check") {
            const auto* check = std::get_if<bool>(&write.value.data);
            if (!check || !*check) return false;
            node = "pi_zone_check";
        } else {
            const auto* name = std::get_if<std::string>(&write.value.data);
            if (!name || name->empty() || name->size() > 80 ||
                name->find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_+-/") != std::string::npos)
                return false;
            node = "pi_zone_apply";
        }
    } else if (write.key == "pi_hostname.check") {
        const auto* check = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-hostname.yaml" || !check || !*check) return false;
        node = "pi_hostname_check";
    } else if (write.key == "pi_hostname.apply") {
        const auto* name = std::get_if<std::string>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/pi-hostname.yaml" ||
            !name || !valid_pi_hostname(*name)) return false;
        node = "pi_hostname_apply";
    } else if (write.key == "pi_keyboard.layout") {
        const auto* layout = std::get_if<std::string>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/input-capabilities.yaml" ||
            !layout || (*layout != "us" && *layout != "fr")) return false;
        node = *layout == "fr" ? "pi_keyboard_layout_fr" : "pi_keyboard_layout_us";
    } else if (write.key == "pi_touch.remember") {
        const auto* remember = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/input-capabilities.yaml" || !remember || !*remember) return false;
        node = "pi_touch_remember";
    } else if (write.key == "pi_touch.scan") {
        const auto* scan = std::get_if<bool>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/input-capabilities.yaml" || !scan || !*scan) return false;
        node = "pi_touch_scan";
    } else if (write.key == "pi_touch.select") {
        const auto* index = std::get_if<double>(&write.value.data);
        if (source != "data/screens/src/shared/device-v1/responsive/input-capabilities.yaml" || !index ||
            !std::isfinite(*index) || *index < 0 || *index >= 32 || std::trunc(*index) != *index) return false;
        repeated_node = "pi_touch_select_" + std::to_string(static_cast<unsigned>(*index));
        node = repeated_node;
    } else return false;
    if (!frame.screen_instance_id || !approved_setting_origin(write, session, *frame.screen_instance_id, node)) return false;
    return unique_enabled_button(frame, node) != nullptr;
}

// The source manifest check belongs to the caller. This policy approves
// specific shipped controls and their resolved, parameterless operation.
inline bool approved_operator_control(std::string_view source, const MachineRequestEffect& request,
                                      const RenderFrame& frame, const OperatorPresentations* approved) {
    if (!request.origin.node_id ||
        request.origin.screen_instance_id != frame.screen_instance_id)
        return false;

    if (configuration_read(request.intent)) {
        const auto& id = *request.origin.node_id;
        return source == "data/screens/src/shared/machine-v1/connection/discovery.yaml" &&
               approved_configuration_read(request.intent) && (id == "n6" || id == "n7") &&
               unique_enabled_button(frame, id);
    }
    if (approved_cancel_intent(request.intent)) {
        const auto& id = *request.origin.node_id;
        if (source != "data/screens/src/shared/machine-v1/common/cancel-confirm.yaml" ||
            (id != "n9" && id != "n10")) return false;
        const auto* node = unique_enabled_button(frame, id);
        return node && approved && approved->matches(*node, request.intent.kind);
    }

    if (approved_stop_intent(request.intent)) {
        if (source != "data/screens/src/shared/machine-v1/common/stop.yaml" ||
            *request.origin.node_id != "operator_stop") return false;
        const auto* node = unique_enabled_button(frame, "operator_stop");
        return node && approved && approved->matches(*node, request.intent.kind);
    }

    if (!approved_pause_intent(request.intent)) return false;
    constexpr std::string_view prefix = "data/screens/src/";
    if (source.substr(0, prefix.size()) != prefix) return false;
    source.remove_prefix(prefix.size());
    const auto slash = source.find('/');
    if (slash == std::string_view::npos) return false;
    const auto family = source.substr(0, slash);
    const auto screen = source.substr(slash + 1);
    if (family != "cnc" && family != "printer" && family != "laser") return false;

    const auto& id = *request.origin.node_id;
    if (id != "operator_pause" && id != "operator_pause_observed") return false;
    if (screen != "job.yaml" &&
        !(family == "cnc" && screen == "run-cnc.yaml") &&
        !(family == "printer" && screen == "run-printer.yaml") &&
        !(family == "laser" && screen == "run-laser.yaml"))
        return false;

    const auto* node = unique_enabled_button(frame, id);
    return node && approved && approved->matches(*node, request.intent.kind);
}

} // namespace smoothie_control::linux_host
