#include "machine_wire.hpp"
#include <cmath>

namespace smoothie_control::wire::machine {
namespace {
constexpr const char* delivery[]={"not_sent","partially_sent","sent_unacknowledged","acknowledged","outcome_unknown"};
DeliveryState receipt(const JsonValue& v){
    auto name=string_member(v,"delivery_state");
    for(unsigned i=0;i<4;i++)if(name==delivery[i])return DeliveryState(i);
    return DeliveryState::outcome_unknown;
}
template<class T>bool dictionary(const JsonValue& v,std::map<std::string,T>& result){
    if(!std::holds_alternative<Object>(v.data))return false;
    for(auto& entry:fields(v)){
        const auto* item=std::get_if<T>(&entry.second.data);
        if(!item)return false;
        result[entry.first]=*item;
    }
    return true;
}
bool request(const JsonValue& v,MachineRequest& r){
    r.key=request_key_value(member(v,"key"));
    const auto& origin=get(v,"origin");
    const auto& grant=get(v,"grant_ref");
    const auto service=string_member(origin,"service");
    if(service=="core")r.origin.service=Origin::Service::core;
    else if(service=="plugin")r.origin.service=Origin::Service::plugin;
    else if(service=="platform")r.origin.service=Origin::Service::platform;
    else return false;
    r.origin.session_id=integer(origin,"session_id");
    if(member(origin,"node_id"))r.origin.node_id=string_member(origin,"node_id");
    if(member(origin,"plugin_id"))r.origin.plugin_id=string_member(origin,"plugin_id");
    if(member(origin,"screen_instance_id"))r.origin.screen_instance_id=integer(origin,"screen_instance_id");
    r.grant_ref={integer(grant,"session_id"),string_member(grant,"token")};
    const auto& intent=get(v,"intent");
    // Unlock belongs to the system alarm overlay. Keep it out of authored
    // screen actions and leave authorization and state checks to the service.
    if(string_member(intent,"kind")=="unlock"){
        if(fields(intent).size()!=1||r.origin.service!=Origin::Service::core||
           (r.origin.node_id!="~alarm.unlock"&&r.origin.node_id!="~alarm.home"))return false;
        r.intent.kind=MachineIntent::Kind::unlock;
        return true;
    }
    if(string_member(intent,"kind")=="probe_cycle"){
        const auto& selection=get(intent,"selection");
        r.intent.kind=MachineIntent::Kind::probe_cycle;
        r.intent.target=string_member(intent,"target");
        auto& s=r.intent.selection.emplace();
        s.session=integer(selection,"session");s.run=integer(selection,"run");
        s.routine=string_member(selection,"routine");
        return number_member(selection,"run")==double(s.run)&&dictionary(get(selection,"values"),s.values)&&
               dictionary(get(selection,"options"),s.options);
    }
    const auto decoded=detail::decode_intent(intent,Limits{});
    if(!decoded.ok)return false;
    r.intent=decoded.value;
    return true;
}
JsonValue transport(const TransportConfig& t){
    using K=TransportConfig::Kind;
    if(t.kind==K::websocket)return Object{{"kind","websocket"},{"url",t.url}};
    if(t.kind==K::http)return Object{{"kind","http"},{"base_url",t.base_url}};
    Object serial{{"kind","serial"},{"baud_rate",double(t.baud_rate)}};
    put_optional(serial,"port_id",t.port_id);
    return serial;
}
}
bool config(const JsonValue& v,MachineConfig& c){
    auto& p=c.profile;
    const auto& profile=get(v,"profile");
    p.id=string_member(profile,"id");p.family=string_member(profile,"family");
    if(p.family!="smoothieware"||string_member(profile,"firmware_generation")!="v2")return false;
    p.firmware_generation=MachineProfile::Generation::v2;
    p.firmware_version=string_member(profile,"firmware_version");
    if(p.firmware_version->empty()||!dictionary(get(profile,"axis_map"),p.axis_map)||
       !dictionary(get(profile,"units"),p.units)||!dictionary(get(profile,"capabilities"),p.capabilities))return false;
    for(const auto& [id,axis]:fields(get(profile,"axis_limits")))
        p.axis_limits[id]={number_member(axis,"min"),number_member(axis,"max"),number_member(axis,"max_feed_rate")};
    for(const auto& [id,range]:fields(get(profile,"override_limits")))
        p.override_limits[id]={number_member(range,"min"),number_member(range,"max")};
    if(const auto* values=member(profile,"output_map")){
        const auto* outputs=std::get_if<Array>(&values->data);
        if(!outputs)return false;
        for(const auto& item:*outputs){
            auto& o=p.output_map.emplace_back();
            const auto kind=string_member(item,"kind");
            using K=OutputMapping::Kind;
            if(kind=="spindle")o.kind=K::spindle;
            else if(kind=="heater")o.kind=K::heater;
            else if(kind=="fan")o.kind=K::fan;
            else if(kind=="laser")o.kind=K::laser;
            else if(kind=="switch")o.kind=K::switch_;
            else return false;
            o.id=string_member(item,"id");o.unit=string_member(item,"unit");
            if(member(item,"role"))o.role=string_member(item,"role");
            if(member(item,"label"))o.label=string_member(item,"label");
            if(member(item,"tool"))o.tool=integer(item,"tool");
            if(!number_member(item,"min")||!number_member(item,"max"))return false;
            o.min=*number_member(item,"min");o.max=*number_member(item,"max");
            o.readable=bool_member(item,"readable");
            const auto& w=get(item,"write");
            o.write.on_code=string_member(w,"on_code");o.write.parameter=string_member(w,"parameter","S");
            if(member(w,"off_code"))o.write.off_code=string_member(w,"off_code");
        }
    }
    const auto& t=get(profile,"transport");
    const auto kind=string_member(t,"kind");
    if(kind=="serial"){
        p.transport.baud_rate=integer(t,"baud_rate");
        if(member(t,"port_id"))p.transport.port_id=string_member(t,"port_id");
    }else if(kind=="websocket"){
        p.transport.kind=TransportConfig::Kind::websocket;p.transport.url=string_member(t,"url");
    }else return false;
    const auto& l=get(v,"limits");
    const auto& policy=get(v,"telemetry_policy");
#define REQUIRED(key) c.limits.key=integer(l,#key)
    REQUIRED(max_receive_bytes);REQUIRED(max_write_bytes);REQUIRED(max_queue_depth);REQUIRED(max_receive_work_per_turn);
    REQUIRED(connect_timeout_ms);REQUIRED(read_timeout_ms);REQUIRED(write_timeout_ms);
#undef REQUIRED
#define OPTIONAL(key) if(member(l,#key))c.limits.key=integer(l,#key)
    OPTIONAL(max_commands_per_request);OPTIONAL(max_response_bytes);OPTIONAL(max_listing_entries);
    OPTIONAL(max_telemetry_fields);OPTIONAL(max_effects);OPTIONAL(max_line_bytes);OPTIONAL(max_axes);
    OPTIONAL(max_outputs);OPTIONAL(max_errors);
#undef OPTIONAL
    auto& q=c.telemetry_policy;
    q.stale_after_ms=integer(policy,"stale_after_ms");q.poll_interval_ms=integer(policy,"poll_interval_ms");
    if(member(policy,"idle_poll_interval_ms"))q.idle_poll_interval_ms=integer(policy,"idle_poll_interval_ms");
    if(member(policy,"running_poll_interval_ms"))q.running_poll_interval_ms=integer(policy,"running_poll_interval_ms");
    return true;
}
bool event(const JsonValue& v,MachineEvent& e){
    const double now=number_member(v,"now_ms").value_or(-1);
    if(!detail::safe_integer(now)||now<0)return false;
    e.now_ms=std::uint64_t(now);
    const auto kind=string_member(v,"kind");
    const auto key=request_key_value(member(v,"key"));
    if(kind=="request")return request(get(v,"request"),e.data.emplace<MachineRequestEvent>().request);
    if(kind=="cancel_request")e.data=CancelRequest{key};
    else if(kind=="host_observation")e.data=HostObservation{get(v,"observation")};
    else if(kind=="transport_opened")e.data=TransportOpened{key};
    else if(kind=="transport_closed")e.data=TransportClosed{key};
    else if(kind=="transport_data")e.data=TransportData{key,bytes_value(get(v,"bytes"))};
    else if(kind=="transport_write_completed")e.data=TransportWriteCompleted{key,integer(v,"accepted_bytes"),receipt(v)};
    else if(kind=="transport_error"){
        auto error=sc_error_value(member(v,"error"));
        if(!error.ok)return false;
        e.data=TransportError{key,std::move(error.value),receipt(v)};
    }else if(kind=="tick")e.data=Tick{};
    else if(kind=="shutdown")e.data=Shutdown{};
    else return false;
    return true;
}
JsonValue effect(const MachineEffect& value){
    return std::visit([](const auto& item)->JsonValue{
        using T=std::decay_t<decltype(item)>;
        if constexpr(std::is_same_v<T,SnapshotChanged>)return Object{{"kind","snapshot_changed"},{"snapshot",snapshot(item.snapshot)}};
        else if constexpr(std::is_same_v<T,Diagnostic>)return Object{{"kind","diagnostic"},{"error",error_json(item.error)}};
        else{
            Object out{{"key",request_key_json(item.key)}};
            if constexpr(std::is_same_v<T,MachineRequestCompleted>){
                out["kind"]="request_completed";
                out["delivery_state"]=delivery[unsigned(item.delivery_state)];
                out["result"]=item.result.ok?success_json(item.result.value):failure_json(item.result.error);
                put_optional(out,"acknowledged_meaning",item.acknowledged_meaning);
            }else if constexpr(std::is_same_v<T,OpenTransport>){
                out["kind"]="open_transport";out["config"]=transport(item.config);
            }else if constexpr(std::is_same_v<T,CloseTransport>)out["kind"]="close_transport";
            else if constexpr(std::is_same_v<T,HttpRequest>){
                Object headers;
                for(auto& pair:item.headers)headers[pair.first]=pair.second;
                out["kind"]="http_request";out["headers"]=std::move(headers);
                out["method"]=item.method;out["path"]=item.path;out["body"]=bytes_json(item.body);
            }else{
                out["kind"]=std::is_same_v<T,WriteBytes>?"write_bytes":"websocket_send";
                out["bytes"]=bytes_json(item.bytes);
            }
            return out;
        }
    },value);
}
}
