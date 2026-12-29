#pragma once
#include "base.hpp"
#include <smoothie_control/core.hpp>

namespace smoothie_control::platform {
/** Scheduler-owned selection and pure validated edits. Persistence remains in
 * GesturePreferences; a rejected draft never changes the active input profile. */
class GesturePreferenceEditor {
    bool has_back_;
    std::optional<std::map<PressButton,std::string>> buttons_;
    std::string unavailable_reason() const;
    PressButton button_=PressButton::enter;
    PressGesture gesture_=PressGesture::long_press;
    // An incomplete action is an inert UI draft, never a persisted configuration.
    std::optional<JsonValue::Object> action_draft_;
    GestureAction selected_action(const GestureConfiguration&) const;
public:
    explicit GesturePreferenceEditor(bool has_back):has_back_(has_back){}
    GesturePreferenceEditor(bool has_back,std::map<PressButton,std::string> buttons);
    Status select(const std::string& button,const std::string& gesture);
    Result<GestureConfiguration> edit(const GestureConfiguration&,const std::string& field,const JsonValue&) const;
    /** Authoritative, inert fields consumed by the authored device settings screen. */
    Result<JsonValue> view(const GestureConfiguration&) const;
    Status choose_action(const GestureConfiguration&,const std::string& kind);
    Status action_parameter(const GestureConfiguration&,const std::string& field,const JsonValue&);
    Result<GestureConfiguration> action_candidate(const GestureConfiguration&) const;
    PressButton button() const{return button_;}
    PressGesture gesture() const{return gesture_;}
};
} // namespace smoothie_control::platform
