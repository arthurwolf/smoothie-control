#include "internal/service.hpp"
#include <algorithm>
#include <cmath>
#include <regex>
namespace smoothie_control::machine_detail {
namespace {
Measurement known(double value,const std::string& unit,std::uint64_t now){Measurement m;m.value=value;m.unit=unit;m.observed_at=now;m.validity=Validity::known;return m;}
}
TelemetryStore::TelemetryStore(const MachineConfig& config):config_(config){
 snapshot.configured_axis_limits=config.profile.axis_limits;
 snapshot.configured_axes.emplace();
 for(const auto& [id,letter]:config.profile.axis_map)snapshot.configured_axes->emplace(letter,id);
 snapshot.capabilities=effective_capabilities(config.profile);for(const auto& axis:config.profile.axis_map){Measurement m;m.unit=config.profile.units.at(axis.first);snapshot.axes.emplace(axis.first,std::move(m));}for(const auto& output:machine_models(config.profile).outputs){Measurement m;m.unit=output.unit;snapshot.outputs.emplace(output.id,std::move(m));}
}
void TelemetryStore::release_observations(){
 extras.clear();labels.clear();host_keys.clear();fan_order.clear();machine_axes.clear();homed.clear();endstops.clear();temperature_targets.clear();job_total.reset();length_mode.reset();length_mode_at.reset();status_observed_at.reset();playback_idle_observed_at.reset();paused_by_service=false;
 snapshot=MachineSnapshot{};
}
bool TelemetryStore::stale(std::uint64_t now,bool force){
 bool changed=false;auto expire=[&](std::map<std::string,Measurement>& fields){for(auto& field:fields)if(field.second.validity==Validity::known&&(force||(now>=field.second.observed_at&&now-field.second.observed_at>=config_.telemetry_policy.stale_after_ms))){field.second.validity=Validity::stale;changed=true;}};
 if(force||(length_mode_at&&now-*length_mode_at>=config_.telemetry_policy.stale_after_ms)){length_mode.reset();length_mode_at.reset();}
 for(auto& entry:extras)if(entry.second.validity==Validity::known&&((force&&!host_keys.count(entry.first))||(now>=entry.second.observed_at&&now-entry.second.observed_at>=config_.telemetry_policy.stale_after_ms))){entry.second.validity=Validity::stale;changed=true;}
 for(auto& entry:labels)if(entry.second.validity==Validity::known&&((force&&!host_keys.count(entry.first))||(now>=entry.second.observed_at&&now-entry.second.observed_at>=config_.telemetry_policy.stale_after_ms))){entry.second.validity=Validity::stale;changed=true;}
 expire(machine_axes);expire(homed);expire(endstops);expire(temperature_targets);
 if(job_total&&job_total->validity==Validity::known&&(force||(now>=job_total->observed_at&&now-job_total->observed_at>=config_.telemetry_policy.stale_after_ms))){job_total->validity=Validity::stale;changed=true;}
 expire(snapshot.axes);expire(snapshot.outputs);expire(snapshot.temperatures);
 if(snapshot.job.progress&&snapshot.job.progress->validity==Validity::known&&(force||(now>=snapshot.job.progress->observed_at&&now-snapshot.job.progress->observed_at>=config_.telemetry_policy.stale_after_ms))){snapshot.job.progress->validity=Validity::stale;changed=true;}
 if(force||(playback_idle_observed_at&&now-*playback_idle_observed_at>=config_.telemetry_policy.stale_after_ms)){
  if(playback_idle_observed_at&&capability(config_.profile,"jog.extruder"))changed=true;
  playback_idle_observed_at.reset();
 }
 if(force||(status_observed_at&&now-*status_observed_at>=config_.telemetry_policy.stale_after_ms)){
  changed=changed||snapshot.machine_state!="unknown"||!snapshot.status_work_axes.empty()||!snapshot.status_machine_axes.empty();
  snapshot.machine_state="unknown";snapshot.status_work_axes.clear();snapshot.status_machine_axes.clear();status_observed_at.reset();
 }
 return changed;
}
void TelemetryStore::invalidate_motion(bool own_jog){
 // Our own jog keeps the controller in a state that still accepts another jog; the next status poll corrects it.
 const auto& job_state=snapshot.job.state;
 if(own_jog&&(snapshot.machine_state=="Idle"||snapshot.machine_state=="Jog")&&job_state!="running"&&job_state!="starting"&&job_state!="pause_requested"&&job_state!="resume_requested"&&job_state!="cancelling"&&job_state!="suspended"&&job_state!="paused"){own_jog_active=true;snapshot.machine_state="Jog";return;}
 own_jog_active=false;
 const auto invalidate=[](std::map<std::string,Measurement>& fields){for(auto& field:fields)if(field.second.validity==Validity::known)field.second.validity=Validity::stale;};
 snapshot.status_work_axes.clear();snapshot.status_machine_axes.clear();invalidate(snapshot.axes);invalidate(machine_axes);invalidate(homed);snapshot.machine_state="unknown";status_observed_at.reset();length_mode.reset();length_mode_at.reset();
}
bool TelemetryStore::observe(const std::string& line,const std::string& kind,std::uint64_t now){
 if(line=="!!"||line=="Entering Alarm/Halt state"||starts(line,"ok Emergency Stop Requested")||starts(line,"ALARM:")||starts(line,"error:Alarm lock")){snapshot.machine_state="Alarm";snapshot.status_work_axes.clear();snapshot.status_machine_axes.clear();status_observed_at=now;snapshot.timestamp=now;if(snapshot.alarms.size()==service_limits(config_).max_errors)snapshot.alarms.erase(snapshot.alarms.begin());snapshot.alarms.push_back({"controller_alarm",line});return true;}
 if(line=="File selected"&&kind!="job_select"){snapshot.job=MachineJob{};playback_idle_observed_at.reset();snapshot.timestamp=now;paused_by_service=false;return true;}
 if(kind=="modal_state"&&starts(line,"[GC:")&&line.size()>5&&line.back()==']'){
  auto modal=line.substr(4,line.size()-5);
  if(modal.find_first_of("[]")!=std::string::npos)return false;
  std::replace(modal.begin(),modal.end(),'\t',' ');
  auto tokens=split(modal,' ');
  std::size_t modes=0,offsets=0;std::string mode;int offset=0;
  for(const auto& token:tokens){
   if(token=="G20"||token=="G21"){++modes;mode=token=="G20"?"in":"mm";}
   if(token.size()==3&&token[0]=='G'&&token[1]=='5'&&token[2]>='4'&&token[2]<='9'){
    ++offsets;offset=token[2]-'3';
   }else if(token.size()==5&&starts(token,"G59.")&&token[4]>='1'&&token[4]<='3'){
    ++offsets;offset=6+(token[4]-'0');
   }
  }
  if(modes!=1)return false;
  length_mode=mode;length_mode_at=now;
  if(offsets==1)set_extra("work_offset",offset,"index",now);
  else if(offsets>1||!host_keys.count("work_offset")){extras.erase("work_offset");host_keys.erase("work_offset");}
  return true;
 }
 if(line=="Suspended"){playback_idle_observed_at.reset();snapshot.job.state="suspended";snapshot.timestamp=now;paused_by_service=false;for(const auto& key:{"job.elapsed_s","job.remaining_s","job.percent"}){extras.erase(key);host_keys.erase(key);}return true;}
 if(line=="Done printing file"||line=="Done printing file."){snapshot.job.state="complete";playback_idle_observed_at.reset();snapshot.timestamp=now;return true;}
 if(kind=="status"&&!line.empty()&&(config_.profile.firmware_generation==MachineProfile::Generation::v2||(line.size()>2&&line.front()=='<'&&line.back()=='>'))){
  if(config_.profile.firmware_generation==MachineProfile::Generation::v1&&line.substr(1,line.size()-2).find_first_of("<>")!=std::string::npos)return false;
  const auto payload=line.front()=='<'&&line.back()=='>'?std::string_view(line).substr(1,line.size()-2):std::string_view(line);
  const auto fields=split(payload,'|');if(fields.size()>service_limits(config_).max_fields||fields.empty())return false;const auto state_parts=split(fields[0],':');const std::set<std::string> valid{"Idle","Run","Hold","Home","Alarm","Sleep","Jog","Door","Check"};if(!valid.count(state_parts[0])||state_parts.size()>2)return false;if(state_parts.size()==2){if(state_parts[1].empty())return false;for(char c:state_parts[1])if(c<'0'||c>'9')return false;}
  // Smoothieware reports Run for every move, jogs included: while our own jog is in flight and no file job runs, that Run is a Jog; any other state ends it.
  {const auto& js=snapshot.job.state;const bool file_job_busy=js=="running"||js=="starting"||js=="pause_requested"||js=="resume_requested"||js=="cancelling"||js=="suspended"||js=="paused";
   snapshot.machine_state=(fields[0]=="Run"&&own_jog_active&&!file_job_busy)?std::string("Jog"):fields[0];if(fields[0]!="Run")own_jog_active=false;}
  if(state_parts[0]!="Alarm")snapshot.alarms.clear();
  snapshot.timestamp=now;status_observed_at=now;
  // Retain both coordinate frames from this response only.
  snapshot.status_work_axes.clear();snapshot.status_machine_axes.clear();
  for(const auto& coordinate_kind:{"WPos:","MPos:"}){std::size_t count=0;std::string encoded;for(const auto& field:fields)if(starts(field,coordinate_kind)){count++;encoded=field;}if(count!=1)continue;auto values=split(std::string_view(encoded).substr(5),',');auto& axes=std::string(coordinate_kind)=="WPos:"?snapshot.axes:machine_axes;for(const auto& axis:config_.profile.axis_map){const auto offset=std::string("XYZABC").find(axis.second);if(offset>=values.size())continue;auto number=parse_decimal(values[offset]);if(number.ok){auto observed=coordinate(number.value,axis.first,axis.second,std::string(coordinate_kind)=="MPos:",now);axes[axis.first]=observed;auto& sample=std::string(coordinate_kind)=="WPos:"?snapshot.status_work_axes:snapshot.status_machine_axes;sample[axis.first]=observed;}}}
  const auto single=[&](const std::string& prefix)->std::optional<std::string>{std::optional<std::string> value;std::size_t count=0;for(const auto& field:fields)if(starts(field,prefix)){value=field.substr(prefix.size());++count;}return count==1?value:std::nullopt;};
  const auto feed=single("F:");if(feed){const auto parts=split(*feed,',');if(parts.size()>=2&&parts.size()<=3){const auto value=parse_decimal(parts.back());if(value.ok&&value.value>=0&&value.value<=10000)set_extra("override.feed",value.value,"percent",now);}}
  const auto laser=single("L:"),spindle=single("S:");if(laser){const auto value=parse_decimal(*laser);if(value.ok&&value.value>=0&&value.value<=100)set_extra("laser.power",value.value,"percent",now);extras.erase("spindle.speed");host_keys.erase("spindle.speed");}else if(spindle){const auto value=parse_decimal(*spindle);if(value.ok&&value.value>=0&&value.value<=1000000)set_extra("spindle.speed",value.value,"rpm",now);}
  return true;
 }
 if(kind=="position"){
  auto fields=numeric_fields(starts(line,"ok ")?std::string_view(line).substr(3):std::string_view(line));if(!fields.ok)return false;bool found=false;
  for(const auto& axis:config_.profile.axis_map){auto number=fields.value.find(axis.second);if(number==fields.value.end())continue;snapshot.axes[axis.first]=coordinate(number->second,axis.first,axis.second,false,now);found=true;}if(found)snapshot.timestamp=now;return found;
 }
 if(kind=="temperature"){
  auto fields=numeric_fields(starts(line,"ok ")?std::string_view(line).substr(3):std::string_view(line));if(!fields.ok)return false;bool found=false;
  for(const auto& field:fields.value){if(field.first.empty()||field.first.size()>32)continue;bool identifier=true;for(char c:field.first)identifier=identifier&&((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_');if(!identifier||!((field.first[0]>='A'&&field.first[0]<='Z')||(field.first[0]>='a'&&field.first[0]<='z'))||(snapshot.temperatures.size()>=service_limits(config_).max_fields&&!snapshot.temperatures.count(field.first)))continue;snapshot.temperatures[field.first]=known(field.second,"celsius",now);found=true;
   const auto marker=field.first+":";auto at=line.find(marker);if(at!=std::string::npos&&(at==0||line[at-1]==' '||line[at-1]=='\t')){at+=marker.size();auto slash=line.find('/',at);auto next=line.find(':',at);if(slash!=std::string::npos&&(next==std::string::npos||slash<next)){auto start=slash+1;while(start<line.size()&&(line[start]==' '||line[start]=='\t'))start++;auto end=line.find_first_of(" \t",start);auto target=parse_decimal(std::string_view(line).substr(start,end==std::string::npos?std::string::npos:end-start));if(target.ok)temperature_targets[field.first]=known(target.value,"celsius",now);}}}if(found)snapshot.timestamp=now;return found;
 }
 if(kind=="job_progress"){
  if(starts(line,"SD printing byte ")){auto values=split(std::string_view(line).substr(17),'/');if(values.size()!=2)return false;for(const auto& part:values){if(part.empty())return false;for(char c:part)if(c<'0'||c>'9')return false;}auto current=parse_decimal(values[0]),total=parse_decimal(values[1]);if(!current.ok||!total.ok||current.value<0||total.value<=0||current.value>total.value||total.value>9007199254740991.0)return false;playback_idle_observed_at.reset();if(snapshot.job.state=="selected"&&current.value==0){snapshot.timestamp=now;return true;}if(snapshot.job.state=="selected"||snapshot.job.state=="complete"){snapshot.job=MachineJob{};paused_by_service=false;}job_total=known(total.value,"byte",now);if(config_.profile.firmware_generation!=MachineProfile::Generation::v2&&!capability(config_.profile,"query.job_time"))snapshot.job.state=snapshot.job.state=="cancelling"?"cancelling":paused_by_service?"paused":"running";snapshot.job.progress=known(current.value,"byte",now);snapshot.timestamp=now;return true;}
  if(line=="Not SD printing"||line=="Not currently playing"){
   auto& job=snapshot.job;
   playback_idle_observed_at.reset();
   // A negative playback report does not contradict an acknowledged selection or an explicit completion.
   if(job.state=="complete")playback_idle_observed_at=now;
   if(job.state!="selected"&&job.state!="complete"){
    if(paused_by_service&&job.state!="cancelling")job.state="paused";
    else {job=MachineJob{};playback_idle_observed_at=now;paused_by_service=false;job_total.reset();for(const auto& key:{"job.elapsed_s","job.remaining_s","job.percent"}){extras.erase(key);host_keys.erase(key);}}
   }
   snapshot.timestamp=now;return true;
  }
 }
 if(kind=="job_time"){
  std::smatch match;const std::regex pattern("^file: ([ -~]{0,255}),  *([0-9]{1,3})(?:[.]0)? % complete, elapsed time: ([0-9]{2,6}):([0-9]{2}):([0-9]{2})(?:, est time: ([0-9]{2,6}):([0-9]{2}):([0-9]{2}))?$");
  if(std::regex_match(line,match,pattern)){
   const auto seconds=[&](int index)->std::optional<double>{const auto h=parse_decimal(match[index].str()),m=parse_decimal(match[index+1].str()),sec=parse_decimal(match[index+2].str());if(!h.ok||!m.ok||!sec.ok||m.value>=60||sec.value>=60)return std::nullopt;return h.value*3600+m.value*60+sec.value;};
   const auto elapsed=seconds(3);const auto percent=parse_decimal(match[2].str());const auto remaining=match[6].matched?seconds(6):std::nullopt;
   if(!elapsed||!percent.ok||percent.value>100||(match[6].matched&&!remaining))return false;
   // Byte reports also describe paused files. Use named timing when available.
   if((config_.profile.firmware_generation==MachineProfile::Generation::v2||capability(config_.profile,"query.job_time"))&&!match[1].str().empty()&&snapshot.job.state!="cancelling"){
    if(snapshot.job.path&&*snapshot.job.path!=match[1].str())snapshot.job.path.reset();
    snapshot.job.state="running";paused_by_service=false;playback_idle_observed_at.reset();
   }
   set_extra("job.elapsed_s",*elapsed,"second",now);set_extra("job.percent",percent.value,"percent",now);if(remaining)set_extra("job.remaining_s",*remaining,"second",now);else{extras.erase("job.remaining_s");host_keys.erase("job.remaining_s");}snapshot.timestamp=now;return true;
  }
  static const std::regex paused("^SD print is paused at [0-9]{1,20}/[0-9]{1,20}$");
  const bool paused_report=std::regex_match(line,paused);
  if(paused_report){
   if(snapshot.job.state!="selected"&&snapshot.job.state!="cancelling"){
    snapshot.job.state="paused";
    if(!paused_by_service)snapshot.job.path.reset();
   }
   playback_idle_observed_at.reset();snapshot.timestamp=now;
  }
  if(line=="Not currently playing"||line=="File size is unknown"||paused_report){for(const auto& key:{"job.elapsed_s","job.remaining_s","job.percent"}){extras.erase(key);host_keys.erase(key);}return true;}
 }
 if(kind=="endstops"||kind=="homing"){
  auto fields=numeric_fields(line);if(!fields.ok)return false;bool found=false;
  for(const auto& field:fields.value){if(field.second!=0&&field.second!=1)continue;
   if(kind=="homing"){for(const auto& axis:config_.profile.axis_map)if(axis.second==field.first){homed[axis.first]=known(field.second,"boolean",now);found=true;}}
   else if(!field.first.empty()){const auto suffix=field.first.substr(1);if(suffix!=""&&suffix!="_min"&&suffix!="_max")continue;for(const auto& axis:config_.profile.axis_map)if(axis.second==field.first.substr(0,1)){endstops[field.first]=known(field.second,"boolean",now);found=true;}}
  }return found;
 }
 return false;
}
void TelemetryStore::set_extra(const std::string& key,double value,const std::string& unit,std::uint64_t now){extras[key]=known(value,unit,now);host_keys.erase(key);}
Measurement TelemetryStore::coordinate(double value,const std::string& id,const std::string& letter,bool machine,std::uint64_t now)const{
 const auto& unit=config_.profile.units.at(id);if(machine&&(letter=="A"||letter=="B"||letter=="C"))return known(value,unit,now);
 // Modal and position replies are separate reads; active jobs can change units between them.
 const auto state=split(snapshot.machine_state,':')[0];const bool moving=state=="Run"||state=="Hold"||state=="Home"||snapshot.job.state=="starting"||snapshot.job.state=="running"||snapshot.job.state=="resume_requested"||snapshot.job.state=="cancelling";
 if(moving||unit!="mm"||!length_mode||!length_mode_at||now-*length_mode_at>=config_.telemetry_policy.stale_after_ms){auto m=known(value,"controller_length",now);m.validity=Validity::unknown;return m;}
 return known(*length_mode=="in"?value*25.4:value,"mm",now);
}
JsonValue TelemetryStore::query_result(const std::string& kind)const{
 const auto measurement=[](const Measurement& m)->JsonValue{return JsonValue::Object{{"value",m.value?JsonValue(*m.value):JsonValue(nullptr)},{"unit",m.unit},{"observed_at",double(m.observed_at)},{"validity",m.validity==Validity::known?"known":m.validity==Validity::stale?"stale":"unknown"}};};
 const auto fields=[&](const std::map<std::string,Measurement>& source)->JsonValue{JsonValue::Object result;for(const auto& field:source)result[field.first]=measurement(field.second);return result;};
 if(kind=="modal_state")return JsonValue::Object{{"length_mode",length_mode?JsonValue(*length_mode):JsonValue(nullptr)},{"observed_at",length_mode_at?JsonValue(double(*length_mode_at)):JsonValue(nullptr)}};
 if(kind=="status")return JsonValue::Object{{"machine_state",snapshot.machine_state},{"observed_at",status_observed_at?JsonValue(double(*status_observed_at)):JsonValue(nullptr)},{"work",fields(snapshot.axes)},{"machine",fields(machine_axes)}};
 if(kind=="position")return JsonValue::Object{{"coordinates","work"},{"axes",fields(snapshot.axes)}};
 if(kind=="temperature")return JsonValue::Object{{"current",fields(snapshot.temperatures)},{"target",fields(temperature_targets)}};
 if(kind=="homing")return JsonValue::Object{{"axes",fields(homed)}};
 if(kind=="endstops")return JsonValue::Object{{"endstops",fields(endstops)}};
 if(kind=="job_time"){JsonValue::Object result;for(const auto& key:{"elapsed_s","remaining_s","percent"}){const auto field=extras.find(std::string("job.")+key);result[key]=field==extras.end()?JsonValue(nullptr):measurement(field->second);}return result;}
 if(kind=="job_progress")return JsonValue::Object{{"state",snapshot.job.state},{"idle_observed_at",(snapshot.job.state=="complete"||(snapshot.job.state=="unknown"&&!snapshot.job.path))&&playback_idle_observed_at?JsonValue(double(*playback_idle_observed_at)):JsonValue(nullptr)},{"path",snapshot.job.path?JsonValue(*snapshot.job.path):JsonValue(nullptr)},{"current",snapshot.job.progress?measurement(*snapshot.job.progress):JsonValue(nullptr)},{"total",job_total?measurement(*job_total):JsonValue(nullptr)}};
 return nullptr;
}
MachineSnapshot TelemetryStore::export_snapshot()const{
 auto result=snapshot;result.work_axes=snapshot.axes;result.machine_axes=machine_axes;
 for(const auto& axis:config_.profile.axis_map){auto field=homed.find(axis.first);result.homed[axis.first]=field==homed.end()||field->second.validity!=Validity::known?"unknown":field->second.value&&*field->second.value==1?"known_homed":"known_unhomed";}
 for(const auto& field:endstops)result.endstops[field.first]=field.second.validity!=Validity::known?"unknown":field.second.value&&*field.second.value==1?"triggered":"open";
 result.targets=temperature_targets;
 if(capability(config_.profile,"jog.extruder"))result.capabilities["jog.extruder.idle"]=playback_idle_observed_at.has_value();
 result.job.total=job_total;
 if(snapshot.job.progress&&snapshot.job.progress->value&&job_total&&job_total->value&&*job_total->value>0&&snapshot.job.progress->validity!=Validity::unknown&&job_total->validity!=Validity::unknown){auto percent=known(std::clamp(*snapshot.job.progress->value*100/ *job_total->value,0.0,100.0),"percent",std::min(snapshot.job.progress->observed_at,job_total->observed_at));if(snapshot.job.progress->validity!=Validity::known||job_total->validity!=Validity::known)percent.validity=Validity::stale;result.job.percent=percent;}else if(extras.count("job.percent"))result.job.percent=extras.at("job.percent");
 const auto field=[&](const std::string& key)->std::optional<Measurement>{const auto entry=extras.find(key);return entry==extras.end()?std::nullopt:std::optional<Measurement>(entry->second);};
 result.job.elapsed_s=field("job.elapsed_s");result.job.remaining_s=field("job.remaining_s");result.job.layer=field("job.layer");result.job.layer_count=field("job.layer_count");
 MachineOverrides overrides;overrides.feed=field("override.feed");overrides.speed=field("override.speed");overrides.flow=field("override.flow");if(overrides.feed||overrides.speed||overrides.flow)result.overrides=overrides;
 if(const auto speed=field("spindle.speed"))result.spindle=MachineSpindle{speed};
 if(const auto power=field("laser.power"))result.laser=MachineLaser{power};
 result.tool=field("tool");result.work_offset=field("work_offset");
 const auto label=[&](const std::string& key)->std::optional<std::string>{const auto entry=labels.find(key);if(entry==labels.end())return std::nullopt;if(entry->second.validity!=Validity::known)return "unknown";const auto value=std::get_if<std::string>(&entry->second.value.data);return value?std::optional<std::string>(*value):std::nullopt;};
 result.probe=label("probe");result.door=label("door");result.coolant=label("coolant");result.light=label("light");
 const auto boolean=[&](const std::string& key)->std::optional<bool>{const auto entry=labels.find(key);if(entry==labels.end()||entry->second.validity!=Validity::known)return std::nullopt;const auto value=std::get_if<bool>(&entry->second.value.data);return value?std::optional<bool>(*value):std::nullopt;};
 if(labels.count("sd_present"))result.sd_present.emplace(boolean("sd_present"));
 if(labels.count("power.state")){MachinePower power;power.state=label("power.state").value_or("unknown");power.voltage=field("power.voltage");power.current=field("power.current");result.power=power;}
 if(labels.count("network.connected")){MachineNetwork network;network.connected=boolean("network.connected");for(const auto& key:{"ssid","ip"}){const auto entry=labels.find(std::string("network.")+key);if(entry!=labels.end()&&entry->second.validity==Validity::known){const auto value=std::get_if<std::string>(&entry->second.value.data);if(value){if(std::string(key)=="ssid")network.ssid=*value;else network.ip=*value;}}}network.rssi=field("network.rssi");result.network=network;}
 std::vector<MachineFan> fans;for(const auto& id:fan_order){const auto percent=field("fan."+id+".percent");if(percent)fans.push_back(MachineFan{id,*percent,field("fan."+id+".rpm")});}if(!fans.empty())result.fans=fans;
 return result;
}

}
