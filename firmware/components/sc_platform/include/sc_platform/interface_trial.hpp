#pragma once
#include <smoothie_control/contracts.hpp>
#include <functional>
#include <algorithm>
#include <string>
#include <map>
#include <optional>
#include <utility>
namespace smoothie_control::platform {
// One boot attempt of an interface (plan §3.2). Choosing an interface saves it and restarts; the
// boot that follows starts an attempt per candidate. The attempt ends exactly once: when its
// interface's entry screen reaches the display, or kDisplayTimeoutMs after it started. The
// scheduler owns it; the caller performs the settings writes and the fallback.
class InterfaceBootTrial {
public:
    static constexpr uint64_t kDisplayTimeoutMs=10000;
    struct Attempt {
        std::string interface_id;
        bool pending_switch=false;  // a newly chosen interface: failure restores `previous`
        std::string previous;       // the id chosen before the switch ("" when none)
        uint64_t started_ms=0;
        uint64_t timeout_ms=kDisplayTimeoutMs;  // longer only for the slow QEMU emulation (composition.cpp)
    };
    void start(Attempt attempt){attempt_=std::move(attempt);}
    bool active()const{return attempt_.has_value();}
    const Attempt* current()const{return attempt_?&*attempt_:nullptr;}
    // The attempt for interface_id displayed its entry screen: returns the finished attempt once.
    std::optional<Attempt> displayed(const std::string& interface_id){
        if(!attempt_||attempt_->interface_id!=interface_id)return {};
        return finish();
    }
    // Returns the attempt once when it has run its timeout (kDisplayTimeoutMs by default) without a display.
    std::optional<Attempt> expired(uint64_t now_ms){
        if(!attempt_||now_ms-attempt_->started_ms<attempt_->timeout_ms)return {};
        return finish();
    }
    // Ends the attempt early (a load failure known before the timeout).
    std::optional<Attempt> failed(){return attempt_?finish():std::nullopt;}
private:
    std::optional<Attempt> attempt_;
    std::optional<Attempt> finish(){auto out=std::move(attempt_);attempt_.reset();return out;}
};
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
    const std::optional<MachineSnapshot>& machine() const { return machine_; }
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
