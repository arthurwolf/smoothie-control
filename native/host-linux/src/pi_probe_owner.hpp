#pragma once

#include <smoothie_control/contracts.hpp>
#include <cmath>
#include "controller_identity.hpp"

namespace smoothie_control::linux_host {

// Binding evidence is supplied by the machine worker after its identity check.
// Endpoint-only firmware matches are deliberately not a persistent owner.
struct ProbeControllerBinding {
    enum class Kind { usb_serial, installation_marker };
    Kind kind = Kind::usb_serial;
    std::string identity;
    std::string firmware_version;
    std::uint64_t verified_generation = 0;
    // Must refer to a controller-observed tool, not a retained host value.
    std::uint64_t tool_observed_generation = 0;
    bool verified = false;
};

inline std::optional<unsigned> probe_tool_index(const MachineSnapshot& snapshot) {
    if (!snapshot.tool || snapshot.tool->validity != Measurement::Validity::known || !snapshot.tool->value ||
        !snapshot.tool->observed_at || snapshot.tool->observed_at > snapshot.timestamp) return {};
    const double tool = *snapshot.tool->value;
    if (!std::isfinite(tool) || tool < 0 || tool > 255 || std::floor(tool) != tool) return {};
    return static_cast<unsigned>(tool);
}

// The portable service projects probe_cycle only with a qualified host
// observation port. Tool indexes alone may merely select an extruder.
inline bool probe_feedback_available(const MachineSnapshot& snapshot) {
    const auto enabled = [&](const char* name) {
        const auto found = snapshot.capabilities.find(name);
        return found != snapshot.capabilities.end() && found->second;
    };
    return snapshot.interface_profile.status == "ready" && snapshot.interface_profile.probe &&
           enabled("probe_search") && enabled("probe_cycle") && enabled("probe_qualified_only");
}

// All stamps use MachineSession's monotonic clock. A fresh status line is
// not a fresh tool reading. Both must postdate the verified handshake.
inline bool current_probe_tool(const MachineSnapshot& snapshot, unsigned expected_tool,
                               std::uint64_t verified_at, std::uint64_t now, std::uint64_t freshness_ms) {
    const auto fresh = [&](std::uint64_t observed) {
        return verified_at && observed > verified_at && observed <= snapshot.timestamp &&
               observed <= now && now - observed < freshness_ms;
    };
    return snapshot.connection_state == MachineSnapshot::ConnectionState::connected &&
        probe_feedback_available(snapshot) && snapshot.timestamp <= now &&
        snapshot.status_observed_at && fresh(*snapshot.status_observed_at) &&
        probe_tool_index(snapshot) == expected_tool && fresh(snapshot.tool->observed_at);
}

inline std::optional<std::string> probe_preference_identity(const MachineSnapshot& snapshot,
        const MachineProfile& profile, const ProbeControllerBinding& binding, std::uint64_t current_generation) {
    if (!binding.verified || !current_generation || binding.verified_generation != current_generation ||
        binding.tool_observed_generation != current_generation ||
        snapshot.connection_state != MachineSnapshot::ConnectionState::connected ||
        !probe_feedback_available(snapshot) ||
        profile.id.empty() || profile.id.size() > 256 || binding.identity.empty() || binding.identity.size() > 256 ||
        !valid_firmware_version(binding.firmware_version) ||
        (profile.firmware_version && *profile.firmware_version != binding.firmware_version) ||
        (profile.firmware_generation != MachineProfile::Generation::v1 &&
         profile.firmware_generation != MachineProfile::Generation::v2))
        return std::nullopt;
    if (binding.kind == ProbeControllerBinding::Kind::usb_serial) {
        if (profile.transport.kind != TransportConfig::Kind::serial || !valid_usb_identity(binding.identity))
            return std::nullopt;
    } else if (binding.kind != ProbeControllerBinding::Kind::installation_marker ||
               profile.transport.kind != TransportConfig::Kind::http ||
               profile.firmware_generation != MachineProfile::Generation::v2 ||
               !valid_installation_id(binding.identity)) return std::nullopt;
    const auto tool = probe_tool_index(snapshot);
    if (!tool) return std::nullopt;
    std::string identity = "probe-preferences:1:";
    const auto append = [&](const std::string& value) {
        identity += std::to_string(value.size()) + ":" + value;
    };
    append(profile.id);
    append(profile.firmware_generation == MachineProfile::Generation::v1 ? "v1" : "v2");
    append(binding.firmware_version);
    append(binding.kind == ProbeControllerBinding::Kind::usb_serial ? "usb" : "installation");
    append(binding.identity);
    append(std::to_string(*tool));
    return identity;
}
} // namespace smoothie_control::linux_host
