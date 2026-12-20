// Actual core invalidations cross the same admission boundary as Application::frame.
#include "sc_platform/frame_admission.hpp"
#include <smoothie_control/core.hpp>
#include <fstream>
#include <iostream>
#include <cstdlib>
using namespace smoothie_control;
using smoothie_control::platform::frame_admission::current_screen_owner;
static unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)){std::cerr<<"FAIL recovery_frame_owner:"<<__LINE__<<" " #x "\n";std::exit(1);} } while(false)
struct Port final:MeasurementPort {
 Result<TextMetrics> measure_text(const TextMeasureRequest& r)override{return Result<TextMetrics>::success({double(r.text.size()*8),16,12});}
 Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}
};
template<class T>T require(Result<T> r){if(!r.ok){std::cerr<<r.error.code<<": "<<r.error.message<<"\n";std::exit(1);}return std::move(r.value);}
int main(){
 Port port;RuntimeConfig config;config.measurement_port=&port;config.viewport.width=360;config.viewport.height=360;
 std::ifstream input("themes/light.yaml");CHECK(bool(input));std::string theme{std::istreambuf_iterator<char>(input),{}};
 config.theme=require(decode_theme(Bytes(theme.begin(),theme.end()),config.limits));
 auto runtime=require(create_runtime(config));uint64_t now=0;unsigned admitted=0;bool recovery_visible=true;
 auto consume=[&](const std::vector<CoreEffect>& effects){unsigned renders=0;for(const auto& effect:effects)if(auto render=std::get_if<Render>(&effect)){++renders;if(current_screen_owner(render->frame(),runtime->get_snapshot())){++admitted;recovery_visible=false;}}return renders;};
 auto send=[&](auto event){return require(runtime->dispatch(CoreEvent{++now,std::move(event)}));};
 // Settings/network roots are published while SD recovery is still pending.
 auto settings=send(HostRootChanged{"settings",JsonValue::Object{{"interfaces",JsonValue::Object{{"count",0.0}}}}, {}});
 CHECK(consume(settings)==1);CHECK(admitted==0);CHECK(recovery_visible);
 CHECK(consume(send(HostRootChanged{"network",JsonValue::Object{{"connected",false}}, {}}))==1);CHECK(recovery_visible);
 auto loading=send(CoreStart{"custom-install","home.yaml"});consume(loading);CHECK(recovery_visible);
 std::optional<ReadContent> read;for(const auto& e:loading)if(auto r=std::get_if<ReadContent>(&e))read=*r;CHECK(read.has_value());
 const std::string screen=R"({"schema_version":"0.1","id":"home","root":{"id":"root","kind":"container"}})";
 auto loaded=send(ContentLoaded{read->key,read->path,Bytes(screen.begin(),screen.end())});CHECK(consume(loaded)==1);CHECK(admitted==1);CHECK(!recovery_visible);
 RenderFrame owned;owned.screen_instance_id=runtime->get_snapshot().screen_instance_id;CHECK(current_screen_owner(owned,runtime->get_snapshot()));
 RenderFrame absent;CHECK(!current_screen_owner(absent,runtime->get_snapshot()));
 RuntimeSnapshot retired;CHECK(!current_screen_owner(owned,retired));CHECK(!current_screen_owner(absent,retired));
 owned.screen_instance_id=*owned.screen_instance_id+1;CHECK(!current_screen_owner(owned,runtime->get_snapshot()));
 std::cout<<"recovery_frame_owner "<<checks<<" checks passed\n";
}
