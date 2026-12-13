#include "internal/service.hpp"
#include <cmath>
#include <algorithm>
#include <regex>
namespace smoothie_control::machine_detail {
Result<void> TelemetryStore::host_observation(const JsonValue& input,std::uint64_t now){
 using Object=JsonValue::Object;
 std::map<std::string,Measurement> numbers;
 std::map<std::string,LabelField> text;
 std::vector<std::string> replaced,next_fan_order;
 const auto bad=[](const std::string& key){return Result<void>::failure(sc_error("malformed_request","Host observation "+key+" is invalid"));};
 const auto object=[](const JsonValue& value){return std::get_if<Object>(&value.data);};
 const auto only=[](const Object& value,const std::set<std::string>& allowed){for(const auto& field:value)if(!allowed.count(field.first))return false;return true;};
 const auto number=[&](const std::string& key,const JsonValue& value,const std::string& unit,double min,double max,bool integer=false){const auto n=std::get_if<double>(&value.data);if(!n||!std::isfinite(*n)||*n<min||*n>max||(integer&&std::floor(*n)!=*n))return false;Measurement m;m.value=*n;m.unit=unit;m.observed_at=now;m.validity=Validity::known;numbers[key]=m;return true;};
 const auto label=[&](const std::string& key,const JsonValue& value,const std::vector<JsonValue>& allowed){if(std::find(allowed.begin(),allowed.end(),value)==allowed.end())return false;text[key]=LabelField{value,now,Validity::known};return true;};
 const auto o=object(input);if(!o)return bad("payload");
 if(!only(*o,{"probe","door","sd_present","power","network","overrides","spindle_rpm","laser_power","tool","work_offset","coolant","light","fans","layer","layer_count","elapsed_s","remaining_s"}))return bad("key");
 for(const auto& field:*o){const auto& key=field.first;const auto& value=field.second;
  if(key=="probe"||key=="door"||key=="coolant"||key=="light"||key=="sd_present"){
   const auto allowed=key=="probe"?std::vector<JsonValue>{"triggered","open"}:key=="door"?std::vector<JsonValue>{"open","closed"}:key=="sd_present"?std::vector<JsonValue>{true,false}:std::vector<JsonValue>{"on","off"};
   if(!label(key,value,allowed))return bad(key);
  }else if(key=="spindle_rpm"||key=="laser_power"||key=="tool"||key=="work_offset"||key=="layer"||key=="layer_count"||key=="elapsed_s"||key=="remaining_s"){
   const std::string store=key=="spindle_rpm"?"spindle.speed":key=="laser_power"?"laser.power":key=="tool"||key=="work_offset"?key:"job."+key;
   const std::string unit=key=="spindle_rpm"?"rpm":key=="laser_power"?"percent":key=="tool"?"tool":key=="work_offset"?"wcs":key=="layer"||key=="layer_count"?"layer":"second";
   const double max=key=="laser_power"?100:key=="tool"?255:key=="work_offset"?9:key=="elapsed_s"||key=="remaining_s"?8640000:1000000;
   if(!number(store,value,unit,key=="work_offset"?1:0,max,key=="tool"||key=="work_offset"||key=="layer"||key=="layer_count"))return bad(key);
  }else if(key=="overrides"){
   const auto group=object(value);if(!group||!only(*group,{"feed","speed","flow"}))return bad(key);
   for(const auto& entry:*group)if(!number("override."+entry.first,entry.second,"percent",1,1000))return bad(key);
  }else if(key=="power"){
   const auto group=object(value);if(!group||!only(*group,{"state","voltage","current"})||!group->count("state")||!label("power.state",group->at("state"),{"on","off"}))return bad(key);
   for(const auto& entry:*group)if(entry.first!="state"&&!number("power."+entry.first,entry.second,entry.first=="voltage"?"volt":"ampere",0,1000))return bad(key);
   replaced.push_back("power.");
  }else if(key=="network"){
   const auto group=object(value);if(!group||!only(*group,{"connected","ssid","ip","rssi"})||!group->count("connected")||!label("network.connected",group->at("connected"),{true,false}))return bad(key);
   for(const auto& entry:*group){if(entry.first=="connected")continue;if(entry.first=="rssi"){if(!number("network.rssi",entry.second,"dbm",-127,0,true))return bad("network rssi");continue;}
    const auto s=std::get_if<std::string>(&entry.second.data);if(!s||s->size()>(entry.first=="ssid"?32U:45U)||!std::regex_match(*s,std::regex(entry.first=="ssid"?"[ -~]{1,32}":"[0-9A-Fa-f:.]{2,45}")))return bad("network "+entry.first);
    text["network."+entry.first]=LabelField{entry.second,now,Validity::known};
   }replaced.push_back("network.");
  }else if(key=="fans"){
   const auto fans=std::get_if<JsonValue::Array>(&value.data);if(!fans||fans->size()>8)return bad(key);std::set<std::string> seen;
   for(const auto& fan:*fans){const auto group=object(fan);if(!group||!only(*group,{"id","percent","rpm"})||!group->count("id")||!group->count("percent"))return bad("fan");const auto id=std::get_if<std::string>(&group->at("id").data);if(!id||id->size()>32||!std::regex_match(*id,std::regex("[A-Za-z][A-Za-z0-9_.-]{0,31}"))||!seen.insert(*id).second)return bad("fan");
    next_fan_order.push_back(*id);
    if(!number("fan."+*id+".percent",group->at("percent"),"percent",0,100))return bad("fan percent");
    if(group->count("rpm")&&!number("fan."+*id+".rpm",group->at("rpm"),"rpm",0,100000))return bad("fan rpm");
   }replaced.push_back("fan.");
  }
 }
 // Apply only after every nested field passes: malformed input never partially replaces a group.
 for(const auto& prefix:replaced){for(auto it=extras.begin();it!=extras.end();)if(starts(it->first,prefix)){host_keys.erase(it->first);it=extras.erase(it);}else ++it;for(auto it=labels.begin();it!=labels.end();)if(starts(it->first,prefix)){host_keys.erase(it->first);it=labels.erase(it);}else ++it;}
 if(o->count("fans"))fan_order=std::move(next_fan_order);
 for(const auto& entry:numbers){extras[entry.first]=entry.second;host_keys.insert(entry.first);}for(const auto& entry:text){labels[entry.first]=entry.second;host_keys.insert(entry.first);}snapshot.timestamp=std::max(snapshot.timestamp,now);return Result<void>::success();
}
}
