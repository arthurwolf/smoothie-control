#include "internal.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace smoothie_control;
using namespace smoothie_control::plugins;
static Bytes bytes(const std::string& text) { return Bytes(text.begin(),text.end()); }
class RejectedLoadEngine final:public Engine {
 public:RequestKey key;unsigned calls=0,terminations=0;
 bool hard_interruption_supported()const noexcept override{return true;}
 void pump()override{}
 bool dispose()noexcept override{return true;}
 Result<void> load(EngineLoad input)override{key=input.key;return Result<void>::success();}
 Result<void> call(EngineCall)override{++calls;return Result<void>::success();}
 void grants(U32,const PluginCapabilitySnapshot&)override{}
 bool terminate(U32)override{++terminations;return true;}
};
int main(int argc,char** argv) {
  assert(argc==2);std::ifstream input(argv[1],std::ios::binary);assert(input);Bytes module{std::istreambuf_iterator<char>(input),{}};
  {
    auto created=create_plugin_service(PluginConfig{});assert(created.ok);auto service=std::move(created.value);
    auto engine=std::make_shared<RejectedLoadEngine>();auto* owner=owned_service(*service);assert(owner);assert(bind_engine(*owner,engine).ok);
    PluginLoad load;load.plugin_id="failed";load.asset={"revision","fixture.wasm"};assert(service->dispatch({0,PluginRequestEvent{{99,1},load}}).ok);
    PluginAssetCompletion completion;completion.key={99,1};completion.result=Result<Bytes>::success(module);completion.integrity_verified=true;completion.trusted=true;assert(complete_plugin_asset(*service,completion,0).ok);
    auto failed=service->dispatch({0,PluginExecutionFinished{engine->key,Result<JsonValue>::failure(sc_error("engine_load_failed","fixture rejection"))}});assert(failed.ok);
    assert(engine->calls==0);assert(engine->terminations>0);service->dispose();
  }
  Budgets limits;
  for(const auto* text:{"{\"x\":1,\"x\":2}","{\"x\":1,\"\\u0078\":2}","\"\\ud800\"","9007199254740992","1e9999","[1,]","true false"}) assert(!decode_json(bytes(text),limits).ok);
  for(const auto* text:{"{\"text\":\"€ 🛠\"}","9007199254740991","5e-324","1e-9999"}) assert(decode_json(bytes(text),limits).ok);
  assert(!decode_request(bytes("{\"abi_version\":1,\"request_id\":1,\"operation\":\"state.get\",\"payload\":{}}"),limits).ok);
  assert(decode_request(bytes("{\"abi_version\":1,\"request_id\":0,\"operation\":\"state.get\",\"payload\":{}}"),limits).ok);
  assert(!inspect_module(Bytes{0,97,115,109,1,0,0,0},limits).ok);
  auto asset=asset_result(Bytes{65,0xe2,0x82},5,true);assert(asset.ok);
  assert(!asset_result(Bytes{0xe0,0x80},0,true).ok);
  GuestRequest request{"machine.request",0,JsonValue::Object{{"intent",JsonValue::Object{{"kind","jog"}}}}};
  PluginCapabilitySnapshot grants;grants.declared=grants.host=grants.user=grants.machine={"machine.movement"};
  assert(authorize(request,grants).ok);grants.user.clear();assert(!authorize(request,grants).ok);
  std::cout<<"{\"type\":\"summary\",\"suite\":\"native plugin codec and capability\",\"result\":\"passed\"}\n";
}
