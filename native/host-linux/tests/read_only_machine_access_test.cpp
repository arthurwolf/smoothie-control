#include "../src/pi_request_feedback.hpp"
#include "../src/pi_control_activation.hpp"
#include "../src/read_only_machine_access.hpp"
#include "../src/screen_source_manifest.hpp"
#include "../src/operator_control_policy.hpp"
#include "../src/pi_serial_ports.hpp"

#include <cstdlib>
#include <limits>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;

int main() {
    {
        using namespace std::chrono;
        const auto first = steady_clock::now();
        PiScreenActivation press;
        InputEvent event;
        event.source = InputEvent::Source::touch;
        event.kind = InputEvent::Kind::pointer_down;
        if (press.activate(event, first, 1, 2, 3)) return EXIT_FAILURE;
        press.presented(1, 2, 3, first);
        if (press.activate(event, first + milliseconds(1), 1, 2, 3)) return EXIT_FAILURE;
        // A telemetry repaint on the same connection must preserve a valid touch.
        press.presented(1, 2, 3, first + milliseconds(2));
        event.kind = InputEvent::Kind::pointer_up;
        if (!press.activate(event, first + milliseconds(3), 1, 2, 3) ||
            press.activate(event, first + milliseconds(3), 1, 2, 3)) return EXIT_FAILURE;
        for (int changed = 0; changed < 4; ++changed) {
            press = {};
            press.presented(1, 2, 3, first);
            event.kind = InputEvent::Kind::pointer_down;
            press.activate(event, first + milliseconds(1), 1, 2, 3);
            const U32 runtime = changed == 0 ? 4 : 1, screen = changed == 1 ? 5 : 2;
            const auto generation = changed == 2 ? 6 : 3;
            const bool alarm = changed == 3;
            press.presented(runtime, screen, generation, first + milliseconds(2), alarm);
            event.kind = InputEvent::Kind::pointer_up;
            if (press.activate(event, first + milliseconds(3), runtime, screen, generation, alarm)) return EXIT_FAILURE;
            event.kind = InputEvent::Kind::pointer_down;
            press.activate(event, first + milliseconds(4), runtime, screen, generation, alarm);
            event.kind = InputEvent::Kind::pointer_up;
            if (!press.activate(event, first + milliseconds(5), runtime, screen, generation, alarm)) return EXIT_FAILURE;
        }
        press.presented(1, 2, 8, first + milliseconds(5));
        event.kind = InputEvent::Kind::pointer_down;
        press.activate(event, first + milliseconds(6), 1, 2, 8);
        event.kind = InputEvent::Kind::pointer_cancel;
        press.activate(event, std::nullopt, 1, 2, 8);
        event.kind = InputEvent::Kind::pointer_up;
        if (press.activate(event, first + milliseconds(7), 1, 2, 8)) return EXIT_FAILURE;
        event.kind = InputEvent::Kind::activate;
        event.source = InputEvent::Source::keyboard;
        event.repeat = true;
        if (press.activate(event, first + milliseconds(8), 1, 2, 8)) return EXIT_FAILURE;
        event.repeat = false;
        if (press.activate(event, first + milliseconds(4), 1, 2, 8) ||
            !press.activate(event, first + milliseconds(9), 1, 2, 8) ||
            press.activate(event, first + milliseconds(9), 1, 2, 8) ||
            press.activate(event, first + milliseconds(10), 1, 2, 9)) return EXIT_FAILURE;
    }
    {
        PiRequestFeedback tracker;
        JsonValue::Object live;
        auto delivery = [&](const char* field) {
            const auto& result = std::get<JsonValue::Object>(live.at(field).data);
            return std::get<std::string>(result.at("delivery").data);
        };
        MachineRequestEffect pause, read;
        pause.key = {7, 1};
        pause.intent.kind = MachineIntent::Kind::job_pause;
        read.key = {7, 2};
        read.intent.kind = MachineIntent::Kind::query;
        const auto ack = Result<JsonValue>::success(JsonValue{});
        const auto lost = Result<JsonValue>::failure(sc_error("timeout", "Reply missing"));
        tracker.submitted(pause, live);
        tracker.submitted(read, live);
        if (delivery("machine_request_result") != "pending" ||
            tracker.completed({{6, 2}, ack, DeliveryState::acknowledged}, live) ||
            !tracker.completed({read.key, ack, DeliveryState::acknowledged}, live) ||
            tracker.completed({read.key, lost, DeliveryState::not_sent}, live) ||
            !tracker.completed({pause.key, lost, DeliveryState::sent_unacknowledged}, live) ||
            delivery("machine_request_result") != "acknowledged" ||
            delivery("pause_request_result") != "outcome_unknown") return EXIT_FAILURE;
        tracker.disconnected(live);
        if (live.count("machine_request_result") ||
            delivery("pause_request_result") != "outcome_unknown") return EXIT_FAILURE;
        pause.key = {8, 3};
        tracker.submitted(pause, live);
        tracker.disconnected(live);
        if (delivery("machine_request_result") != "outcome_unknown" ||
            tracker.completed({pause.key, ack, DeliveryState::acknowledged}, live)) return EXIT_FAILURE;
        tracker.reset(live);
        if (!live.empty() || tracker.canceled(pause.key, live)) return EXIT_FAILURE;
        tracker.submitted(read, live);
        if (!tracker.completed({read.key, lost, DeliveryState::not_sent}, live) ||
            delivery("machine_request_result") != "not_sent") return EXIT_FAILURE;
        for (const auto& [kind, field] : {
                std::pair{MachineIntent::Kind::stop, "stop_request_result"},
                std::pair{MachineIntent::Kind::job_cancel, "cancel_request_result"},
                std::pair{MachineIntent::Kind::job_pause, "pause_request_result"}}) {
            tracker.reset(live);
            MachineRequestEffect action;
            action.key = {17, 1};
            action.intent.kind = kind;
            tracker.submitted(action, live);
            tracker.submitted(read, live);
            if (delivery(field) != "pending" ||
                !tracker.completed({read.key, ack, DeliveryState::acknowledged}, live) ||
                !tracker.completed({action.key, lost, DeliveryState::sent_unacknowledged}, live) ||
                delivery(field) != "outcome_unknown" || delivery("machine_request_result") != "acknowledged")
                return EXIT_FAILURE;
            tracker.disconnected(live);
            if (delivery(field) != "outcome_unknown" ||
                tracker.completed({action.key, ack, DeliveryState::acknowledged}, live)) return EXIT_FAILURE;
            action.key.request_id++;
            tracker.submitted(action, live);
            if (!tracker.completed({action.key, lost, DeliveryState::not_sent}, live) ||
                delivery(field) != "outcome_unknown") return EXIT_FAILURE;
            action.key.request_id++;
            tracker.submitted(action, live);
            if (!tracker.completed({action.key, ack, DeliveryState::acknowledged}, live) ||
                delivery(field) != "acknowledged") return EXIT_FAILURE;
            tracker.disconnected(live);
            if (!live.empty()) return EXIT_FAILURE;
        }
        tracker.submitted(read, live);
        if (!tracker.completed({read.key, lost, DeliveryState::not_sent}, live)) return EXIT_FAILURE;
        MachineRequestEffect background;
        background.key = {9, 1};
        background.intent.query_kind = "status";
        for (auto kind : {MachineIntent::Kind::query, MachineIntent::Kind::refresh_status}) {
            background.intent.kind = kind;
            tracker.submitted(background, live);
            if (delivery("machine_request_result") != "not_sent" ||
                tracker.completed({background.key, ack, DeliveryState::acknowledged}, live)) return EXIT_FAILURE;
            ++background.key.request_id;
        }
        background.direct_activation = true;
        tracker.submitted(background, live);
        if (delivery("machine_request_result") != "pending" ||
            !tracker.completed({background.key, ack, DeliveryState::acknowledged}, live) ||
            delivery("machine_request_result") != "acknowledged") return EXIT_FAILURE;
        read.intent.query_kind = "machine_config";
        read.key = {9, 5};
        tracker.submitted(read, live);
        if (delivery("configuration_request_result") != "pending") return EXIT_FAILURE;
        tracker.submitted(pause, live);
        if (!tracker.completed({read.key, lost, DeliveryState::not_sent}, live) ||
            delivery("configuration_request_result") != "not_sent" ||
            delivery("machine_request_result") != "pending") return EXIT_FAILURE;
        read.key.request_id++;
        tracker.submitted(read, live);
        if (!tracker.leave_configuration(live) || !tracker.completed({read.key, ack, DeliveryState::acknowledged}, live) ||
            live.count("configuration_request_result")) return EXIT_FAILURE;
    }
    {
        MachineSnapshot current;
        current.connection_state = MachineSnapshot::ConnectionState::connected;
        current.machine_state = "Idle";
        current.job.state = "selected";
        const std::string path = "/sd/www/demo.gcode";
        if (reviewed_selection_current(current, path)) return EXIT_FAILURE;
        current.job.path = path;
        if (!reviewed_selection_current(current, path) ||
            reviewed_selection_current(current, "/sd/www/other.gcode")) return EXIT_FAILURE;
        auto stale = current;
        stale.job.state = "running";
        if (reviewed_selection_current(stale, path)) return EXIT_FAILURE;
        stale = current;
        stale.machine_state = "Alarm:2";
        if (reviewed_selection_current(stale, path)) return EXIT_FAILURE;
        stale = current;
        stale.alarms.push_back({"controller_alarm", "!!"});
        if (reviewed_selection_current(stale, path)) return EXIT_FAILURE;
        stale = current;
        stale.connection_state = MachineSnapshot::ConnectionState::disconnected;
        if (reviewed_selection_current(stale, path)) return EXIT_FAILURE;
    }
    {
        using namespace std::chrono;
        const auto press = steady_clock::now();
        using Action = PanelExitReview::Action;
        const PanelExitReview power{Action::shutdown, press}, desktop{Action::desktop, press};
        const auto second = press + seconds(1);
        if (power.allows(Action::desktop, second, second) || desktop.allows(Action::shutdown, second, second) ||
            power.allows(Action::shutdown, second - milliseconds(1), second) ||
            !power.allows(Action::shutdown, second, second) ||
            power.allows(Action::shutdown, second, press + seconds(15)) ||
            power.allows(Action::shutdown, second, press) ||
            !desktop.allows(Action::desktop, second, second)) return EXIT_FAILURE;
        std::optional<MachineSnapshot> snapshot{MachineSnapshot{}};
        JsonValue::Object live;
        if (!allows_display_trial(false, live, std::nullopt) ||
            allows_display_trial(true, live, std::nullopt)) return EXIT_FAILURE;
        snapshot->connection_state = MachineSnapshot::ConnectionState::disconnected;
        snapshot->job.state = "unknown";
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        live["controller_connection_enabled"] = true;
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        live["controller_connection_enabled"] = false;
        if (!allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        snapshot->connection_state = MachineSnapshot::ConnectionState::error;
        if (!allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        live["controller_connection_enabled"] = true;
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        live["controller_connection_enabled"] = false;
        snapshot->connection_state = MachineSnapshot::ConnectionState::connected;
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        snapshot->connection_state = MachineSnapshot::ConnectionState::disconnected;
        snapshot->job.state = "paused";
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        snapshot->job.state = "idle";
        snapshot->job.path = "/sd/job.nc";
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        snapshot->job.path.reset();
        snapshot->job.reported_name = "other.nc";
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        snapshot->job.reported_name.reset();
        snapshot->machine_state = "Alarm: hard limit";
        if (allows_display_trial(true, live, snapshot)) return EXIT_FAILURE;
        snapshot.emplace();
        const auto missing = ConnectionReview::capture(false, press, 3, std::nullopt);
        if (missing.current(second, 3, snapshot)) return EXIT_FAILURE;
        snapshot->job.state = "running";
        snapshot->job.reported_name = "first.nc";
        const auto reported = ConnectionReview::capture(false, press, 3, snapshot);
        snapshot->timestamp++;
        if (!reported.current(second, 3, snapshot)) return EXIT_FAILURE;
        snapshot->job.reported_name = "other.nc";
        if (reported.current(second, 3, snapshot)) return EXIT_FAILURE;
        snapshot->job.reported_name.reset();
        snapshot->job.path = "/sd/job.nc";
        const auto review = ConnectionReview::capture(false, press, 3, snapshot);
        if (!review.allows(false, second, second, 3, snapshot) ||
            review.allows(true, second, second, 3, snapshot) ||
            review.allows(false, second, second, 4, snapshot) ||
            review.allows(false, press, second, 3, snapshot) ||
            review.allows(false, second, press + seconds(15), 3, snapshot) ||
            review.allows(false, second, second, 3, std::nullopt)) return EXIT_FAILURE;
        snapshot->job.state = "paused";
        if (review.current(second, 3, snapshot)) return EXIT_FAILURE;
        snapshot->job.state = "running";
        snapshot->job.path = "/sd/new.nc";
        if (review.current(second, 3, snapshot)) return EXIT_FAILURE;
        snapshot->job.path = "/sd/job.nc";
        snapshot->alarms.push_back({"controller_alarm", "!!"});
        if (review.current(second, 3, snapshot)) return EXIT_FAILURE;
        const auto alarm = ConnectionReview::capture(true, press, 3, snapshot);
        snapshot->alarms.front().message = "Limit";
        if (alarm.current(second, 3, snapshot)) return EXIT_FAILURE;
        snapshot->alarms.clear();
        snapshot->machine_state = "Alarm: hard limit";
        if (review.current(second, 3, snapshot)) return EXIT_FAILURE;
        if (remaining_operator_time(press, press - microseconds(1)).count() != 0 ||
            remaining_operator_time(press, press).count() != 500 ||
            remaining_operator_time(press, press + microseconds(1)).count() != 499 ||
            remaining_operator_time(press, press + milliseconds(499)).count() != 1 ||
            remaining_operator_time(press, press + microseconds(499999)).count() != 0 ||
            remaining_operator_time(press, press + milliseconds(500)).count() != 0)
            return EXIT_FAILURE;
    }
    MachineRequestCompleted status{{7, 10}, Result<JsonValue>::success(
        JsonValue::Object{{"machine_state", "Idle"}, {"observed_at", 110.0}}), DeliveryState::acknowledged, {}};
    MachineRequestCompleted playback{{7, 11}, Result<JsonValue>::success(
        JsonValue::Object{{"idle_observed_at", 115.0}, {"state", "complete"}}), DeliveryState::acknowledged, {}};
    const TransferIdleQuery motion_check{{7, 10}, 105, status};
    const TransferIdleQuery playback_check{{7, 11}, 111, playback};
    if (!fresh_transfer_idle(motion_check, playback_check, 120, 20) ||
        fresh_transfer_idle(motion_check, playback_check, 130, 20) ||
        fresh_transfer_idle(motion_check, playback_check, 114, 20) ||
        fresh_transfer_idle(motion_check, {{7, 11}, 116, playback}, 120, 20) ||
        fresh_transfer_idle(motion_check, {{7, 12}, 111, playback}, 120, 20) ||
        fresh_transfer_idle(motion_check, {{8, 11}, 111, playback}, 120, 20))
        return EXIT_FAILURE;
    // Firmware verification started at 105, but motion was requested at
    // 111. An idle sample from 110 cannot authorize this transfer.
    if (fresh_transfer_idle({{7, 10}, 111, status}, playback_check, 120, 20))
        return EXIT_FAILURE;
    status.delivery_state = DeliveryState::outcome_unknown;
    if (fresh_transfer_idle(motion_check, playback_check, 120, 20)) return EXIT_FAILURE;
    status.delivery_state = DeliveryState::acknowledged;
    auto& player = std::get<JsonValue::Object>(playback.result.value.data);
    for (double invalid : {110.0, 115.5, 121.0, std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()}) {
        player["idle_observed_at"] = invalid;
        if (fresh_transfer_idle(motion_check, playback_check, 120, 20)) return EXIT_FAILURE;
    }
    player["idle_observed_at"] = 115.0;
    for (const auto* phase : {"selected", "running", "paused", "suspended", "cancelling", "unknown"}) {
        player["state"] = phase;
        if (fresh_transfer_idle(motion_check, playback_check, 120, 20)) return EXIT_FAILURE;
    }
    player["path"] = "/sd/job.nc";
    if (fresh_transfer_idle(motion_check, playback_check, 120, 20)) return EXIT_FAILURE;
    player["path"] = nullptr;
    if (!fresh_transfer_idle(motion_check, playback_check, 120, 20) ||
        fresh_transfer_idle(motion_check, playback_check, 125, 20) ||
        fresh_transfer_idle(motion_check, {{7, 11}, 109, playback}, 120, 20) ||
        fresh_transfer_idle({{7, 10}, 0, status}, playback_check, 120, 20)) return EXIT_FAILURE;
    playback.delivery_state = DeliveryState::outcome_unknown;
    if (fresh_transfer_idle(motion_check, playback_check, 120, 20)) return EXIT_FAILURE;
    playback.delivery_state = DeliveryState::acknowledged;
    auto& status_fields = std::get<JsonValue::Object>(status.result.value.data);
    status_fields["machine_state"] = "Run";
    if (fresh_transfer_idle(motion_check, playback_check, 120, 20)) return EXIT_FAILURE;
    status_fields["machine_state"] = "Idle";
    std::get<JsonValue::Object>(playback.result.value.data)["idle_observed_at"] = nullptr;
    if (fresh_transfer_idle(motion_check, playback_check, 120, 20)) return EXIT_FAILURE;

    const std::string path = "data/screens/src/printer/start.yaml";
    const std::string digest(64, 'a');
    const auto row = digest + "  " + path + "\n";
    const auto manifest = ScreenSourceManifest::parse(row);
    if (!manifest.matches(path, digest) ||
        manifest.matches(path, std::string(64, 'b')) ||
        manifest.matches("data/screens/src/mill/start.yaml", digest) ||
        ScreenSourceManifest::parse(row + row).matches(path, digest) ||
        ScreenSourceManifest::parse(row + "invalid").matches(path, digest))
        return EXIT_FAILURE;

    using Kind = MachineIntent::Kind;
    ReadOnlyMachineAccess access(7);
    Origin platform;
    platform.service = Origin::Service::platform;
    platform.session_id = 7;
    Origin screen;
    screen.session_id = 7;
    screen.screen_instance_id = 42;
    Origin plugin = screen;
    plugin.service = Origin::Service::plugin;

    SettingWrite selection{"program_library.select", "part.nc"};
    if (approved_setting_origin(selection, 7, 42, "local_programs_select")) return EXIT_FAILURE;
    screen.node_id = "local_programs_select";
    selection.origin = screen;
    selection.direct_activation = true;
    if (!approved_setting_origin(selection, 7, 42, "local_programs_select") ||
        approved_setting_origin(selection, 8, 42, "local_programs_select") ||
        approved_setting_origin(selection, 7, 43, "local_programs_select") ||
        approved_setting_origin(selection, 7, 42, "local_programs_transfer")) return EXIT_FAILURE;
    auto invalid_origin = selection;
    invalid_origin.origin->plugin_id = "fixture";
    if (approved_setting_origin(invalid_origin, 7, 42, "local_programs_select")) return EXIT_FAILURE;
    invalid_origin = selection;
    invalid_origin.origin->session_id = 0;
    if (approved_setting_origin(invalid_origin, 0, 42, "local_programs_select")) return EXIT_FAILURE;
    invalid_origin = selection;
    invalid_origin.origin->screen_instance_id = 0;
    if (approved_setting_origin(invalid_origin, 7, 0, "local_programs_select")) return EXIT_FAILURE;
    invalid_origin = selection;
    invalid_origin.origin->node_id = "";
    if (approved_setting_origin(invalid_origin, 7, 42, "")) return EXIT_FAILURE;
    selection.direct_activation = false;
    if (approved_setting_origin(selection, 7, 42, "local_programs_select")) return EXIT_FAILURE;
    selection.direct_activation = true;
    selection.origin->service = Origin::Service::plugin;
    if (approved_setting_origin(selection, 7, 42, "local_programs_select")) return EXIT_FAILURE;

    RenderFrame appliance_frame;
    appliance_frame.screen_instance_id = 42;
    RenderNode appliance_button;
    appliance_button.kind = PrimitiveKind::button;
    appliance_button.id = "ethernet_mode";
    appliance_button.interaction.enabled = true;
    appliance_button.clip.width = appliance_button.clip.height = 20;
    appliance_button.bounds.width = appliance_button.bounds.height = 20;
    appliance_frame.nodes.push_back(appliance_button);
    for (const bool inspect : {false, true}) {
        auto library = appliance_frame;
        auto origin = screen;
        library.nodes.front().id = inspect ? "local_programs_inspected" : "local_programs_cancel_upload";
        origin.node_id = library.nodes.front().id;
        SettingWrite action{inspect ? "program_library.inspected" : "program_library.cancel_upload", true, origin, true};
        constexpr auto page = "data/screens/src/shared/device-v1/responsive/local-programs.yaml";
        if (!approved_appliance_setting_control(page, action, 7, library) ||
            approved_appliance_setting_control("other.yaml", action, 7, library)) return EXIT_FAILURE;
        action.value = false;
        if (approved_appliance_setting_control(page, action, 7, library)) return EXIT_FAILURE;
        action.value = true;
        action.direct_activation = false;
        if (approved_appliance_setting_control(page, action, 7, library)) return EXIT_FAILURE;
        action.direct_activation = true;
        action.origin->node_id = inspect ? "local_programs_cancel_upload" : "local_programs_inspected";
        if (approved_appliance_setting_control(page, action, 7, library)) return EXIT_FAILURE;
    }
    screen.node_id = "ethernet_mode";
    SettingWrite ethernet{"ethernet.mode", "client", screen, true};
    constexpr auto ethernet_source = "data/screens/src/shared/device-v1/responsive/ethernet.yaml";
    if (!approved_appliance_setting_control(ethernet_source, ethernet, 7, appliance_frame) ||
        approved_appliance_setting_control("other.yaml", ethernet, 7, appliance_frame) ||
        approved_appliance_setting_control(ethernet_source, ethernet, 8, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.push_back(appliance_button);
    appliance_frame.nodes.back().interaction.enabled = false;
    if (approved_appliance_setting_control(ethernet_source, ethernet, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.pop_back();
    ethernet.value = "invalid";
    if (approved_appliance_setting_control(ethernet_source, ethernet, 7, appliance_frame)) return EXIT_FAILURE;
    ethernet.value = "router";
    ethernet.direct_activation = false;
    if (approved_appliance_setting_control(ethernet_source, ethernet, 7, appliance_frame)) return EXIT_FAILURE;
    ethernet.direct_activation = true;
    appliance_frame.nodes.front().interaction.enabled = false;
    if (approved_appliance_setting_control(ethernet_source, ethernet, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().interaction.enabled = true;
    appliance_frame.nodes.front().clip.width = 0;
    if (approved_appliance_setting_control(ethernet_source, ethernet, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().clip.width = 20;
    appliance_frame.nodes.front().bounds.x = 20;
    if (approved_appliance_setting_control(ethernet_source, ethernet, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "local_programs_select";
    if (visible_enabled_button(appliance_frame.nodes.front(), "local_programs_select")) return EXIT_FAILURE;
    appliance_frame.nodes.front().bounds.x = 19;
    if (!visible_enabled_button(appliance_frame.nodes.front(), "local_programs_select")) return EXIT_FAILURE;
    appliance_frame.nodes.front().bounds.x = 0;
    appliance_frame.nodes.front().id = "disable_login";
    screen.node_id = "disable_login";
    SettingWrite disable_login{"pi_login.disable", true, screen, true};
    constexpr auto login_source = "data/screens/src/shared/device-v1/responsive/raspberry-login.yaml";
    if (!approved_appliance_setting_control(login_source, disable_login, 7, appliance_frame) ||
        approved_appliance_setting_control(ethernet_source, disable_login, 7, appliance_frame)) return EXIT_FAILURE;
    disable_login.value = false;
    if (approved_appliance_setting_control(login_source, disable_login, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "save_login_password";
    screen.node_id = "save_login_password";
    SettingWrite login_password{"pi_login.password", "fixture-password", screen, true};
    if (!approved_appliance_setting_control(login_source, login_password, 7, appliance_frame) ||
        approved_appliance_setting_control(ethernet_source, login_password, 7, appliance_frame)) return EXIT_FAILURE;
    login_password.value = false;
    if (approved_appliance_setting_control(login_source, login_password, 7, appliance_frame)) return EXIT_FAILURE;

    constexpr auto touch_source = "data/screens/src/shared/device-v1/responsive/input-capabilities.yaml";
    for (const std::string layout : {"fr", "us"}) {
        screen.node_id = "pi_keyboard_layout_" + layout;
        appliance_frame.nodes.front().id = *screen.node_id;
        SettingWrite keyboard{"pi_keyboard.layout", layout, screen, true};
        if (!approved_appliance_setting_control(touch_source, keyboard, 7, appliance_frame) ||
            approved_appliance_setting_control(login_source, keyboard, 7, appliance_frame) ||
            approved_appliance_setting_control(touch_source, keyboard, 8, appliance_frame)) return EXIT_FAILURE;
        keyboard.direct_activation = false;
        if (approved_appliance_setting_control(touch_source, keyboard, 7, appliance_frame)) return EXIT_FAILURE;
        keyboard.direct_activation = true;
        for (const auto* other : {"us", "fr", "invalid"}) {
            keyboard.value = other;
            if (approved_appliance_setting_control(touch_source, keyboard, 7, appliance_frame) != (layout == other))
                return EXIT_FAILURE;
        }
    }
    appliance_frame.nodes.front().id = "pi_touch_remember";
    screen.node_id = "pi_touch_remember";
    SettingWrite remember_touch{"pi_touch.remember", true, screen, true};
    if (!approved_appliance_setting_control(touch_source, remember_touch, 7, appliance_frame) ||
        approved_appliance_setting_control(login_source, remember_touch, 7, appliance_frame) ||
        approved_appliance_setting_control(touch_source, remember_touch, 8, appliance_frame)) return EXIT_FAILURE;
    remember_touch.value = false;
    if (approved_appliance_setting_control(touch_source, remember_touch, 7, appliance_frame)) return EXIT_FAILURE;
    remember_touch.value = true; remember_touch.direct_activation = false;
    if (approved_appliance_setting_control(touch_source, remember_touch, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "pi_touch_scan";
    screen.node_id = "pi_touch_scan";
    SettingWrite scan_touch{"pi_touch.scan", true, screen, true};
    if (!approved_appliance_setting_control(touch_source, scan_touch, 7, appliance_frame) ||
        approved_appliance_setting_control(login_source, scan_touch, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "pi_touch_select_3";
    screen.node_id = "pi_touch_select_3";
    SettingWrite select_touch{"pi_touch.select", 3.0, screen, true};
    if (!approved_appliance_setting_control(touch_source, select_touch, 7, appliance_frame)) return EXIT_FAILURE;
    select_touch.value = 2.0;
    if (approved_appliance_setting_control(touch_source, select_touch, 7, appliance_frame)) return EXIT_FAILURE;
    select_touch.value = 32.0;
    if (approved_appliance_setting_control(touch_source, select_touch, 7, appliance_frame)) return EXIT_FAILURE;
    select_touch.value = 3.5;
    if (approved_appliance_setting_control(touch_source, select_touch, 7, appliance_frame)) return EXIT_FAILURE;

    constexpr auto wifi_source = "data/screens/src/shared/device-v1/responsive/wifi.yaml";
    appliance_frame.nodes.front().id = "wifi_connect";
    screen.node_id = "wifi_connect";
    SettingWrite wifi_connect{"network.connect", true, screen, true};
    if (!approved_appliance_setting_control(wifi_source, wifi_connect, 7, appliance_frame) ||
        approved_appliance_setting_control(login_source, wifi_connect, 7, appliance_frame)) return EXIT_FAILURE;
    wifi_connect.value = false;
    if (approved_appliance_setting_control(wifi_source, wifi_connect, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "wifi_disconnect";
    screen.node_id = "wifi_disconnect";
    SettingWrite wifi_disconnect{"network.disconnect", true, screen, true};
    if (!approved_appliance_setting_control(wifi_source, wifi_disconnect, 7, appliance_frame)) return EXIT_FAILURE;
    wifi_disconnect.direct_activation = false;
    if (approved_appliance_setting_control(wifi_source, wifi_disconnect, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "wifi_forget_saved";
    screen.node_id = "wifi_forget_saved";
    SettingWrite wifi_forget{"network.forget", true, screen, true};
    if (!approved_appliance_setting_control(wifi_source, wifi_forget, 7, appliance_frame) ||
        approved_appliance_setting_control(login_source, wifi_forget, 7, appliance_frame) ||
        approved_appliance_setting_control(wifi_source, wifi_forget, 8, appliance_frame)) return EXIT_FAILURE;
    wifi_forget.direct_activation = false;
    if (approved_appliance_setting_control(wifi_source, wifi_forget, 7, appliance_frame)) return EXIT_FAILURE;
    wifi_forget.direct_activation = true;
    wifi_forget.value = false;
    if (approved_appliance_setting_control(wifi_source, wifi_forget, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "wifi_enabled.hit";
    appliance_frame.nodes.front().kind = PrimitiveKind::button;
    screen.node_id = "wifi_enabled.hit";
    SettingWrite wifi_radio{"wifi.enabled", false, screen, true};
    if (!approved_appliance_setting_control(wifi_source, wifi_radio, 7, appliance_frame) ||
        approved_appliance_setting_control(login_source, wifi_radio, 7, appliance_frame) ||
        approved_appliance_setting_control(wifi_source, wifi_radio, 8, appliance_frame)) return EXIT_FAILURE;
    wifi_radio.origin.reset();
    if (approved_appliance_setting_control(wifi_source, wifi_radio, 7, appliance_frame)) return EXIT_FAILURE;
    wifi_radio.origin = screen;
    wifi_radio.direct_activation = false;
    if (approved_appliance_setting_control(wifi_source, wifi_radio, 7, appliance_frame)) return EXIT_FAILURE;
    wifi_radio.direct_activation = true;
    appliance_frame.nodes.front().id = "wifi_enabled";
    if (approved_appliance_setting_control(wifi_source, wifi_radio, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "wifi_enabled.hit";
    appliance_frame.nodes.front().kind = PrimitiveKind::toggle;
    if (approved_appliance_setting_control(wifi_source, wifi_radio, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().kind = PrimitiveKind::button;
    appliance_frame.nodes.front().interaction.enabled = false;
    if (approved_appliance_setting_control(wifi_source, wifi_radio, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().interaction.enabled = true;
    appliance_frame.nodes.front().kind = PrimitiveKind::button;

    constexpr auto profile_source = "data/screens/src/shared/device-v1/responsive/controller-profile.yaml";
    {
        const auto ports = describe_serial_ports([](const std::string& path) -> std::optional<SerialPortObservation> {
            if (path == "/dev/serial0" || path == "/dev/ttyAMA0") return SerialPortObservation{1, ""};
            if (path == "/dev/ttyACM2") return SerialPortObservation{2, "board-42"};
            if (path == "/dev/ttyUSB3") return SerialPortObservation{3, "bad\nserial"};
            return {};
        });
        if (!ports.endpoint.empty() || !ports.serial.empty() || ports.description != "/dev/serial0\n/dev/ttyACM2 · USB board-42\n/dev/ttyUSB3 · USB serial unavailable")
            return EXIT_FAILURE;
        if (describe_serial_ports([](const auto&) { return std::optional<SerialPortObservation>{}; }).description !=
            "No matching serial ports") return EXIT_FAILURE;
        const auto filtered = describe_serial_ports([](const std::string& path) {
            return std::optional<SerialPortObservation>{{path == "/dev/ttyUSB1" ? dev_t{2} : dev_t{1}, ""}};
        }, {1});
        if (filtered.description != "/dev/ttyUSB1" || !filtered.endpoint.empty()) return EXIT_FAILURE;
        const std::string alias = "/dev/serial/by-id/usb-Smoothie-board42-if00";
        const auto scan = [&](bool other, bool changed) {
            return describe_serial_ports([&](const std::string& path) -> std::optional<SerialPortObservation> {
                if (path == "/dev/ttyUSB1") return SerialPortObservation{2, "board42"};
                if (path == alias) return SerialPortObservation{2, changed ? "other" : "board42"};
                if (path == "/dev/ttyACM0" && other) return SerialPortObservation{3, ""};
                if (path == "/dev/ttyAMA0") return SerialPortObservation{4, ""};
                if (path == "/dev/serial/by-id/0") return SerialPortObservation{3, "board42"};
                return {};
            }, {}, {alias, "/dev/serial/by-id/0"});
        };
        const auto only = scan(false, false);
        if (only.endpoint != alias || only.serial != "board42" || only.description.find(alias) == std::string::npos)
            return EXIT_FAILURE;
        if (scan(false, true).endpoint != "/dev/ttyUSB1" || !scan(true, false).endpoint.empty()) return EXIT_FAILURE;
        dev_t index = 0;
        const auto many = describe_serial_ports([&](const auto&) {
            return std::optional<SerialPortObservation>{{++index, ""}};
        });
        if (index != 9 || !many.endpoint.empty() || many.description.find("More ports available") == std::string::npos) return EXIT_FAILURE;
    }
    appliance_frame.nodes.front().id = "profile_scan";
    screen.node_id = "profile_scan";
    SettingWrite scan{"controller_profile.scan", true, screen, true};
    if (!approved_appliance_setting_control(profile_source, scan, 7, appliance_frame) ||
        approved_appliance_setting_control(login_source, scan, 7, appliance_frame)) return EXIT_FAILURE;
    scan.value = false;
    if (approved_appliance_setting_control(profile_source, scan, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "profile_save";
    screen.node_id = "profile_save";
    SettingWrite profile_save{"controller_profile.save", "profile", screen, true};
    if (!approved_appliance_setting_control(profile_source, profile_save, 7, appliance_frame) ||
        approved_appliance_setting_control(login_source, profile_save, 7, appliance_frame)) return EXIT_FAILURE;
    profile_save.value = true;
    if (approved_appliance_setting_control(profile_source, profile_save, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "profile_connect";
    screen.node_id = "profile_connect";
    SettingWrite profile_connection{"controller_profile.connection", true, screen, true};
    if (!approved_appliance_setting_control(profile_source, profile_connection, 7, appliance_frame)) return EXIT_FAILURE;
    profile_connection.value = false;
    if (approved_appliance_setting_control(profile_source, profile_connection, 7, appliance_frame)) return EXIT_FAILURE;
    screen.node_id = "profile_disconnect";
    profile_connection.origin = screen;
    appliance_frame.nodes.front().id = "profile_disconnect";
    if (!approved_appliance_setting_control(profile_source, profile_connection, 7, appliance_frame)) return EXIT_FAILURE;

    for (const auto* id : {"profile_confirm_disconnect", "profile_confirm_connect", "profile_keep_connection"}) {
        screen.node_id = id;
        appliance_frame.nodes.front().id = id;
        const bool keep = screen.node_id == "profile_keep_connection";
        const bool action = screen.node_id != "profile_confirm_disconnect";
        SettingWrite approval{keep ? "controller_profile.keep" : "controller_profile.confirm", action, screen, true};
        if (!approved_appliance_setting_control(profile_source, approval, 7, appliance_frame) ||
            approved_appliance_setting_control(login_source, approval, 7, appliance_frame) ||
            approved_appliance_setting_control(profile_source, approval, 8, appliance_frame)) return EXIT_FAILURE;
        approval.value = !action;
        if (approved_appliance_setting_control(profile_source, approval, 7, appliance_frame)) return EXIT_FAILURE;
    }
    constexpr auto storage_source = "data/screens/src/shared/device-v1/responsive/pi-data-storage.yaml";
    appliance_frame.nodes.front().id = "pi_storage_refresh";
    screen.node_id = "pi_storage_refresh";
    SettingWrite storage_refresh{"pi_storage.refresh", true, screen, true};
    if (!approved_appliance_setting_control(storage_source, storage_refresh, 7, appliance_frame) ||
        approved_appliance_setting_control(profile_source, storage_refresh, 7, appliance_frame) ||
        approved_appliance_setting_control(storage_source, storage_refresh, 8, appliance_frame)) return EXIT_FAILURE;
    storage_refresh.value = false;
    if (approved_appliance_setting_control(storage_source, storage_refresh, 7, appliance_frame)) return EXIT_FAILURE;
    storage_refresh.value = true;
    storage_refresh.direct_activation = false;
    if (approved_appliance_setting_control(storage_source, storage_refresh, 7, appliance_frame)) return EXIT_FAILURE;

    screen.node_id = "shared_storage_recheck";
    appliance_frame.nodes.front().id = *screen.node_id;
    SettingWrite recheck{"storage.recheck", true, screen, true};
    constexpr auto recheck_source = "data/screens/src/shared/device-v1/responsive/storage.yaml";
    if (!approved_appliance_setting_control(recheck_source, recheck, 7, appliance_frame) ||
        approved_appliance_setting_control(storage_source, recheck, 7, appliance_frame)) return EXIT_FAILURE;
    recheck.value = false;
    if (approved_appliance_setting_control(recheck_source, recheck, 7, appliance_frame)) return EXIT_FAILURE;
    for (const std::string action : {"review", "install", "cancel"}) {
        screen.node_id = "pi_pack_" + action;
        appliance_frame.nodes.front().id = *screen.node_id;
        SettingWrite operation{"pi_pack." + action, true, screen, true};
        if (!approved_appliance_setting_control(recheck_source, operation, 7, appliance_frame) ||
            approved_appliance_setting_control(storage_source, operation, 7, appliance_frame) ||
            approved_appliance_setting_control(recheck_source, operation, 8, appliance_frame)) return EXIT_FAILURE;
        operation.direct_activation = false;
        if (approved_appliance_setting_control(recheck_source, operation, 7, appliance_frame)) return EXIT_FAILURE;
        operation.direct_activation = true;
        operation.value = false;
        if (approved_appliance_setting_control(recheck_source, operation, 7, appliance_frame)) return EXIT_FAILURE;
        operation.value = true;
        operation.key = action == "install" ? "pi_pack.review" : "pi_pack.install";
        if (approved_appliance_setting_control(recheck_source, operation, 7, appliance_frame)) return EXIT_FAILURE;
    }
    screen.node_id = "pi_diagnostics_refresh";
    appliance_frame.nodes.front().id = *screen.node_id;
    SettingWrite report{"pi_diagnostics.refresh", true, screen, true};
    constexpr auto report_source = "data/screens/src/shared/device-v1/responsive/pi-diagnostics.yaml";
    if (!approved_appliance_setting_control(report_source, report, 7, appliance_frame) ||
        approved_appliance_setting_control(storage_source, report, 7, appliance_frame)) return EXIT_FAILURE;
    report.direct_activation = false;
    if (approved_appliance_setting_control(report_source, report, 7, appliance_frame)) return EXIT_FAILURE;

    constexpr auto travel_source = "data/screens/src/shared/device-v1/responsive/pi-travel.yaml";
    for (const std::string action : {"review", "save", "refresh", "cancel"}) {
        appliance_frame.nodes.front().id = "pi_travel_" + action;
        screen.node_id = appliance_frame.nodes.front().id;
        SettingWrite travel{"pi_travel." + action, true, screen, true};
        if (action == "review" || action == "save") travel.value = "12";
        if (!approved_appliance_setting_control(travel_source, travel, 7, appliance_frame) ||
            approved_appliance_setting_control(profile_source, travel, 7, appliance_frame) ||
            approved_appliance_setting_control(travel_source, travel, 8, appliance_frame)) return EXIT_FAILURE;
        travel.direct_activation = false;
        if (approved_appliance_setting_control(travel_source, travel, 7, appliance_frame)) return EXIT_FAILURE;
    }

    constexpr auto hostname_source = "data/screens/src/shared/device-v1/responsive/pi-hostname.yaml";
    constexpr auto audio_source = "data/screens/src/shared/device-v1/responsive/pi-audio.yaml";
    screen.node_id = "pi_audio_apply";
    appliance_frame.nodes.front().id = *screen.node_id;
    SettingWrite audio_choice{"pi_audio.apply", "Speaker:1", screen, true};
    if (!approved_appliance_setting_control(audio_source, audio_choice, 7, appliance_frame) ||
        approved_appliance_setting_control(hostname_source, audio_choice, 7, appliance_frame)) return EXIT_FAILURE;
    audio_choice.value = "";
    if (approved_appliance_setting_control(audio_source, audio_choice, 7, appliance_frame)) return EXIT_FAILURE;
    constexpr auto first_source = "data/screens/src/shared/device-v1/responsive/pi-first-boot.yaml";
    for (const std::string family : {"cnc", "printer", "laser", "demo"}) {
        screen.node_id = "pi_first_" + family;
        appliance_frame.nodes.front().id = *screen.node_id;
        SettingWrite choice{"interface.select", "sd:" + family, screen, true};
        const auto active = appliance_frame.screen_instance_id;
        if (!direct_interface_choice(choice, 7, appliance_frame, active) ||
            direct_interface_choice(choice, 8, appliance_frame, active) ||
            direct_interface_choice(choice, 7, appliance_frame, std::nullopt) ||
            direct_interface_choice(choice, 7, appliance_frame, *active + 1)) return EXIT_FAILURE;
        auto duplicate = appliance_frame;
        duplicate.nodes.push_back(appliance_frame.nodes.front());
        if (direct_interface_choice(choice, 7, duplicate, active)) return EXIT_FAILURE;
        choice.direct_activation = false;
        if (direct_interface_choice(choice, 7, appliance_frame, active)) return EXIT_FAILURE;
        choice.direct_activation = true;
        if (!approved_appliance_setting_control(first_source, choice, 7, appliance_frame) ||
            approved_appliance_setting_control(hostname_source, choice, 7, appliance_frame)) return EXIT_FAILURE;
        choice.value = family == "printer" ? "sd:cnc" : "sd:printer";
        if (approved_appliance_setting_control(first_source, choice, 7, appliance_frame)) return EXIT_FAILURE;
    }
    for (const std::string action : {"preview", "keep", "cancel"}) {
        constexpr auto orientation_source = "data/screens/src/shared/device-v1/responsive/pi-orientation.yaml";
        screen.node_id = "pi_orientation_" + action;
        appliance_frame.nodes.front().id = *screen.node_id;
        SettingWrite rotation{"pi_orientation." + action, true, screen, true};
        if (!approved_appliance_setting_control(orientation_source, rotation, 7, appliance_frame) ||
            approved_appliance_setting_control(profile_source, rotation, 7, appliance_frame)) return EXIT_FAILURE;
        rotation.value = false;
        if (approved_appliance_setting_control(orientation_source, rotation, 7, appliance_frame)) return EXIT_FAILURE;
        rotation.value = true;
        rotation.direct_activation = false;
        if (approved_appliance_setting_control(orientation_source, rotation, 7, appliance_frame)) return EXIT_FAILURE;
    }
    constexpr auto startup_source = "data/screens/src/shared/device-v1/responsive/pi-startup.yaml";
    for (const std::string action : {"panel", "desktop", "review", "exit", "check", "power_review", "poweroff"}) {
        screen.node_id = "pi_startup_" + action;
        appliance_frame.nodes.front().id = *screen.node_id;
        SettingWrite startup{"pi_startup." + action, true, screen, true};
        if (!approved_appliance_setting_control(startup_source, startup, 7, appliance_frame) ||
            approved_appliance_setting_control(hostname_source, startup, 7, appliance_frame)) return EXIT_FAILURE;
        startup.direct_activation = false;
        if (approved_appliance_setting_control(startup_source, startup, 7, appliance_frame)) return EXIT_FAILURE;
        startup.direct_activation = true;
        startup.value = false;
        if (approved_appliance_setting_control(startup_source, startup, 7, appliance_frame)) return EXIT_FAILURE;
    }
    constexpr auto zone_source = "data/screens/src/shared/device-v1/responsive/pi-zone.yaml";
    screen.node_id = "pi_zone_apply";
    appliance_frame.nodes.front().id = "pi_zone_apply";
    SettingWrite time_zone{"pi_zone.apply", "Europe/Paris", screen, true};
    if (!approved_appliance_setting_control(zone_source, time_zone, 7, appliance_frame) ||
        approved_appliance_setting_control(hostname_source, time_zone, 7, appliance_frame)) return EXIT_FAILURE;
    time_zone.value = "../not-a-zone";
    if (approved_appliance_setting_control(zone_source, time_zone, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "pi_hostname_apply";
    screen.node_id = "pi_hostname_apply";
    SettingWrite hostname_apply{"pi_hostname.apply", "panel-1", screen, true};
    if (!valid_pi_hostname("A") || !valid_pi_hostname("a--1") ||
        !valid_pi_hostname("12345678901234567890123456789012")) return EXIT_FAILURE;
    if (!approved_appliance_setting_control(hostname_source, hostname_apply, 7, appliance_frame) ||
        approved_appliance_setting_control(storage_source, hostname_apply, 7, appliance_frame) ||
        approved_appliance_setting_control(hostname_source, hostname_apply, 8, appliance_frame)) return EXIT_FAILURE;
    for (const auto* invalid : {"", "-panel", "panel-", "panel_name", "panel.example", "é", "123456789012345678901234567890123"}) {
        hostname_apply.value = invalid;
        if (valid_pi_hostname(invalid) || approved_appliance_setting_control(hostname_source, hostname_apply, 7, appliance_frame)) return EXIT_FAILURE;
    }
    hostname_apply.value = "panel-1";
    hostname_apply.direct_activation = false;
    if (approved_appliance_setting_control(hostname_source, hostname_apply, 7, appliance_frame)) return EXIT_FAILURE;
    appliance_frame.nodes.front().id = "pi_hostname_check";
    screen.node_id = "pi_hostname_check";
    SettingWrite hostname_check{"pi_hostname.check", true, screen, true};
    if (!approved_appliance_setting_control(hostname_source, hostname_check, 7, appliance_frame)) return EXIT_FAILURE;
    hostname_check.value = false;
    if (approved_appliance_setting_control(hostname_source, hostname_check, 7, appliance_frame)) return EXIT_FAILURE;

    screen.node_id = "start";
    MachineRequestEffect activated{{7, 1}, {}, screen, true};
    if (!operator_activation(activated, 42) ||
        operator_activation(activated, std::nullopt) ||
        operator_activation(activated, 43))
        return EXIT_FAILURE;
    activated.direct_activation = false;
    if (operator_activation(activated, 42)) return EXIT_FAILURE;
    activated.direct_activation = true;
    activated.origin.service = Origin::Service::plugin;
    if (operator_activation(activated, 42)) return EXIT_FAILURE;
    activated.origin = screen;
    activated.origin.plugin_id = "fixture";
    if (operator_activation(activated, 42)) return EXIT_FAILURE;
    activated.origin = screen;
    activated.origin.screen_instance_id = 0;
    if (operator_activation(activated, 0)) return EXIT_FAILURE;
    activated.origin = screen;
    activated.key.session_id = 8;
    if (operator_activation(activated, 42)) return EXIT_FAILURE;

    MachineRequestEffect pause{{7, 2}, {}, screen, true};
    pause.intent.kind = Kind::job_pause;
    pause.origin.node_id = "operator_pause";
    RenderFrame frame;
    frame.screen_instance_id = 42;
    RenderNode button;
    button.id = "operator_pause";
    button.kind = PrimitiveKind::button;
    button.text = "Pause";
    button.a11y.label = button.text;
    ScreenDefinition trusted;
    auto control = [&](const char* id, Kind kind, const char* text, const char* label) {
        NodeDefinition node;
        node.id = id;
        node.kind = PrimitiveKind::button;
        node.text = text;
        node.a11y.label = label;
        Action action;
        action.kind = Action::Kind::machine_request;
        action.intent.kind = kind;
        node.events["activate"].push_back(action);
        trusted.root.children.push_back(node);
    };
    control("operator_pause", Kind::job_pause, "Pause", "Pause");
    control("operator_pause_observed", Kind::job_pause, "Pause", "Pause");
    control("operator_stop", Kind::stop, "Stop", "Send stop now");
    for (auto id : {"n9", "n10"}) control(id, Kind::job_cancel, "Cancel job now", "Cancel job now");
    const OperatorPresentations approved(trusted);
    auto check_control = [&](std::string_view path, const MachineRequestEffect& request, const RenderFrame& page) {
        return approved_operator_control(path, request, page, &approved);
    };
    button.interaction.enabled = true;
    button.clip.width = button.clip.height = 20;
    button.bounds.width = button.bounds.height = 20;
    frame.nodes.push_back(button);
    constexpr auto job_screen = "data/screens/src/printer/job.yaml";
    {
        if (approved_operator_control(job_screen, pause, frame, nullptr)) return EXIT_FAILURE;
        auto local = frame;
        local.nodes.front().text = "Pausar";
        local.nodes.front().a11y.label = "Pausar";
        if (check_control(job_screen, pause, local)) return EXIT_FAILURE;
        auto translated = trusted;
        translated.root.children.front().text = "Pausar";
        translated.root.children.front().a11y.label.reset();
        const OperatorPresentations localized(translated);
        if (!approved_operator_control(job_screen, pause, local, &localized)) return EXIT_FAILURE;
        translated.root.children.front().events["activate"].front().intent.kind = Kind::job_resume;
        const OperatorPresentations wrong_action(translated);
        if (approved_operator_control(job_screen, pause, local, &wrong_action)) return EXIT_FAILURE;
    }
    {
        using State = MachineSnapshot::ConnectionState;
        RenderFrame alarm;
        auto setup = button;
        setup.id = "~alarm.setup";
        setup.text = "Configuration";
        auto retry = button;
        retry.id = "~alarm.home";
        retry.text = "Reconnecter";
        alarm.nodes = {setup, retry};
        if (!disconnected_alarm_controls(alarm, State::error) ||
            disconnected_alarm_controls(alarm, State::connected)) return EXIT_FAILURE;
        alarm.nodes.push_back(setup);
        if (disconnected_alarm_controls(alarm, State::disconnected)) return EXIT_FAILURE;
        alarm.nodes.back().id = "~alarm.unlock";
        if (disconnected_alarm_controls(alarm, State::disconnected)) return EXIT_FAILURE;
        alarm.nodes.pop_back();
        alarm.nodes.front().clip.width = 0;
        if (disconnected_alarm_controls(alarm, State::disconnected)) return EXIT_FAILURE;
        alarm.nodes.front() = setup;
        alarm.nodes.back().interaction.enabled = false;
        if (disconnected_alarm_controls(alarm, State::disconnected)) return EXIT_FAILURE;
    }
    {
        constexpr auto discovery = "data/screens/src/shared/machine-v1/connection/discovery.yaml";
        auto read = pause;
        read.intent.kind = Kind::query;
        read.intent.query_kind = "machine_config";
        auto page = frame;
        for (const auto* id : {"n6", "n7"}) {
            read.origin.node_id = id;
            page.nodes.front().id = id;
            if (!check_control(discovery, read, page) ||
                check_control(job_screen, read, page)) return EXIT_FAILURE;
        }
        read.intent.path = "/sd/other";
        if (check_control(discovery, read, page)) return EXIT_FAILURE;
        read.intent.path.clear();
        page.nodes.front().interaction.enabled = false;
        if (check_control(discovery, read, page)) return EXIT_FAILURE;
    }
    {
        constexpr auto confirm = "data/screens/src/shared/machine-v1/common/cancel-confirm.yaml";
        auto cancel = pause;
        cancel.intent.kind = Kind::job_cancel;
        cancel.intent.path = "/sd/part.nc";
        auto dialog = frame;
        for (const auto* id : {"n9", "n10"}) {
            cancel.origin.node_id = id;
            dialog.nodes.front().id = id;
            dialog.nodes.front().text = "Cancel job now";
            dialog.nodes.front().a11y.label = "Cancel job now";
            if (!check_control(confirm, cancel, dialog) ||
                check_control(job_screen, cancel, dialog)) return EXIT_FAILURE;
        }
        dialog.nodes.push_back(dialog.nodes.front());
        if (check_control(confirm, cancel, dialog)) return EXIT_FAILURE;
        MachineSessionAccess access(7);
        bool current = true;
        auto grant = access.issue_cancel(cancel.key, cancel.origin, cancel.intent, 100, 25, [&] { return current; });
        if (!grant || !access.authorize(*grant, cancel.origin, cancel.intent, 101).value.allowed ||
            access.authorize(*grant, cancel.origin, cancel.intent, 125).value.allowed) return EXIT_FAILURE;
        auto wrong = cancel.intent;
        wrong.kind = Kind::job_select;
        if (access.authorize(*grant, cancel.origin, wrong, 102).value.allowed) return EXIT_FAILURE;
        wrong = cancel.intent;
        wrong.path = "/sd/other.nc";
        if (access.authorize(*grant, cancel.origin, wrong, 102).value.allowed) return EXIT_FAILURE;
        wrong = cancel.intent;
        wrong.text = "extra";
        if (approved_cancel_intent(wrong) || access.authorize(*grant, cancel.origin, wrong, 103).value.allowed)
            return EXIT_FAILURE;
        current = false;
        if (access.authorize(*grant, cancel.origin, cancel.intent, 104).value.allowed) return EXIT_FAILURE;
        cancel.intent.path = "/sd/parts/part one.nc";
        if (!approved_cancel_intent(cancel.intent)) return EXIT_FAILURE;
        for (const auto* path : {"", "part.nc", "/sd/", "/sd/..", "/sd/../job", "/sd/a\nb", "/sd/a//b", "/sd/a/"}) {
            cancel.intent.path = path;
            if (approved_cancel_intent(cancel.intent)) return EXIT_FAILURE;
        }
    }
    if (!check_control(job_screen, pause, frame) ||
        !check_control("data/screens/src/printer/run-printer.yaml", pause, frame) ||
        check_control("data/screens/src/printer/run-cnc.yaml", pause, frame))
        return EXIT_FAILURE;
    frame.nodes.push_back(button);
    if (check_control(job_screen, pause, frame)) return EXIT_FAILURE;
    frame.nodes.pop_back();
    frame.nodes.front().bounds.x = 20;
    if (check_control(job_screen, pause, frame)) return EXIT_FAILURE;
    frame.nodes.front().bounds.x = 0;
    pause.origin.node_id = "operator_pause_observed";
    frame.nodes.front().id = "operator_pause_observed";
    if (!check_control(job_screen, pause, frame) ||
        !check_control("data/screens/src/printer/run-printer.yaml", pause, frame))
        return EXIT_FAILURE;
    pause.origin.node_id = "n29";
    frame.nodes.front().id = "n29";
    if (check_control(job_screen, pause, frame)) return EXIT_FAILURE;
    pause.origin.node_id = button.id;
    frame.nodes.front().id = button.id;
    pause.intent.path = "unexpected.nc";
    if (check_control(job_screen, pause, frame)) return EXIT_FAILURE;
    pause.intent.path.clear();
    pause.intent.absolute_target = AbsoluteMoveTarget{10, 20, 0, 0, 7, 1};
    if (check_control(job_screen, pause, frame)) return EXIT_FAILURE;
    pause.intent.absolute_target.reset();
    auto absolute = pause;
    absolute.intent.kind = Kind::move_absolute_xy;
    absolute.intent.absolute_target = AbsoluteMoveTarget{10, 20, 0, 0, 7, 1};
    absolute.intent.feed_rate = 100;
    if (check_control(job_screen, absolute, frame)) return EXIT_FAILURE;
    for (const auto& origin : {platform, screen, plugin}) {
        const auto decision = access.authorize(access.grant(), origin, absolute.intent, 100);
        if (!decision.ok || decision.value.allowed) return EXIT_FAILURE;
    }
    frame.nodes.front().text = "Refresh";
    if (check_control(job_screen, pause, frame)) return EXIT_FAILURE;
    frame.nodes.front().text = "Pause";
    frame.screen_instance_id = 43;
    if (check_control(job_screen, pause, frame)) return EXIT_FAILURE;

    {
        MachineSessionAccess timed(7);
        int checks = 0;
        const auto grant = timed.issue_pause(pause.key, pause.origin, pause.intent, 100, 25,
                                              [&] { ++checks; return true; });
        if (!grant || timed.authorize(*grant, pause.origin, pause.intent, 99).value.allowed ||
            !timed.authorize(*grant, pause.origin, pause.intent, 124).value.allowed ||
            timed.authorize(*grant, pause.origin, pause.intent, 125).value.allowed ||
            checks != 1) return EXIT_FAILURE;
        if (timed.issue_pause({7, 9}, pause.origin, pause.intent, UINT64_MAX - 10, 25))
            return EXIT_FAILURE;
    }
    {
        MachineSessionAccess selection_access(7);
        auto origin = pause.origin;
        origin.node_id = "local_programs_select";
        const auto grant = selection_access.issue_selection({7, 1}, origin, "part.nc", 100, [] { return true; });
        MachineIntent select;
        select.kind = MachineIntent::Kind::job_select;
        select.path = "part.nc";
        if (!grant || !selection_access.authorize(*grant, origin, select, 101).value.allowed) return EXIT_FAILURE;
        select.path = "other.nc";
        if (selection_access.authorize(*grant, origin, select, 101).value.allowed) return EXIT_FAILURE;
        for (auto extra : {0, 1, 2}) {
            MachineIntent intent;
            if (extra == 0) intent.prefix = "unexpected";
            if (extra == 1) intent.probe_sample = true;
            if (extra == 2) intent.selection = ProbeSelection{};
            intent.kind = MachineIntent::Kind::job_pause;
            if (approved_pause_intent(intent)) return EXIT_FAILURE;
            intent.kind = MachineIntent::Kind::stop;
            if (approved_stop_intent(intent)) return EXIT_FAILURE;
            intent.kind = MachineIntent::Kind::job_select;
            intent.path = "part.nc";
            if (selection_access.authorize(*grant, origin, intent, 101).value.allowed) return EXIT_FAILURE;
        }
    }
    MachineSessionAccess session_access(7);
    const auto pause_grant = session_access.issue_pause(pause.key, pause.origin, pause.intent, 100);
    if (!pause_grant || session_access.issue_pause({7, 3}, pause.origin, pause.intent, 200))
        return EXIT_FAILURE;
    auto pause_decision = session_access.authorize(*pause_grant, pause.origin, pause.intent, 200);
    if (!pause_decision.ok || !pause_decision.value.allowed || pause_decision.value.expires_at != 600)
        return EXIT_FAILURE;
    const auto absolute_decision = session_access.authorize(*pause_grant, pause.origin, absolute.intent, 200);
    if (!absolute_decision.ok || absolute_decision.value.allowed) return EXIT_FAILURE;
    Origin other_control = pause.origin;
    other_control.node_id = "n28";
    if (session_access.authorize(*pause_grant, other_control, pause.intent, 200).value.allowed)
        return EXIT_FAILURE;
    session_access.revoke(pause.key);
    if (session_access.authorize(*pause_grant, pause.origin, pause.intent, 200).value.allowed ||
        session_access.issue_pause(pause.key, pause.origin, pause.intent, 200))
        return EXIT_FAILURE;
    bool still_current = true;
    const auto shorter = session_access.issue_pause({7, 3}, pause.origin, pause.intent, 300, 100,
                                                    [&] { return still_current; });
    if (!shorter || session_access.authorize(*shorter, pause.origin, pause.intent, 301).value.expires_at != 400)
        return EXIT_FAILURE;
    still_current = false;
    if (session_access.authorize(*shorter, pause.origin, pause.intent, 302).value.allowed)
        return EXIT_FAILURE;

    MachineRequestEffect stop{{7, 4}, {}, screen, true};
    stop.intent.kind = Kind::stop;
    stop.origin.node_id = "operator_stop";
    for (int conflict = 0; conflict < 7; ++conflict) {
        auto invalid = stop.origin;
        switch (conflict) {
            case 0: invalid.screen_instance_id = 0; break;
            case 1: invalid.screen_instance_id.reset(); break;
            case 2: invalid.plugin_id = "plugin"; break;
            case 3: invalid.service = Origin::Service::platform; break;
            case 4: invalid.session_id = 8; break;
            case 5: invalid.node_id = ""; break;
            case 6: invalid.node_id.reset(); break;
        }
        MachineSessionAccess access(7);
        if (access.issue_stop(stop.key, invalid, stop.intent, 350)) return EXIT_FAILURE;
        if (conflict < 5) invalid.node_id = "operator_pause";
        if (access.issue_pause(pause.key, invalid, pause.intent, 350)) return EXIT_FAILURE;
        if (conflict < 5) invalid.node_id = "local_programs_select";
        if (access.issue_selection({7, 5}, invalid, "part.nc", 350, [] { return true; }))
            return EXIT_FAILURE;
        if (!access.issue_stop(stop.key, stop.origin, stop.intent, 350)) return EXIT_FAILURE;
    }
    RenderFrame stop_frame;
    stop_frame.screen_instance_id = 42;
    RenderNode stop_button;
    stop_button.id = "operator_stop";
    stop_button.kind = PrimitiveKind::button;
    stop_button.text = "Stop";
    stop_button.a11y.label = "Send stop now";
    stop_button.interaction.enabled = true;
    stop_button.clip.width = stop_button.clip.height = 20;
    stop_button.bounds.width = stop_button.bounds.height = 20;
    stop_frame.nodes.push_back(stop_button);
    constexpr auto stop_screen = "data/screens/src/shared/machine-v1/common/stop.yaml";
    if (!check_control(stop_screen, stop, stop_frame) ||
        check_control(job_screen, stop, stop_frame)) return EXIT_FAILURE;
    stop_frame.nodes.push_back(stop_button);
    stop_frame.nodes.back().bounds.y = 20;
    if (check_control(stop_screen, stop, stop_frame)) return EXIT_FAILURE;
    stop_frame.nodes.pop_back();
    stop_frame.nodes.front().bounds.y = 20;
    if (check_control(stop_screen, stop, stop_frame)) return EXIT_FAILURE;
    stop_frame.nodes.front().bounds.y = 0;
    stop.intent.text = "unexpected";
    if (check_control(stop_screen, stop, stop_frame)) return EXIT_FAILURE;
    stop.intent.text.clear();
    if (session_access.issue_pause(stop.key, stop.origin, stop.intent, 350) ||
        session_access.issue_stop(stop.key, pause.origin, pause.intent, 350)) return EXIT_FAILURE;
    stop_frame.nodes.front().a11y.label = "Start";
    if (check_control(stop_screen, stop, stop_frame)) return EXIT_FAILURE;
    stop_frame.nodes.front().a11y.label = "Send stop now";
    still_current = true;
    const auto stop_grant = session_access.issue_stop(stop.key, stop.origin, stop.intent, 350);
    if (!stop_grant || !session_access.authorize(*stop_grant, stop.origin, stop.intent, 351).value.allowed ||
        session_access.authorize(*shorter, pause.origin, pause.intent, 351).value.allowed ||
        session_access.authorize(*stop_grant, stop.origin, pause.intent, 351).value.allowed ||
        session_access.authorize(*stop_grant, pause.origin, stop.intent, 351).value.allowed)
        return EXIT_FAILURE;
    if (session_access.authorize(*stop_grant, stop.origin, stop.intent, 850).value.allowed)
        return EXIT_FAILURE;
    session_access.revoke(stop.key);
    if (session_access.authorize(*stop_grant, stop.origin, stop.intent, 352).value.allowed ||
        session_access.issue_stop(stop.key, stop.origin, stop.intent, 352)) return EXIT_FAILURE;

    auto allowed = [&](Kind kind, const Origin& origin, HostGrantRef grant) {
        MachineIntent intent;
        intent.kind = kind;
        auto result = access.authorize(grant, origin, intent, 1);
        return result.ok && result.value.allowed;
    };

    const auto grant = access.grant();
    if (!allowed(Kind::connect, platform, grant) ||
        !allowed(Kind::disconnect, platform, grant) ||
        !allowed(Kind::refresh_status, screen, grant) ||
        !allowed(Kind::query, screen, grant) ||
        !allowed(Kind::job_list, screen, grant) ||
        allowed(Kind::connect, screen, grant) ||
        allowed(Kind::query, plugin, grant) ||
        allowed(Kind::query, screen, {8, grant.token}) ||
        allowed(Kind::query, screen, {7, "wrong-grant"}))
        return EXIT_FAILURE;

    for (Kind mutation : {Kind::console_command, Kind::unlock, Kind::jog, Kind::home,
                          Kind::set_output, Kind::job_start, Kind::job_resume,
                          Kind::job_cancel, Kind::stop}) {
        if (allowed(mutation, screen, grant) || allowed(mutation, platform, grant))
            return EXIT_FAILURE;
    }
}
