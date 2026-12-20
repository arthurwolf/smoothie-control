#include <iomanip>
#include <sstream>
#include "internal.hpp"
#include "components.hpp"
#include "registry_json.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
template<class T>T required(Result<T> r){if(!r.ok)throw std::runtime_error(r.error.code+": "+r.error.message);return std::move(r.value);}
void json(std::ostream& out,const JsonValue& value){std::visit([&](const auto& item){using T=std::decay_t<decltype(item)>;if constexpr(std::is_same_v<T,std::nullptr_t>)out<<"null";else if constexpr(std::is_same_v<T,bool>)out<<(item?"true":"false");else if constexpr(std::is_same_v<T,double>)out<<std::setprecision(17)<<item;else if constexpr(std::is_same_v<T,std::string>){out<<'"';for(unsigned char c:item){if(c=='"'||c=='\\')out<<'\\';if(c=='\n')out<<"\\n";else out<<char(c);}out<<'"';}else if constexpr(std::is_same_v<T,Array>){out<<'[';bool first=true;for(const auto& child:item){if(!first)out<<',';first=false;json(out,child);}out<<']';}else{out<<'{';bool first=true;for(const auto& child:item){if(!first)out<<',';first=false;json(out,JsonValue(child.first));out<<':';json(out,child.second);}out<<'}';}},value.data);}
}
int run_trigger_trace(const std::string& root){
 std::ifstream file(root+"/contracts/fixtures/change-triggers-v0.1.json");if(!file)throw std::runtime_error("Missing trigger fixture");std::string text{std::istreambuf_iterator<char>(file),{}};auto fixture=required(parse_json_text(text));Array traces;
 for(const auto& case_value:*array(*field(*object(fixture),"cases"))){const auto& c=*object(case_value);ScreenSession screen;screen.definition=std::make_shared<const ScreenDefinition>(required(decode_screen_value(*field(c,"screen"),Limits{})));screen.state=screen.definition->state_defaults;screen.id=1;RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;Object session=screen.definition->session_defaults;JsonValue machine;Array steps;
  auto settle=[&](const std::string& label){std::size_t actions=0;auto error=settle_change_triggers(screen,config,[&]{return BindingSnapshot{screen.state,session,machine,config.capabilities,{}};},[&](Action::Scope scope,const std::string& key,const JsonValue& value){std::uint64_t revision=0;return set_state(scope==Action::Scope::screen?screen.state:session,revision,key,value,config.limits);},[&]{return ++actions<=config.limits.max_actions_per_dispatch;});Array diagnostics;if(error)diagnostics.emplace_back(error->code);steps.emplace_back(Object{{"label",label},{"screen",screen.state},{"diagnostics",std::move(diagnostics)}});};
  settle("initialize");if(auto list=field(c,"steps"))for(const auto& step:*array(*list)){const auto& v=*object(step);if(auto patch=field(v,"screen_patch"))for(const auto& kv:*object(*patch))screen.state[kv.first]=kv.second;if(auto patch=field(v,"session_patch"))for(const auto& kv:*object(*patch))session[kv.first]=kv.second;if(auto value=field(v,"machine"))machine=*value;if(auto viewport=field(v,"viewport")){const auto& vp=*object(*viewport);config.viewport.width=number(field(vp,"width"),config.viewport.width);config.viewport.height=number(field(vp,"height"),config.viewport.height);config.viewport.density=number(field(vp,"density"),config.viewport.density);config.viewport.shape=string(field(vp,"shape"))=="round"?Viewport::Shape::round:Viewport::Shape::rect;}settle(string(field(v,"label")));}traces.emplace_back(Object{{"name",string(field(c,"name"))},{"steps",std::move(steps)}});
 }
 json(std::cout,traces);std::cout<<'\n';return 0;
}

