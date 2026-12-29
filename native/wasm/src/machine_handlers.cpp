#include "handlers.hpp"
#include "machine_wire.hpp"
#include "../../core/src/components.hpp"
#include <emscripten/emscripten.h>

EM_JS(int, sc_machine_host,(int handle,const char* request,char* result,int capacity),{
    try {
        const response = Module.sc_machine(handle,JSON.parse(UTF8ToString(request)));
        if (response == null) return 0;
        const text = JSON.stringify(response);
        if (lengthBytesUTF8(text) >= capacity) return 0;
        return stringToUTF8(text,result,capacity);
    } catch (error) {
        return 0;
    }
});

namespace smoothie_control::wire {
namespace {
using namespace machine;
JsonValue invalid(const char* reason){return failure_json(sc_error("invalid_machine_boundary",reason));}
bool point(const JsonValue& parent,const char* key,probe::Point& p){
    const auto* a=std::get_if<Array>(&get(parent,key).data);
    if(!a||a->size()!=3)return false;
    for(unsigned i=0;i<3;i++){
        const auto* n=std::get_if<double>(&(*a)[i].data);
        if(!n||!std::isfinite(*n))return false;
        p[i]=*n;
    }
    return true;
}
JsonValue xyz(probe::Point p){return Array{p[0],p[1],p[2]};}

// Browser policy remains outside the engine. Re-enter it synchronously at
// each authorization and clearance boundary, including the final handoff.
class Host final:public AuthorizationPort,public probe::Qualification{
    int handle_;
    JsonValue call(const Object& request)const{
        const auto text=write_json(request);
        char buffer[4096];
        int n=sc_machine_host(handle_,text.c_str(),buffer,sizeof(buffer));
        if(n<=0||n>=int(sizeof(buffer)))return {};
        auto parsed=detail::parse_json_text(std::string(buffer,n));
        return parsed.ok?std::move(parsed.value):JsonValue{};
    }
public:
    explicit Host(int id):handle_(id){}
    std::unique_ptr<MachineService> service;
    Result<AuthorizationDecision> authorize(const HostGrantRef& grant,const Origin& o,
                                             const MachineIntent& intent,std::uint64_t now)override{
        const char* names[]={"core","plugin","platform"};
        Object source{{"session_id",double(o.session_id)},{"service",names[unsigned(o.service)]}};
        if(o.screen_instance_id)source["screen_instance_id"]=double(*o.screen_instance_id);
        put_optional(source,"node_id",o.node_id);put_optional(source,"plugin_id",o.plugin_id);
        const auto reply=call({{"kind","authorize"},{"origin",std::move(source)},{"intent",detail::machine_intent_json(intent)},
                               {"now_ms",double(now)},{"grant",Object{{"session_id",double(grant.session_id)},{"token",grant.token}}}});
        AuthorizationDecision d;
        d.allowed=bool_member(reply,"allowed");
        if(member(reply,"expires_at")){
            const auto time=number_member(reply,"expires_at").value_or(-1);
            if(time<0||!detail::safe_integer(time))d.allowed=false;
            else d.expires_at=std::uint64_t(time);
        }
        return Result<AuthorizationDecision>::success(d);
    }
    std::optional<probe::RackReading> rack(const MachineSnapshot& s,std::uint64_t now)const override{
        const auto value=call({{"kind","rack"},{"snapshot",snapshot(s)},{"now_ms",double(now)}});
        auto identity=string_member(value,"identity");
        if(identity.empty()||identity.size()>2048)return {};
        for(const auto* key:{"occupied","clamped","selected"})
            if(!std::holds_alternative<bool>(get(value,key).data))return {};
        return probe::RackReading{identity,bool_member(value,"occupied"),bool_member(value,"clamped"),bool_member(value,"selected")};
    }
    bool supports(const MachineSnapshot& s,probe::Routine r)const override{
        return bool_member(call({{"kind","supports"},{"session",double(s.session_id)},
            {"routine",std::string(probe::catalogue[unsigned(r)].key)}}),"supported");
    }
    bool approves(const probe::Identity& id,probe::Point from,const probe::Command& cmd)const override{
        const char* stages[]={"draft","review","transfer","descend","search","withdraw","return_anchor","lift","index","exchange"};
        if(cmd.stage<probe::Stage::transfer||cmd.stage>probe::Stage::exchange)return false;
        return bool_member(call({{"kind","clearance"},{"machine",id.machine},{"session",double(id.session)},
            {"configuration",double(id.configuration)},{"epoch",double(id.epoch)},{"calibration",double(id.calibration)},
            {"run",double(id.run)},{"tool",double(id.tool)},{"from",xyz(from)},{"target",xyz(cmd.target)},
            {"requested_tool",double(cmd.tool)},{"index_degrees",double(cmd.index_degrees)},
            {"stage",stages[unsigned(cmd.stage)]},{"feed",cmd.feed},{"sample",cmd.sample}}),"approved");
    }
    std::optional<probe::Context> observe(const MachineSnapshot& s,probe::Routine r,std::uint64_t now)const override{
        const auto facts=call({{"kind","observe"},{"snapshot",snapshot(s)},{"now_ms",double(now)},
                               {"routine",std::string(probe::catalogue[unsigned(r)].key)}});
        probe::Context c;
        auto& o=c.observed;
        auto& owner=o.work.owner;
        owner.machine=string_member(facts,"machine");
        owner.configuration=integer(facts,"configuration");owner.epoch=integer(facts,"epoch");
        owner.tool=integer(facts,"tool");owner.calibration=integer(facts,"calibration");
        const auto deadline=number_member(facts,"deadline").value_or(0);
        const auto stamp=number_member(facts,"observed_at").value_or(-1);
        if(!owner.configuration||!owner.epoch||!owner.calibration||!owner.tool||
           !detail::safe_integer(deadline)||deadline<=now||deadline-now>3600000||
           !detail::safe_integer(stamp)||stamp<0||stamp>now||now-stamp>1000||
           integer(facts,"session")!=s.session_id||!point(facts,"minimum",c.minimum)||
           !point(facts,"maximum",c.maximum)||!point(facts,"reference",c.reference))return {};
        c.deadline=std::uint64_t(deadline);
        c.feedback_at=std::uint64_t(stamp);
        owner.session=s.session_id;
#define OBS(key) o.key=bool_member(facts,#key)
        OBS(homed);OBS(interlocked);OBS(spindle_off);OBS(laser_off);OBS(selected_input);OBS(tool_seated);
#undef OBS
#define FLAG(key) c.key=bool_member(facts,#key)
        FLAG(qualified_clear);FLAG(solid_stock);FLAG(swept_clear);FLAG(entry_verified);
        FLAG(setter);FLAG(lateral);FLAG(indexable);FLAG(exchange);
#undef FLAG
        if(r==probe::Routine::eccentricity){
            const auto angle=number_member(facts,"index_degrees");
            if(!angle||(*angle!=0&&*angle!=180))return {};
            o.index_degrees=unsigned(*angle);
        }
#define DIM(key) if(!number_member(facts,#key))return {};c.key=*number_member(facts,#key)
        DIM(feed_limit);DIM(margin);DIM(shaft_radius);DIM(ball);DIM(vertical_correction);
        DIM(surface_z);DIM(scan_extent);DIM(floor_z);DIM(runout);DIM(bore_tolerance);
        DIM(pitch_error);DIM(angle_error);DIM(pad_diameter);
#undef DIM
        c.tool_reference=number_member(facts,"tool_reference");
        return c;
    }
};
std::map<int,std::unique_ptr<Host>> machines;
}
void register_machine_handlers(HandlerTable& table){
    table.add("machine_create",[](const JsonValue& args){
        const auto id=integer(args,"handle");
        MachineConfig c;
        if(!id||id>2147483647||machines.count(id)||machines.size()>=16||!machine::config(args,c))
            return invalid("Invalid controller profile or handle");
        auto host=std::make_unique<Host>(id);
        c.authorization_port=host.get();
        auto created=create_machine_service(c,host.get());
        if(!created.ok)return failure_json(created.error);
        host->service=std::move(created.value);
        machines.emplace(id,std::move(host));
        return success_json(true);
    });
    table.add("machine_dispatch",[](const JsonValue& args){
        const auto it=machines.find(integer(args,"handle"));
        MachineEvent e;
        if(it==machines.end()||!machine::event(get(args,"event"),e))return invalid("Invalid machine event or closed service");
        auto turn=it->second->service->dispatch(e);
        if(!turn.ok)return failure_json(turn.error);
        Array effects;
        for(const auto& item:turn.value)effects.push_back(machine::effect(item));
        return success_json(std::move(effects));
    });
    table.add("machine_dispose",[](const JsonValue& args){
        const auto it=machines.find(integer(args,"handle"));
        if(it!=machines.end()){it->second->service->dispose();machines.erase(it);}
        return success_json(true);
    });
}
}
