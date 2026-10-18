#include "internal.hpp"
#include "components.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
template<class T>T required(Result<T> value){if(!value.ok)throw std::runtime_error(value.error.code+": "+value.error.message);return std::move(value.value);}
}
int run_adaptive_variant_cases(const std::string& root){
 int checks=0,failures=0;auto check=[&](bool ok,const char* name){++checks;if(!ok){++failures;std::cerr<<"FAIL adaptive "<<name<<'\n';}};
 auto decode=[](const std::string& text){return decode_screen_value(required(parse_json_text(text)),Limits{});};
 const auto definition=required(decode(R"JSON({"schema_version":"0.1","id":"conditional","root":{"id":"base","kind":"container"},"variants":[{"when":"screen.enabled","min_width":400,"priority":2,"root":{"id":"wide","kind":"container"}},{"when":"screen.enabled","priority":1,"root":{"id":"first","kind":"container"}},{"when":"screen.enabled","priority":1,"root":{"id":"second","kind":"container"}}]})JSON"));
 RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;BindingSnapshot snapshot;snapshot.screen={{"enabled",true}};
 check(select_screen_variant(definition,config.viewport,snapshot,config.limits)==2,"declaration tie");
 config.viewport.width=500;check(select_screen_variant(definition,config.viewport,snapshot,config.limits)==1,"viewport conjunction");
 for(const auto& value:{JsonValue(false),JsonValue(1),JsonValue()}){snapshot.screen={{"enabled",value}};check(select_screen_variant(definition,config.viewport,snapshot,config.limits)==0,"strict true fallback");}
 check(!decode(R"JSON({"schema_version":"0.1","id":"invalid","root":{"id":"root","kind":"container"},"variants":[{"when":"screen.(","root":{"id":"root","kind":"container"}}]})JSON").ok,"invalid condition rejected");
 snapshot.screen={{"key","job.pause"},{"map",Object{{"job.pause",true},{"job.resume",false}}}};
 auto lookup=evaluate_binding(required(parse_binding("at(screen.map, screen.key)",config.limits)),snapshot,config.limits);check(lookup.known&&lookup.value==JsonValue(true),"dynamic dotted key");
 lookup=evaluate_binding(required(parse_binding("at(screen.map, 'job.resume')",config.limits)),snapshot,config.limits);check(lookup.known&&lookup.value==JsonValue(false),"false mapping value");
 lookup=evaluate_binding(required(parse_binding("at(screen.map, 'missing')",config.limits)),snapshot,config.limits);check(!lookup.known,"missing mapping unknown");
 BindingCache cache;snapshot.machine=Object{{"capabilities",Object{{"laser",false}}}};
 const auto machine_definition=required(decode(R"JSON({"schema_version":"0.1","id":"machine","root":{"id":"root","kind":"container"},"variants":[{"when":"at(machine.capabilities, 'laser')","root":{"id":"root","kind":"container"}}]})JSON"));
 check(select_screen_variant(machine_definition,config.viewport,snapshot,config.limits)==0,"machine base");snapshot.machine=Object{{"capabilities",Object{{"laser",true}}}};check(select_screen_variant(machine_definition,config.viewport,snapshot,config.limits)==1,"machine update");
 check(cache.evaluate("value","10",snapshot,config.limits).value==JsonValue(10)&&cache.evaluate("value","20",snapshot,config.limits).value==JsonValue(20),"reused binding expression");
 struct Port:MeasurementPort{Result<TextMetrics> measure_text(const TextMeasureRequest& r)override{return Result<TextMetrics>::success({double(r.text.size()*8),16,12});}Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}} port;
 std::ifstream theme_file(root+"/themes/light.yaml");std::string theme_text{std::istreambuf_iterator<char>(theme_file),{}};config.theme=required(decode_theme(Bytes(theme_text.begin(),theme_text.end()),config.limits));config.measurement_port=&port;auto runtime=required(create_runtime(config));std::uint64_t now=0;
 auto send=[&](auto event){return required(runtime->dispatch(CoreEvent{++now,std::move(event)}));};
 auto effects=send(CoreStart{"adaptive","machine.yaml"});ReadContent read;for(const auto& effect:effects)if(auto item=std::get_if<ReadContent>(&effect))read=*item;
 const std::string authored=R"JSON({"schema_version":"0.1","id":"machine","root":{"id":"root","kind":"container","children":[{"id":"value","kind":"value","bindings":{"value":"10"}}]},"variants":[{"when":"at(machine.capabilities, 'laser')","root":{"id":"root","kind":"container","children":[{"id":"value","kind":"value","bindings":{"value":"20"}}]}}]})JSON";
 auto rendered=[](const std::vector<CoreEffect>& values){for(const auto& effect:values)if(auto render=std::get_if<Render>(&effect))for(const auto& node:render->frame.nodes)if(node.id=="value")return node.value.value_or(JsonValue());return JsonValue();};
 check(rendered(send(ContentLoaded{read.key,read.path,Bytes(authored.begin(),authored.end())}))==JsonValue(10),"runtime initial root");const auto instance=runtime->get_snapshot().screen_instance_id;
 MachineSnapshot machine;machine.session_id=1;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.capabilities={{"laser",true}};check(rendered(send(CoreMachineSnapshot{machine}))==JsonValue(20),"runtime machine switches root");machine.capabilities["laser"]=false;machine.timestamp=2;check(rendered(send(CoreMachineSnapshot{machine}))==JsonValue(10)&&runtime->get_snapshot().screen_instance_id==instance,"runtime machine restores without reload");
 ScreenSession screen;screen.definition=std::make_shared<const ScreenDefinition>(required(decode(R"JSON({"schema_version":"0.1","id":"retirement","state_defaults":{"version":0,"stale":0},"root":{"id":"root","kind":"container","children":[{"id":"owner","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[{"kind":"set_state","scope":"screen","key":"version","value":1},{"kind":"set_state","scope":"screen","key":"stale","value":99}]}]},{"id":"queued","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[{"kind":"set_state","scope":"screen","key":"stale","value":98}]}]}]},"variants":[{"when":"screen.version == 1","root":{"id":"root","kind":"container","children":[{"id":"owner","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[]}]},{"id":"queued","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[{"kind":"set_state","scope":"screen","key":"stale","value":7}]}]}]}}]})JSON")));
 screen.state=screen.definition->state_defaults;std::size_t actions=0;auto error=settle_change_triggers(screen,config,[&]{return BindingSnapshot{screen.state,{},JsonValue(),{},{}};},[&](Action::Scope,const std::string& key,const JsonValue& value){std::uint64_t revision=0;return set_state(screen.state,revision,key,value,config.limits);},[&]{return ++actions<100;});
 check(!error&&*field(screen.state,"stale")==JsonValue(7),"retire queued and remaining actions");
 std::cout<<"Native adaptive variants: "<<(checks-failures)<<" passed, "<<failures<<" failed\n";return failures;
}
