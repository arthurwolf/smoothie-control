#include "composition.hpp"
#include <smoothie_control/probe_settings.hpp>

namespace smoothie_control::platform {
namespace {
using Values=JsonValue::Object;
template<class T>const T* get(const Values& object,const char* key){
    auto it=object.find(key);
    return it==object.end()?nullptr:std::get_if<T>(&it->second.data);
}
// Settings provides checksummed records, preserves unknown formats and
// verifies each commit. Check the full identity even on a short-key match.
Result<JsonValue> stored(Settings& settings,const std::string& owner,const std::optional<Bytes>& replacement){
    using Reply=Result<JsonValue>;
    const auto key="pb"+owner.substr(0,13);
    Bytes bytes;
    const auto read=settings.read(key,bytes);
    Values values;
    if(read.ok()){
        auto decoded=probe_settings::decode(owner,bytes);
        if(!decoded)return Reply::failure(sc_error("probe_settings_invalid","Preserving unrecognized probe preferences"));
        values=std::move(*decoded);
    }else if(read.code!="settings_not_found")return Reply::failure(sc_error(read.code,read.message));
    if(!replacement)return Reply::success(std::move(values));
    if(bytes!=*replacement){
        const auto status=settings.write(key,*replacement);
        if(!status.ok())return Reply::failure(sc_error(status.code,status.message));
    }
    return Reply::success(JsonValue{});
}
}
void Application::probe_settings_select(const MachineSnapshot& snapshot){
    const auto& p=configuration_.machine;
    std::string raw;
    const auto number=probe_preference_owner_.observe(snapshot,now_ms());
    if(number&&!p.id.empty()&&p.id!="unconfigured"){
        const auto& t=p.transport;
        const auto endpoint=t.kind==TransportConfig::Kind::serial?t.port_id.value_or("uart"):
                            t.kind==TransportConfig::Kind::websocket?t.url:t.base_url;
        const auto identity=std::to_string(static_cast<double>(*number));
        raw=p.id+'\0'+p.firmware_version.value_or("")+'\0'+endpoint+'\0'+identity;
    }
    if(raw==probe_settings_identity_)return;
    const auto owner=raw.empty()?std::string{}:sha256_hex(reinterpret_cast<const uint8_t*>(raw.data()),raw.size());
    probe_settings_identity_=std::move(raw);
    probe_settings_.select(owner);
    settings_publish_pending_=true;
}
Status Application::probe_settings_write(const SettingWrite& write){
    auto& p=*probe_settings_.selected();
    const auto* object=std::get_if<Values>(&write.value.data);
    if(!object||p.owner.empty())return Status::failure("probe_settings_unavailable","Session only");
    const auto* owner=get<std::string>(*object,"owner");
    const auto* key=get<std::string>(*object,"routine");
    const auto* fields=get<Values>(*object,"values");
    const auto* numeric=get<bool>(*object,"numeric");
    if(!owner||*owner!=(p.loaded?p.owner:"retry:"+p.owner)||!key||!probe_settings::routine_key(*key)||!fields||
       !probe_settings::allowed(*fields)||!numeric)
        return Status::failure("probe_settings_invalid","Check probe preferences");
    if(p.loaded){
        if(!probe_settings_.accepts_edit()){
            p.status="Pending saves full";
            settings_publish_pending_=true;
            return Status::failure("probe_settings_full",p.status);
        }
        if(fields->empty())p.values.erase(*key);
        else p.values[*key]=*fields;
        ++p.revision;
        p.due=now_ms()+(*numeric?600:1);
        p.status="Waiting to save";
    }
    p.retry=false;
    settings_publish_pending_=true;
    return {};
}
void Application::probe_settings_turn(uint64_t now){
    if(!storage_worker_.available())return;
    const auto document=probe_settings_.next(now);
    if(!document)return;
    auto& p=*document;
    const auto owner=p.owner;
    const auto revision=p.revision;
    const bool saving=p.loaded;
    const auto bytes=saving?probe_settings::encode(owner,p.values):std::optional<Bytes>{};
    if(saving&&!bytes){
        p.status="Check probe preferences";p.retry=true;settings_publish_pending_=true;
        return;
    }
    p.busy=true;p.due=0;
    p.status=saving?"Saving":"Loading preferences";
    settings_publish_pending_=true;
    const auto operation=key();
    auto completion=[this,document,revision,saving,operation](Result<JsonValue> reply){
        enqueue(AdminFinished{[this,document,revision,saving](AdminResult result){
            auto& current=*document;
            current.busy=false;
            if(current.revision!=revision)return;
            current.retry=!result.result.ok;
            if(current.retry)current.status=saving?"Save failed":"Load failed";
            else{
                if(!saving)current.values=std::move(std::get<Values>(result.result.value.data));
                current.loaded=true;
                current.status=saving?"Saved":"Ready";
            }
            if(document==probe_settings_.selected())settings_publish_pending_=true;
        },{operation,"probe_preferences",std::move(reply)}});
    };
    auto failed=[completion]{completion(Result<JsonValue>::failure(sc_error("resource_limit","Probe storage unavailable")));};
    auto op=std::make_shared<Operation>(OperationId{operation.session_id,operation.request_id},now+30000);
    if(!storage_work(op,[this,owner,bytes,completion]{completion(stored(settings_,owner,bytes));},failed))failed();
}
}
