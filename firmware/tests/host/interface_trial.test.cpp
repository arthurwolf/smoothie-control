// The same transaction coordinator used by Application, with deterministic ports.
#include "sc_platform/interface_trial.hpp"
#include <iostream>
#include <cstdlib>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" " #x "\n";std::exit(1);}}while(false)
struct Fixture {
 std::vector<std::string> calls;unsigned completions=0,releases=0;bool durable=false,old_visible=true;
 bool save_queued=true,rollback_queued=true;std::optional<ScError> start_error,present_error,commit_error;Result<JsonValue> outcome;
 InterfaceTrialCoordinator transaction;
 Fixture():transaction({
  [this](){calls.push_back("seed/start");return start_error;},
  [this](){calls.push_back("save");return save_queued;},
  [this](){calls.push_back("present");if(!present_error)old_visible=false;return present_error;},
  [this](){calls.push_back("commit");return commit_error;},
  [this](){calls.push_back("restore");old_visible=true;},
  [this](){calls.push_back("rollback");return rollback_queued;},
  [this](){++releases;calls.push_back("release");},
  [this](Result<JsonValue> result){++completions;outcome=std::move(result);calls.push_back("complete");}
 }){}
 void saved(std::optional<ScError> error={}){durable=true;transaction.saved(std::move(error));}
 void rolled_back(std::optional<ScError> error={}){if(!error)durable=false;transaction.rolled_back(std::move(error));}
};
static ScError error(const char* code){return sc_error(code,code);}
static void success(){Fixture f;f.transaction.start();CHECK(f.calls==std::vector<std::string>{"seed/start"});f.transaction.home_ready();CHECK(f.transaction.saving());f.saved();CHECK(f.transaction.presenting());CHECK(f.completions==0);f.transaction.flushed();CHECK(f.outcome.ok);CHECK(f.completions==1);CHECK(f.releases==0);f.transaction.flushed();f.transaction.fail(error("late"));CHECK(f.completions==1);}
static void precommit(){
 {Fixture f;f.start_error=error("decode");f.transaction.start();CHECK(f.completions==1);CHECK(f.outcome.error.code=="decode");CHECK(f.releases==1);CHECK(f.old_visible);CHECK(!f.durable);}
 {Fixture f;f.transaction.start();f.transaction.fail(error("image_decode"));CHECK(f.completions==1);CHECK(f.outcome.error.code=="image_decode");CHECK(f.releases==1);CHECK(!f.durable);}
 {Fixture f;f.save_queued=false;f.transaction.start();f.transaction.home_ready();CHECK(f.completions==1);CHECK(!f.durable);CHECK(f.releases==1);}
}
static void persistence_and_display_failures(){
 {Fixture f;f.transaction.start();f.transaction.home_ready();f.saved(error("nvs_commit"));CHECK(f.completions==0);CHECK(f.old_visible);f.rolled_back();CHECK(!f.durable);CHECK(f.outcome.error.code=="nvs_commit");CHECK(f.releases==1);}
 {Fixture f;f.present_error=error("display");f.transaction.start();f.transaction.home_ready();f.saved();CHECK(f.completions==0);CHECK(f.old_visible);f.rolled_back();CHECK(f.outcome.error.code=="display");CHECK(!f.durable);CHECK(f.releases==1);}
 {Fixture f;f.commit_error=error("selected_store");f.transaction.start();f.transaction.home_ready();f.saved();f.transaction.flushed();CHECK(f.old_visible);f.rolled_back();CHECK(f.outcome.error.code=="selected_store");CHECK(f.releases==1);}
}
static void shutdown(){
 {Fixture f;f.transaction.start();f.transaction.home_ready();f.transaction.fail(error("cancelled"));CHECK(f.completions==0);f.saved();CHECK(f.old_visible);CHECK(!f.transaction.presenting());f.rolled_back();CHECK(f.outcome.error.code=="cancelled");CHECK(f.completions==1);CHECK(f.releases==1);}
 {Fixture f;f.transaction.start();f.transaction.home_ready();f.saved();CHECK(!f.old_visible);f.transaction.fail(error("cancelled"));CHECK(f.old_visible);f.rolled_back();CHECK(f.outcome.error.code=="cancelled");f.transaction.flushed();CHECK(f.completions==1);}
}
static void uncertain_rollback(){
 {Fixture f;f.transaction.start();f.transaction.home_ready();f.saved(error("save"));f.rolled_back(error("rollback"));CHECK(f.outcome.error.code=="interface_rollback_failed");CHECK(f.old_visible);CHECK(f.durable);CHECK(f.releases==1);f.rolled_back();CHECK(f.completions==1);}
 {Fixture f;f.rollback_queued=false;f.transaction.start();f.transaction.home_ready();f.saved(error("save"));CHECK(f.outcome.error.code=="interface_rollback_failed");CHECK(f.completions==1);CHECK(f.releases==1);}
}
static void discarded_frames(){
 using Effect=std::variant<CoreEffect,int>;
 std::vector<Effect> pending{CoreEffect{Render{}},CoreEffect{Diagnostic{error("keep")}},7};
 size_t bytes=111;
 discard_interface_runtime_frames(pending,bytes,[](const Effect&){return size_t(37);});
 CHECK(pending.size()==2);CHECK(bytes==74);CHECK(std::holds_alternative<Diagnostic>(std::get<CoreEffect>(pending[0])));CHECK(std::get<int>(pending[1])==7);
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
int main(){success();precommit();persistence_and_display_failures();shutdown();uncertain_rollback();discarded_frames();context_replay();std::cout<<"interface trial checks "<<checks<<"\n";}