int run_change_trigger_cases(const std::string& root){
 int failures=0,checks=0;auto check=[&](bool ok,const char* label){checks++;if(!ok){std::cerr<<"FAIL trigger "<<label<<'\n';failures++;}};
 auto decode=[&](const std::string& text){return decode_screen_value(required(parse_json_text(text)),Limits{});};
 const std::string valid=R"({"schema_version":"0.1","id":"alarm","state_defaults":{"source":false,"latched":false},"on_change":[{"id":"latch","watch":"screen.source","initial":true,"then":[{"kind":"set_state","scope":"screen","key":"latched","value":true,"if":"screen.source"}]}],"root":{"id":"root","kind":"container"}})";
 auto decoded=decode(valid);check(decoded.ok,"decode valid");if(decoded.ok){ScreenSession screen;screen.definition=std::make_shared<const ScreenDefinition>(decoded.value);screen.state=screen.definition->state_defaults;RuntimeConfig config;Object session;std::size_t action_count=0;auto settle=[&]{return settle_change_triggers(screen,config,[&]{return BindingSnapshot{screen.state,session,JsonValue(),{}, {}};},[&](Action::Scope scope,const std::string& key,const JsonValue& value){std::uint64_t revision=0;return set_state(scope==Action::Scope::screen?screen.state:session,revision,key,value,config.limits);},[&]{return ++action_count<1000;});};check(!settle(),"initial settles");screen.state["source"]=true;check(!settle()&&boolean(field(screen.state,"latched")),"alarm latches");screen.state["source"]=false;check(!settle()&&boolean(field(screen.state,"latched")),"alarm remains latched");const auto before=action_count;check(!settle()&&action_count==before,"equal suppresses");}
 for(const auto& watch:{std::string("1"),std::string("time.ms"),std::string("pointer.x")}){auto bad=valid;bad.replace(bad.find("screen.source"),13,watch);check(!decode(bad).ok,"reject invalid dependency");}
 auto unsafe=valid;const std::string state_action=R"("kind":"set_state","scope":"screen","key":"latched","value":true)";unsafe.replace(unsafe.find(state_action),state_action.size(),R"("kind":"back")");check(!decode(unsafe).ok,"reject machine-capable action lane");
 // Runtime ownership: covered screens retain their baseline, restoration catches up,
 // and late completions cannot resurrect a replaced subscription owner.
 struct Port:MeasurementPort {Result<TextMetrics> measure_text(const TextMeasureRequest& r)override{return Result<TextMetrics>::success({double(r.text.size()*8),16,12});}Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}} port;
 std::ifstream theme_file(root+"/themes/light.yaml");std::string theme_text{std::istreambuf_iterator<char>(theme_file),{}};RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;config.measurement_port=&port;config.theme=required(decode_theme(Bytes(theme_text.begin(),theme_text.end()),config.limits));auto runtime=required(create_runtime(config));std::uint64_t now=0;
 auto send=[&](auto event){return required(runtime->dispatch(CoreEvent{++now,std::move(event)}));};
 auto read_effect=[&](const std::vector<CoreEffect>& effects){for(const auto& effect:effects)if(auto read=std::get_if<ReadContent>(&effect))return *read;throw std::runtime_error("Missing read");};
 auto load=[&](const std::string& content,const std::string& path){auto effects=runtime->get_snapshot().stack_depth?send(CoreNavigate{path}):send(CoreStart{"triggers",path});auto read=read_effect(effects);return send(ContentLoaded{read.key,read.path,Bytes(content.begin(),content.end())});};
 auto rendered_count=[&](const std::vector<CoreEffect>& effects){for(const auto& effect:effects)if(auto render=std::get_if<Render>(&effect))for(const auto& node:render->frame().nodes)if(node.id=="count")return node.value.value_or(JsonValue());return JsonValue();};
 const std::string owner=R"({"schema_version":"0.1","id":"owner","state_defaults":{"count":0},"on_change":[{"id":"watch","watch":"machine.connection_state","then":[{"kind":"set_state","scope":"screen","key":"count","value":{"expr":"screen.count+1"}}]}],"root":{"id":"root","kind":"container","children":[{"id":"count","kind":"value","bindings":{"value":"screen.count"}}]}})";
 load(owner,"owner.yaml");MachineSnapshot machine;machine.session_id=1;machine.connection_state=MachineSnapshot::ConnectionState::connected;check(rendered_count(send(CoreMachineSnapshot{machine}))==JsonValue(1),"runtime machine update");
 const std::string other=R"({"schema_version":"0.1","id":"other","root":{"id":"root","kind":"container"}})";load(other,"other.yaml");machine.connection_state=MachineSnapshot::ConnectionState::disconnected;send(CoreMachineSnapshot{machine});InputEvent input;input.kind=InputEvent::Kind::back;input.timestamp=now+1;check(rendered_count(send(CoreInput{input}))==JsonValue(2),"covered catchup");
 auto reads=send(CoreNavigate{"late.yaml",Action::NavigationMode::replace});auto late=read_effect(reads);input.timestamp=now+1;send(CoreInput{input});auto late_effects=send(ContentLoaded{late.key,late.path,Bytes(other.begin(),other.end())});check(runtime->get_snapshot().screen_id==std::optional<std::string>("owner"),"late content cannot replace owner");check(std::none_of(late_effects.begin(),late_effects.end(),[](const CoreEffect& effect){return std::holds_alternative<MachineRequestEffect>(effect);}),"late content grants no machine operation");
 std::cout<<"Native change-trigger cases: "<<(checks-failures)<<" passed, "<<failures<<" failed\n";return failures;
}

