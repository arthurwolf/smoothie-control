#include "sc_platform/favorite_editor.hpp"
#include <algorithm>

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
} // namespace smoothie_control::platform
