#include "sc_platform/gesture_editor.hpp"
#include <algorithm>
#include <set>

namespace smoothie_control::platform {
GesturePreferenceEditor::GesturePreferenceEditor(bool has_back,std::map<PressButton,std::string> buttons)
    :has_back_(has_back),buttons_(std::move(buttons)){
    if(!buttons_->count(button_))for(const auto& button:*buttons_)if(button.second.empty()){button_=button.first;break;}
}
std::string GesturePreferenceEditor::unavailable_reason()const{
    if(!buttons_)return {};
    const auto found=buttons_->find(button_);
    return found==buttons_->end()?"This physical button is not attached":found->second;
}
Status GesturePreferenceEditor::select(const std::string& button,const std::string& gesture){
    // Reuse the contract decoder so authoring and device editing accept exactly
    // the same role names and reject single presses or unknown gestures.
    JsonValue document=JsonValue::Object{{"version",1.0},{"long_ms",650.0},{"gap_ms",300.0},
        {"bindings",JsonValue::Object{{button,JsonValue::Object{{gesture,JsonValue::Object{{"kind","none"}}}}}}}};
    const auto decoded=decode_gesture_configuration(document);
    if(!decoded.ok)return Status::failure(decoded.error.code,decoded.error.message);
    const auto& selected=*decoded.value.bindings.begin();
    button_=selected.first;gesture_=selected.second.begin()->first;action_draft_.reset();return {};
}
Result<GestureConfiguration> GesturePreferenceEditor::edit(const GestureConfiguration& current,const std::string& field,const JsonValue& value)const{
    using Output=Result<GestureConfiguration>;
    // Validate even reset requests: unsupported future profiles require explicit
    // recovery rather than an editor silently replacing them with old defaults.
    auto original=encode_gesture_configuration(current);
    if(!original.ok)return Output::failure(original.error);
    auto candidate=current;
    if(field=="binding"){
        const auto reason=unavailable_reason();if(!reason.empty())return Output::failure(sc_error("gesture_unavailable",reason));
        const auto action=decode_gesture_action(value);
        if(!action.ok)return Output::failure(action.error);
        candidate.bindings[button_][gesture_]=action.value;
    }else if(field=="defaults"){
        const auto confirmed=std::get_if<bool>(&value.data);
        if(!confirmed||!*confirmed)return Output::failure(sc_error("gesture_settings_invalid","Defaults reset requires true"));
        candidate=GestureConfiguration{};candidate.bindings=default_gesture_bindings(has_back_);
    }else if(field=="long_ms"||field=="gap_ms"){
        const auto number=std::get_if<double>(&value.data);
        if(!number)return Output::failure(sc_error("gesture_settings_invalid","Gesture timing must be a number"));
        if(field=="long_ms")candidate.timing.long_ms=*number;else candidate.timing.gap_ms=*number;
    }else return Output::failure(sc_error("gesture_settings_invalid","Unknown gesture editor field"));
    const auto validated=encode_gesture_configuration(candidate);
    return validated.ok?Output::success(std::move(candidate)):Output::failure(validated.error);
}
GestureAction GesturePreferenceEditor::selected_action(const GestureConfiguration& configuration)const{
    auto bindings=default_gesture_bindings(has_back_);
    for(const auto& button:configuration.bindings)for(const auto& binding:button.second)
        bindings[button.first][binding.first]=binding.second;
    GestureAction action;
    const auto button=bindings.find(button_);
    if(button!=bindings.end()){
        const auto binding=button->second.find(gesture_);
        if(binding!=button->second.end())action=binding->second;
    }
    return action;
}
Status GesturePreferenceEditor::choose_action(const GestureConfiguration& configuration,const std::string& kind){
    const auto reason=unavailable_reason();if(!reason.empty())return Status::failure("gesture_unavailable",reason);
    const auto valid=encode_gesture_configuration(configuration);
    if(!valid.ok)return Status::failure(valid.error.code,valid.error.message);
    const auto catalogue=gesture_action_catalogue();
    for(std::size_t index=0;index<catalogue.size();++index){
        const auto& row=std::get<JsonValue::Object>(catalogue[index].data);
        if(row.at("key")!=JsonValue(kind))continue;
        auto action=selected_action(configuration);
        if(std::size_t(action.kind)!=index){action=GestureAction{};action.kind=GestureAction::Kind(index);}
        action_draft_=std::get<JsonValue::Object>(encode_gesture_action(action).data);
        return {};
    }
    return Status::failure("gesture_settings_invalid","Unknown gesture action");
}
Status GesturePreferenceEditor::action_parameter(const GestureConfiguration& current,const std::string& field,const JsonValue& value){
    const auto reason=unavailable_reason();if(!reason.empty())return Status::failure("gesture_unavailable",reason);
    // A selected persisted binding already has visible parameters, even when
    // the user has not changed its action kind in this editing session.
    if(!action_draft_){
        const auto valid=encode_gesture_configuration(current);
        if(!valid.ok)return Status::failure(valid.error.code,valid.error.message);
        action_draft_=std::get<JsonValue::Object>(encode_gesture_action(selected_action(current)).data);
    }
    if(!action_draft_||!action_draft_->count(field)||
       (field!="path"&&field!="macro_id"&&field!="levels"&&field!="value"&&field!="values"))
        return Status::failure("gesture_settings_invalid","Parameter does not belong to the selected action");
    auto candidate=*action_draft_;candidate[field]=value;
    const auto valid=decode_gesture_action(JsonValue(candidate));
    // Clearing a destination/identifier is a useful intermediate edit. Keep it
    // visible, but action_candidate still rejects it until complete and valid.
    const auto text=std::get_if<std::string>(&value.data);
    const bool incomplete=(field=="path"||field=="macro_id")&&text&&text->empty();
    if(!valid.ok&&!incomplete)return Status::failure(valid.error.code,valid.error.message);
    action_draft_=std::move(candidate);return {};
}
Result<GestureConfiguration> GesturePreferenceEditor::action_candidate(const GestureConfiguration& configuration)const{
    if(!action_draft_)return Result<GestureConfiguration>::failure(sc_error("gesture_settings_invalid","Choose an action first"));
    return edit(configuration,"binding",JsonValue(*action_draft_));
}
Result<JsonValue> GesturePreferenceEditor::view(const GestureConfiguration& configuration)const{
    auto projection=configuration;
    // Populate unassigned extras for attached controls without persisting them.
    if(buttons_)for(const auto& button:*buttons_)for(const auto gesture:{PressGesture::long_press,PressGesture::double_click,PressGesture::triple}){
        const auto defaults=default_gesture_bindings(has_back_);
        auto& bindings=projection.bindings[button.first];
        if(!bindings.count(gesture)){
            const auto main=defaults.find(button.first);
            bindings[gesture]=main!=defaults.end()?main->second.at(gesture):GestureAction{};
        }
    }
    auto rows=describe_gesture_bindings(projection,has_back_);
    if(!rows.ok)return Result<JsonValue>::failure(rows.error);
    if(buttons_){
        std::set<std::string> visible;
        for(const auto& button:*buttons_)for(const auto gesture:{PressGesture::long_press,PressGesture::double_click,PressGesture::triple})visible.insert(gesture_binding_key(button.first,gesture));
        for(const auto& button:configuration.bindings)for(const auto& binding:button.second)visible.insert(gesture_binding_key(button.first,binding.first));
        auto& entries=rows.value;
        entries.erase(std::remove_if(entries.begin(),entries.end(),[&](const JsonValue& row){return !visible.count(std::get<std::string>(std::get<JsonValue::Object>(row.data).at("key").data));}),entries.end());
    }
    auto parameters=action_draft_?JsonValue(*action_draft_):encode_gesture_action(selected_action(configuration));
    const auto& fields=std::get<JsonValue::Object>(parameters.data);
    return Result<JsonValue>::success(JsonValue::Object{
        {"selected_slot",gesture_binding_key(button_,gesture_)},
        {"selected_available",unavailable_reason().empty()},{"capability_status",unavailable_reason()},
        {"selected_action",fields.at("kind")},{"action_parameters",std::move(parameters)},
        {"slot_entries",rows.value},{"action_entries",gesture_action_catalogue()},
        {"long_ms",configuration.timing.long_ms},{"gap_ms",configuration.timing.gap_ms}});
}
} // namespace smoothie_control::platform