int run_trigger_lifecycle_trace(const std::string& root){
 struct Port:MeasurementPort {
  Result<TextMetrics> measure_text(const TextMeasureRequest& request)override{return Result<TextMetrics>::success({double(request.text.size()*8),16,12});}
  Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}
 } port;
 std::ifstream theme_file(root+"/themes/light.yaml");
 std::string theme_text{std::istreambuf_iterator<char>(theme_file),{}};
 RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;config.measurement_port=&port;
 config.theme=required(decode_theme(Bytes(theme_text.begin(),theme_text.end()),config.limits));
 auto runtime=required(create_runtime(config));std::uint64_t now=0;Array trace;
 auto send=[&](const std::string& label,auto event){
  auto effects=required(runtime->dispatch(CoreEvent{++now,std::move(event)}));
  if(label.empty())return effects;
  const auto snapshot=runtime->get_snapshot();JsonValue count,total;Array diagnostics;std::size_t machine_effects=0;
  for(const auto& effect:effects){
   if(auto render=std::get_if<Render>(&effect))for(const auto& node:render->frame().nodes){if(node.id=="count")count=node.value.value_or(JsonValue());if(node.id=="total")total=node.value.value_or(JsonValue());}
   if(auto diagnostic=std::get_if<Diagnostic>(&effect))diagnostics.emplace_back(diagnostic->error.code);
   if(std::holds_alternative<MachineRequestEffect>(effect))machine_effects++;
  }
  trace.emplace_back(Object{{"label",label},{"screen",snapshot.screen_id?JsonValue(*snapshot.screen_id):JsonValue()},{"instance",snapshot.screen_instance_id?JsonValue(double(*snapshot.screen_instance_id)):JsonValue()},{"stack",double(snapshot.stack_depth)},{"count",count},{"total",total},{"diagnostics",std::move(diagnostics)},{"machine_effects",double(machine_effects)}});
  return effects;
 };
 auto read=[&](const std::vector<CoreEffect>& effects){for(const auto& effect:effects)if(auto value=std::get_if<ReadContent>(&effect))return *value;throw std::runtime_error("Missing lifecycle content read");};
 const std::string owner=R"({"schema_version":"0.1","id":"owner","state_defaults":{"count":0},"session_defaults":{"total":0},"on_change":[{"id":"watch","watch":"machine.connection_state","then":[{"kind":"set_state","scope":"screen","key":"count","value":{"expr":"screen.count+1"}}]},{"id":"total","watch":"machine.connection_state","then":[{"kind":"set_state","scope":"session","key":"total","value":{"expr":"session.total+1"}}]}],"root":{"id":"root","kind":"container","children":[{"id":"count","kind":"value","bindings":{"value":"screen.count"}},{"id":"total","kind":"value","bindings":{"value":"session.total"}}]}})";
 const std::string other=R"({"schema_version":"0.1","id":"other","root":{"id":"root","kind":"container"}})";
 auto first=read(send("",CoreStart{"triggers","owner.yaml"}));
 send("initialize",ContentLoaded{first.key,first.path,Bytes(owner.begin(),owner.end())});
 MachineSnapshot machine;machine.session_id=1;machine.connection_state=MachineSnapshot::ConnectionState::connected;
 send("connected",CoreMachineSnapshot{machine});
 auto cover=read(send("",CoreNavigate{"other.yaml"}));
 send("covered",ContentLoaded{cover.key,cover.path,Bytes(other.begin(),other.end())});
 machine.connection_state=MachineSnapshot::ConnectionState::disconnected;
 send("covered-update",CoreMachineSnapshot{machine});
 InputEvent input;input.kind=InputEvent::Kind::back;input.timestamp=now+1;
 send("restored",CoreInput{input});
 auto late=read(send("pending",CoreNavigate{"late.yaml",Action::NavigationMode::replace}));
 input.timestamp=now+1;send("canceled",CoreInput{input});
 send("late",ContentLoaded{late.key,late.path,Bytes(other.begin(),other.end())});
 auto replace=read(send("",CoreNavigate{"owner.yaml",Action::NavigationMode::replace}));
 send("replacement",ContentLoaded{replace.key,replace.path,Bytes(owner.begin(),owner.end())});
 send("equal-tick",Tick{});
 machine.connection_state=MachineSnapshot::ConnectionState::connected;send("replacement-connected",CoreMachineSnapshot{machine});
 json(std::cout,trace);std::cout<<'\n';return 0;
}

