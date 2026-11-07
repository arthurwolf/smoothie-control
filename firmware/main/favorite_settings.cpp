// Favorites presentation commands stay on the scheduler. Only immutable,
// validated candidates cross into the storage worker; renderers never save.
#include "composition.hpp"
namespace smoothie_control::platform {
JsonValue Application::favorite_settings_view()const{
    JsonValue::Object result;
    if(favorite_editor_&&favorite_save_){
        const auto view=favorite_editor_->view(favorite_save_->displayed());
        if(view.ok)result=std::get<JsonValue::Object>(view.value.data);
    }
    result["available"]=bool(favorite_editor_&&favorite_save_&&!stopping_);
    result["busy"]=favorite_save_&&favorite_save_->busy();
    result["status"]=favorite_settings_status_;
    preference_targets_view(result);
    return result;
}
Status Application::favorite_settings_write(const SettingWrite& write){
    if(!favorite_editor_||!favorite_save_)return Status::failure("favorites_unavailable","Favorite preferences could not be loaded");
    if(favorite_save_->busy())return Status::failure("favorites_busy","Wait until the current save finishes");
    const auto field=write.key.substr(10);
    const auto& current=favorite_save_->displayed();
    if(field=="select"){
        const auto* id=std::get_if<std::string>(&write.value.data);
        return id?favorite_editor_->select(current,*id):Status::failure("favorites_invalid","Choose a favorite");
    }
    if(field=="add"){
        const auto* confirmed=std::get_if<bool>(&write.value.data);
        if(!confirmed||!*confirmed)return Status::failure("favorites_invalid","Add requires true");
        const auto status=favorite_editor_->add(current);
        if(status.ok())favorite_settings_status_="Enter a label and destination; saved favorites unchanged";
        return status;
    }
    Result<FavoriteConfiguration> candidate;
    uint64_t debounce=0;
    if(field=="up"||field=="down"||field=="remove"){
        const auto* confirmed=std::get_if<bool>(&write.value.data);
        if(!confirmed||!*confirmed)return Status::failure("favorites_invalid","Favorite command requires true");
        candidate=field=="remove"?favorite_editor_->remove(current):favorite_editor_->move(current,field=="up"?-1:1);
        if(!candidate.ok)return Status::failure(candidate.error.code,candidate.error.message);
    }else{
        const auto staged=favorite_editor_->field(field,write.value);
        if(!staged.ok())return staged;
        candidate=favorite_editor_->candidate(current);
        if(!candidate.ok){favorite_settings_status_="Complete valid favorite details; saved favorites unchanged";return {};}
        for(const auto& entry:candidate.value.entries){
            const auto previous=std::find_if(current.entries.begin(),current.entries.end(),[&](const auto& saved){return saved.id==entry.id;});
            if(previous!=current.entries.end()&&encode_gesture_action(previous->action)==encode_gesture_action(entry.action))continue;
            const auto target=validate_preference_target(entry.action);
            if(!target.ok()){favorite_settings_status_=target.message;return {};}
        }
        if(field!="kind")debounce=600;
    }
    const auto staged=favorite_save_->stage(candidate.value,now_ms(),debounce);
    if(staged.ok()){
        if(field!="up"&&field!="down"&&field!="remove"){
            const auto accepted=favorite_editor_->accept_staged(candidate.value);
            if(!accepted.ok())return accepted;
        }
        favorite_settings_status_="Waiting to save";
    }
    return staged;
}
void Application::favorite_settings_turn(uint64_t now){
    if(!favorite_save_||!storage_worker_.available())return;
    const auto request=favorite_save_->begin(now);if(!request)return;
    favorite_settings_status_="Saving";settings_publish_pending_=true;
    // Preserve the selected identity across successful publication, including
    // the transition from an unsaved new draft to a persisted favorite.
    std::string selected;
    const auto view=favorite_editor_->view(request->configuration);
    if(view.ok)selected=std::get<std::string>(std::get<JsonValue::Object>(view.value.data).at("selected_id").data);
    const auto operation=key();
    auto completion=[this,generation=request->generation,operation,selected](Status status){
        enqueue(AdminFinished{[this,generation,selected](AdminResult result){
            const auto status=result.result.ok?Status{}:Status::failure(result.result.error.code,result.result.error.message);
            if(favorite_save_&&favorite_save_->finish(generation,status)){
                favorite_configuration_=favorite_save_->active();
                if(!favorite_configuration_.entries.empty()){
                    const auto chosen=favorite_editor_->select(favorite_configuration_,selected);
                    if(!chosen.ok())favorite_editor_->select(favorite_configuration_,favorite_configuration_.entries.front().id);
                }
                favorite_settings_status_="Saved";
                enqueue(CoreEvent{now_ms(),CoreGesture{GestureAction{},gesture_configuration_,favorite_configuration_}},false);
            }else favorite_settings_status_="Save failed; previous favorites remain active: "+status.message;
            settings_publish_pending_=true;
        },{operation,"favorite_preferences",status.ok()?Result<JsonValue>::success(JsonValue{}):
            Result<JsonValue>::failure(sc_error(status.code,status.message))}});
    };
    auto op=std::make_shared<Operation>(OperationId{operation.session_id,operation.request_id},now+30000);
    if(!storage_work(op,[this,request,completion]{
        auto status=GesturePreferences(settings_).write_favorites(request->configuration);
        if(status.ok()){
            FavoriteConfiguration readback;status=GesturePreferences(settings_).read_favorites(readback);
            if(status.ok()){
                const auto wanted=encode_favorite_configuration(request->configuration),actual=encode_favorite_configuration(readback);
                if(!wanted.ok||!actual.ok||wanted.value!=actual.value)status=Status::failure("favorites_readback","Saved favorite readback differs");
            }
        }
        completion(status);
    },[completion]{completion(Status::failure("resource_limit","Favorite save allocation failed"));}))
        completion(Status::failure("resource_limit","Favorite storage worker unavailable"));
}
} // namespace smoothie_control::platform
