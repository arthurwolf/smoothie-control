#pragma once

#include <string_view>

namespace smoothie_control {

struct InputAvailability {
    const char* setting;
    const char* capability;
    const char* method;
};

inline constexpr InputAvailability input_availability[] = {
    {"inputs.keyboard", "input_keyboard", "keyboard"},
    {"inputs.touch", "input_touch", "touch"},
    {"inputs.pointer", "input_pointer", "pointer"},
    {"inputs.buttons", "input_buttons", "buttons"},
    {"inputs.encoder", "input_encoder", "encoder"},
    {"inputs.joystick", "input_joystick", "joystick"},
    {"inputs.gamepad", "input_gamepad", "gamepad"},
};

constexpr const InputAvailability* input_availability_for(std::string_view capability) {
    for (const auto& input : input_availability)
        if (input.capability == capability) return &input;
    return nullptr;
}

constexpr bool valid_input_availability(std::string_view value) {
    return value == "auto" || value == "available" || value == "unavailable";
}

} // namespace smoothie_control
