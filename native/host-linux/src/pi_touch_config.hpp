#pragma once

#include "../input/evdev_input.hpp"
#include "pi_settings_record.hpp"

namespace smoothie_control::linux_host {
// An absent record leaves touch discovery unconfigured. Invalid records are
// replaced only after an explicit operator selection; unknown versions remain untouched.
class PiTouchConfig {
    enum class State { blocked, repairable, writable };
    PiSettingsRecord record_{1100, "pi-touch-device"};
    State state_ = State::blocked;
public:
    Result<std::optional<TouchIdentity>> load(const std::string& state_dir);
    Result<TouchIdentity> save(const std::string& state_dir, const TouchIdentity& identity,
                               bool replace_invalid = false);
};
}
