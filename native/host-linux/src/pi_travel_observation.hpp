#pragma once

#include "pi_travel.hpp"

namespace smoothie_control::linux_host {

// Diagnostic only. Do not use a display snapshot as permission to move.
// Only machine coordinates in the same status report are comparable with
// travel limits. A work position or a retained coordinate cannot substitute.
inline std::string travel_position_diagnostic(const MachineSnapshot& snapshot,
                                               const MachineProfile& profile,
                                               const PiTravel& travel) {
    if (snapshot.connection_state != MachineSnapshot::ConnectionState::connected ||
        !snapshot.session_id || !snapshot.status_observed_at)
        return "Machine position unavailable";
    std::string missing, unreferenced, outside;
    for (const auto& [id, letter] : profile.axis_map) {
        const auto bounds = travel.machine_limits.find(id);
        const auto unit = profile.units.find(id);
        const auto position = snapshot.status_machine_axes.find(id);
        const auto homing = snapshot.homed.find(id);
        if (homing == snapshot.homed.end() || homing->second != "known_homed") unreferenced += letter;
        if (position == snapshot.status_machine_axes.end() || unit == profile.units.end() ||
            bounds == travel.machine_limits.end() || !bounds->second.min || !bounds->second.max ||
            position->second.observed_at != *snapshot.status_observed_at ||
            position->second.validity != Measurement::Validity::known ||
            position->second.unit != unit->second || !position->second.value ||
            !std::isfinite(*position->second.value)) {
            missing += letter;
            continue;
        }
        if (*position->second.value < *bounds->second.min || *position->second.value > *bounds->second.max)
            outside += letter;
    }
    if (profile.axis_map.empty()) return "No axes configured";
    std::string report;
    auto append = [&](const std::string& label, const std::string& axes) {
        if (axes.empty()) return;
        if (!report.empty()) report += "\n";
        report += label + axes;
    };
    append("Outside saved limits: ", outside);
    append("No machine position: ", missing);
    append("Homing unconfirmed: ", unreferenced);
    return report.empty() ? "Last reported machine positions within saved limits" : report;
}
} // namespace smoothie_control::linux_host
