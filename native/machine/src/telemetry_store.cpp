#include "internal/service.hpp"
#include <algorithm>
#include <cmath>
namespace smoothie_control::machine_detail {
namespace {
Measurement known(double value,const std::string& unit,std::uint64_t now){Measurement m;m.value=value;m.unit=unit;m.observed_at=now;m.validity=Validity::known;return m;}
}
TelemetryStore::TelemetryStore(const MachineConfig& config):config_(config){
 snapshot.capabilities=effective_capabilities(config.profile);for(const auto& axis:config.profile.axis_map){Measurement m;m.unit=config.profile.units.at(axis.first);snapshot.axes.emplace(axis.first,std::move(m));}for(const auto& output:machine_models(config.profile).outputs){Measurement m;m.unit=output.unit;snapshot.outputs.emplace(output.id,std::move(m));}
}
void TelemetryStore::release_observations(){
 machine_axes.clear();homed.clear();endstops.clear();temperature_targets.clear();job_total.reset();length_mode.reset();length_mode_at.reset();status_observed_at.reset();paused_by_service=false;
 snapshot=MachineSnapshot{};
}
bool TelemetryStore::stale(std::uint64_t now,bool force){
 bool changed=false;auto expire=[&](std::map<std::string,Measurement>& fields){for(auto& field:fields)if(field.second.validity==Validity::known&&(force||now-field.second.observed_at>=config_.telemetry_policy.stale_after_ms)){field.second.validity=Validity::stale;changed=true;}};
 if(force||(length_mode_at&&now-*length_mode_at>=config_.telemetry_policy.stale_after_ms)){length_mode.reset();length_mode_at.reset();}
 expire(machine_axes);expire(homed);expire(endstops);expire(temperature_targets);
 if(job_total&&job_total->validity==Validity::known&&(force||now-job_total->observed_at>=config_.telemetry_policy.stale_after_ms)){job_total->validity=Validity::stale;changed=true;}
 expire(snapshot.axes);expire(snapshot.outputs);expire(snapshot.temperatures);
 if(snapshot.job.progress&&snapshot.job.progress->validity==Validity::known&&(force||now-snapshot.job.progress->observed_at>=config_.telemetry_policy.stale_after_ms)){snapshot.job.progress->validity=Validity::stale;changed=true;}
 if(force||(status_observed_at&&now-*status_observed_at>=config_.telemetry_policy.stale_after_ms)){changed=changed||snapshot.machine_state!="unknown";snapshot.machine_state="unknown";status_observed_at.reset();}return changed;
}
void TelemetryStore::invalidate_motion(){
 const auto invalidate=[](std::map<std::string,Measurement>& fields){for(auto& field:fields)if(field.second.validity==Validity::known)field.second.validity=Validity::stale;};
 invalidate(snapshot.axes);invalidate(machine_axes);invalidate(homed);snapshot.machine_state="unknown";status_observed_at.reset();length_mode.reset();length_mode_at.reset();
}
bool TelemetryStore::observe(const std::string& line,const std::string& kind,std::uint64_t now){
 if(line=="!!"||line=="Entering Alarm/Halt state"||starts(line,"ok Emergency Stop Requested")||starts(line,"ALARM:")||starts(line,"error:Alarm lock")){snapshot.machine_state="Alarm";status_observed_at=now;snapshot.timestamp=now;if(snapshot.alarms.size()==service_limits(config_).max_errors)snapshot.alarms.erase(snapshot.alarms.begin());snapshot.alarms.push_back({"controller_alarm","Controller reports alarm/halt"});return true;}
 if(line=="File selected"&&kind!="job_select"){snapshot.job=MachineJob{};snapshot.timestamp=now;paused_by_service=false;return true;}
 if(kind=="modal_state"&&starts(line,"[GC:")&&line.size()>5&&line.back()==']'){auto modal=line.substr(4,line.size()-5);if(modal.find_first_of("[]")!=std::string::npos)return false;std::replace(modal.begin(),modal.end(),'\t',' ');auto tokens=split(modal,' ');std::size_t found=0;std::string mode;for(const auto& token:tokens)if(token=="G20"||token=="G21"){found++;mode=token=="G20"?"in":"mm";}if(found!=1)return false;length_mode=mode;length_mode_at=now;return true;}
 if(line=="Suspended"){snapshot.job.state="suspended";snapshot.timestamp=now;paused_by_service=false;return true;}
 if(line=="Done printing file"||line=="Done printing file."){snapshot.job.state="complete";snapshot.timestamp=now;return true;}
 if(kind=="status"&&!line.empty()&&(config_.profile.firmware_generation==MachineProfile::Generation::v2||(line.size()>2&&line.front()=='<'&&line.back()=='>'))){
  if(config_.profile.firmware_generation==MachineProfile::Generation::v1&&line.substr(1,line.size()-2).find_first_of("<>")!=std::string::npos)return false;
  const auto payload=line.front()=='<'&&line.back()=='>'?std::string_view(line).substr(1,line.size()-2):std::string_view(line);
  const auto fields=split(payload,'|');if(fields.size()>service_limits(config_).max_fields||fields.empty())return false;const auto state_parts=split(fields[0],':');const std::set<std::string> valid{"Idle","Run","Hold","Home","Alarm","Sleep","Jog","Door","Check"};if(!valid.count(state_parts[0])||state_parts.size()>2)return false;if(state_parts.size()==2){if(state_parts[1].empty())return false;for(char c:state_parts[1])if(c<'0'||c>'9')return false;}
  snapshot.machine_state=fields[0];snapshot.timestamp=now;status_observed_at=now;
  for(const auto& coordinate_kind:{"WPos:","MPos:"}){std::size_t count=0;std::string encoded;for(const auto& field:fields)if(starts(field,coordinate_kind)){count++;encoded=field;}if(count!=1)continue;auto values=split(std::string_view(encoded).substr(5),',');auto& axes=std::string(coordinate_kind)=="WPos:"?snapshot.axes:machine_axes;for(const auto& axis:config_.profile.axis_map){const auto offset=std::string("XYZABC").find(axis.second);if(offset>=values.size())continue;auto number=parse_decimal(values[offset]);if(number.ok)axes[axis.first]=coordinate(number.value,axis.first,axis.second,std::string(coordinate_kind)=="MPos:",now);}}
  return true;
 }
 if(kind=="position"){
  auto fields=numeric_fields(starts(line,"ok ")?std::string_view(line).substr(3):std::string_view(line));if(!fields.ok)return false;bool found=false;
  for(const auto& axis:config_.profile.axis_map){auto number=fields.value.find(axis.second);if(number==fields.value.end())continue;snapshot.axes[axis.first]=coordinate(number->second,axis.first,axis.second,false,now);found=true;}if(found)snapshot.timestamp=now;return found;
 }
 if(kind=="temperature"){
  auto fields=numeric_fields(starts(line,"ok ")?std::string_view(line).substr(3):std::string_view(line));if(!fields.ok)return false;bool found=false;
  for(const auto& field:fields.value){if(field.first.empty()||field.first.size()>32)continue;bool identifier=true;for(char c:field.first)identifier=identifier&&((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_');if(!identifier||(snapshot.temperatures.size()>=service_limits(config_).max_fields&&!snapshot.temperatures.count(field.first)))continue;snapshot.temperatures[field.first]=known(field.second,"celsius",now);found=true;
   const auto marker=field.first+":";auto at=line.find(marker);if(at!=std::string::npos&&(at==0||line[at-1]==' '||line[at-1]=='\t')){at+=marker.size();auto slash=line.find('/',at);auto next=line.find(':',at);if(slash!=std::string::npos&&(next==std::string::npos||slash<next)){auto start=slash+1;while(start<line.size()&&(line[start]==' '||line[start]=='\t'))start++;auto end=line.find_first_of(" \t",start);auto target=parse_decimal(std::string_view(line).substr(start,end==std::string::npos?std::string::npos:end-start));if(target.ok)temperature_targets[field.first]=known(target.value,"celsius",now);}}}if(found)snapshot.timestamp=now;return found;
 }
 if(kind=="job_progress"){
  if(starts(line,"SD printing byte ")){auto values=split(std::string_view(line).substr(17),'/');if(values.size()!=2)return false;for(const auto& part:values){if(part.empty())return false;for(char c:part)if(c<'0'||c>'9')return false;}auto current=parse_decimal(values[0]),total=parse_decimal(values[1]);if(!current.ok||!total.ok||current.value<0||total.value<=0||current.value>total.value)return false;if(snapshot.job.state=="selected"||snapshot.job.state=="complete"){snapshot.job=MachineJob{};paused_by_service=false;}job_total=known(total.value,"byte",now);snapshot.job.state=snapshot.job.state=="cancelling"?"cancelling":paused_by_service?"paused":"running";snapshot.job.progress=known(current.value,"byte",now);snapshot.timestamp=now;return true;}
  if(line=="Not SD printing"||line=="Not currently playing"){snapshot.job.state=snapshot.job.state=="cancelling"?"unknown":paused_by_service?"paused":"unknown";snapshot.timestamp=now;return true;}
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
Measurement TelemetryStore::coordinate(double value,const std::string& id,const std::string& letter,bool machine,std::uint64_t now)const{
 const auto& unit=config_.profile.units.at(id);if(machine&&(letter=="A"||letter=="B"||letter=="C"))return known(value,unit,now);
 // Modal and position replies are separate reads; active jobs can change units between them.
 const auto state=split(snapshot.machine_state,':')[0];const bool moving=state=="Run"||state=="Hold"||state=="Home"||state=="Jog"||snapshot.job.state=="starting"||snapshot.job.state=="running"||snapshot.job.state=="resume_requested"||snapshot.job.state=="cancelling";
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
 if(kind=="job_progress")return JsonValue::Object{{"state",snapshot.job.state},{"path",snapshot.job.path?JsonValue(*snapshot.job.path):JsonValue(nullptr)},{"current",snapshot.job.progress?measurement(*snapshot.job.progress):JsonValue(nullptr)},{"total",job_total?measurement(*job_total):JsonValue(nullptr)}};
 return nullptr;
}
MachineSnapshot TelemetryStore::export_snapshot()const{
 auto result=snapshot;result.work_axes=snapshot.axes;result.machine_axes=machine_axes;
 for(const auto& axis:config_.profile.axis_map){auto field=homed.find(axis.first);result.homed[axis.first]=field==homed.end()||field->second.validity!=Validity::known?"unknown":field->second.value&&*field->second.value==1?"known_homed":"known_unhomed";}
 for(const auto& field:endstops)result.endstops[field.first]=field.second.validity!=Validity::known?"unknown":field.second.value&&*field.second.value==1?"triggered":"open";
 return result;
}

}
