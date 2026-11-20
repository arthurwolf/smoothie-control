// Package reads belong to the storage worker. Settings expose inert validated
// choices; neither the catalogue nor its YAML consumers execute a destination.
#include "composition.hpp"
#include "sc_platform/builtin_content.hpp"
namespace smoothie_control::platform {
void Application::preference_targets_view(JsonValue::Object& view)const{
    const bool current=last_snapshot_.interface_id==std::optional<std::string>{preference_targets_revision_};
    view["destinations"]=current?preference_targets_.screens():JsonValue::Array{};
    view["macros"]=current?preference_targets_.macros():JsonValue::Array{};
    view["targets_status"]=current?preference_targets_status_:"Destinations have not been loaded for this interface";
}
Status Application::validate_preference_target(const GestureAction& action)const{
    using K=GestureAction::Kind;
    if(action.kind!=K::open_screen&&action.kind!=K::run_macro)return {};
    if(last_snapshot_.interface_id!=std::optional<std::string>{preference_targets_revision_})
        return Status::failure("targets_loading","Wait for this interface's destinations to load");
    const bool found=action.kind==K::open_screen?preference_targets_.contains_screen(action.path):preference_targets_.contains_macro(action.macro_id);
    if(found)return {};
    return Status::failure("target_unavailable",preference_targets_complete_?"Choose a validated destination or configured macro":"Destination catalogue is loading; saved preferences unchanged");
}
namespace {
// Every YAML document of a folder interface: its own folder, then the shared library as "shared/...".
// Bounded breadth-first walk; deeper than 8 levels or more than max paths fails closed.
Status list_folder_documents(const ContentFiles& files,const ContentPath& base,const std::string& prefix,size_t max,
                             std::vector<std::string>& paths){
    std::vector<std::pair<std::string,unsigned>> pending{{"",0}};
    while(!pending.empty()){
        const auto [relative,depth]=pending.back();pending.pop_back();
        std::vector<DirectoryEntry> listing;
        const auto status=files.list({base.root,base.relative+(relative.empty()?"":"/"+relative)},256,listing);
        if(!status.ok())return relative.empty()&&status.code=="content_not_found"?Status{}:status;
        for(const auto& item:listing){
            if(item.name.empty()||item.name[0]=='.')continue;
            const auto child=relative.empty()?item.name:relative+"/"+item.name;
            if(item.is_directory){
                if(depth>=8)return Status::failure("resource_limit","Interface folder nesting exceeds 8 levels");
                pending.push_back({child,depth+1});
                continue;
            }
            const auto dot=child.rfind('.');
            if(dot==std::string::npos)continue;
            const auto suffix=child.substr(dot);
            if(suffix!=".yaml"&&suffix!=".yml")continue;
            if(paths.size()>=max)return Status::failure("resource_limit","Interface has too many YAML documents");
            paths.push_back(prefix+child);
        }
    }
    return {};
}
}
void Application::preference_targets_turn(uint64_t now){
    const auto screen=last_snapshot_.screen_id.value_or("");
    if((screen!="gesture_settings"&&screen!="favorite_settings")||preference_targets_busy_||!storage_worker_.available())return;
    const auto revision=last_snapshot_.interface_id.value_or("");
    if(revision.empty()||!metadata_.count(revision))return;
    if(revision!=preference_targets_revision_){
        preference_targets_revision_=revision;preference_targets_={};
        preference_targets_index_=0;preference_targets_complete_=false;
        preference_target_paths_.reset();
    }
    if(preference_targets_complete_)return;
    const auto operation=key();
    if(!preference_target_paths_){
        {
            // Interfaces have no inventory: list their documents on the storage worker.
            preference_targets_busy_=true;preference_targets_status_="Listing interface destinations";
            settings_publish_pending_=true;
            auto op=std::make_shared<Operation>(OperationId{operation.session_id,operation.request_id},now+30000);
            auto finish=[this,revision,operation](Status status,std::vector<std::string> paths){
                enqueue(AdminFinished{[this,revision,status,paths=std::move(paths)](AdminResult)mutable{
                    preference_targets_busy_=false;
                    if(preference_targets_revision_!=revision)return;
                    if(status.ok())preference_target_paths_=std::move(paths);
                    else{preference_targets_complete_=true;preference_targets_status_="Cannot list destinations: "+status.message;}
                    settings_publish_pending_=true;
                },{operation,"preference_targets",Result<JsonValue>::success(JsonValue{})}});
            };
            if(!storage_work(op,[this,revision,finish]{
                std::vector<std::string> paths;
                Status status;
                if(revision==kBuiltinInterfaceId)status=list_builtin_files(512,paths);
                else if(const auto parsed=parse_interface_id(revision);parsed&&files_){
                    const std::string src(content_layout::kSourcePrefix);
                    status=list_folder_documents(*files_,{parsed->first,src+parsed->second},"",512,paths);
                    if(status.ok())status=list_folder_documents(*files_,{parsed->first,src+"shared"},"shared/",512,paths);
                }else status=Status::failure("storage_unavailable","Interface files are unavailable");
                finish(status,std::move(paths));
            },[finish]{finish(Status::failure("resource_limit","Destination listing allocation failed"),{});}))
                finish(Status::failure("resource_limit","Destination listing queue is full"),{});
            return;
        }
    }
    const auto& files=*preference_target_paths_;
    if(preference_targets_index_>=files.size()){
        preference_targets_complete_=true;
        preference_targets_status_="Validated interface choices. Macros run only where authored.";
        settings_publish_pending_=true;return;
    }
    const auto end=std::min(files.size(),preference_targets_index_+4);
    std::vector<InterfaceRead> batch;
    for(size_t i=preference_targets_index_;i<end;++i){
        const auto& path=files[i];
        const auto dot=path.rfind('.');
        if(dot==std::string::npos)continue;
        const auto suffix=path.substr(dot);
        if(suffix!=".yaml"&&suffix!=".yml")continue;
        ScError refused;
        if(auto prepared=prepare_read(revision,path,refused))batch.push_back(std::move(*prepared));
    }
    auto candidate=std::make_shared<PreferenceTargetCatalogue>(preference_targets_);
    preference_targets_busy_=true;preference_targets_status_="Loading interface destinations";
    settings_publish_pending_=true;
    auto completion=[this,revision,end,candidate,operation](Status status){
        enqueue(AdminFinished{[this,revision,end,candidate,status](AdminResult){
            preference_targets_busy_=false;
            if(last_snapshot_.interface_id!=std::optional<std::string>{revision})return;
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
    if(!storage_work(op,[this,batch,candidate,limits,registry,op,completion]{
        for(const auto& read:batch){
            FileInfo info;
            const auto status=read_interface(read,limits.max_document_bytes,info,op.get());
            // An oversized document is skipped like before; anything else stops the catalogue.
            if(status.code=="content_too_large")continue;
            if(!status.ok()){completion(status);return;}
            // Themes and other YAML documents are deliberately excluded by the
            // screen decoder. Invalid macros do not invalidate a valid screen.
            candidate->add(read.path,info.document,limits,registry);
        }
        completion({});
    },[completion]{completion(Status::failure("resource_limit","Destination read allocation failed"));}))
        completion(Status::failure("resource_limit","Destination read queue is full"));
}
}
