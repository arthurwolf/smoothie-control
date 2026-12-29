// Package reads belong to the storage worker. Settings expose inert validated
// choices; neither the catalogue nor its YAML consumers execute a destination.
#include "composition.hpp"
#include "sc_platform/builtin_content.hpp"
namespace smoothie_control::platform {
void Application::preference_targets_view(JsonValue::Object& view)const{
    const bool current=preference_revision_==interface_changes_.destinations() && last_snapshot_.interface_id==std::optional<std::string>{preference_targets_revision_};
    view["destinations"]=current?preference_targets_.screens():JsonValue::Array{};
    view["macros"]=current?preference_targets_.macros():JsonValue::Array{};
    view["targets_status"]=current?preference_targets_status_:"Destinations have not been loaded for this interface";
}
Status Application::validate_preference_target(const GestureAction& action)const{
    using K=GestureAction::Kind;
    if(action.kind!=K::open_screen&&action.kind!=K::run_macro)return {};
    if(preference_revision_!=interface_changes_.destinations() || last_snapshot_.interface_id!=std::optional<std::string>{preference_targets_revision_})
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
        auto [relative,depth]=std::move(pending.back());pending.pop_back();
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
            if(!content_layout::is_yaml_name(child))continue;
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
    const auto revision_number=interface_changes_.destinations();
    if(revision!=preference_targets_revision_ || preference_revision_!=revision_number){
        preference_revision_=revision_number;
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
                    if(preference_targets_revision_!=revision || preference_revision_!=interface_changes_.destinations())return;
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
    if(preference_targets_index_>=files.size() || preference_targets_.full()){
        preference_targets_complete_=true;
        preference_targets_status_=preference_targets_index_<files.size()
            ? "Showing the first 256 validated destinations."
            : "Validated interface choices. Macros run only where authored.";
        preference_target_paths_.reset();
        settings_publish_pending_=true;return;
    }
    const auto end=std::min(files.size(),preference_targets_index_+4);
    std::vector<InterfaceRead> batch;
    batch.reserve(end - preference_targets_index_);
    for(size_t i=preference_targets_index_;i<end;++i){
        const auto& path=files[i];
        if(!content_layout::is_yaml_name(path))continue;
        ScError refused;
        if(auto prepared=prepare_read(revision,path,refused))batch.push_back(std::move(*prepared));
    }
    if(batch.empty()){
        preference_targets_index_=end;
        return;
    }
    auto candidate=std::make_shared<PreferenceTargetCatalogue::Batch>();
    preference_targets_busy_=true;
    if(preference_targets_status_!="Loading interface destinations"){
        preference_targets_status_="Loading interface destinations";
        settings_publish_pending_=true;
    }
    auto completion=[this,revision,end,candidate,operation](Status status){
        enqueue(AdminFinished{[this,revision,end,candidate,status](AdminResult){
            preference_targets_busy_=false;
            if(last_snapshot_.interface_id!=std::optional<std::string>{revision} || preference_revision_!=interface_changes_.destinations())return;
            if(status.ok()){
                preference_targets_index_=end;
                if(!preference_targets_.append(std::move(*candidate)))return;
            }else{
                preference_targets_complete_=true;preference_targets_status_="Destination read failed: "+status.message;
                preference_target_paths_.reset();
            }
            settings_publish_pending_=true;
        },{operation,"preference_targets",status.ok()?Result<JsonValue>::success(JsonValue{}):Result<JsonValue>::failure(sc_error(status.code,status.message))}});
    };
    const auto limits=runtime_configuration_.limits;const auto registry=runtime_configuration_.registry;
    auto op=std::make_shared<Operation>(OperationId{operation.session_id,operation.request_id},now+30000);
    if(!storage_work(op,[this,batch=std::move(batch),candidate,limits,registry,op,completion]{
        Bytes document;
        for(const auto& read:batch){
            const auto status=read_document(read,limits.max_document_bytes,document,op.get());
            // An oversized document is skipped like before; anything else stops the catalogue.
            if(status.code=="content_too_large")continue;
            if(!status.ok()){completion(status);return;}
            // Themes and other YAML documents are deliberately excluded by the
            // screen decoder. Invalid macros do not invalidate a valid screen.
            candidate->add(read.path,document,limits,registry);
        }
        completion({});
    },[completion]{completion(Status::failure("resource_limit","Destination read allocation failed"));}))
        completion(Status::failure("resource_limit","Destination read queue is full"));
}
}
