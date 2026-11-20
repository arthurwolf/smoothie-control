// The boot trial (plan §3.2) and the runtime context used by Application.
#include "sc_platform/interface_trial.hpp"
#include <iostream>
#include <cstdlib>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" " #x "\n";std::exit(1);}}while(false)
static ScError error(const char* code){return sc_error(code,code);}
static InterfaceBootTrial::Attempt attempt(const char* id,uint64_t at,bool pending=false){return {id,pending,pending?"sd:old":"",at};}
static void trial_reverts_after_10000_ms_without_display(){
 InterfaceBootTrial trial;trial.start(attempt("sd:new",5,true));
 CHECK(trial.active());CHECK(!trial.expired(10004));
 const auto ended=trial.expired(10005);CHECK(ended&&ended->interface_id=="sd:new"&&ended->pending_switch&&ended->previous=="sd:old");
 CHECK(!trial.active());CHECK(!trial.expired(30000));CHECK(!trial.displayed("sd:new"));
}
static void display_ends_the_attempt_once(){
 InterfaceBootTrial trial;trial.start(attempt("sd:cnc",0));
 CHECK(!trial.displayed("sd:laser"));CHECK(trial.active());
 const auto ended=trial.displayed("sd:cnc");CHECK(ended&&!ended->pending_switch);
 CHECK(!trial.displayed("sd:cnc"));CHECK(!trial.expired(20000));CHECK(!trial.failed());
}
static void failure_and_next_candidate(){
 InterfaceBootTrial trial;trial.start(attempt("sd:a",0));
 CHECK(trial.failed()->interface_id=="sd:a");CHECK(!trial.active());
 trial.start(attempt("flash:b",9000));CHECK(!trial.expired(18999));CHECK(trial.expired(19000)->interface_id=="flash:b");
 CHECK(trial.current()==nullptr);
}
static void context_replay(){
 InterfaceRuntimeContext context;CHECK(context.reserve_session(1)==2);CHECK(context.reserve_session(1)==4);CHECK(context.reserve_session(9)==10);CHECK(!context.reserve_session(4294967294U));RuntimeConfig config;config.controls=ControlScheme::none;
 context.observe(CoreEvent{0,HostRootChanged{"settings",JsonValue::Object{{"interfaces",JsonValue::Object{{"count",2.0}}}}, {}}});
 context.observe(CoreEvent{0,HostRootChanged{"network",JsonValue::Object{{"connected",true}}, {}}});
 context.observe(CoreEvent{0,HostRootChanged{"live",JsonValue::Object{{"online",true}}, {}}});
 MachineSnapshot machine;context.observe(CoreEvent{0,CoreMachineSnapshot{machine}});
 Viewport viewport;viewport.width=640;viewport.height=480;context.observe(CoreEvent{0,ViewportChanged{viewport}});
 context.observe(CoreEvent{0,ControlsChanged{ControlScheme::two_button}});
 context.configure(config);CHECK(config.viewport.width==640);CHECK(config.controls==ControlScheme::two_button);
 std::vector<CoreEvent> events;CHECK(!context.replay([&](CoreEvent e)->std::optional<ScError>{events.push_back(std::move(e));return {};},10));
 CHECK(events.size()==4);CHECK(std::get<HostRootChanged>(events[0].data).root=="live");CHECK(std::get<HostRootChanged>(events[2].data).root=="settings");CHECK(std::holds_alternative<CoreMachineSnapshot>(events[3].data));
 unsigned count=0;CHECK(context.replay([&](CoreEvent)->std::optional<ScError>{++count;return error("seed");},10)->code=="seed");CHECK(count==1);
}
int main(){trial_reverts_after_10000_ms_without_display();display_ends_the_attempt_once();failure_and_next_candidate();context_replay();std::cout<<"interface trial checks "<<checks<<"\n";}
