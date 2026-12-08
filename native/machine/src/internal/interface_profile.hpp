#pragma once
#include "service.hpp"
#include <cctype>
namespace smoothie_control::machine_detail {
inline std::string config_trim(std::string value){const auto first=value.find_first_not_of(" \t\r\n");if(first==std::string::npos)return {};return value.substr(first,value.find_last_not_of(" \t\r\n")-first+1);}
inline std::string config_lower(std::string value){for(auto& c:value)c=char(std::tolower(static_cast<unsigned char>(c)));return value;}
inline MachineInterfaceProfile parse_interface_profile(const std::string& text,const MachineProfile& profile,const std::string& source){
 std::map<std::string,std::string> values;std::string section;bool malformed=false;
 for(auto line:split(text,'\n')){
  line=config_trim(line.substr(0,line.find_first_of(";#")));if(line.empty())continue;
  if(line.front()=='['&&line.back()==']'){
   const auto heading=config_trim(line.substr(1,line.size()-2));bool valid=!heading.empty();
   for(unsigned char c:heading)valid=valid&&(std::isalnum(c)||c=='_'||c=='.'||c==' '||c=='-');
   if(!valid){malformed=true;continue;}
   section.clear();for(char c:config_lower(heading)){if(c==' '){if(section.empty()||section.back()!='_')section+='_';}else section+=c;}continue;
  }
  const auto at=line.find_first_of("= \t");if(at==std::string::npos){malformed=true;continue;}
  auto key=config_lower(line.substr(0,at));auto value=config_trim(line.substr(at));if(!value.empty()&&value.front()=='=')value=config_trim(value.substr(1));
  if(key.empty()||value.empty()){malformed=true;continue;}
  bool valid=true;for(unsigned char c:key)valid=valid&&(std::isalnum(c)||c=='_'||c=='.'||c=='-');if(!valid){malformed=true;continue;}
  values[(section.empty()?"":section+".")+key]=value;
 }
 MachineInterfaceProfile result;result.source=source;if(malformed){result.status="error";return result;}result.status=values.empty()?"unknown":"ready";result.source=source;
 const auto enabled=[](const std::string& v){const auto l=config_lower(v);return l=="true"||l=="1"||l=="yes"||l=="on";};
 const auto lookup=[&](const std::string& key){auto it=values.find(key);return it==values.end()?std::string{}:it->second;};
 for(const auto& pair:values){
  if(!enabled(pair.second))continue;
  const auto parts=split(pair.first,'.');
  const auto module=[&](const std::string& name){return (parts.size()==2||parts.size()==3)&&parts.front()==name&&parts.back()=="enable";};
  result.extruder=result.extruder||module("extruder");result.spindle=result.spindle||module("spindle");
  result.laser=result.laser||pair.first=="laser.enable"||pair.first=="laser_module_enable";
  result.probe=result.probe||pair.first=="zprobe.enable"||pair.first=="probe.enable";
  if(parts.size()==3&&parts[0]=="temperature_control"&&parts[2]=="enable")result.heated_bed=result.heated_bed||parts[1]=="bed"||parts[1]=="heated_bed"||config_lower(lookup("temperature_control."+parts[1]+".designator"))=="b";
  if(parts.size()==3&&parts[0]=="switch"&&parts[2]=="enable"){
   bool fan_name=parts[1]=="fan";if(starts(parts[1],"fan")&&parts[1].size()>3){fan_name=true;for(std::size_t i=3;i<parts[1].size();++i)fan_name=fan_name&&parts[1][i]>='0'&&parts[1][i]<='9';}
   const auto on=config_lower(lookup("switch."+parts[1]+".input_on_command"));const auto code=on.substr(0,on.find_first_of(" \t"));result.spindle=result.spindle||code=="m3"||code=="m03";
   result.fan=result.fan||fan_name||config_lower(lookup("switch."+parts[1]+".input_on_command"))=="m106";
  }
 }
 auto types=config_lower(lookup("ui.machine_type"));if(types.empty())types=config_lower(lookup("machine_type"));for(auto& c:types)if(c==','||c=='+')c=' ';
 result.printer=result.extruder;result.cnc=false;
 for(const auto& type:split(types,' ')){result.printer=result.printer||type=="printer";result.cnc=result.cnc||type=="cnc";result.laser=result.laser||type=="laser";result.plotter=result.plotter||type=="plotter";result.lathe=result.lathe||type=="lathe";}
 // A spindle implies milling unless the declared type says the machine is a lathe.
 result.cnc=result.cnc||(result.spindle&&!result.lathe);
 // Output identities come only from host mappings, never from downloaded config.
 for(const auto& output:profile.output_map){
  if(output.kind==OutputMapping::Kind::heater&&output.write.on_code=="M104"&&result.hotend_output.empty()){result.hotend_output=output.id;result.hotend_unit=output.unit;}
  if(output.kind==OutputMapping::Kind::heater&&output.write.on_code=="M140"&&result.bed_output.empty()){result.bed_output=output.id;result.bed_unit=output.unit;}
  if(output.kind==OutputMapping::Kind::fan&&output_dialect(profile,output)){
   if(result.fan_output.empty()){result.fan_output=output.id;result.fan_unit=output.unit;}
   if(!result.fan_outputs)result.fan_outputs.emplace();
   result.fan_outputs->push_back({output.id,output.unit});
   result.fan=true;
  }
  if(output.kind==OutputMapping::Kind::spindle&&result.spindle_output.empty()){result.spindle_output=output.id;result.spindle_unit=output.unit;}
 }
 return result;
}
}
