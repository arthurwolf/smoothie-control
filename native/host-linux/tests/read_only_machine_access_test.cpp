#include "../src/read_only_machine_access.hpp"
#include "../src/screen_source_manifest.hpp"
#include "../src/operator_control_policy.hpp"

#include <cstdlib>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;

int main() {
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
    button.interaction.enabled = true;
    button.clip.width = button.clip.height = 20;
    frame.nodes.push_back(button);
    constexpr auto job_screen = "data/screens/src/printer/job.yaml";
    if (!approved_operator_control(job_screen, pause, frame) ||
        !approved_operator_control("data/screens/src/printer/run-printer.yaml", pause, frame) ||
        approved_operator_control("data/screens/src/printer/run-cnc.yaml", pause, frame))
        return EXIT_FAILURE;
    pause.origin.node_id = "operator_pause_observed";
    frame.nodes.front().id = "operator_pause_observed";
    if (!approved_operator_control(job_screen, pause, frame) ||
        !approved_operator_control("data/screens/src/printer/run-printer.yaml", pause, frame))
        return EXIT_FAILURE;
    pause.origin.node_id = "n29";
    frame.nodes.front().id = "n29";
    if (approved_operator_control(job_screen, pause, frame)) return EXIT_FAILURE;
    pause.origin.node_id = button.id;
    frame.nodes.front().id = button.id;
    pause.intent.path = "unexpected.nc";
    if (approved_operator_control(job_screen, pause, frame)) return EXIT_FAILURE;
    pause.intent.path.clear();
    pause.intent.absolute_target = AbsoluteMoveTarget{10, 20, 0, 0, 7, 1};
    if (approved_operator_control(job_screen, pause, frame)) return EXIT_FAILURE;
    pause.intent.absolute_target.reset();
    auto absolute = pause;
    absolute.intent.kind = Kind::move_absolute_xy;
    absolute.intent.absolute_target = AbsoluteMoveTarget{10, 20, 0, 0, 7, 1};
    absolute.intent.feed_rate = 100;
    if (approved_operator_control(job_screen, absolute, frame)) return EXIT_FAILURE;
    for (const auto& origin : {platform, screen, plugin}) {
        const auto decision = access.authorize(access.grant(), origin, absolute.intent, 100);
        if (!decision.ok || decision.value.allowed) return EXIT_FAILURE;
    }
    frame.nodes.front().text = "Refresh";
    if (approved_operator_control(job_screen, pause, frame)) return EXIT_FAILURE;
    frame.nodes.front().text = "Pause";
    frame.screen_instance_id = 43;
    if (approved_operator_control(job_screen, pause, frame)) return EXIT_FAILURE;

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
