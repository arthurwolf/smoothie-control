#include <functional>
#include "internal.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
std::string read_file(const std::string& path) {
 std::ifstream stream(path,std::ios::binary);
 if(!stream)throw std::runtime_error("Cannot open fixture: "+path);
 return {std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
}
Bytes bytes(const std::string& text){return {text.begin(),text.end()};}
struct FlowPort final:MeasurementPort {
 Result<TextMetrics> measure_text(const TextMeasureRequest& request)override{return Result<TextMetrics>::success({double(request.text.size()*8),16,12});}
 Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}
};
ScError flow_error(const std::string& message){ScError error;error.code="invalid_content";error.message=message;return error;}
/** `settings_flow`: input is JSON {"screen":"<screen definition as a JSON string>","steps":[{"activate":true}|{"host_root":..,"value":..,"rejected":[..]}]}; the result lists, per step, the host-visible effects plus the latest rendered node texts. Mirrors packages/core/src/test/settings_flow.ts. */
Result<JsonValue> run_settings_flow(const std::string& input,const std::string& root){
 using Out=Result<JsonValue>;
 auto parsed=read_restricted_yaml(bytes(input),Limits{});if(!parsed.ok)return Out::failure(parsed.error);
 const auto* scenario=object(parsed.value);if(!scenario)return Out::failure(flow_error("Invalid settings_flow input"));
 FlowPort port;RuntimeConfig config;config.measurement_port=&port;config.viewport.width=320;config.viewport.height=240;
 auto theme=decode_theme(bytes(read_file(root+"/themes/light.yaml")),config.limits,"light.yaml");if(!theme.ok)return Out::failure(theme.error);
 config.theme=theme.value;config.capabilities={{"motion",true}};
 auto created=create_runtime(config);if(!created.ok)return Out::failure(created.error);
 auto runtime=std::move(created.value);std::uint64_t now=0;JsonValue::Object texts;JsonValue::Array unknown;
 auto send=[&](auto event){now+=1;return runtime->dispatch(CoreEvent{now,std::move(event)});};
 auto absorb=[&](const std::vector<CoreEffect>& effects,JsonValue::Array& projected){
  for(const auto& effect:effects){
   if(const auto* render=std::get_if<Render>(&effect)){texts.clear();unknown.clear();for(const auto& node:render->frame().nodes){texts[node.id]=node.text?JsonValue(*node.text):JsonValue();if(node.interaction.unknown)unknown.emplace_back(node.id);}}
   else if(const auto* write=std::get_if<SettingWrite>(&effect))projected.emplace_back(JsonValue::Object{{"kind","setting_write"},{"key",write->key},{"value",write->value}});
   else if(const auto* diagnostic=std::get_if<Diagnostic>(&effect))projected.emplace_back(JsonValue::Object{{"kind","diagnostic"},{"code",diagnostic->error.code},{"message",diagnostic->error.message}});
  }
 };
 const std::string screen_json=string(field(*scenario,"screen"));
 {
  auto started=send(CoreStart{"flow-revision","flow.yaml"});if(!started.ok)return Out::failure(started.error);
  const ReadContent* read=nullptr;for(const auto& effect:started.value)if(const auto* item=std::get_if<ReadContent>(&effect))read=item;
  if(!read)return Out::failure(flow_error("Expected content read"));
  auto loaded=send(ContentLoaded{read->key,read->path,bytes(screen_json)});if(!loaded.ok)return Out::failure(loaded.error);
  JsonValue::Array ignored;absorb(loaded.value,ignored);
 }
 const auto* steps_value=field(*scenario,"steps");const auto* steps=steps_value?array(*steps_value):nullptr;if(!steps)return Out::failure(flow_error("Missing steps"));
 JsonValue::Array results;
 for(const auto& step_value:*steps){
  const auto* step=object(step_value);if(!step)return Out::failure(flow_error("Invalid step"));
  Result<std::vector<CoreEffect>> result;
  if(field(*step,"activate")){InputEvent input;input.kind=InputEvent::Kind::activate;input.source=InputEvent::Source::button;input.timestamp=now+1;result=send(CoreInput{input});}
  else{
   HostRootChanged event;event.root=string(field(*step,"host_root"));if(const auto* value=field(*step,"value"))event.value=*value;
   if(const auto* rejected=field(*step,"rejected"))if(const auto* list=array(*rejected))for(const auto& entry:*list)if(const auto* item=object(entry))event.rejected.push_back({string(field(*item,"key")),string(field(*item,"message"))});
   result=send(std::move(event));
  }
  if(!result.ok){results.emplace_back(JsonValue::Object{{"error",result.error.code}});continue;}
  JsonValue::Array projected;absorb(result.value,projected);
  results.emplace_back(JsonValue::Object{{"effects",std::move(projected)},{"texts",texts},{"unknown",unknown}});
 }
 return Out::success(JsonValue(std::move(results)));
}
Result<JsonValue> run_case(const Object& fixture,const std::string& root) {
 const auto op=string(field(fixture,"op")),input=string(field(fixture,"input"));Limits limits;
 if(op=="yaml")return read_restricted_yaml(bytes(input),limits,string(field(fixture,"id")));
 if(op=="path"){auto value=normalize_content_path(input);return value.ok?Result<JsonValue>::success(value.value):Result<JsonValue>::failure(value.error);}
 if(op=="binding"){
  auto expression=parse_binding(input,limits);if(!expression.ok)return Result<JsonValue>::failure(expression.error);
  BindingSnapshot snapshot;snapshot.screen={{"x",3},{"first",Object{{"a",1}}},{"second",Object{{"a",1}}}};snapshot.session={{"y",4}};snapshot.machine=Object{};snapshot.capabilities={{"motion",true}};
  auto value=evaluate_binding(expression.value,snapshot,limits);if(value.known)return Result<JsonValue>::success(value.value);value.reason.code="unknown";return Result<JsonValue>::failure(value.reason);
 }
 if(op=="number"){NodeDefinition node;node.id="number";node.kind=PrimitiveKind::number_input;node.widget.edit().min=-10;node.widget.edit().max=10;node.widget.edit().step=0.5;auto value=commit_number(input,node);return value.ok?Result<JsonValue>::success(value.value):Result<JsonValue>::failure(value.error);}
 if(op=="screen"){auto value=decode_screen(bytes(input),limits);return value.ok?Result<JsonValue>::success(value.value.id):Result<JsonValue>::failure(value.error);}
 if(op=="screen_nodes"){auto value=decode_screen(bytes(input),limits);if(!value.ok)return Result<JsonValue>::failure(value.error);std::string out;
  std::function<void(const NodeDefinition&)> walk=[&](const NodeDefinition& node){if(node.id.rfind("row_",0)==0)out+=node.id+"="+node.text.value_or("")+" ";for(const auto& child:node.children)walk(child);};walk(value.value.root);return Result<JsonValue>::success(out);}
 if(op=="theme"){auto value=decode_theme(bytes(read_file(root+"/"+input)),limits,input);return value.ok?Result<JsonValue>::success(value.value.id):Result<JsonValue>::failure(value.error);}
 if(op=="settings_flow")return run_settings_flow(input,root);
 if(op=="sha256")return Result<JsonValue>::success(sha256(bytes(input)));
 if(op=="package_metadata"){auto value=decode_package_metadata(bytes(input),limits);return value.ok?Result<JsonValue>::success(value.value.package_id+"|"+value.value.entry_screen+"|"+std::to_string(value.value.plugins.size())+"|"+std::to_string(value.value.warnings.size())):Result<JsonValue>::failure(value.error);}
 throw std::runtime_error("Unknown fixture operation "+op);
}
}
int run_runtime_cases(const std::string& root);
int run_limits_cases();
int run_gesture_cases();
int run_gesture_corpus(const std::string& root);
int run_gesture_settings_corpus(const std::string& root);
int run_adaptive_variant_cases(const std::string& root);
int run_trace(const std::string& root);
int run_trigger_trace(const std::string& root);
int run_trigger_lifecycle_trace(const std::string& root);
int run_trigger_component_trace(const std::string& root);
int run_change_trigger_cases(const std::string& root);
int run_component_cases(const std::string& root);
int run_prefetch_cases(const std::string& root);
int run_scene_cache_cases(const std::string& root);
int run_screen_customization_cases();
int run_package_metadata_cases();
int run_frame_cases();
int run_registry_binary_cases();
int run_screen_pack_cases(const std::string& root);
int run_screen_compiler_cases(const std::string& root);
int main(int argc,char** argv) {
 if(argc==3&&std::string(argv[2])=="--trigger-component-trace")return run_trigger_component_trace(argv[1]);
 if(argc==3&&std::string(argv[2])=="--trigger-lifecycle-trace")return run_trigger_lifecycle_trace(argv[1]);
 if(argc==3&&std::string(argv[2])=="--trigger-trace")return run_trigger_trace(argv[1]);
 if(argc==3&&std::string(argv[2])=="--trace")return run_trace(argv[1]);
 if(argc!=2){std::cerr<<"Expected repository root\n";return 2;}
 try {
  std::ifstream fixtures(std::string(argv[1])+"/contracts/fixtures/runtime-v0.1.jsonl");if(!fixtures)throw std::runtime_error("Missing shared fixtures");
  std::string line;std::size_t passed=0,failed=0;
  while(std::getline(fixtures,line)){
   auto parsed=read_restricted_yaml(bytes(line),Limits{});if(!parsed.ok||!object(parsed.value))throw std::runtime_error("Invalid fixture envelope");
   const auto& fixture=*object(parsed.value);auto result=run_case(fixture,argv[1]);auto expected=field(fixture,"want");auto error=string(field(fixture,"error"));
   bool valid=error.empty()?result.ok&&expected&&result.value==*expected:!result.ok&&(error=="invalid"||result.error.code==error);
   if(!error.empty()&&string(field(fixture,"op"))=="yaml")valid=valid&&result.error.source_line&&*result.error.source_line>=1;
   if(valid)++passed;else{++failed;std::cerr<<"FAIL "<<string(field(fixture,"id"))<<": "<<(result.ok?"unexpected value/success":result.error.code+": "+result.error.message)<<"\n";}
  }
  std::cout<<"Native shared conformance: "<<passed<<" passed, "<<failed<<" failed\n";failed+=std::size_t(run_runtime_cases(argv[1]));failed+=std::size_t(run_limits_cases());failed+=std::size_t(run_gesture_cases());failed+=std::size_t(run_gesture_corpus(argv[1]));failed+=std::size_t(run_gesture_settings_corpus(argv[1]));failed+=std::size_t(run_adaptive_variant_cases(argv[1]));failed+=std::size_t(run_change_trigger_cases(argv[1]));failed+=std::size_t(run_component_cases(argv[1]));failed+=std::size_t(run_prefetch_cases(argv[1]));failed+=std::size_t(run_scene_cache_cases(argv[1]));failed+=std::size_t(run_screen_customization_cases());failed+=std::size_t(run_package_metadata_cases());failed+=std::size_t(run_frame_cases());failed+=std::size_t(run_registry_binary_cases());failed+=std::size_t(run_screen_pack_cases(argv[1]));failed+=std::size_t(run_screen_compiler_cases(argv[1]));return failed?1:0;
 }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 2;}
}
