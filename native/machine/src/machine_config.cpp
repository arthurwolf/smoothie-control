#include "internal/service.hpp"
#include <algorithm>
#include <cmath>
namespace smoothie_control::machine_detail {
namespace {
bool identity(const std::string& text,std::size_t bound){if(text.empty()||text.size()>bound)return false;for(char c:text)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='.'||c=='-'))return false;return true;}
bool endpoint(const std::string& url,bool websocket){
 if(url.size()>2048)return false;
 const auto scheme=url.find("://");
 if(scheme==std::string::npos)return false;
 const auto prefix=url.substr(0,scheme);if(websocket?(prefix!="ws"&&prefix!="wss"):(prefix!="http"&&prefix!="https"))return false;
 const auto path=url.find('/',scheme+3);auto authority=url.substr(scheme+3,path==std::string::npos?std::string::npos:path-scheme-3);
 if(websocket?(path==std::string::npos||url.substr(path)!="/command"):(path!=std::string::npos&&url.substr(path)!="/"))return false;
 const auto colon=authority.find(':');auto host=authority.substr(0,colon);
 if(colon!=std::string::npos){const auto port=authority.substr(colon+1);if(port.empty()||port.size()>5||port[0]<'1'||port[0]>'9')return false;unsigned value=0;for(char c:port){if(c<'0'||c>'9')return false;value=value*10+unsigned(c-'0');}if(value>65535)return false;}
 if(host.empty()||host.size()>253)return false;
 for(char c:host)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return false;
 const auto labels=split(host,'.');bool numeric=true;for(const auto& label:labels){if(label.empty()||label.size()>63||label.front()=='-'||label.back()=='-')return false;for(char c:label)numeric=numeric&&(c>='0'&&c<='9');}
 if(numeric){if(labels.size()!=4)return false;for(const auto& label:labels){if(label.size()>3||(label.size()>1&&label[0]=='0'))return false;unsigned value=0;for(char c:label)value=value*10+unsigned(c-'0');if(value>255)return false;}return true;}
 const auto& final_label=labels.back();if(final_label.size()>2&&final_label[0]=='0'&&(final_label[1]=='x'||final_label[1]=='X')){bool hex=true;for(std::size_t i=2;i<final_label.size();++i){const char c=final_label[i];hex=hex&&((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F'));}if(hex)return false;}
 for(char c:labels.back())if((c>='A'&&c<='Z')||(c>='a'&&c<='z'))return true;
 return false;
}
}
ServiceLimits service_limits(const MachineConfig& config){const auto& l=config.limits;return {l.max_line_bytes.value_or(std::min<std::size_t>(4096,l.max_receive_bytes)),l.max_response_bytes.value_or(std::min<std::size_t>(65536,l.max_receive_bytes)),l.max_listing_entries.value_or(std::min<std::size_t>(256,l.max_queue_depth*4)),l.max_telemetry_fields.value_or(128),l.max_effects.value_or(l.max_queue_depth+8),l.max_commands_per_request.value_or(8),l.max_axes.value_or(6),l.max_outputs.value_or(32),l.max_errors.value_or(16)};}
TransportConfig command_transport(const MachineProfile& profile){
 auto transport=profile.transport;
 if(profile.firmware_generation==MachineProfile::Generation::v2&&transport.kind==TransportConfig::Kind::http){
  transport.kind=TransportConfig::Kind::websocket;auto origin=transport.base_url;while(!origin.empty()&&origin.back()=='/')origin.pop_back();
  transport.url=(starts(origin,"https://")?"wss://"+origin.substr(8):"ws://"+origin.substr(7))+"/command";
 }
 return transport;
}
Result<void> validate_config(const MachineConfig& config){
 const auto& p=config.profile;const auto& l=config.limits;
 if(p.family!="smoothieware"||!identity(p.id,80)||(p.firmware_generation!=MachineProfile::Generation::v1&&p.firmware_generation!=MachineProfile::Generation::v2&&p.firmware_generation!=MachineProfile::Generation::unknown))return Result<void>::failure(error("invalid_profile","Invalid explicit firmware profile"));
 const std::uint64_t values[]={l.max_receive_bytes,l.max_write_bytes,l.max_queue_depth,l.max_receive_work_per_turn,l.connect_timeout_ms,l.read_timeout_ms,l.write_timeout_ms};
 for(auto v:values)if(v==0||v>16777216)return Result<void>::failure(error("invalid_profile","Limits require positive bounded values"));
 if(l.max_queue_depth>128||l.max_receive_bytes>1048576||l.max_write_bytes>65536||l.max_receive_work_per_turn>l.max_receive_bytes)return Result<void>::failure(error("invalid_profile","Transport limits exceed portable ceiling"));
 if(!config.authorization_port||config.telemetry_policy.stale_after_ms==0||config.telemetry_policy.stale_after_ms>9007199254740991ULL||config.telemetry_policy.poll_interval_ms>9007199254740991ULL)return Result<void>::failure(error("invalid_profile","Missing authority or invalid telemetry policy"));
 const auto resource=service_limits(config);
 if(p.axis_map.size()>resource.max_axes||p.capabilities.size()>128||p.units.size()>128)return Result<void>::failure(error("invalid_profile","Profile maps exceed bounds"));
 std::set<std::string> mapped;for(const auto& axis:p.axis_map){auto unit=p.units.find(axis.first);if(!identity(axis.first,64)||!((axis.first[0]>='A'&&axis.first[0]<='Z')||(axis.first[0]>='a'&&axis.first[0]<='z'))||axis.second.size()!=1||std::string("XYZABC").find(axis.second)==std::string::npos||!mapped.insert(axis.second).second||unit==p.units.end()||(unit->second!="mm"&&unit->second!="degree"))return Result<void>::failure(error("invalid_profile","Invalid axis identity, mapping or dimension"));}
 for(const auto& cap:p.capabilities)if(cap.first.size()>128)return Result<void>::failure(error("invalid_profile","Capability name exceeds bound"));
 if(p.output_map.size()>resource.max_outputs)return Result<void>::failure(error("invalid_profile","Output map exceeds bound"));
 std::set<std::string> output_ids;std::set<std::pair<std::string,std::int64_t>> output_codes;
 for(const auto& output:p.output_map){const auto dialect=output_dialect(p,output);auto unit=p.units.find(output.id);
  if(!identity(output.id,64)||!((output.id[0]>='A'&&output.id[0]<='Z')||(output.id[0]>='a'&&output.id[0]<='z'))||!output_ids.insert(output.id).second||!output_codes.insert({output.write.on_code,output.tool?std::int64_t(*output.tool):-1}).second||unit==p.units.end()||unit->second!=output.unit||!dialect||!std::isfinite(output.min)||!std::isfinite(output.max)||output.min<0||output.min>output.max||output.max>dialect->ceiling)return Result<void>::failure(error("invalid_profile","Output mapping, unit or explicit range invalid"));
 }
 for(const auto& limit:p.override_limits){
  if(limit.first!="feed"&&limit.first!="speed"&&limit.first!="flow")return Result<void>::failure(error("invalid_profile","Override limits name feed, speed or flow only"));
  const auto minimum=limit.second.min.value_or(10),maximum=limit.second.max.value_or(200);
  if(!std::isfinite(minimum)||!std::isfinite(maximum)||minimum<1||maximum>1000||minimum>maximum)return Result<void>::failure(error("invalid_profile","Override limits must satisfy 1 <= min <= max <= 1000"));
 }
 if(p.axis_limits.size()>resource.max_axes)return Result<void>::failure(error("invalid_profile","Axis limit map exceeds bound"));
 for(const auto& range:p.axis_limits){if(!p.axis_map.count(range.first))return Result<void>::failure(error("invalid_profile","Axis limit needs configured identity"));const std::optional<double> values[]={range.second.min,range.second.max,range.second.max_feed_rate};for(const auto& v:values)if(v&&(!std::isfinite(*v)||std::abs(*v)>1e9))return Result<void>::failure(error("invalid_profile","Axis range must be finite"));if((range.second.min&&range.second.max&&*range.second.min>*range.second.max)||(range.second.max_feed_rate&&*range.second.max_feed_rate<=0))return Result<void>::failure(error("invalid_profile","Axis range order or feed invalid"));}
 if(resource.max_line>l.max_receive_bytes||resource.max_effects<l.max_queue_depth+8||resource.max_fields<p.axis_map.size())return Result<void>::failure(error("invalid_profile","Insufficient reserved resource capacity"));
 const std::pair<std::optional<std::size_t>,std::size_t> ceilings[]={{l.max_commands_per_request,8},{l.max_response_bytes,1048576},{l.max_listing_entries,4096},{l.max_telemetry_fields,128},{l.max_effects,256},{l.max_line_bytes,16384},{l.max_axes,6},{l.max_outputs,32},{l.max_errors,64}};
 for(const auto& limit:ceilings)if(limit.first&&(*limit.first==0||*limit.first>limit.second))return Result<void>::failure(error("invalid_profile","Machine resource ceiling invalid"));
 for(const auto& interval:{config.telemetry_policy.idle_poll_interval_ms,config.telemetry_policy.running_poll_interval_ms})if(interval&&*interval>9007199254740991ULL)return Result<void>::failure(error("invalid_profile","Polling cadence exceeds safe clock range"));
 for(const auto& unit:p.units)if(unit.first.size()>64||unit.second.size()>32)return Result<void>::failure(error("invalid_profile","Units map exceeds bounds"));
 if(capability(p,"query.firmware_identity.require_match")&&
    (!capability(p,"query.firmware_identity")||!p.firmware_version||p.firmware_version->empty()))
  return Result<void>::failure(error("invalid_profile","Firmware pin requires a version and identity query"));
 if(p.firmware_version&&p.firmware_version->size()>128)return Result<void>::failure(error("invalid_profile","Firmware version exceeds bound"));
 if(p.transport.kind==TransportConfig::Kind::serial){if(p.transport.port_id&&(p.transport.port_id->size()>256||std::any_of(p.transport.port_id->begin(),p.transport.port_id->end(),[](unsigned char c){return c<32;})))return Result<void>::failure(error("invalid_profile","Serial port identity exceeds bound"));if(p.transport.baud_rate==0||p.transport.baud_rate>4000000)return Result<void>::failure(error("invalid_profile","Explicit valid baud rate required"));}
 else if(!endpoint(p.transport.kind==TransportConfig::Kind::http?p.transport.base_url:p.transport.url,p.transport.kind==TransportConfig::Kind::websocket))return Result<void>::failure(error("invalid_profile","Endpoint must be credential-free with exact transport path"));
 return Result<void>::success();
}
}
