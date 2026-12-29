#pragma once

#include "machine_profile.hpp"
#include "controller_identity.hpp"
#include <smoothie_control/core.hpp>
#include <cmath>

namespace smoothie_control::linux_host {

// Keep travel separate from connection settings. Editing an endpoint must
// neither erase the record nor transfer it to a replacement controller.
struct PiTravel {
    std::map<std::string, AxisLimits> machine_limits;
};

template<class T>
inline const T* travel_field(const JsonValue::Object& object, const std::string& key) {
    auto it = object.find(key);
    return it == object.end() ? nullptr : std::get_if<T>(&it->second.data);
}

// Validate against configured identity only. Live identity, homing and fresh
// machine coordinates still have to be checked at command time.
inline Result<PiTravel> decode_pi_travel(const Bytes& bytes, const SavedMachineProfile& saved) {
    auto reject = [](const char* reason) {
        return Result<PiTravel>::failure(sc_error("invalid_pi_travel", reason));
    };
    Limits limits;
    limits.max_document_bytes = 4096;
    limits.max_nodes = 64;
    limits.max_depth = 4;
    limits.max_string_bytes = 256;
    auto parsed = read_restricted_yaml(bytes, limits, "travel.yaml");
    if (!parsed.ok) return Result<PiTravel>::failure(parsed.error);
    using Object = JsonValue::Object;
    auto root = std::get_if<Object>(&parsed.value.data);
    const auto& expected_version = saved.config.profile.firmware_version;
    if (!root || root->size() != (expected_version ? 6u : 5u))
        return reject("Travel record fields differ from the controller profile");
    if (expected_version) {
        const auto* reported = travel_field<std::string>(*root, "firmware_version");
        if (!reported || !valid_firmware_version(*reported) || *reported != *expected_version)
            return reject("Travel belongs to another firmware version");
    }
    auto version = travel_field<double>(*root, "version");
    auto frame = travel_field<std::string>(*root, "frame");
    auto generation = travel_field<std::string>(*root, "generation");
    auto axes = travel_field<Object>(*root, "axes");
    const auto& profile = saved.config.profile;
    using Generation = MachineProfile::Generation;
    if (!version || *version != 1 || !frame || *frame != "machine" || !axes ||
        axes->empty() || axes->size() != profile.axis_map.size())
        return reject("Expected machine travel version 1 for every configured axis");
    if (!generation || !((*generation == "v1" && profile.firmware_generation == Generation::v1) ||
                         (*generation == "v2" && profile.firmware_generation == Generation::v2)))
        return reject("Travel firmware generation differs from controller profile");
    if (saved.expected_usb_serial.has_value() == saved.expected_installation_id.has_value())
        return reject("Travel requires one configured controller identity");
    auto identity = travel_field<std::string>(*root, saved.expected_usb_serial ? "usb_serial" : "installation_id");
    const auto& expected = saved.expected_usb_serial ? *saved.expected_usb_serial : *saved.expected_installation_id;
    if (!identity || identity->empty() || *identity != expected)
        return reject("Travel belongs to another controller");
    if (!saved.enabled("query.homing"))
        return reject("Enable homing observation before configuring travel");
    PiTravel travel;
    for (const auto& [id, letter] : profile.axis_map) {
        auto axis = travel_field<Object>(*axes, letter);
        if (!axis || axis->size() != 4) return reject("Missing or incomplete axis travel");
        auto unit = travel_field<std::string>(*axis, "unit");
        auto low = travel_field<double>(*axis, "min");
        auto high = travel_field<double>(*axis, "max");
        auto feed = travel_field<double>(*axis, "max_feed_rate");
        auto configured = profile.units.find(id);
        if (!unit || configured == profile.units.end() || *unit != configured->second)
            return reject("Travel units differ from controller profile");
        if (!low || !high || !feed || !std::isfinite(*low) || !std::isfinite(*high) ||
            !std::isfinite(*feed) || *low >= *high || *low < -1e9 || *high > 1e9 ||
            *feed <= 0 || *feed > 1e9)
            return reject("Enter ordered travel bounds and a positive feed per minute");
        travel.machine_limits.emplace(id, AxisLimits{*low, *high, *feed});
    }
    return Result<PiTravel>::success(std::move(travel));
}

} // namespace smoothie_control::linux_host
