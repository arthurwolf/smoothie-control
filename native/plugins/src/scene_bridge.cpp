#include "internal.hpp"
#include <smoothie_control/core.hpp>
#include <algorithm>
#include <cmath>
namespace smoothie_control::plugins {
namespace {
Result<Route> invalid(const char* message){return Result<Route>::failure(sc_error("invalid_payload",message));}
bool path(const std::string& value){return normalize_content_path(value).ok;}
bool integer(double n,double maximum){return std::isfinite(n)&&n>=0&&n<=maximum&&std::floor(n)==n;}
Result<MachineIntent> intent(const JsonValue& value){
 const auto kind=text(field(value,"kind"));if(!kind)return Result<MachineIntent>::failure(sc_error("invalid_payload","MachineIntent required"));MachineIntent out;
 const std::map<std::string,std::pair<MachineIntent::Kind,std::vector<std::string>>> kinds={{"connect",{MachineIntent::Kind::connect,{}}},{"disconnect",{MachineIntent::Kind::disconnect,{}}},{"refresh_status",{MachineIntent::Kind::refresh_status,{}}},{"query",{MachineIntent::Kind::query,{"query_kind"}}},{"home",{MachineIntent::Kind::home,{"axes"}}},{"jog",{MachineIntent::Kind::jog,{"axis","delta","feed_rate"}}},{"set_output",{MachineIntent::Kind::set_output,{"output_id","value","unit"}}},{"job_list",{MachineIntent::Kind::job_list,{}}},{"job_select",{MachineIntent::Kind::job_select,{"path"}}},{"job_start",{MachineIntent::Kind::job_start,{}}},{"job_pause",{MachineIntent::Kind::job_pause,{}}},{"job_resume",{MachineIntent::Kind::job_resume,{}}},{"job_cancel",{MachineIntent::Kind::job_cancel,{}}},{"stop",{MachineIntent::Kind::stop,{}}},{"console_command",{MachineIntent::Kind::console_command,{"text"}}}};
 auto found=kinds.find(*kind);auto object=std::get_if<JsonValue::Object>(&value.data);if(found==kinds.end()||!object)return Result<MachineIntent>::failure(sc_error("invalid_payload","Unknown machine intent"));
 for(const auto& pair:*object)if(pair.first!="kind"&&std::find(found->second.second.begin(),found->second.second.end(),pair.first)==found->second.second.end())return Result<MachineIntent>::failure(sc_error("invalid_payload","Unknown intent/authority field"));
 for(const auto& name:found->second.second)if(!object->count(name))return Result<MachineIntent>::failure(sc_error("invalid_payload","Missing intent field"));
 out.kind=found->second.first;
 const std::pair<const char*,std::string*> string_fields[]={{"axis",&out.axis},{"query_kind",&out.query_kind},{"output_id",&out.output_id},{"unit",&out.unit},{"path",&out.path},{"text",&out.text}};
 for(const auto& pair:string_fields){if(!field(value,pair.first))continue;auto s=text(field(value,pair.first));if(!s||s->empty()||s->size()>4096)return Result<MachineIntent>::failure(sc_error("invalid_payload","Invalid intent string"));*pair.second=*s;}
 const std::pair<const char*,double*> numeric_fields[]={{"delta",&out.delta},{"feed_rate",&out.feed_rate},{"value",&out.value}};
 for(const auto& pair:numeric_fields){if(!field(value,pair.first))continue;auto n=number(field(value,pair.first));if(!n||!std::isfinite(*n))return Result<MachineIntent>::failure(sc_error("invalid_payload","Invalid intent number"));*pair.second=*n;}
 if(out.kind==MachineIntent::Kind::jog&&out.feed_rate<=0)return Result<MachineIntent>::failure(sc_error("invalid_payload","Feed rate must be positive"));
 if(out.kind==MachineIntent::Kind::job_select&&!path(out.path))return Result<MachineIntent>::failure(sc_error("invalid_path","Machine file path"));
 if(out.kind==MachineIntent::Kind::home){const auto* axes=field(value,"axes");auto array=axes?std::get_if<JsonValue::Array>(&axes->data):nullptr;if(!array||array->size()>16)return Result<MachineIntent>::failure(sc_error("invalid_payload","Invalid axes"));for(const auto& axis:*array){auto s=text(&axis);if(!s||s->empty()||s->size()>32)return Result<MachineIntent>::failure(sc_error("invalid_payload","Invalid axis"));out.axes.push_back(*s);}}
 return Result<MachineIntent>::success(std::move(out));
}
}
Result<Route> route_operation(const GuestRequest& request,RequestKey key,const Scope& scope,const Budgets& limits){
 const auto& p=request.payload;Route out;
 if(request.operation=="scene.present"){
  if(!fields(p,{"screen"},{"screen"}))return invalid("scene.present fields");
  // Task 01 owns complete screen semantics, shared with package content.
  Limits canonical;canonical.max_nodes=limits.scene_nodes;canonical.max_depth=limits.json_depth;canonical.max_document_bytes=limits.json_bytes;
  canonical.max_draw_primitives=limits.scene_nodes;canonical.max_dialogs=std::min<std::size_t>(8,limits.handles);auto screen=decode_screen_value(*field(p,"screen"),canonical);if(!screen.ok)return Result<Route>::failure(screen.error);
  out.effects.emplace_back(SceneChanged{scope.session_id,std::move(screen.value),key,scope.scene_revision+1});out.scene=true;
 }else if(request.operation=="navigation.request"){
  if(!fields(p,{"action"},{"action"}))return invalid("Navigation fields");
  const auto& a=*field(p,"action");
  auto kind=text(field(a,"kind"));
  Action action;
  if(kind=="back"&&fields(a,{"kind"},{"kind"}))action.kind=Action::Kind::back;
  else if(kind=="navigate"&&fields(a,{"kind","target","mode"},{"kind","target","mode"})){auto target=text(field(a,"target")),mode=text(field(a,"mode"));
  if(!target||!path(*target)||(mode!="push"&&mode!="replace"))return invalid("Invalid navigation target/mode");
  action.kind=Action::Kind::navigate;
  action.target=*target;
  action.mode=mode=="push"?Action::NavigationMode::push:Action::NavigationMode::replace;
  }else return invalid("Canonical navigate/back required");
  out.effects.emplace_back(PluginCoreAction{key,scope.session_id,std::move(action)});
 }else if(request.operation=="dialog.open"){
  if(!fields(p,{"dialog"},{"dialog"}))return invalid("Dialog fields");
  const auto& d=*field(p,"dialog");
  if(!fields(d,{"id","text","choices","cancelable","input"},{"id","text","choices","cancelable"}))return invalid("Unknown dialog field");
  auto id=text(field(d,"id")),message=text(field(d,"text"));
  auto cancel=field(d,"cancelable");
  auto choices=field(d,"choices");
  auto array=choices?std::get_if<JsonValue::Array>(&choices->data):nullptr;
  if(!id||id->empty()||id->size()>64||id->find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos||!message||message->size()>16384||!cancel||!std::holds_alternative<bool>(cancel->data)||!array||array->empty()||array->size()>16)return invalid("Invalid dialog");
  if(scope.used_dialogs.size()>=limits.handles||scope.used_dialogs.count(*id))return Result<Route>::failure(sc_error("resource_exhausted","Dialog handles"));
  DialogDefinition dialog;dialog.id=std::to_string(scope.session_id)+":"+*id;dialog.text=*message;dialog.cancelable=std::get<bool>(cancel->data);std::set<std::string> ids;
  for(const auto& c:*array){auto cid=text(field(c,"id")),label=text(field(c,"label"));if(!fields(c,{"id","label"},{"id","label"})||!cid||cid->empty()||cid->size()>64||!label||label->empty()||label->size()>1024||ids.count(*cid))return invalid("Invalid choice");ids.insert(*cid);dialog.choices.push_back({*cid,*label});}
  if(auto input=field(d,"input")){if(!fields(*input,{"kind","max_length","min","max"},{"kind"}))return invalid("Dialog input fields");auto kind=text(field(*input,"kind"));if(kind!="text"&&kind!="number")return invalid("Dialog input kind");DialogInput value;value.kind=kind=="text"?DialogInput::Kind::text:DialogInput::Kind::number;if(auto n=number(field(*input,"max_length"))){if(!integer(*n,16384))return invalid("Input length");value.max_length=std::size_t(*n);}for(auto name:{"min","max","max_length"})if(field(*input,name)&&!number(field(*input,name)))return invalid("Numeric dialog input option required");value.min=number(field(*input,"min"));value.max=number(field(*input,"max"));if(value.min&&value.max&&*value.min>*value.max)return invalid("Input range");dialog.input=value;}
  out.effects.emplace_back(DialogRequest{key,std::move(dialog)});out.opened_dialog=*id;
 }else if(request.operation=="dialog.close"){
  if(!fields(p,{"dialog_id","result"},{"dialog_id"}))return invalid("Close dialog fields");
  auto id=text(field(p,"dialog_id"));
  if(!id||!scope.dialogs.count(*id))return Result<Route>::failure(sc_error("invalid_handle","Foreign/retired dialog"));
  Action action;
  action.kind=Action::Kind::close_dialog;
  action.dialog_id=std::to_string(scope.session_id)+":"+*id;
  if(auto v=field(p,"result"))action.result=*v;
  out.effects.emplace_back(PluginCoreAction{key,scope.session_id,std::move(action)});
  out.closed_dialog=*id;
 }else if(request.operation=="state.get"||request.operation=="state.set"){
  bool set=request.operation=="state.set";if(set?!fields(p,{"key","value"},{"key","value"}):!fields(p,{"key"},{"key"}))return invalid("State fields");auto name=text(field(p,"key"));if(!name||name->empty()||name->size()>128||name->find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-")!=std::string::npos)return invalid("State key");PluginStateRequest state;state.key=key;state.session_id=scope.session_id;state.operation=set?PluginStateRequest::Operation::set:PluginStateRequest::Operation::get;state.state_key=scope.package_id+"/"+scope.plugin_id+"/"+*name;if(set)state.value=*field(p,"value");out.effects.emplace_back(std::move(state));
 }else if(request.operation=="machine.request"){
  if(!fields(p,{"intent"},{"intent"}))return invalid("Machine fields");
  auto parsed=intent(*field(p,"intent"));
  if(!parsed.ok)return Result<Route>::failure(parsed.error);
  Origin origin;
  origin.service=Origin::Service::plugin;
  origin.session_id=scope.session_id;
  origin.plugin_id=scope.plugin_id;
  out.effects.emplace_back(MachineRequestEffect{key,std::move(parsed.value),origin});
 }else if(request.operation=="sound.play"){
  if(!fields(p,{"asset","tone"},{})||bool(field(p,"asset"))==bool(field(p,"tone")))return invalid("Exactly one sound source required");
  PluginSoundRequest sound;
  sound.key=key;
  if(auto asset=text(field(p,"asset"))){if(!path(*asset))return invalid("Sound path");sound.asset=AssetReference{scope.package_revision,*asset};}else{auto t=field(p,"tone");if(!t||!fields(*t,{"frequency_hz","duration_ms"},{"frequency_hz","duration_ms"}))return invalid("Tone fields");auto frequency=number(field(*t,"frequency_hz")),duration=number(field(*t,"duration_ms"));if(!frequency||!duration||*frequency<20||*frequency>20000||*duration<1||*duration>10000)return invalid("Tone range");sound.tone=Tone{*frequency,*duration};}out.effects.emplace_back(sound);
 }else if(request.operation=="asset.read"){
  if(!fields(p,{"path","offset","length","encoding"},{"path","offset","length","encoding"}))return invalid("Asset fields");
  auto file=text(field(p,"path")),encoding=text(field(p,"encoding"));
  auto offset=number(field(p,"offset")),length=number(field(p,"length"));
  if(!file||!path(*file)||!offset||!integer(*offset,std::min<double>(9007199254740991.0,double(std::numeric_limits<std::size_t>::max())))||!length||!integer(*length,limits.asset_bytes)||!*length||*offset>9007199254740991.0-*length||(encoding!="bytes"&&encoding!="utf8"))return invalid("Asset slice");
  out.effects.emplace_back(ReadPluginAsset{key,{scope.package_revision,*file},std::size_t(*length),std::size_t(*offset),*encoding});
 }else if(request.operation=="lifecycle.finish"){
  if(!fields(p,{"result"},{}))return invalid("Finish fields");
  out.finish=field(p,"result")?*field(p,"result"):JsonValue();
 }else return Result<Route>::failure(sc_error("unsupported_operation","Unknown operation"));
 return Result<Route>::success(std::move(out));
}
}
