#pragma once

#include <smoothie_control/contracts.hpp>

namespace smoothie_control::linux_host {

struct SavedMachineProfile {
    MachineConfig config;
    std::optional<std::string> expected_usb_serial;
    std::optional<std::string> expected_installation_id = std::nullopt;

    bool enabled(const std::string& capability) const {
        const auto& flags = config.profile.capabilities;
        const auto found = flags.find(capability);
        return found != flags.end() && found->second;
    }
};

Result<SavedMachineProfile> decode_machine_profile(const Bytes& bytes);
Result<std::string> encode_machine_profile_form(std::string_view form);
Result<MachineConfig> make_read_only_machine_profile(std::string_view generation,
                                                      std::string_view transport,
                                                      std::string endpoint,
                                                      unsigned baud_rate = 115200);

} // namespace smoothie_control::linux_host
