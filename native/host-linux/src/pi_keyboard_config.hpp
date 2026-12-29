#pragma once

#include "pi_settings_record.hpp"

namespace smoothie_control::linux_host {
class PiKeyboardConfig {
    PiSettingsRecord record_{3, "pi-keyboard-layout"};
    bool writable_ = false;
public:
    // An absent record leaves the installation's configured default in effect.
    Result<std::optional<std::string>> load(const std::string& state_dir);
    Result<std::string> save(const std::string& state_dir, const std::string& layout);
};
}
