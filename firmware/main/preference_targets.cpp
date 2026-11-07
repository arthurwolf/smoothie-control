// Package reads belong to the storage worker. Settings expose inert validated
// choices; neither the catalogue nor its YAML consumers execute a destination.
#include "composition.hpp"
namespace smoothie_control::platform {
void Application::preference_targets_view(JsonValue::Object& view)const{
    const bool current=last_snapshot_.package_revision==std::optional<std::string>{preference_targets_revision_};
    view["destinations"]=current?preference_targets_.screens():JsonValue::Array{};
    view["macros"]=current?preference_targets_.macros():JsonValue::Array{};
    view["targets_status"]=current?preference_targets_status_:"Destinations have not been loaded for this interface";
}
Status Application::validate_preference_target(const GestureAction& action)const{
    using K=GestureAction::Kind;
    if(action.kind!=K::open_screen&&action.kind!=K::run_macro)return {};
    if(last_snapshot_.package_revision!=std::optional<std::string>{preference_targets_revision_})
        return Status::failure("targets_loading","Wait for this interface's destinations to load");
    const bool found=action.kind==K::open_screen?preference_targets_.contains_screen(action.path):preference_targets_.contains_macro(action.macro_id);
    if(found)return {};
    return Status::failure("target_unavailable",preference_targets_complete_?"Choose a validated destination or configured macro":"Destination catalogue is loading; saved preferences unchanged");
}
void Application::preference_targets_turn(uint64_t now){
    const auto screen=last_snapshot_.screen_id.value_or("");
    if((screen!="gesture_settings"&&screen!="favorite_settings")||preference_targets_busy_||!storage_worker_.available())return;
    const auto revision=last_snapshot_.package_revision.value_or("");
    const auto inventory=manifests_.find(revision);
    if(revision.empty()||inventory==manifests_.end())return;
    if(revision!=preference_targets_revision_){
        preference_targets_revision_=revision;preference_targets_={};
        preference_targets_index_=0;preference_targets_complete_=false;
    }
    if(preference_targets_complete_)return;
    const auto& files=inventory->second.files;
    if(preference_targets_index_>=files.size()){
        preference_targets_complete_=true;
        preference_targets_status_="Validated package choices. Macros run only where authored.";
        settings_publish_pending_=true;return;
    }
    const auto end=std::min(files.size(),preference_targets_index_+4);
    const std::vector<FileRecord> batch(files.begin()+preference_targets_index_,files.begin()+end);
    auto candidate=std::make_shared<PreferenceTargetCatalogue>(preference_targets_);
    const auto pinned=store_.pin(revision);
    if(!pinned.ok()){
        preference_targets_status_="Cannot read destinations: "+pinned.message;
        preference_targets_complete_=true;settings_publish_pending_=true;return;
    }
    preference_targets_busy_=true;preference_targets_status_="Loading validated package destinations";
    settings_publish_pending_=true;
    const auto operation=key();
    auto completion=[this,revision,end,candidate,operation](Status status){
        store_.release(revision);
        enqueue(AdminFinished{[this,revision,end,candidate,status](AdminResult){
            preference_targets_busy_=false;
            if(last_snapshot_.package_revision!=std::optional<std::string>{revision})return;
            if(status.ok()){
                preference_targets_=std::move(*candidate);preference_targets_index_=end;
            }else{
                preference_targets_complete_=true;preference_targets_status_="Destination read failed: "+status.message;
            }
            settings_publish_pending_=true;
        },{operation,"preference_targets",status.ok()?Result<JsonValue>::success(JsonValue{}):Result<JsonValue>::failure(sc_error(status.code,status.message))}});
    };
    const auto limits=runtime_configuration_.limits;const auto registry=runtime_configuration_.registry;
    auto op=std::make_shared<Operation>(OperationId{operation.session_id,operation.request_id},now+30000);
    if(!storage_work(op,[this,revision,batch,candidate,limits,registry,op,completion]{
        for(const auto& file:batch){
            const auto dot=file.path.rfind('.');
            if(dot==std::string::npos)continue;
            const auto suffix=file.path.substr(dot);
            if((suffix!=".yaml"&&suffix!=".yml")||file.byte_length>limits.max_document_bytes)continue;
            FileInfo info;
            const auto read=store_.inspect(revision,file.path,limits.max_document_bytes,true,info,op.get());
            if(!read.ok()){completion(read);return;}
            if(info.bytes!=file.byte_length||info.sha256!=file.sha256){completion(Status::failure("content_digest_mismatch","Pinned destination bytes changed"));return;}
            // Themes and other YAML documents are deliberately excluded by the
            // screen decoder. Invalid macros do not invalidate a valid screen.
            candidate->add(file.path,info.document,limits,registry);
        }
        completion({});
    },[completion]{completion(Status::failure("resource_limit","Destination read allocation failed"));}))
        completion(Status::failure("resource_limit","Destination read queue is full"));
}
}
