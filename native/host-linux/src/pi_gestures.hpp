#pragma once
#include "pi_settings_record.hpp"
#include "sc_platform/gesture_editor.hpp"
#include "sc_platform/preference_targets.hpp"
#include <smoothie_control/press_recognizer.hpp>

namespace smoothie_control::linux_host {

class PiGestures {
    using Targets = platform::PreferenceTargetCatalogue;
    using Editor = platform::GesturePreferenceEditor;
    PiSettingsRecord record_{16384};
    GestureConfiguration saved_;
    Editor editor_{true, {{PressButton::enter, ""}, {PressButton::back, ""}}};
    PressRecognizer presses_;
    bool available_ = false, keyboard_ = false, testing_ = false;
    std::string status_ = "Special presses unavailable";
    std::optional<U32> screen_;
    double test_end_ = 0;
    bool changed_ = false;
public:
    void load(const std::string& directory, const std::string& id);
    JsonValue view(const Targets* targets) const;
    platform::Status write(const std::string& directory, const SettingWrite&, const Targets*, double now);
    const GestureConfiguration& saved() const { return saved_; }
    void keyboard(bool present);
    void cancel();
    bool changed() { bool result = changed_; changed_ = false; return result; }
    std::optional<GestureAction> input(U32 screen, double now, std::optional<ButtonTransition> edge = {});
};

} // namespace smoothie_control::linux_host
