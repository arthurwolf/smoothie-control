#include "composition.hpp"
#include <sc_platform/probe_card_archive.hpp>

namespace smoothie_control::platform {
void Application::archive_observe(const MachineSnapshot& snapshot){
    const auto& p=configuration_.machine;
    const bool eligible=snapshot.connection_state==MachineSnapshot::ConnectionState::connected&&
        snapshot.interface_profile.status=="ready"&&snapshot.interface_profile.probe&&
        !p.id.empty()&&p.id!="unconfigured"&&snapshot.session_id;
    auto& a=archive_;
    // A re-read hides probe controls until the configuration is known.
    // Keep this connection's saved rows separate from earlier sessions.
    if(!eligible&&a.document&&a.session==snapshot.session_id&&
       snapshot.connection_state==MachineSnapshot::ConnectionState::connected){
        a.active=true;
        return;
    }
    if(!eligible){
        if(a.document){a={};settings_publish_pending_=true;}
        return;
    }
    const auto& t=p.transport;
    const auto endpoint=t.kind==TransportConfig::Kind::serial?t.port_id.value_or("uart"):
                        t.kind==TransportConfig::Kind::websocket?t.url:t.base_url;
    const auto identity=p.id+'\0'+p.firmware_version.value_or("")+'\0'+endpoint;
    if(a.identity!=identity||a.session!=snapshot.session_id){
        a={};
        a.identity=identity;
        a.session=snapshot.session_id;
        a.owner=sha256_hex(reinterpret_cast<const uint8_t*>(identity.data()),identity.size());
        a.document=std::make_shared<ProbeCardArchive>();
        a.pending=true;
        a.generation=++archive_generation_;
        settings_publish_pending_=true;
    }
    a.active=snapshot.capabilities.count("probe_stop")&&snapshot.capabilities.at("probe_stop");
    if(a.active||!snapshot.probe_history||snapshot.probe_history->empty())return;
    const auto& rows=*snapshot.probe_history;
    const auto& first=rows.front();
    if(first.run==a.run&&first.report==a.report&&first.timestamp==a.timestamp)return;
    if(!probe_archive::valid(rows)||!std::all_of(rows.begin(),rows.end(),[&](const auto& r){
        return r.session==a.session&&r.machine==p.id;
    }))return;
    a.run=first.run;a.report=first.report;a.timestamp=first.timestamp;
    a.rows=rows;a.pending=true;
}

void Application::archive_turn(uint64_t now){
    auto& a=archive_;
    if(!a.pending||a.active||a.busy||!a.warning.empty()||!storage_worker_.available())return;
    if(!files_||a.owner.size()!=64){
        a.warning="Session only";settings_publish_pending_=true;return;
    }
    a.busy=true;a.pending=false;
    const auto request=key();
    auto done=[this,request,document=a.document](Result<JsonValue> reply){
        enqueue(AdminFinished{[this,document](AdminResult result){
            auto& current=archive_;
            if(current.document!=document)return;
            current.busy=false;
            if(result.result.ok)current.visible=std::move(result.result.value);
            else current.warning=result.result.error.message;
            current.generation=++archive_generation_;
            settings_publish_pending_=true;
        },{request,"probe_archive",std::move(reply)}});
    };
    auto failed=[done]{done(Result<JsonValue>::failure(sc_error("storage_unavailable","Session only")));};
    auto op=std::make_shared<Operation>(OperationId{request.session_id,request.request_id},now+30000);
    if(!storage_work(op,[this,document=a.document,owner=a.owner,rows=std::move(a.rows),done]{
        done(document->update(*files_,owner,rows,sha256_hex));
    },failed))failed();
}
}