int run_trigger_component_trace(const std::string& root){
 std::ifstream file(root+"/contracts/fixtures/change-trigger-component-v0.1.json");
 if(!file)throw std::runtime_error("Missing component trigger fixture");
 const std::string text{std::istreambuf_iterator<char>(file),{}};
 const auto fixture=required(parse_json_text(text));const auto& envelope=*object(fixture);
 struct Registry:ComponentRegistry {
  std::map<std::string,std::string> definitions;
  bool contains(std::string_view kind)const override{return definitions.count(std::string(kind))>0;}
  ComponentLookup lookup(std::string_view kind)const override{auto found=definitions.find(std::string(kind));return found==definitions.end()?ComponentLookup{}:component_from_json_text(kind,found->second);}
  std::size_t count()const override{return definitions.size();}
 } registry;
 for(const auto& entry:*object(*field(envelope,"registry"))){std::ostringstream encoded;json(encoded,entry.second);registry.definitions.emplace(entry.first,encoded.str());}
 ScreenSession screen;screen.id=1;screen.definition=std::make_shared<const ScreenDefinition>(required(decode_screen_value(*field(envelope,"screen"),Limits{},&registry)));screen.state=screen.definition->state_defaults;
 Object session=screen.definition->session_defaults;RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;
 Array triggers;std::function<void(const NodeDefinition&)> visit=[&](const NodeDefinition& node){
  for(const auto& trigger:node.on_change){Array actions;for(const auto& action:trigger.then)actions.emplace_back(Object{{"key",action.key},{"condition",action.condition?JsonValue(*action.condition):JsonValue()},{"value_expr",action.value_expr?JsonValue(*action.value_expr):JsonValue()}});triggers.emplace_back(Object{{"owner",node.id},{"id",trigger.id},{"watch",trigger.watch},{"actions",std::move(actions)}});}
  for(const auto& child:node.children)visit(child);
 };visit(screen.definition->root);
 std::size_t actions=0;auto error=settle_change_triggers(screen,config,[&]{return BindingSnapshot{screen.state,session,JsonValue(),{}, {}};},[&](Action::Scope scope,const std::string& key,const JsonValue& value){std::uint64_t revision=0;return set_state(scope==Action::Scope::screen?screen.state:session,revision,key,value,config.limits);},[&]{return ++actions<=config.limits.max_actions_per_dispatch;});
 if(error)throw std::runtime_error(error->code+": "+error->message);
 json(std::cout,Object{{"triggers",std::move(triggers)},{"screen",screen.state}});std::cout<<'\n';return 0;
}
