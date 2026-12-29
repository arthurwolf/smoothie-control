#include "internal/service.hpp"
#include <cmath>
namespace smoothie_control::machine_detail {
bool capability(const MachineProfile& profile,const std::string& name){auto it=profile.capabilities.find(name);return it!=profile.capabilities.end()&&it->second;}
// V2 CommandShell::jog_cmd resolves E through the active tool and compensates
// for volumetric scaling. Never substitute one of the raw motor axes.
const OutputMapping* filament_hotend(const MachineProfile& p){
 if(p.firmware_generation!=MachineProfile::Generation::v2||!p.firmware_version||p.firmware_version->empty()||
    !capability(p,"jog")||!capability(p,"jog.extruder")||p.axis_map.count("E"))return nullptr;
 const OutputMapping* heater=nullptr;
 for(const auto& output:p.output_map){
  if(output.write.on_code!="M104")continue;
  if(heater||output.kind!=OutputMapping::Kind::heater||!output.readable||output.tool!=0||
     output.role.value_or("hotend")!="hotend"||!output_dialect(p,output)||output.max<170)return nullptr;
  heater=&output;
 }
 return heater;
}
bool filament_ready(const MachineProfile& profile,const MachineSnapshot& s){
 const auto* heater=filament_hotend(profile);
 const auto& setup=s.interface_profile;
 if(!heater||setup.status!="ready"||!setup.extruder||setup.tool_count!=1||setup.hotend_output!=heater->id||
    s.connection_state!=Connection::connected||!s.timestamp||s.machine_state!="Idle"||
    (s.job.state!="idle"&&s.job.state!="selected"&&s.job.state!="complete"&&
     !(s.job.state=="unknown"&&!s.job.path&&s.capabilities.count("jog.extruder.idle")&&s.capabilities.at("jog.extruder.idle"))))return false;
 if(s.tool&&(s.tool->validity!=Validity::known||s.tool->value!=0))return false;
 const auto measured=s.temperatures.find(heater->id),target=s.targets.find(heater->id);
 if(measured==s.temperatures.end()||target==s.targets.end())return false;
 const auto in_range=[heater](const Measurement& sample){
  return sample.validity==Validity::known&&sample.unit=="celsius"&&sample.observed_at>0&&sample.value&&
         *sample.value>=170&&*sample.value>=heater->min&&*sample.value<=heater->max;
 };
 return in_range(measured->second)&&in_range(target->second)&&measured->second.observed_at==target->second.observed_at&&
        std::abs(*measured->second.value-*target->second.value)<=5;
}
std::map<std::string,bool> effective_capabilities(const MachineProfile& profile){
 auto result=profile.capabilities;auto resolved=resolve_profile(profile);for(auto& field:result)field.second=false;
 if(resolved.ok){for(const auto& operation:resolved.value.operations)result[operation.capability]=capability(profile,operation.capability);
  result["home"]=result["home"]&&!profile.axis_map.empty()&&profile.capabilities.count("protocol.grbl_mode");
  if(capability(profile,"probe_search")&&profile.firmware_generation==MachineProfile::Generation::v2){
   for(const auto& [id,letter]:profile.axis_map){
    if(letter!="X"&&letter!="Y"&&letter!="Z")continue;
    auto bounds=profile.axis_limits.find(id);
    auto units=profile.units.find(id);
    if(bounds==profile.axis_limits.end()||units==profile.units.end()||units->second!="mm"||
       !bounds->second.min||!bounds->second.max||*bounds->second.min>=*bounds->second.max||
       !(bounds->second.max_feed_rate.value_or(0)>0))continue;
    const auto key="probe_search."+letter;
    if(capability(profile,key)){
     result[key]=true;
     if(letter=="Z"&&capability(profile,"probe_sample.Z"))result["probe_sample.Z"]=true;
    }
   }
  }
  bool linear=false,rotary=false;
  for(const auto& [id,letter]:profile.axis_map){
   auto unit=profile.units.find(id);
   if(unit==profile.units.end())continue;
   linear=linear||unit->second=="mm";
   if(unit->second!="degree"||(letter!="A"&&letter!="B"&&letter!="C"))continue;
   auto bounds=profile.axis_limits.find(id);
   rotary=rotary||(bounds!=profile.axis_limits.end()&&bounds->second.min&&bounds->second.max&&bounds->second.max_feed_rate.value_or(0)>0);
  }
  rotary=rotary&&capability(profile,"jog.rotary");
  const bool feeder=filament_hotend(profile)!=nullptr;
  result["jog"]=result["jog"]&&(linear||rotary||feeder);
  if(profile.capabilities.count("jog.extruder"))result["jog.extruder"]=feeder;
  if(profile.capabilities.count("jog.rotary"))result["jog.rotary"]=result["jog"]&&rotary;
  bool mapped=false;for(const auto& output:profile.output_map)mapped=mapped||output_dialect(profile,output).has_value();result["set_output"]=result["set_output"]&&mapped;
  for(const auto* target:{"feed","speed","flow"}){const auto key=std::string("override.")+target;if(profile.capabilities.count(key))result[key]=result["override"]&&capability(profile,key);}
  if(profile.capabilities.count("babystep.during_job"))result["babystep.during_job"]=result["babystep"]&&capability(profile,"babystep.during_job");
  bool has_z=false;for(const auto& axis:profile.axis_map)has_z=has_z||axis.second=="Z";result["z_offset"]=result["z_offset"]&&has_z;
  auto mode=profile.capabilities.find("protocol.grbl_mode");if(profile.firmware_generation==MachineProfile::Generation::v2&&(mode==profile.capabilities.end()||mode->second))result["job.list"]=false;
  if(profile.firmware_generation!=MachineProfile::Generation::v2||!result["job.list"])result["job.move"]=result["job.delete"]=false;
 }return result;
}
static bool switch_code(const std::string& code){
 const auto dot=code.find('.');const auto number=code.substr(1,dot==std::string::npos?std::string::npos:dot-1);
 const auto digits=[](const std::string& v,std::size_t max){return !v.empty()&&v.size()<=max&&v.find_first_not_of("0123456789")==std::string::npos;};
 return !code.empty()&&code[0]=='M'&&digits(number,4)&&(dot==std::string::npos||digits(code.substr(dot+1),3));
}
std::optional<OutputDialect> output_dialect(const MachineProfile& profile,const OutputMapping& mapping){
 using K=OutputMapping::Kind;const auto& write=mapping.write;
 if(write.parameter!="S")return {};
 // An on/off module: two distinct bare M-codes, no setpoint is ever appended (S1 on a PWM switch would be nearly off).
 if(mapping.kind==K::switch_)return mapping.unit=="switch"&&write.off_code&&*write.off_code!=write.on_code&&switch_code(write.on_code)&&switch_code(*write.off_code)?std::optional<OutputDialect>(OutputDialect{1,1}):std::nullopt;
 if(mapping.kind==K::spindle&&write.on_code=="M3"&&write.off_code&&*write.off_code=="M5"){
  if(mapping.unit=="rpm"&&profile.firmware_generation!=MachineProfile::Generation::v2)return OutputDialect{1,1000000};
  if(mapping.unit=="normalized")return OutputDialect{100,1}; // configured Switch HWPWM consumes percentage
 }
 if(mapping.kind==K::heater&&(write.on_code=="M104"||write.on_code=="M140"||write.on_code=="M141")&&!write.off_code&&mapping.unit=="celsius")return OutputDialect{1,1000};
 if(mapping.kind==K::fan&&write.off_code&&mapping.unit=="pwm"){
  if(write.on_code=="M106"&&*write.off_code=="M107")return OutputDialect{1,255};
  // Smoothieware Switch dispatches by the matching G-code subcode for on and off.
  if(write.on_code.compare(0,5,"M106.")==0&&write.on_code.size()>=6&&write.on_code.size()<=8){
   const auto selector=write.on_code.substr(5);
   if(selector.front()=='0'||selector.find_first_not_of("0123456789")!=std::string::npos)return {};
   unsigned number=0;
   for(const auto digit:selector)number=number*10+unsigned(digit-'0');
   if(number<=255&&*write.off_code=="M107."+selector)return OutputDialect{1,255};
  }
 }
 return {};
}
MachineModels machine_models(const MachineProfile& profile){
 MachineModels models;for(const auto& axis:profile.axis_map){auto unit=profile.units.find(axis.first);models.axes.push_back({axis.first,axis.second,unit==profile.units.end()?"":unit->second});}
 for(const auto& output:profile.output_map){const char* const kinds[]={"spindle","heater","fan","switch","laser"};const std::string kind=kinds[static_cast<std::size_t>(output.kind)];models.outputs.push_back({output.id,kind,output.unit,false,resolve_profile(profile).ok&&capability(profile,"set_output")&&output_dialect(profile,output).has_value(),output.min,output.max});}
 return models;
}
JsonValue configuration_result(const MachineConfig& config,const MachineSnapshot& snapshot,const std::optional<std::string>& reported_firmware_version){
 const auto models=machine_models(config.profile);JsonValue::Array axes,outputs;JsonValue::Object configured,protocol;
 for(const auto& axis:models.axes){JsonValue::Object limits{{"min",nullptr},{"max",nullptr},{"max_feed_rate",nullptr}};auto range=config.profile.axis_limits.find(axis.id);if(range!=config.profile.axis_limits.end()){if(range->second.min)limits["min"]=*range->second.min;if(range->second.max)limits["max"]=*range->second.max;if(range->second.max_feed_rate)limits["max_feed_rate"]=*range->second.max_feed_rate;}axes.emplace_back(JsonValue::Object{{"id",axis.id},{"wire_axis",axis.wire_axis},{"unit",axis.unit},{"position_coordinates",axis.wire_axis=="A"||axis.wire_axis=="B"||axis.wire_axis=="C"?"actuator":"work"},{"homing_observation","query.homing"},{"limits",std::move(limits)}});}
 for(const auto& output:models.outputs)outputs.emplace_back(JsonValue::Object{{"id",output.id},{"kind",output.kind},{"unit",output.unit},{"min",output.min},{"max",output.max},{"readable",output.readable},{"writable",output.writable}});
 for(const auto& field:config.profile.capabilities)configured[field.first]=field.second;
 for(const auto& field:effective_capabilities(config.profile))protocol[field.first]=field.second;
 return JsonValue::Object{{"profile_id",config.profile.id},{"firmware_generation",config.profile.firmware_generation==MachineProfile::Generation::v1?"v1":config.profile.firmware_generation==MachineProfile::Generation::v2?"v2":"unknown"},{"firmware_version",config.profile.firmware_version?JsonValue(*config.profile.firmware_version):JsonValue(nullptr)},{"reported_firmware_version",reported_firmware_version?JsonValue(*reported_firmware_version):JsonValue(nullptr)},{"configured_capabilities",std::move(configured)},{"protocol_capabilities",std::move(protocol)},{"axes",std::move(axes)},{"outputs",std::move(outputs)},{"authorization","per_request_host_port"},{"observed_restrictions",snapshot.machine_state}};
}
}
