#pragma once

#include "pi_travel.hpp"
#include <array>

namespace smoothie_control::linux_host {

// The panel edits one row per configured axis. Never accept identity, units,
// axis letters or a coordinate frame supplied by a screen as profile metadata.
using TravelDraft = std::map<std::string, std::array<std::string, 3>>;

inline bool travel_decimal(std::string_view value) {
    if (value.empty() || value.size() > 18) return false;
    if (value.front() == '-') value.remove_prefix(1);
    if (value.empty() || value.front() == '.' || value.back() == '.') return false;
    const auto point = value.find('.');
    if (point != value.npos && (value.size() - point > 7 || value.find('.', point + 1) != value.npos))
        return false;
    return value.find_first_not_of("0123456789.") == value.npos;
}

inline Result<Bytes> encode_travel_draft(const SavedMachineProfile& saved, const TravelDraft& draft) {
    auto reject = [](const char* reason) {
        return Result<Bytes>::failure(sc_error("invalid_pi_travel", reason));
    };
    const auto& profile = saved.config.profile;
    if (draft.empty() || draft.size() != profile.axis_map.size())
        return reject("Enter limits for every configured axis");
    if (saved.expected_usb_serial.has_value() == saved.expected_installation_id.has_value())
        return reject("Set a controller identity first");
    const auto& identity = saved.expected_usb_serial ? *saved.expected_usb_serial : *saved.expected_installation_id;
    std::string document = "version: 1\nframe: machine\ngeneration: ";
    document += profile.firmware_generation == MachineProfile::Generation::v1 ? "v1" : "v2";
    document += saved.expected_usb_serial ? "\nusb_serial: \"" : "\ninstallation_id: \"";
    for (unsigned char c : identity) {
        if (c < 32 || c == 127) return reject("Invalid controller identity");
        if (c == '"' || c == '\\') document += '\\';
        document += static_cast<char>(c);
    }
    document += "\"\n";
    if (profile.firmware_version) {
        if (!valid_firmware_version(*profile.firmware_version)) return reject("Invalid firmware version");
        document += "firmware_version: \"";
        for (char c : *profile.firmware_version) {
            if (c == '"' || c == '\\') document += '\\';
            document += c;
        }
        document += "\"\n";
    }
    document += "axes:\n";
    for (const auto& [id, letter] : profile.axis_map) {
        const auto row = draft.find(id);
        const auto unit = profile.units.find(id);
        if (row == draft.end() || unit == profile.units.end() || letter.size() != 1 ||
            std::string_view("XYZABC").find(letter) == std::string_view::npos ||
            (unit->second != "mm" && unit->second != "degree"))
            return reject("Review controller axes and units");
        const auto& [low, high, feed] = row->second;
        if (!travel_decimal(low) || !travel_decimal(high) || !travel_decimal(feed))
            return reject("Enter decimal values with up to six decimal places");
        document += "  " + letter + ": {unit: " + unit->second + ", min: " + low +
                    ", max: " + high + ", max_feed_rate: " + feed + "}\n";
    }
    Bytes bytes(document.begin(), document.end());
    const auto checked = decode_pi_travel(bytes, saved);
    if (!checked.ok) return Result<Bytes>::failure(checked.error);
    return Result<Bytes>::success(std::move(bytes));
}

} // namespace smoothie_control::linux_host
