#pragma once
#include "runtime_wire.hpp"
#include "../../core/src/internal.hpp"
#include <smoothie_control/machine.hpp>
#include <smoothie_control/probe_port.hpp>

namespace smoothie_control::wire::machine {
inline const JsonValue& get(const JsonValue& parent,const char* key){
    static const JsonValue empty;
    const auto* v=member(parent,key);
    return v?*v:empty;
}
inline const Object& fields(const JsonValue& value){
    static const Object empty;
    const auto* o=std::get_if<Object>(&value.data);
    return o?*o:empty;
}
inline U32 integer(const JsonValue& parent,const char* key){
    const auto n=number_member(parent,key).value_or(0);
    return n>=0 && n<=4294967295. && double(U32(n))==n?U32(n):0;
}
inline JsonValue numbers(const std::vector<double>& values){
    Array a;a.reserve(values.size());
    for(double n:values)a.emplace_back(n);
    return a;
}
inline JsonValue snapshot(const MachineSnapshot& s){
    auto v=detail::machine_json(s);
    auto& out=std::get<Object>(v.data);
    // The expression view omits vectors. A host must retain these for the
    // renderer, without importing derived menu flags as controller facts.
    Object caps;
    for(const auto& item:s.capabilities)caps[item.first]=item.second;
    out["capabilities"]=std::move(caps);
    if(s.probe_history){
        Array history;
        for(const auto& h:*s.probe_history){
            Object row{{"routine",h.routine},{"machine",h.machine},{"session",double(h.session)},{"run",double(h.run)},
                {"epoch",double(h.epoch)},{"configuration",double(h.configuration)},{"tool",double(h.tool)},
                {"calibration",double(h.calibration)},{"system",double(h.system)},{"timestamp",double(h.timestamp)},{"report",h.report}};
            put_optional(row,"x",h.x);put_optional(row,"y",h.y);
            history.emplace_back(std::move(row));
        }
        out["probe_history"]=std::move(history);
    }
    if(s.probing){
        const auto& p=*s.probing;
        out["probing"]=Object{{"session",double(p.session)},{"run",double(p.run)},{"routine",p.routine},
            {"stage",p.stage},{"review",p.review},{"verified",p.verified},{"position",numbers(p.position)},
            {"leg_start",numbers(p.leg_start)},{"destination",numbers(p.destination)},{"contacts",numbers(p.contacts)},
            {"scan_samples",numbers(p.scan_samples)}};
    }
    return v;
}
bool config(const JsonValue&,MachineConfig&);
bool event(const JsonValue&,MachineEvent&);
JsonValue effect(const MachineEffect&);
}
