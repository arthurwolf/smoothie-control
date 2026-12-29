#pragma once
#include "service.hpp"
#include <cctype>
namespace smoothie_control::machine_detail {
inline std::string config_trim(std::string value){const auto first=value.find_first_not_of(" \t\r\n");if(first==std::string::npos)return {};return value.substr(first,value.find_last_not_of(" \t\r\n")-first+1);}
inline std::string config_lower(std::string value){for(auto& c:value)c=char(std::tolower(static_cast<unsigned char>(c)));return value;}
// Only the zprobe module owns the touch input. A pin declaration does not
// establish controller readiness or permission to move.
inline bool valid_probe_pin(const std::string& value, bool v2) {
 if(value.size()<3)return false;
 const auto port=std::toupper(static_cast<unsigned char>(value[1]));
 if(v2 && ((value[0]!='P' && value[0]!='p') || port<'A' || port>'K'))return false;
 if(!v2 && (value[0]<'0' || value[0]>'4' || value[1]!='.'))return false;
 std::size_t i=v2 && (value[2]=='.'||value[2]=='_') ? 3 : 2;
 const auto begin=i;
 unsigned pin=0;
 while(i<value.size() && value[i]>='0' && value[i]<='9'){
  pin=pin*10+unsigned(value[i++]-'0');
  if(i-begin>2 || pin>(v2?15u:31u))return false;
 }
 return i>begin && value.find_first_not_of(v2?"!o^v-":"!o^v@",i)==std::string::npos;
}
// Normalize the port, number and logical polarity. The board may also
// print pull resistors and drive flags, which do not change this identity.
inline std::string probe_route(const std::string& pin){
 if(!valid_probe_pin(pin,true))return {};
 std::string route="P";
 route+=char(std::toupper(static_cast<unsigned char>(pin[1])));
 unsigned number=0;
 for(unsigned char c:pin)if(std::isdigit(c))number=10*number+unsigned(c-'0');
 return route+std::to_string(number)+(pin.find('!')==std::string::npos?"":"!");
}
inline MachineInterfaceProfile parse_interface_profile(const std::string& text,const MachineProfile& profile,const std::string& source,std::string* route=nullptr){
 if(route)route->clear();
 std::map<std::string,std::string> values;std::string section;bool malformed=false;
 const bool v2=profile.firmware_generation==MachineProfile::Generation::v2;
 bool ambiguous_probe=false;
 bool probe_section=false,seen_probe=false;
 for(auto line:split(text,'\n')){
  const bool semicolon=v2&&line.find(';')<line.find('#');
  line=config_trim(line.substr(0,line.find_first_of(";#")));if(line.empty())continue;
  if(line.front()=='['&&line.back()==']'){
   const auto heading=config_trim(line.substr(1,line.size()-2));bool valid=!heading.empty();
   for(unsigned char c:heading)valid=valid&&(std::isalnum(c)||c=='_'||c=='.'||c==' '||c=='-');
   if(!valid){malformed=true;continue;}
   // ConfigReader matches the literal heading and stops at the next
   // different section. Never assemble one probe from multiple blocks.
   probe_section=line=="[zprobe]";
   if(v2&&config_lower(heading)=="zprobe"){
    if(seen_probe||!probe_section)ambiguous_probe=true;
    seen_probe=true;
   }
   section.clear();for(char c:config_lower(heading)){if(c==' '){if(section.empty()||section.back()!='_')section+='_';}else section+=c;}continue;
  }
  const auto at=line.find_first_of("= \t");if(at==std::string::npos){malformed=true;continue;}
  auto key=config_lower(line.substr(0,at));auto value=config_trim(line.substr(at));if(!value.empty()&&value.front()=='=')value=config_trim(value.substr(1));
  if(key.empty()||value.empty()){malformed=true;continue;}
  bool valid=true;for(unsigned char c:key)valid=valid&&(std::isalnum(c)||c=='_'||c=='.'||c=='-');if(!valid){malformed=true;continue;}
  const auto full=(section.empty()?"":section+".")+key;
  if(full=="zprobe.enable" || full=="zprobe.probe_pin"){
   const auto original=line.substr(0,at);
   if(semicolon || values.count(full) || original!=key ||
      (v2 ? (!probe_section || key.find('.')!=std::string::npos || config_trim(line.substr(at)).front()!='=')
          : (!section.empty() || line[at]=='=')))ambiguous_probe=true;
  }
  values[full]=value;
 }
 MachineInterfaceProfile result;result.source=source;if(malformed){result.status="error";return result;}result.status=values.empty()?"unknown":"ready";result.source=source;
 const auto enabled=[](const std::string& v){const auto l=config_lower(v);return l=="true"||l=="1"||l=="yes"||l=="on";};
 const auto lookup=[&](const std::string& key){auto it=values.find(key);return it==values.end()?std::string{}:it->second;};
 const auto flag=lookup("zprobe.enable");
 result.probe=profile.firmware_generation!=MachineProfile::Generation::unknown && !ambiguous_probe && (flag=="true" || flag=="1" || flag=="t" || (!v2 && (flag=="yes" || flag=="y"))) &&
              valid_probe_pin(lookup("zprobe.probe_pin"),v2);
 if(route&&result.probe&&v2)*route=probe_route(lookup("zprobe.probe_pin"));
  // Configured on/off modules, keyed by the M-code that turns each one on.
 struct Module{std::string on;bool wired;};std::vector<Module> modules;std::size_t extruders=0;
 std::set<std::string> as_switch;for(const auto& output:profile.output_map)if(output.kind==OutputMapping::Kind::switch_)as_switch.insert(output.write.on_code);
 for(const auto& pair:values){
  const auto parts=split(pair.first,'.');if(parts.size()!=3||parts[2]!="enable"||!enabled(pair.second))continue;
  if(parts[0]=="extruder")++extruders;
  if(parts[0]!="switch")continue;
  auto on=lookup("switch."+parts[1]+".input_on_command");on=on.substr(0,on.find_first_of(" \t"));for(auto& c:on)c=char(std::toupper(static_cast<unsigned char>(c)));
  modules.push_back({on,config_lower(lookup("switch."+parts[1]+".output_pin"))!="nc"});
 }
 for(const auto& pair:values){
  if(!enabled(pair.second))continue;
  const auto parts=split(pair.first,'.');
  const auto module=[&](const std::string& name){return (parts.size()==2||parts.size()==3)&&parts.front()==name&&parts.back()=="enable";};
  result.extruder=result.extruder||module("extruder");result.spindle=result.spindle||module("spindle");
  result.laser=result.laser||pair.first=="laser.enable"||pair.first=="laser_module_enable";
  if(parts.size()==3&&parts[0]=="temperature_control"&&parts[2]=="enable")result.heated_bed=result.heated_bed||parts[1]=="bed"||parts[1]=="heated_bed"||config_lower(lookup("temperature_control."+parts[1]+".designator"))=="b";
  if(parts.size()==3&&parts[0]=="switch"&&parts[2]=="enable"){
   bool fan_name=parts[1]=="fan";if(starts(parts[1],"fan")&&parts[1].size()>3){fan_name=true;for(std::size_t i=3;i<parts[1].size();++i)fan_name=fan_name&&parts[1][i]>='0'&&parts[1][i]<='9';}
   const auto on=config_lower(lookup("switch."+parts[1]+".input_on_command"));const auto code=on.substr(0,on.find_first_of(" \t"));result.spindle=result.spindle||((code=="m3"||code=="m03")&&!as_switch.count("M3"));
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
 // A mapping is listed unless every configured module on its M-code is on pin nc.
 std::vector<DeviceEntry> devices;std::set<std::string> mapped_codes;std::size_t hotends=0;
 for(const auto& output:profile.output_map){
  const auto& code=output.write.on_code;mapped_codes.insert(code);
  bool found=false,wired=false;for(const auto& module:modules)if(module.on==code){found=true;wired=wired||module.wired;}
  if(found&&!wired)continue;
  const char* const kinds[]={"spindle","heater","fan","switch","laser"};std::string kind=kinds[static_cast<std::size_t>(output.kind)];
  std::string role=output.role.value_or("");
  if(output.kind==OutputMapping::Kind::heater){if(!output.role)role=code=="M140"?"bed":code=="M141"?"chamber":"hotend";if(role=="hotend"){kind="hotend";++hotends;}}
  devices.push_back({kind,output.id,output.label.value_or(output.id),output.unit,role,output.tool,output_dialect(profile,output).has_value()});
 }
 if(!devices.empty())result.devices=std::move(devices);
 result.tool_count=std::uint32_t(std::min<std::size_t>(32,std::max(extruders,hotends)));
 for(const auto& module:modules)if(module.wired&&!mapped_codes.count(module.on))++result.unmapped_count;
 return result;
}
}
