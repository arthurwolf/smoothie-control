#include "sc_platform/gesture_preferences.hpp"
#include <algorithm>
#include <set>
namespace smoothie_control::platform {
Status FavoritePreferenceEditor::add(const FavoriteConfiguration& current){
    const auto valid=encode_favorite_configuration(current);
    if(!valid.ok)return Status::failure(valid.error.code,valid.error.message);
    if(current.entries.size()>=32)return Status::failure("favorites_invalid","Favorites limit reached");
    unsigned index=1;
    for(;;++index){
        const auto id="favorite-"+std::to_string(index);bool used=false;
        for(const auto& entry:current.entries)if(entry.id==id)used=true;
        if(used)continue;
        FavoriteEntry entry;entry.id=id;entry.label="Favorite "+std::to_string(index);
        entry.action.kind=GestureAction::Kind::open_screen;
        draft_=std::move(entry);staged_entry_.reset();adding_=true;return {};
    }
}
Status FavoritePreferenceEditor::select(const FavoriteConfiguration& current,const std::string& id){
    for(const auto& entry:current.entries)if(entry.id==id){draft_=entry;staged_entry_.reset();adding_=false;return {};}
    return Status::failure("favorites_invalid","Favorite no longer exists");
}
Status FavoritePreferenceEditor::field(const std::string& key,const JsonValue& value){
    const auto text=std::get_if<std::string>(&value.data);
    if(!draft_||!text)return Status::failure("favorites_invalid","Choose a favorite and enter text");
    if(key=="label")draft_->label=*text;
    else if(key=="kind"){
        if(*text!="open_screen"&&*text!="run_macro")return Status::failure("favorites_invalid","Unsupported favorite action");
        const auto kind=*text=="open_screen"?GestureAction::Kind::open_screen:GestureAction::Kind::run_macro;
        if(draft_->action.kind!=kind){draft_->action=GestureAction{};draft_->action.kind=kind;}
    }else if(key=="path"&&draft_->action.kind==GestureAction::Kind::open_screen)draft_->action.path=*text;
    else if(key=="macro_id"&&draft_->action.kind==GestureAction::Kind::run_macro)draft_->action.macro_id=*text;
    else return Status::failure("favorites_invalid","Field does not belong to this favorite");
    return {};
}
Result<FavoriteConfiguration> FavoritePreferenceEditor::candidate(const FavoriteConfiguration& current)const{
    using Output=Result<FavoriteConfiguration>;
    if(!draft_)return Output::failure(sc_error("favorites_invalid","Choose a favorite"));
    auto next=current;bool found=false;
    for(auto& entry:next.entries)if(entry.id==draft_->id){
        if(adding_){
            FavoriteConfiguration singleton;singleton.entries.push_back(entry);
            const auto encoded=encode_favorite_configuration(singleton);
            if(!staged_entry_||!encoded.ok||encoded.value!=*staged_entry_)
                return Output::failure(sc_error("favorites_conflict","Favorite identity already exists"));
        }
        entry=*draft_;found=true;
    }
    if(!found&&!adding_)return Output::failure(sc_error("favorites_conflict","Favorite was removed"));
    if(!found)next.entries.push_back(*draft_);
    const auto valid=encode_favorite_configuration(next);
    return valid.ok?Output::success(std::move(next)):Output::failure(valid.error);
}
Status FavoritePreferenceEditor::accept_staged(const FavoriteConfiguration& configuration){
    const auto valid=encode_favorite_configuration(configuration);
    if(!valid.ok||!draft_)return Status::failure("favorites_invalid","No valid favorite draft was staged");
    const auto entry=std::find_if(configuration.entries.begin(),configuration.entries.end(),[&](const auto& value){return value.id==draft_->id;});
    if(entry==configuration.entries.end())return Status::failure("favorites_conflict","Staged favorite is missing");
    FavoriteConfiguration selected,expected;selected.entries.push_back(*entry);expected.entries.push_back(*draft_);
    const auto actual=encode_favorite_configuration(selected),wanted=encode_favorite_configuration(expected);
    if(!actual.ok||!wanted.ok||actual.value!=wanted.value)return Status::failure("favorites_conflict","Staged favorite differs from its draft");
    staged_entry_=actual.value;return {};
}
Result<FavoriteConfiguration> FavoritePreferenceEditor::move(const FavoriteConfiguration& current,int delta)const{
    using Output=Result<FavoriteConfiguration>;
    if(!draft_||(delta!=-1&&delta!=1))return Output::failure(sc_error("favorites_invalid","Choose an adjacent position"));
    auto next=current;
    for(std::size_t index=0;index<next.entries.size();++index)if(next.entries[index].id==draft_->id){
        const auto target=static_cast<int>(index)+delta;
        if(target<0||target>=static_cast<int>(next.entries.size()))return Output::failure(sc_error("favorites_invalid","Favorite is already at the edge"));
        std::swap(next.entries[index],next.entries[static_cast<std::size_t>(target)]);
        const auto valid=encode_favorite_configuration(next);
        return valid.ok?Output::success(std::move(next)):Output::failure(valid.error);
    }
    return Output::failure(sc_error("favorites_conflict","Favorite was removed"));
}
Result<FavoriteConfiguration> FavoritePreferenceEditor::remove(const FavoriteConfiguration& current){
    using Output=Result<FavoriteConfiguration>;
    if(!draft_)return Output::failure(sc_error("favorites_invalid","Choose a favorite"));
    auto next=current;
    for(auto entry=next.entries.begin();entry!=next.entries.end();++entry)if(entry->id==draft_->id){
        next.entries.erase(entry);const auto valid=encode_favorite_configuration(next);
        if(valid.ok)draft_.reset();
        return valid.ok?Output::success(std::move(next)):Output::failure(valid.error);
    }
    return Output::failure(sc_error("favorites_conflict","Favorite was removed"));
}
Result<JsonValue> FavoritePreferenceEditor::view(const FavoriteConfiguration& current)const{
    const auto valid=encode_favorite_configuration(current);
    if(!valid.ok)return Result<JsonValue>::failure(valid.error);
    JsonValue::Array entries;
    for(const auto& entry:current.entries)entries.emplace_back(JsonValue::Object{{"key",entry.id},{"text",entry.label}});
    JsonValue::Object fields{{"entries",std::move(entries)},{"selected_id",""},{"label",""},{"kind","open_screen"},{"path",""},{"macro_id",""}};
    if(draft_){
        fields["selected_id"]=draft_->id;fields["label"]=draft_->label;
        fields["kind"]=draft_->action.kind==GestureAction::Kind::run_macro?"run_macro":"open_screen";
        fields["path"]=draft_->action.path;fields["macro_id"]=draft_->action.macro_id;
    }
    return Result<JsonValue>::success(std::move(fields));
}
namespace {
const char* record_key(ControlScheme scheme){
    switch(scheme){
        case ControlScheme::none:return "gestures_none";
        case ControlScheme::encoder:return "gestures_wheel";
        case ControlScheme::cross:return "gestures_cross";
        case ControlScheme::two_button:return "gestures_two";
    }
    return nullptr;
}
Status decode(const Bytes& document,GestureConfiguration& out){
    Limits limits;limits.max_document_bytes=16384;
    auto value=read_restricted_yaml(document,limits);
    if(!value.ok)return Status::failure("gesture_settings_invalid",value.error.message);
    auto decoded=decode_gesture_configuration(value.value);
    if(!decoded.ok)return Status::failure(decoded.error.code,decoded.error.message);
    out=std::move(decoded.value);return {};
}
}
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
Status GesturePreferences::read(ControlScheme scheme,GestureConfiguration& out,bool has_back){
    const auto key=record_key(scheme);if(!key)return Status::failure("gesture_scheme","Unknown control scheme");
    Bytes document;auto status=settings_.read(key,document);
    if(status.code=="settings_not_found"){
        GestureConfiguration defaults;
        if(scheme!=ControlScheme::none)defaults.bindings=default_gesture_bindings(scheme!=ControlScheme::two_button&&has_back);
        out=std::move(defaults);return {};
    }
    return status.ok()?decode(document,out):status;
}
Status GesturePreferences::write(ControlScheme scheme,const Bytes& document){
    const auto key=record_key(scheme);if(!key)return Status::failure("gesture_scheme","Unknown control scheme");
    GestureConfiguration parsed;auto valid=decode(document,parsed);if(!valid.ok())return valid;
    Bytes previous;auto status=settings_.read(key,previous);
    if(status.ok()){valid=decode(previous,parsed);if(!valid.ok())return valid;}
    else if(status.code!="settings_not_found")return status;
    // Settings owns the envelope checksum, commit and authoritative readback.
    return settings_.write(key,document);
}
Status GesturePreferences::write(ControlScheme scheme,const GestureConfiguration& configuration){
    auto encoded=encode_gesture_configuration(configuration);
    return encoded.ok?write(scheme,encoded.value):Status::failure(encoded.error.code,encoded.error.message);
}
Status GesturePreferences::write_favorites(const FavoriteConfiguration& configuration){
    auto encoded=encode_favorite_configuration(configuration);
    return encoded.ok?write_favorites(encoded.value):Status::failure(encoded.error.code,encoded.error.message);
}
Status GesturePreferences::read_favorites(FavoriteConfiguration& out){
    Bytes document;auto status=settings_.read("favorites_v1",document);
    if(status.code=="settings_not_found"){out=FavoriteConfiguration{};return {};}
    if(!status.ok())return status;
    Limits limits;limits.max_document_bytes=16384;auto value=read_restricted_yaml(document,limits);
    if(!value.ok)return Status::failure("favorites_invalid",value.error.message);
    auto decoded=decode_favorite_configuration(value.value);if(!decoded.ok)return Status::failure(decoded.error.code,decoded.error.message);
    out=std::move(decoded.value);return {};
}
Status GesturePreferences::write_favorites(const Bytes& document){
    Limits limits;limits.max_document_bytes=16384;auto value=read_restricted_yaml(document,limits);
    if(!value.ok)return Status::failure("favorites_invalid",value.error.message);
    const auto parsed=decode_favorite_configuration(value.value);if(!parsed.ok)return Status::failure(parsed.error.code,parsed.error.message);
    FavoriteConfiguration previous;const auto status=read_favorites(previous);if(!status.ok())return status;
    return settings_.write("favorites_v1",document);
}
}
