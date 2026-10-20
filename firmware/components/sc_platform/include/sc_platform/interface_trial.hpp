#pragma once
#include <smoothie_control/contracts.hpp>
#include <functional>
#include <algorithm>
#include <map>
#include <optional>
#include <utility>
namespace smoothie_control::platform {
// Scheduler-owned transaction. Ports own runtime/frame bytes and perform I/O;
// this coordinator owns ordering and exactly-once terminal receipts. A failed
// persistence receipt may follow a physical commit, so it always rolls back.
// Power loss between durable save and display acknowledgement cannot roll back.
class InterfaceTrialCoordinator {
public:
    using Error=std::optional<ScError>;
    struct Ports {
        std::function<Error()> seed_and_start;
        std::function<bool()> save;
        std::function<Error()> present;
        std::function<Error()> commit_selection;
        std::function<void()> restore_runtime;
        std::function<bool()> rollback;
        std::function<void()> release_candidate;
        std::function<void(Result<JsonValue>)> complete;
    };
    explicit InterfaceTrialCoordinator(Ports ports):ports_(std::move(ports)){}
    bool loading()const{return phase_==Phase::loading;}
    bool saving()const{return phase_==Phase::saving;}
    bool presenting()const{return phase_==Phase::presenting;}
    bool rolling_back()const{return phase_==Phase::rollback;}
    void start(){
        if(phase_!=Phase::created)return;
        phase_=Phase::loading;
        if(auto error=ports_.seed_and_start())fail(std::move(*error));
    }
    void home_ready(){
        if(phase_!=Phase::loading)return;
        phase_=Phase::saving;
        if(!ports_.save()){
            phase_=Phase::loading;
            fail(sc_error("resource_limit","Interface preference worker queue"));
        }
    }
    void saved(Error error={}){
        if(phase_!=Phase::saving)return;
        durable_maybe_=true;
        phase_=Phase::loading;
        if(error){fail(std::move(*error));return;}
        if(failure_){fail(*failure_);return;}
        phase_=Phase::presenting;
        if(auto refused=ports_.present())fail(std::move(*refused));
    }
    void flushed(){
        if(phase_!=Phase::presenting)return;
        if(auto error=ports_.commit_selection()){fail(std::move(*error));return;}
        finish(Result<JsonValue>::success(JsonValue{}));
    }
    void fail(ScError error){
        if(phase_==Phase::done||phase_==Phase::rollback)return;
        if(phase_==Phase::saving){if(!failure_)failure_=std::move(error);return;}
        failure_=std::move(error);
        phase_=Phase::rollback;
        ports_.restore_runtime();
        if(durable_maybe_){
            if(!ports_.rollback())rolled_back(sc_error("resource_limit","Preference rollback could not be queued"));
            return;
        }
        finish(Result<JsonValue>::failure(*failure_));
    }
    void rolled_back(Error error={}){
        if(phase_!=Phase::rollback||!durable_maybe_)return;
        if(error){
            auto uncertain=sc_error("interface_rollback_failed","Previous runtime restored but durable preference rollback failed");
            uncertain.details["rollback_code"]=error->code;
            finish(Result<JsonValue>::failure(std::move(uncertain)));
        }else finish(Result<JsonValue>::failure(*failure_));
    }
private:
    enum class Phase{created,loading,saving,presenting,rollback,done};
    Ports ports_;Phase phase_=Phase::created;bool durable_maybe_=false;Error failure_;
    void finish(Result<JsonValue> result){
        if(phase_==Phase::done)return;
        phase_=Phase::done;
        if(!result.ok)ports_.release_candidate();
        ports_.complete(std::move(result));
    }
};
// RenderFrame contains a screen-instance ID but no runtime-instance identity.
// Retiring pending frames prevents equal IDs in two runtimes from crossing the
// adoption/rollback boundary. Other service effects retain their queue order.
template<class Queue,class Cost> void discard_interface_runtime_frames(Queue& queue,size_t& bytes,Cost cost){
    for(auto item=queue.begin();item!=queue.end();){
        const auto* core=std::get_if<CoreEffect>(&*item);
        if(core&&std::holds_alternative<Render>(*core)){
            bytes-=std::min(bytes,cost(*item));item=queue.erase(item);
        }else ++item;
    }
}
// Canonical context is independent of a runtime instance. Replay precedes start
// so the first home render sees current settings/interfaces/network/live/machine.
class InterfaceRuntimeContext {
public:
    void observe(const CoreEvent& event){
        if(const auto* root=std::get_if<HostRootChanged>(&event.data))roots_[root->root]=root->value;
        if(const auto* machine=std::get_if<CoreMachineSnapshot>(&event.data))machine_=machine->snapshot;
        if(const auto* controls=std::get_if<ControlsChanged>(&event.data))controls_=controls->scheme;
        if(const auto* viewport=std::get_if<ViewportChanged>(&event.data))viewport_=viewport->viewport;
    }
    // Reserve both the loading session and the CoreStart committed session.
    // A rollback must never reuse keys from its abandoned candidate runtime.
    std::optional<U32> reserve_session(U32 current){
        if(current>last_reserved_)last_reserved_=current;
        if(last_reserved_>=4294967294U)return {};
        const auto seed=last_reserved_+1;
        last_reserved_=seed+1;
        return seed;
    }
    void configure(RuntimeConfig& config)const{if(controls_)config.controls=*controls_;if(viewport_)config.viewport=*viewport_;}
    template<class Dispatch> std::optional<ScError> replay(Dispatch dispatch,uint64_t now)const{
        for(const auto& root:roots_)if(auto error=dispatch(CoreEvent{now,HostRootChanged{root.first,root.second,{}}}))return error;
        if(machine_)if(auto error=dispatch(CoreEvent{now,CoreMachineSnapshot{*machine_}}))return error;
        return {};
    }
private:
    U32 last_reserved_=0;
    std::map<std::string,JsonValue> roots_;
    std::optional<MachineSnapshot> machine_;
    std::optional<ControlScheme> controls_;
    std::optional<Viewport> viewport_;
};
}
