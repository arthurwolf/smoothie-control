#pragma once
#include "base.hpp"
#include "sdkconfig.h"
#include <esp_random.h>
#include <map>
namespace smoothie_control::platform {
class Authorization final:public AuthorizationPort {
    struct Grant {HostGrantRef ref;Origin origin;MachineIntent intent;uint64_t expires;bool mutating=false;};
    std::map<std::string,Grant> grants_;uint32_t authority_session_=1;
    bool enabled_=false,allow_mutations_=false,allow_console_=false;
public:
    void configure(bool enabled,bool mutations,bool console){
#if defined(CONFIG_SC_S3_USB_LOCAL_ONLY) && CONFIG_SC_S3_USB_LOCAL_ONLY
        (void)enabled;(void)mutations;(void)console;
        enabled_=false;allow_mutations_=false;allow_console_=false;grants_.clear();
#else
        enabled_=enabled;allow_mutations_=mutations;allow_console_=console;
#endif
    }
    static bool mutation(MachineIntent::Kind kind){
        return kind!=MachineIntent::Kind::connect&&kind!=MachineIntent::Kind::disconnect&&kind!=MachineIntent::Kind::refresh_status&&kind!=MachineIntent::Kind::query&&kind!=MachineIntent::Kind::job_list;
    }
    static bool requires_console(MachineIntent::Kind kind) {
        return kind == MachineIntent::Kind::console_command || kind == MachineIntent::Kind::unlock;
    }
    static bool same_intent(const MachineIntent& a,const MachineIntent& b){
        return a.kind==b.kind&&a.query_kind==b.query_kind&&a.axis==b.axis&&a.output_id==b.output_id&&
            a.unit==b.unit&&a.path==b.path&&a.target==b.target&&a.text==b.text&&a.axes==b.axes&&a.delta==b.delta&&
            a.feed_rate==b.feed_rate&&a.value==b.value;
    }
    Result<HostGrantRef> mint(const Origin& origin,const MachineIntent& intent,uint64_t at){
        if(!enabled_||(mutation(intent.kind)&&!allow_mutations_)||(requires_console(intent.kind)&&!allow_console_))
            return Result<HostGrantRef>::failure(sc_error("permission_denied","Host machine policy denies this action"));
        for(auto i=grants_.begin();i!=grants_.end();)if(i->second.expires<=at)i=grants_.erase(i);else ++i;
        if(grants_.size()>=128)return Result<HostGrantRef>::failure(sc_error("resource_limit","Live authorization grants"));
        // A collision must not return another owner's existing grant. Bound
        // retries so a failing entropy source cannot stall the scheduler.
        for(unsigned attempt=0;attempt<4;++attempt){
            uint8_t random[16];esp_fill_random(random,sizeof(random));static const char hex[]="0123456789abcdef";std::string token;
            for(auto b:random){token+=hex[b>>4];token+=hex[b&15];}
            HostGrantRef ref{authority_session_,token};
            if(grants_.emplace(token,Grant{ref,origin,intent,at+30000,mutation(intent.kind)}).second)
                return Result<HostGrantRef>::success(std::move(ref));
        }
        return Result<HostGrantRef>::failure(sc_error("authorization_entropy_unavailable","Could not allocate a unique host grant"));
    }
    Result<AuthorizationDecision> authorize(const HostGrantRef& ref,const Origin& origin,const MachineIntent& intent,uint64_t at)override{
        auto found=grants_.find(ref.token);
        bool allowed=enabled_&&ref.session_id==authority_session_&&found!=grants_.end();
        if(allowed){
            const auto& g=found->second;
            allowed=g.ref.session_id==ref.session_id&&same_intent(g.intent,intent)&&g.expires>at&&
                g.origin.service==origin.service&&g.origin.session_id==origin.session_id&&
                g.origin.screen_instance_id==origin.screen_instance_id&&g.origin.node_id==origin.node_id&&g.origin.plugin_id==origin.plugin_id&&
                (!g.mutating||allow_mutations_)&&(!requires_console(intent.kind)||allow_console_);
        }
        AuthorizationDecision decision;decision.allowed=allowed;
        if(!allowed)decision.reason="Host grant expired, revoked, mismatched or disabled";
        else decision.expires_at=found->second.expires;
        return Result<AuthorizationDecision>::success(std::move(decision));
    }
    void revoke_owner(Origin::Service service,uint32_t session){
        for(auto i=grants_.begin();i!=grants_.end();)if(i->second.origin.service==service&&i->second.origin.session_id==session)i=grants_.erase(i);else ++i;
    }
    void revoke_screen(uint32_t session,std::optional<U32> screen){
        for(auto i=grants_.begin();i!=grants_.end();)if(i->second.origin.service==Origin::Service::core&&i->second.origin.session_id==session&&i->second.origin.screen_instance_id==screen)i=grants_.erase(i);else ++i;
    }
    void revoke(const HostGrantRef& ref){grants_.erase(ref.token);}
    void shutdown(){enabled_=false;grants_.clear();if(++authority_session_==0)authority_session_=1;}
};
}
