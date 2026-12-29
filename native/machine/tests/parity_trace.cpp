#include <map>
#include <smoothie_control/machine.hpp>
#include <fstream>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <iomanip>
namespace smoothie_control::detail {
Result<JsonValue> parse_json_text(const std::string&);
JsonValue machine_json(const MachineSnapshot&);
Result<void> preflight_machine(const MachineSnapshot&,const Limits&);
Result<MachineIntent> decode_intent(const JsonValue&,const Limits&);
JsonValue machine_intent_json(const MachineIntent&);
}
using namespace smoothie_control;
namespace {
using O=JsonValue::Object;using A=JsonValue::Array;
const O& object(const JsonValue& v){return std::get<O>(v.data);}
const A& array(const JsonValue& v){return std::get<A>(v.data);}
std::string str(const JsonValue& v){return std::get<std::string>(v.data);}
std::string text(const O& o,const char* k,std::string fallback=""){auto it=o.find(k);
 return it==o.end()?fallback:str(it->second);}
double number(const O& o,const char* k,double fallback=0){auto it=o.find(k);
 return it==o.end()?fallback:std::get<double>(it->second.data);}
bool boolean(const O& o,const char* k,bool fallback=false){auto it=o.find(k);
 return it==o.end()?fallback:std::get<bool>(it->second.data);}
void emit(const JsonValue& v,std::ostream& output=std::cout){std::visit([&output](const auto& x){using T=std::decay_t<decltype(x)>;if constexpr(std::is_same_v<T,std::nullptr_t>)output<<"null";else if constexpr(std::is_same_v<T,bool>)output<<(x?"true":"false");else if constexpr(std::is_same_v<T,double>)output<<std::setprecision(17)<<x;else if constexpr(std::is_same_v<T,std::string>){output<<'"';
 for(unsigned char c:x){if(c=='"'||c=='\\')output<<'\\'<<c;else if(c<32)output<<"\\u00"<<"0123456789abcdef"[c>>4]<<"0123456789abcdef"[c&15];else output<<c;}output<<'"';}else{output<<(std::is_same_v<T,O>?'{':'[');bool first=true;
 for(const auto& e:x){if(!first)output<<',';first=false;if constexpr(std::is_same_v<T,O>){emit(e.first,output);output<<':';emit(e.second,output);}else emit(e,output);}output<<(std::is_same_v<T,O>?'}':']');}},v.data);}
JsonValue measurement(const Measurement& m){return O{{"value",m.value?JsonValue(*m.value):JsonValue(nullptr)},{"unit",m.unit},{"observed_at",double(m.observed_at)},{"validity",m.validity==Measurement::Validity::known?"known":m.validity==Measurement::Validity::stale?"stale":"unknown"}};}
template<class T>void optional_measure(O& o,const char* name,const T& m){if(m)o[name]=measurement(*m);}
JsonValue measurements(const std::map<std::string,Measurement>& m){O o;
 for(const auto& p:m)o[p.first]=measurement(p.second);
 return o;}
JsonValue snapshot(const MachineSnapshot& s){
 const char* states[]={"disconnected","connecting","connected","closing","error"};O caps,homed,endstops;A alarms;
 for(const auto& p:s.capabilities)caps[p.first]=p.second;
 for(const auto& p:s.homed)homed[p.first]=p.second;
 for(const auto& p:s.endstops)endstops[p.first]=p.second;
 for(const auto& p:s.alarms)alarms.emplace_back(O{{"code",p.code},{"message",p.message}});
 O job{{"state",s.job.state}};
 if(s.job.path)job["path"]=*s.job.path;
 if(s.job.reported_name)job["reported_name"]=*s.job.reported_name;
 optional_measure(job,"progress",s.job.progress);optional_measure(job,"total",s.job.total);optional_measure(job,"percent",s.job.percent);optional_measure(job,"elapsed_s",s.job.elapsed_s);optional_measure(job,"remaining_s",s.job.remaining_s);optional_measure(job,"layer",s.job.layer);optional_measure(job,"layer_count",s.job.layer_count);
 O o{{"session_id",double(s.session_id)},{"connection_state",states[int(s.connection_state)]},{"machine_state",s.machine_state},{"timestamp",double(s.timestamp)},{"capabilities",caps},{"axes",measurements(s.axes)},{"work_axes",measurements(s.work_axes)},{"machine_axes",measurements(s.machine_axes)},{"outputs",measurements(s.outputs)},{"temperatures",measurements(s.temperatures)},{"homed",homed},{"endstops",endstops},{"job",job},{"alarms",alarms},{"interface_profile",interface_profile_json(s.interface_profile)}};
 if(s.status_observed_at)o["status_observed_at"]=double(*s.status_observed_at);
 o["status_work_axes"]=measurements(s.status_work_axes);
 o["status_machine_axes"]=measurements(s.status_machine_axes);
 if(s.configured_axes){O axes;for(const auto& [letter,id]:*s.configured_axes)axes[letter]=id;o["configured_axes"]=std::move(axes);}
 if(!s.configured_axis_limits.empty()){
  O limits;
  for(const auto& [axis,limit]:s.configured_axis_limits){
   O fields;
   if(limit.min)fields["min"]=*limit.min;
   if(limit.max)fields["max"]=*limit.max;
   if(limit.max_feed_rate)fields["max_feed_rate"]=*limit.max_feed_rate;
   limits[axis]=std::move(fields);
  }
  o["configured_axis_limits"]=std::move(limits);
 }
 if(s.job_listing){A entries;for(const auto& entry:s.job_listing->entries)entries.emplace_back(O{{"path",entry.path},{"kind",entry.kind},{"selectable",entry.selectable}});o["job_listing"]=O{{"entries",entries},{"complete",s.job_listing->complete}};}
 if(!s.targets.empty())o["targets"]=measurements(s.targets);
 if(s.overrides){O p;optional_measure(p,"feed",s.overrides->feed);optional_measure(p,"speed",s.overrides->speed);optional_measure(p,"flow",s.overrides->flow);o["overrides"]=p;}
 if(s.spindle){O p;optional_measure(p,"speed",s.spindle->speed);o["spindle"]=p;}if(s.laser){O p;optional_measure(p,"power",s.laser->power);o["laser"]=p;}
 optional_measure(o,"tool",s.tool);optional_measure(o,"work_offset",s.work_offset);
 if(s.probe)o["probe"]=*s.probe;
 if(s.door)o["door"]=*s.door;
 if(s.coolant)o["coolant"]=*s.coolant;
 if(s.light)o["light"]=*s.light;
 if(s.sd_present)o["sd_present"]=*s.sd_present?JsonValue(**s.sd_present):JsonValue(nullptr);
 if(s.power){O p{{"state",s.power->state}};optional_measure(p,"voltage",s.power->voltage);optional_measure(p,"current",s.power->current);o["power"]=p;}
 if(s.network){O p{{"connected",s.network->connected?JsonValue(*s.network->connected):JsonValue(nullptr)}};
 if(s.network->ssid)p["ssid"]=*s.network->ssid;
 if(s.network->ip)p["ip"]=*s.network->ip;optional_measure(p,"rssi",s.network->rssi);o["network"]=p;}
 if(s.fans){A p;
 for(const auto& f:*s.fans){O fan{{"id",f.id},{"percent",measurement(f.percent)}};optional_measure(fan,"rpm",f.rpm);p.emplace_back(fan);}o["fans"]=p;}return o;
}
std::string current_scenario;
std::string json_text(const JsonValue& value){std::ostringstream output;emit(value,output);return output.str();}
/** Validate the actual core consumer boundary, independently of the trace projection. */
JsonValue checked_snapshot(const MachineSnapshot& value){
 const auto expected=snapshot(value);
 auto expected_consumer=expected;
 O slots;
 for(char letter:std::string("XYZABC")){
  std::string wire(1,letter);
  std::string axis(1,char(letter-'A'+'a'));
  if(value.configured_axes){
   auto mapped=value.configured_axes->find(wire);
   if(mapped==value.configured_axes->end())continue;
   axis=mapped->second;
  }
  O slot;
  if(auto found=value.status_work_axes.find(axis);found!=value.status_work_axes.end())slot["work"]=measurement(found->second);
  if(auto found=value.status_machine_axes.find(axis);found!=value.status_machine_axes.end())slot["machine"]=measurement(found->second);
  if(value.configured_axis_limits.count(axis))slot["limits"]=std::get<O>(std::get<O>(expected.data).at("configured_axis_limits").data).at(axis);
  if(value.axes.count(axis))slot["axis"]=std::get<O>(std::get<O>(expected.data).at("axes").data).at(axis);
  if(!slot.empty()){slot["id"]=axis;slots[wire]=std::move(slot);}
 }
 if(!slots.empty())std::get<O>(expected_consumer.data)["axis_slots"]=std::move(slots);
 A alarm_messages;
 for(const auto& alarm:value.alarms)
  alarm_messages.emplace_back(!alarm.message.empty()?alarm.message:!alarm.code.empty()?alarm.code:"Alarm details unavailable");
 std::get<O>(expected_consumer.data)["alarm_messages"]=std::move(alarm_messages);
 A fan_choices;
 O fan_by_slot;
 if(value.interface_profile.fan_outputs){
  const auto& outputs=*value.interface_profile.fan_outputs;
  for(std::size_t index=0;index<outputs.size();++index){
   const auto& output=outputs[index];
   const auto slot=std::to_string(index);
   fan_choices.emplace_back(O{{"key",slot},{"text",output.id}});
   fan_by_slot.emplace(slot,O{{"id",output.id},{"unit",output.unit}});
  }
 }
 std::get<O>(expected_consumer.data)["fan_choices"]=std::move(fan_choices);
 std::get<O>(expected_consumer.data)["fan_by_slot"]=std::move(fan_by_slot);
 {// No scenario maps devices: every kind is an empty list, and only the tool buttons depend on the report.
  O devices;
  for(const char* kind:{"fan","switch","hotend","heater","spindle","laser"}){devices.emplace(kind,A{});devices.emplace(std::string(kind)+"_slot",O{});}
  const auto& profile=value.interface_profile;
  const bool counted=profile.status=="ready"&&(profile.extruder||(profile.printer&&!profile.cnc));
  A tools;
  for(std::uint32_t index=0;index<(counted?profile.tool_count:4u)&&index<32;++index)tools.emplace_back(O{{"id",std::to_string(index)},{"label","T"+std::to_string(index)},{"value",double(index)}});
  devices.emplace("tools",double(profile.tool_count));devices.emplace("tool",std::move(tools));devices.emplace("unmapped_count",double(profile.unmapped_count));
  std::get<O>(expected_consumer.data)["devices"]=std::move(devices);
  std::get<O>(expected_consumer.data)["device"]=O{};
 }
 if(value.job_listing){
  auto& listing=std::get<O>(std::get<O>(expected_consumer.data).at("job_listing").data);
  // A path listed twice is never selectable; the folder is named once when every entry shares it.
  std::map<std::string,int> listed;
  for(const auto& entry:value.job_listing->entries)++listed[entry.path];
  const auto folder_of=[](const std::string& path){return path.substr(0,path.rfind('/')+1);};
  std::string folder=value.job_listing->entries.empty()?"":folder_of(value.job_listing->entries.front().path);
  for(const auto& entry:value.job_listing->entries)if(folder_of(entry.path)!=folder){folder.clear();break;}
  A items,select_actions,play_actions,sizes,more;
  O folders,details;
  auto& rows=std::get<A>(listing.at("entries").data);
  for(size_t i=0;i<rows.size();++i)
   std::get<O>(rows[i].data)["bytes"]=value.job_listing->entries[i].bytes;
  O selectable;
  for(const auto& entry:value.job_listing->entries){
   if(selectable.count(entry.path))continue;
   const bool allowed=listed[entry.path]==1&&entry.selectable&&entry.kind!="directory";
   const bool chosen=value.job.path==entry.path&&value.job.state=="selected";
   const auto name=entry.path.substr(folder.size());
   selectable[entry.path]=allowed;
   const bool dir=entry.kind=="directory";
   const auto bytes=dir||entry.bytes.empty()?std::string{}:entry.bytes+" B";
   if(dir)folders[entry.path]=true;
   details[entry.path]=bytes.empty()?entry.path:entry.path+"   "+bytes;
   sizes.emplace_back(O{{"key",entry.path},{"text",bytes.empty()?"—":bytes}});
   more.emplace_back(O{{"key",entry.path},{"text",dir?"—":"…"}});
   items.emplace_back(O{{"key",entry.path},{"text",dir?"›  "+name+"/":(name.empty()?entry.path:name)}});
   select_actions.emplace_back(O{{"key",entry.path},{"text",!allowed?"—":chosen?"●":"✓"}});
   play_actions.emplace_back(O{{"key",entry.path},{"text",allowed?"›":"—"}});
  }
  listing["folder"]=folder;
  listing["sizes"]=sizes;
  listing["more"]=more;
  listing["count"]=double(items.size());
  listing["folders"]=folders;
  listing["details"]=details;
  listing["items"]=std::move(items);
  listing["select_actions"]=std::move(select_actions);
  listing["play_actions"]=std::move(play_actions);
  listing["selectable"]=std::move(selectable);
 }
 const auto actual=detail::machine_json(value);
 if(actual!=expected_consumer)throw std::runtime_error("core machine_json differs from full trace snapshot projection in scenario "+current_scenario+"\nactual="+json_text(actual)+"\nexpected="+json_text(expected_consumer));
 const auto accepted=detail::preflight_machine(value,Limits{});
 if(!accepted.ok)throw std::runtime_error("core preflight rejected service snapshot: "+accepted.error.code);
 return expected;
}
void consumer_regressions(){
 const Limits limits;
 const JsonValue explicit_empty=O{{"kind","set_work_offset"},{"index",1},{"zero_axes",A{}}};
 auto decoded=detail::decode_intent(explicit_empty,limits);
 if(!decoded.ok||!decoded.value.zero_axes_present||!decoded.value.zero_axes.empty()||detail::machine_intent_json(decoded.value)!=explicit_empty)throw std::runtime_error("empty zero_axes presence lost at core content boundary");
 const JsonValue omitted=O{{"kind","set_work_offset"},{"index",1}};
 decoded=detail::decode_intent(omitted,limits);
 if(!decoded.ok||decoded.value.zero_axes_present||detail::machine_intent_json(decoded.value)!=omitted)throw std::runtime_error("omitted zero_axes changed at core content boundary");
 MachineSnapshot reported;
 reported.alarms={{"repeat","First report"},{"repeat","Second report"},{"limit",""},{"",""}};
 reported.interface_profile.fan_outputs=std::vector<FanOutput>{{"part","pwm"},{"case","pwm"}};
 checked_snapshot(reported);
 MachineSnapshot malformed;
 malformed.probe="invalid";
 if(detail::preflight_machine(malformed,limits).ok)throw std::runtime_error("invalid probe enum accepted");
 malformed.probe.reset();malformed.door="invalid";
 if(detail::preflight_machine(malformed,limits).ok)throw std::runtime_error("invalid door enum accepted");
 malformed.door.reset();malformed.coolant="invalid";
 if(detail::preflight_machine(malformed,limits).ok)throw std::runtime_error("invalid coolant enum accepted");
 malformed.coolant.reset();malformed.light="invalid";
 if(detail::preflight_machine(malformed,limits).ok)throw std::runtime_error("invalid light enum accepted");
 malformed.light.reset();malformed.power=MachinePower{};malformed.power->state="invalid";
 if(detail::preflight_machine(malformed,limits).ok)throw std::runtime_error("invalid power enum accepted");
 malformed.power.reset();malformed.fans=std::vector<MachineFan>(limits.max_sequence_items+1);
 if(detail::preflight_machine(malformed,limits).ok)throw std::runtime_error("oversized fan vector accepted");
}
JsonValue key_json(RequestKey k){return O{{"session_id",double(k.session_id)},{"request_id",double(k.request_id)}};}
const char* delivery_name(DeliveryState d){const char* names[]={"not_sent","partially_sent","sent_unacknowledged","acknowledged","outcome_unknown"};
 return names[int(d)];}
DeliveryState delivery(const O& o){const auto name=text(o,"delivery_state","outcome_unknown");
 for(int i=0;i<5;++i)if(name==delivery_name(DeliveryState(i)))return DeliveryState(i);throw std::runtime_error("unknown delivery state");}
JsonValue without_error_messages(const JsonValue& value){
 if(const auto* values=std::get_if<A>(&value.data)){A out;for(const auto& item:*values)out.push_back(without_error_messages(item));return out;}
 if(const auto* values=std::get_if<O>(&value.data)){O out;const auto code=values->find("code"),message=values->find("message");const bool is_error=code!=values->end()&&message!=values->end()&&std::holds_alternative<std::string>(code->second.data)&&std::holds_alternative<std::string>(message->second.data);for(const auto& item:*values)if(!(is_error&&item.first=="message"))out[item.first]=without_error_messages(item.second);return out;}
 return value;
}
JsonValue failure(const ScError& error){O out{{"code",error.code},{"retryable",error.retryable},{"details",without_error_messages(error.details)}};if(error.path)out["path"]=*error.path;if(error.source_line)out["source_line"]=double(*error.source_line);if(error.source_column)out["source_column"]=double(*error.source_column);return out;}
JsonValue effects_json(const std::vector<MachineEffect>& effects){A out;
 for(const auto& effect:effects)std::visit([&](const auto& e){using T=std::decay_t<decltype(e)>;O o;
 if constexpr(std::is_same_v<T,SnapshotChanged>)o={{"kind","snapshot_changed"},{"snapshot",checked_snapshot(e.snapshot)}};
 else if constexpr(std::is_same_v<T,Diagnostic>)o={{"kind","diagnostic"},{"error",e.error.code},{"failure",failure(e.error)}};
 else {o["key"]=key_json(e.key);
 if constexpr(std::is_same_v<T,OpenTransport>)o["kind"]="open_transport";
 else if constexpr(std::is_same_v<T,CloseTransport>)o["kind"]="close_transport";
 else if constexpr(std::is_same_v<T,WriteBytes>||std::is_same_v<T,WebsocketSend>){o["kind"]=std::is_same_v<T,WriteBytes>?"write_bytes":"websocket_send";o["text"]=std::string(e.bytes.begin(),e.bytes.end());}
 else if constexpr(std::is_same_v<T,HttpRequest>){o["kind"]="http_request";o["method"]=e.method;o["path"]=e.path;O headers;
 for(const auto& p:e.headers)headers[p.first]=p.second;o["headers"]=headers;o["text"]=std::string(e.body.begin(),e.body.end());}
 else if constexpr(std::is_same_v<T,MachineRequestCompleted>){o["kind"]="request_completed";o["ok"]=e.result.ok;o["error"]=e.result.ok?JsonValue(nullptr):JsonValue(e.result.error.code);o["value"]=e.result.ok?without_error_messages(e.result.value):JsonValue(nullptr);o["failure"]=e.result.ok?JsonValue(nullptr):failure(e.result.error);o["delivery_state"]=delivery_name(e.delivery_state);o["acknowledged_meaning"]=e.acknowledged_meaning?JsonValue(*e.acknowledged_meaning):JsonValue(nullptr);}}
 out.emplace_back(o);},effect);
 return out;}
struct Authority:AuthorizationPort{bool allowed=true;Result<AuthorizationDecision> authorize(const HostGrantRef&,const Origin&,const MachineIntent&,std::uint64_t)override{AuthorizationDecision d;d.allowed=allowed;
 return Result<AuthorizationDecision>::success(d);}};
MachineIntent intent(const O& o){MachineIntent i;const std::vector<std::string> kinds={"connect","disconnect","refresh_status","query","home","jog","set_output","job_list","job_select","job_start","job_pause","job_resume","job_cancel","stop","console_command","set_override","set_babystep","set_z_offset","set_tool","set_work_offset"};auto name=text(o,"kind");auto at=std::find(kinds.begin(),kinds.end(),name);
 if(at==kinds.end())throw std::runtime_error("unknown fixture intent");i.kind=MachineIntent::Kind(at-kinds.begin());i.query_kind=text(o,"query_kind");i.axis=text(o,"axis");i.target=text(o,"target");i.path=text(o,"path");i.text=text(o,"text");i.output_id=text(o,"output_id");i.unit=text(o,"unit");i.delta=number(o,"delta");i.feed_rate=number(o,"feed_rate");i.value=number(o,"value");i.percent=number(o,"percent");i.tool=number(o,"tool");i.index=number(o,"index",1);
 for(const auto* field:{"axes","zero_axes"}){auto p=o.find(field);
 if(p!=o.end())for(const auto& v:array(p->second))(std::string(field)=="axes"?i.axes:i.zero_axes).push_back(str(v));}i.zero_axes_present=o.count("zero_axes")!=0;
 return i;}
JsonValue run(const O& scenario){current_scenario=text(scenario,"name");Authority authority;MachineConfig c;c.authorization_port=&authority;c.profile.id="regression-profile";c.profile.firmware_generation=text(scenario,"generation","v2")=="v1"?MachineProfile::Generation::v1:MachineProfile::Generation::v2;c.profile.axis_map={{"x","X"},{"y","Y"},{"z","Z"}};c.profile.units={{"x","mm"},{"y","mm"},{"z","mm"}};
 for(const auto* name:{"query.modal_state","query.status","query.temperature","query.endstops","query.homing","query.position","query.job_progress","job.list","job.select","job.start","job.pause","job.resume","job.cancel","home","jog","console","stop","override","override.feed","override.flow","babystep","z_offset","tool","work_offset","query.job_time"})c.profile.capabilities[name]=true;c.profile.capabilities["protocol.grbl_mode"]=false;
 if(boolean(scenario,"output_mapping")){c.profile.units["laser"]="normalized";OutputMapping output;output.id="laser";output.kind=OutputMapping::Kind::spindle;output.unit="normalized";output.min=0;output.max=1;output.write.on_code="M3";output.write.off_code="M5";output.write.parameter="S";c.profile.output_map.push_back(output);}
 if(scenario.count("firmware_version"))c.profile.firmware_version=text(scenario,"firmware_version");
 if(scenario.count("capabilities"))for(const auto& p:object(scenario.at("capabilities")))c.profile.capabilities[p.first]=std::get<bool>(p.second.data);
 c.limits.max_receive_bytes=4096;c.limits.max_write_bytes=128;c.limits.max_queue_depth=4;c.limits.max_receive_work_per_turn=4096;c.limits.connect_timeout_ms=100;c.limits.read_timeout_ms=100;c.limits.write_timeout_ms=50;c.telemetry_policy.stale_after_ms=100;c.telemetry_policy.poll_interval_ms=0;
 if(scenario.count("limits")){const auto& limits=object(scenario.at("limits"));if(limits.count("max_write_bytes"))c.limits.max_write_bytes=std::size_t(number(limits,"max_write_bytes"));if(limits.count("max_response_bytes"))c.limits.max_response_bytes=std::size_t(number(limits,"max_response_bytes"));}
 auto created=create_machine_service(c);
 if(!created.ok)throw std::runtime_error(created.error.code);auto service=std::move(created.value);std::map<int,RequestKey> channels;int next_channel=0;JsonValue last_snapshot=nullptr;A turns;
 for(const auto& row:array(scenario.at("events"))){const auto& o=object(row);auto kind=text(o,"kind");
 if(kind=="authorize"){authority.allowed=boolean(o,"allowed");turns.emplace_back(O{{"effects",A{}},{"snapshot",last_snapshot}});continue;}
 RequestKey key{U32(number(o,"session_id",1)),U32(number(o,"id"))};auto alias=int(number(o,"channel",next_channel));
 if(channels.count(alias)&&kind!="cancel_request"&&kind!="transport_write_completed")key=channels.at(alias);
 MachineEvent e;e.now_ms=std::uint64_t(number(o,"now_ms",1));
 if(kind=="request"){MachineRequest r;r.key={U32(number(o,"session_id",1)),U32(number(o,"id"))};r.intent=intent(object(o.at("intent")));r.origin.service=Origin::Service::platform;r.origin.session_id=r.key.session_id;r.grant_ref={r.key.session_id,"test-only-host-grant"};e.data=MachineRequestEvent{r};}
 else if(kind=="host_observation")e.data=HostObservation{o.at("observation")};
 else if(kind=="transport_opened")e.data=TransportOpened{key};else if(kind=="transport_closed")e.data=TransportClosed{key};else if(kind=="cancel_request")e.data=CancelRequest{key};
 else if(kind=="transport_data"){auto s=text(o,"text");e.data=TransportData{key,Bytes(s.begin(),s.end())};}
 else if(kind=="transport_error")e.data=TransportError{key,sc_error(text(o,"error","io_failure"),"fixture transport error"),delivery(o)};
 else if(kind=="transport_write_completed")e.data=TransportWriteCompleted{key,std::size_t(number(o,"accepted_bytes")),delivery(o)};
 else if(kind=="tick")e.data=Tick{};else if(kind=="shutdown")e.data=Shutdown{};else throw std::runtime_error("unknown fixture event");
 auto result=service->dispatch(e);
 for(const auto& effect:result.value){if(auto p=std::get_if<OpenTransport>(&effect))channels[++next_channel]=p->key;
 if(auto p=std::get_if<SnapshotChanged>(&effect))last_snapshot=checked_snapshot(p->snapshot);}
 turns.emplace_back(O{{"effects",effects_json(result.value)},{"snapshot",last_snapshot},{"dispatch_error",result.ok?JsonValue(nullptr):JsonValue(result.error.code)},{"dispatch_failure",result.ok?JsonValue(nullptr):failure(result.error)}});
 }return O{{"name",text(scenario,"name")},{"turns",turns}};
}
}
int main(int argc,char** argv){try{consumer_regressions();if(argc!=2)throw std::runtime_error("pass shared fixture path");std::ifstream f(argv[1]);std::stringstream bytes;bytes<<f.rdbuf();auto fixture=smoothie_control::detail::parse_json_text(bytes.str());
 if(!fixture.ok)throw std::runtime_error(fixture.error.message);A out;
 for(const auto& s:array(object(fixture.value).at("scenarios")))out.push_back(run(object(s)));emit(out);std::cout<<'\n';
 return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';
 return 1;}}
