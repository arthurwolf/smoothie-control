#include <smoothie_control/plugins.hpp>
#include <cassert>
#include <deque>
#include <fstream>
#include <iostream>
using namespace smoothie_control;
static void denied_admission(const Bytes& module,bool trusted,bool cooperative) {
  auto created=create_plugin_service(PluginConfig{});assert(created.ok);auto service=std::move(created.value);
  std::vector<std::uint8_t> arena(8*1024*1024);std::deque<PluginEvent> events;
  WamrOptions options;options.runtime_arena=arena.data();options.runtime_arena_bytes=U32(arena.size());options.allow_cooperative_trusted=cooperative;options.now_ms=[](){return std::uint64_t(0);};options.enqueue=[&](PluginEvent event){events.push_back(std::move(event));};
  auto bound=bind_wamr_engine(*service,options);assert(bound.ok);assert(!bound.value->hard_interruption_supported());
  PluginLoad load;load.plugin_id="denied";load.asset={"revision","fixture.wasm"};
  assert(service->dispatch({0,PluginRequestEvent{{99,1},load}}).ok);
  PluginAssetCompletion completion;completion.key={99,1};completion.result=Result<Bytes>::success(module);completion.integrity_verified=true;completion.trusted=trusted;
  auto result=complete_plugin_asset(*service,completion,0);assert(result.ok);bool denied=false;
  for(const auto& effect:result.value)if(const auto* done=std::get_if<RequestCompleted>(&effect)){assert(!done->result.ok);assert(done->result.error.code=="containment_unavailable");denied=true;}
  assert(denied);assert(events.empty()); // Rejection occurs before any guest export executes.
  service->dispose();assert(bound.value->dispose());service.reset();bound.value.reset();
}
static void lifecycle(const Bytes& module,bool pull) {
  PluginConfig config;const std::vector<std::string> caps={"scene","navigation","dialogs","state","assets","sound","machine.observe"};for(auto& cap:caps)config.capability_policy[cap]=true;
  auto created=create_plugin_service(config);assert(created.ok);auto service=std::move(created.value);
  std::vector<std::uint8_t> arena(8*1024*1024);std::deque<PluginEvent> events;
  WamrOptions options;options.runtime_arena=arena.data();options.runtime_arena_bytes=U32(arena.size());options.enqueue=[&](PluginEvent event){events.push_back(std::move(event));};options.now_ms=[](){return std::uint64_t(0);};
  options.allow_cooperative_trusted=true;auto bound=bind_wamr_engine(*service,options);assert(bound.ok);auto engine=bound.value;assert(!engine->hard_interruption_supported());
  PluginLoad load;load.plugin_id="fixture";load.asset={"revision","fixture.wasm"};load.permissions=caps;
  auto effects=service->dispatch({0,PluginRequestEvent{{99,1},load}});assert(effects.ok);
  PluginAssetCompletion completion;completion.key={99,1};completion.result=Result<Bytes>::success(module);completion.integrity_verified=true;completion.trusted=true;
  completion.delivery=pull?PluginAssetCompletion::Delivery::pull:PluginAssetCompletion::Delivery::push;
  auto loaded=complete_plugin_asset(*service,completion,0);assert(loaded.ok);
  engine->pump();assert(!events.empty());bool ready=false;
  while(!events.empty()){auto event=std::move(events.front());events.pop_front();auto result=service->dispatch(event);assert(result.ok);for(auto& effect:result.value)if(auto done=std::get_if<RequestCompleted>(&effect)){assert(done->result.ok);ready=true;}}
  assert(ready);PluginCapabilitySnapshot grants;grants.declared=grants.host=grants.user=grants.machine=caps;grants.revision=1;assert(set_plugin_capabilities(*service,1,grants).ok);
  assert(service->dispatch({0,PluginRequestEvent{{99,2},PluginStart{"fixture","test",{}}}}).ok);
  std::size_t requests=0,retirements=0,parent_completions=0,external_keys=0;bool quiescent=false;
  // Synchronous bounded queue drain, not a timer/polling loop. Every pump runs real guest code.
  for(unsigned turn=0;turn<64;++turn){
    engine->pump();if(events.empty()){quiescent=true;break;}
    while(!events.empty()){
      auto event=std::move(events.front());events.pop_front();if(std::holds_alternative<PluginGuestRequest>(event.data))++requests;
      auto result=service->dispatch(event);assert(result.ok);
      for(const auto& effect:result.value){
        if(const auto* retired=std::get_if<RetireScope>(&effect)){++retirements;external_keys+=retired->pending_keys.size();assert(retired->pending_keys.size()==9);assert(retired->dialog_ids.size()==1);}
        if(const auto* done=std::get_if<RequestCompleted>(&effect))if(done->key==RequestKey{99,2}){assert(done->result.ok);++parent_completions;}
        if(const auto* machine=std::get_if<MachineRequestEffect>(&effect)){assert(machine->origin.service==Origin::Service::plugin);assert(machine->intent.kind==MachineIntent::Kind::refresh_status);}
      }
    }
  }
  assert(quiescent);assert(requests==10);assert(retirements==1);assert(parent_completions==1);assert(external_keys==9);
  auto stopped=service->dispatch({0,Shutdown{}});assert(stopped.ok);
  engine->pump();while(!events.empty()){auto event=std::move(events.front());events.pop_front();assert(service->dispatch(event).ok);}
  service->dispose();assert(engine->dispose());service.reset();engine.reset();bound.value.reset();
  std::cout<<"{\"type\":\"summary\",\"suite\":\"native WAMR plugin lifecycle\",\"delivery\":\""<<(pull?"pull":"push")<<"\",\"accepted_operations\":"<<requests<<",\"retired_external_keys\":"<<external_keys<<",\"result\":\"passed\"}\n";
}
int main(int argc,char** argv) {
  assert(argc==2);std::ifstream input(argv[1],std::ios::binary);assert(input);Bytes module{std::istreambuf_iterator<char>(input),{}};
  denied_admission(module,false,true);denied_admission(module,true,false);
  lifecycle(module,false);lifecycle(module,true);
}
