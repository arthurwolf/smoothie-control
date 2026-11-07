// Scheduler-owned device settings workflow. The YAML screen sends commands;
// the storage worker commits immutable requests and never mutates live inputs.
#include "composition.hpp"
#include <sstream>
namespace smoothie_control::platform {
namespace {
std::string text(const JsonValue& value){
    const auto* string=std::get_if<std::string>(&value.data);return string?*string:std::string{};
}
}
Status Application::apply_gesture_preferences(const GestureConfiguration& preferences){
    const auto configured=inputs_.configure_gestures(preferences,[this](GestureAction action){
        InputEvent wake;wake.kind=InputEvent::Kind::activate;wake.source=InputEvent::Source::button;wake.timestamp=now_ms();
        if(power_.input(wake)){inputs_.cancel_gestures();return true;}
        return enqueue(CoreEvent{now_ms(),CoreGesture{std::move(action),gesture_configuration_,favorite_configuration_}},false);
    });
    if(configured.ok())gesture_configuration_=preferences;
    return configured;
}
JsonValue Application::gesture_settings_view()const{
    JsonValue::Object result;
    if(gesture_editor_&&gesture_save_){
        const auto view=gesture_editor_->view(gesture_save_->displayed());
        if(view.ok){
            result=std::get<JsonValue::Object>(view.value.data);
            const auto& parameters=std::get<JsonValue::Object>(result.at("action_parameters").data);
            const auto values=parameters.find("values");
            if(values!=parameters.end())if(const auto* array=std::get_if<JsonValue::Array>(&values->second.data)){
                std::ostringstream display;display<<"[";bool first=true;
                for(const auto& value:*array){if(!first)display<<", ";first=false;display<<std::get<double>(value.data);}
                display<<"]";result["brightness_values"]=display.str();
            }
        }
    }
    result["available"]=bool(gesture_editor_&&gesture_save_&&!stopping_);
    result["busy"]=gesture_testing_||(gesture_save_&&gesture_save_->busy());
    result["status"]=gesture_settings_status_;
    result["profile_label"]=control_scheme_==ControlScheme::two_button?"Two buttons":
        control_scheme_==ControlScheme::encoder?"Wheel / encoder":control_scheme_==ControlScheme::cross?"Arrow keys":"No physical controls";
    preference_targets_view(result);
    return result;
}
Status Application::gesture_settings_write(const SettingWrite& write){
    if(!gesture_editor_||!gesture_save_)return Status::failure("gesture_settings_unavailable","No editable physical input profile");
    if(gesture_save_->busy()||gesture_testing_)return Status::failure("gesture_settings_busy","Finish the current save or test first");
    const auto field=write.key.substr(9);
    const auto& current=gesture_save_->displayed();
    if(field=="slot"){
        const auto slot=text(write.value);const auto separator=slot.find('-');
        if(separator==std::string::npos)return Status::failure("gesture_settings_invalid","Choose a button and press");
        return gesture_editor_->select(slot.substr(0,separator),slot.substr(separator+1));
    }
    if(field=="test"){
        const auto* confirmed=std::get_if<bool>(&write.value.data);
        if(!confirmed||!*confirmed)return Status::failure("gesture_settings_invalid","Test requires true");
        if(gesture_save_->pending())return Status::failure("gesture_settings_busy","Wait until pending preferences are saved");
        gesture_testing_=true;gesture_test_result_.reset();gesture_test_screen_=last_snapshot_.screen_instance_id;
        gesture_settings_status_="Press a physical button. Its action will not run.";
        inputs_.test_gestures([this](RecognizedPress press){if(!gesture_test_result_)gesture_test_result_=press;});
        return {};
    }
    Result<GestureConfiguration> candidate;
    uint64_t debounce=0;
    if(field=="action"||field.compare(0,10,"parameter.")==0){
        auto parameter=write.value;
        if(field=="parameter.values")if(const auto* source=std::get_if<std::string>(&parameter.data)){
            Limits limits;limits.max_document_bytes=512;
            const auto decoded=read_restricted_yaml(Bytes(source->begin(),source->end()),limits);
            if(!decoded.ok)return Status::failure(decoded.error.code,decoded.error.message);
            parameter=decoded.value;
        }
        const auto staged=field=="action"?gesture_editor_->choose_action(current,text(write.value)):
            gesture_editor_->action_parameter(current,field.substr(10),parameter);
        if(!staged.ok())return staged;
        candidate=gesture_editor_->action_candidate(current);
        if(!candidate.ok){gesture_settings_status_="Complete the action parameters; saved binding unchanged";return {};}
        const auto target=validate_preference_target(candidate.value.bindings.at(gesture_editor_->button()).at(gesture_editor_->gesture()));
        if(!target.ok()){gesture_settings_status_=target.message;return {};}
        if(field!="action")debounce=600;
    }else{
        candidate=gesture_editor_->edit(current,field,write.value);
        if(!candidate.ok)return Status::failure(candidate.error.code,candidate.error.message);
        if(field=="long_ms"||field=="gap_ms")debounce=600;
    }
    const auto staged=gesture_save_->stage(candidate.value,now_ms(),debounce);
    if(staged.ok()){
        if(field=="defaults"){
            const auto slot=gesture_binding_key(gesture_editor_->button(),gesture_editor_->gesture());
            const auto separator=slot.find('-');
            gesture_editor_->select(slot.substr(0,separator),slot.substr(separator+1));
        }
        gesture_settings_status_="Waiting to save";
    }
    return staged;
}
void Application::gesture_settings_turn(uint64_t now){
    // Remove the observer after Inputs::poll has returned, so a callback cannot
    // destroy itself. Screen changes cancel capture without executing a press.
    if(gesture_testing_&&(gesture_test_result_||gesture_test_screen_!=last_snapshot_.screen_instance_id)){
        inputs_.test_gestures({});gesture_testing_=false;
        if(gesture_test_result_){
            const auto press=*gesture_test_result_;
            gesture_settings_status_=gesture_binding_key(press.button,press.gesture);
            if(press.gesture==PressGesture::single)gesture_settings_status_="Single press recognized";
            gesture_settings_status_+=" — no action executed";
        }else gesture_settings_status_="Gesture test cancelled after leaving the screen";
        gesture_test_result_.reset();settings_publish_pending_=true;
    }
    if(!gesture_save_||!storage_worker_.available())return;
    const auto request=gesture_save_->begin(now);if(!request)return;
    gesture_settings_status_="Saving";settings_publish_pending_=true;
    const auto operation=key();const auto scheme=control_scheme_;
    auto completion=[this,generation=request->generation,operation](Status status){
        enqueue(AdminFinished{[this,generation](AdminResult result){
            const auto status=result.result.ok?Status{}:Status::failure(result.result.error.code,result.result.error.message);
            const bool committed=gesture_save_&&gesture_save_->finish(generation,status);
            if(committed){
                const auto applied=apply_gesture_preferences(gesture_save_->active());
                gesture_settings_status_=applied.ok()?"Saved":("Saved; input update failed: "+applied.message);
                // An inert gesture updates help/favorites metadata without
                // executing a configured command or waiting for a real press.
                if(applied.ok())enqueue(CoreEvent{now_ms(),CoreGesture{GestureAction{},gesture_configuration_,favorite_configuration_}},false);
            }else gesture_settings_status_="Save failed; previous bindings remain active: "+status.message;
            settings_publish_pending_=true;
        },{operation,"gesture_preferences",status.ok()?Result<JsonValue>::success(JsonValue{}):
            Result<JsonValue>::failure(sc_error(status.code,status.message))}});
    };
    auto op=std::make_shared<Operation>(OperationId{operation.session_id,operation.request_id},now+30000);
    if(!storage_work(op,[this,scheme,request,completion]{
        auto status=GesturePreferences(settings_).write(scheme,request->configuration);
        if(status.ok()){
            GestureConfiguration readback;status=GesturePreferences(settings_).read(scheme,readback);
            if(status.ok()){
                const auto wanted=encode_gesture_configuration(request->configuration),actual=encode_gesture_configuration(readback);
                if(!wanted.ok||!actual.ok||wanted.value!=actual.value)status=Status::failure("gesture_settings_readback","Saved profile readback differs");
            }
        }
        completion(status);
    },[completion]{completion(Status::failure("resource_limit","Gesture save allocation failed"));}))
        completion(Status::failure("resource_limit","Gesture storage worker unavailable"));
}
} // namespace smoothie_control::platform
