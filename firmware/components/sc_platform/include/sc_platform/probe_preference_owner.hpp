#pragma once
#include <smoothie_control/contracts.hpp>
#include <cmath>

namespace smoothie_control::platform {
// A host-origin tool reading can survive a disconnect. Only a new observation
// made after this connection opened can select a persistent settings record.
class ProbePreferenceOwner {
    std::optional<U32> session_;
    std::uint64_t opened_=0;
public:
    std::optional<U32> observe(const MachineSnapshot& snapshot,std::uint64_t now){
        if(snapshot.connection_state!=MachineSnapshot::ConnectionState::connected){
            session_.reset();
            return {};
        }
        if(!session_||*session_!=snapshot.session_id){
            session_=snapshot.session_id;
            opened_=now;
        }
        const auto& tool=snapshot.tool;
        if(snapshot.interface_profile.status!="ready"||!snapshot.interface_profile.probe||
           !tool||tool->validity!=Measurement::Validity::known||!tool->value||
           tool->observed_at<=opened_||tool->observed_at>now)return {};
        const auto number=*tool->value;
        if(!std::isfinite(number)||number<0||number>UINT32_MAX||std::floor(number)!=number)return {};
        return static_cast<U32>(number);
    }
};
}
