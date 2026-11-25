#pragma once

#include <algorithm>
#include <cmath>
#include <smoothie_control/contracts.hpp>
#include <string_view>

namespace smoothie_control::linux_host {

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
        freshness_ms == 0) return false;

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
    return value && *value == "Idle";
}

inline bool approved_pause_intent(const MachineIntent& intent) {
    return intent.kind == MachineIntent::Kind::job_pause &&
           intent.query_kind.empty() && intent.axis.empty() && intent.output_id.empty() &&
           intent.unit.empty() && intent.path.empty() && intent.text.empty() && intent.target.empty() &&
           intent.axes.empty() && intent.zero_axes.empty() && !intent.zero_axes_present &&
           intent.delta == 0 && intent.feed_rate == 0 && intent.value == 0 &&
           intent.percent == 0 && intent.tool == 0 && intent.index == 1;
}

// The source manifest check belongs to the caller. This policy approves
// specific shipped controls and their resolved, parameterless operation.
inline bool approved_operator_control(std::string_view source, const MachineRequestEffect& request,
                                      const RenderFrame& frame) {
    if (!approved_pause_intent(request.intent) || !request.origin.node_id ||
        request.origin.screen_instance_id != frame.screen_instance_id)
        return false;

    constexpr std::string_view prefix = "data/screens/src/";
    if (source.substr(0, prefix.size()) != prefix) return false;
    source.remove_prefix(prefix.size());
    const auto slash = source.find('/');
    if (slash == std::string_view::npos) return false;
    const auto family = source.substr(0, slash);
    const auto screen = source.substr(slash + 1);
    if (family != "cnc" && family != "printer" && family != "laser") return false;

    const auto& id = *request.origin.node_id;
    if (screen == "job.yaml") {
        if (id != "n28" && id != "n29") return false;
    } else {
        if ((family == "cnc" && screen != "run-cnc.yaml") ||
            (family == "printer" && screen != "run-printer.yaml") ||
            (family == "laser" && screen != "run-laser.yaml") ||
            (id != "n17" && id != "n18"))
            return false;
    }

    return std::any_of(frame.nodes.begin(), frame.nodes.end(), [&](const RenderNode& node) {
        return node.id == id && node.kind == PrimitiveKind::button && node.interaction.enabled &&
               node.text == "Pause" && node.clip.width > 0 && node.clip.height > 0;
    });
}

} // namespace smoothie_control::linux_host
