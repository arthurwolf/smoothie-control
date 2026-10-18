#include "internal/protocol.hpp"
#include <algorithm>
#include <cctype>
namespace smoothie_control::machine_detail {
ReplyProgress ResponseAssembler::accept(const std::string& line,MachineProfile::Generation generation,bool observation){
 bytes_+=line.size()+1;if(bytes_>max_bytes_)return {true,false,Result<JsonValue>::failure(error("receive_overflow","Response exceeds configured bound"))};observed_=observed_||observation;
 if(kind_=="machine_config"){
  if(line==std::string(1,char(26)))return {true,true,Result<JsonValue>::success(JsonValue::Object{{"config_text",std::move(config_text_)}})};
  if(starts(line,"File not found: "))return {true,false,Result<JsonValue>::failure(error("config_not_found","Controller config file was not found"))};
  if(line=="cat aborted")return {true,false,Result<JsonValue>::failure(error("config_aborted","Controller config transfer was aborted"))};
  if(line=="you have 5 seconds to initiate the upload command on the host...")return {};
  config_text_+=line;config_text_+='\n';return {};
 }
 if(kind_=="halt_v2"){if(line=="ALARM: Abort during cycle")return {true,true,Result<JsonValue>::success(JsonValue::Object{{"halt_reported",true},{"physical_stop_verified",false}})};return {};}
 if(kind_=="job_list"){
  if(line=="Begin file list"){if(listing_||listing_ended_)listing_complete_=false;listing_=true;return {};}
  if(line=="End file list"){if(!listing_||listing_ended_)listing_complete_=false;listing_ended_=listing_;listing_=false;return {};}
  if(listing_){if(entries_.size()>=max_entries_)listing_complete_=false;else{auto entry=parse_job_entry(line,generation);if(entry.ok)entries_.push_back(std::move(entry.value));else listing_complete_=false;}return {};}
  if(listing_ended_&&!line.empty()&&line!="ok"&&!starts(line,"ok ")&&!starts(line,"ok\t"))listing_complete_=false;
 }
 if(kind_=="stop"&&generation==MachineProfile::Generation::v1){if(line=="ok Emergency Stop Requested - reset or M999 required to exit HALT state")return {true,true,Result<JsonValue>::success(JsonValue::Object{{"halt_reported",true},{"physical_stop_verified",false}})};return {};}
 if((line=="!!"||line=="error:Alarm lock")&&!(generation==MachineProfile::Generation::v2&&kind_=="jog"))return {true,false,Result<JsonValue>::failure(error("command_rejected","Controller alarm lock rejected command"))};
 if(generation==MachineProfile::Generation::v2&&(line=="error:Invalid statement"||starts(line,"error:Unsupported command - ")||line=="Entering Alarm/Halt state"))return {true,false,Result<JsonValue>::failure(error("command_rejected","Controller rejected command without trailing acknowledgment"))};
 auto lower=line;std::transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return char(std::tolower(c));});
 if(starts(lower,"error:")||starts(lower,"error ")||line=="!!"||starts(lower,"file.open failed")||starts(lower,"no file loaded")||starts(lower,"currently printing")||(lower.find(" command ")!=std::string::npos&&lower.find("ignored")!=std::string::npos))error_=error("command_rejected","Firmware rejected operation; raw text withheld");
 if(line=="File selected")selected_=true;
 const bool ack=line=="ok"||starts(line,"ok ")||starts(line,"ok\t");
 bool terminal=ack;
 if(kind_=="status"&&generation==MachineProfile::Generation::v1&&starts(line,"<")&&!line.empty()&&line.back()=='>')terminal=true;
 if(kind_=="abort")terminal=generation==MachineProfile::Generation::v1?(starts(line,"Aborted playing or paused file.")||line=="Not currently playing"):ack;
 if(!terminal)return {};
 if(error_)return {true,ack,Result<JsonValue>::failure(*error_)};
 if(kind_=="job_list")return {true,ack,Result<JsonValue>::success(listing_result(entries_,listing_complete_&&listing_ended_))};
 if(kind_=="job_select"&&!selected_)return {true,ack,Result<JsonValue>::failure(error("malformed_response","Selection lacks File selected evidence"))};
 if((kind_=="modal_state"||kind_=="status"||kind_=="position"||kind_=="temperature"||kind_=="endstops"||kind_=="homing"||kind_=="job_progress"||kind_=="job_time")&&!observed_)return {true,ack,Result<JsonValue>::failure(error("malformed_response","Query acknowledged without supported observation"))};
 return {true,ack,Result<JsonValue>::success(JsonValue::Object{{"operation",kind_},{"observed",observed_}})};
}
}
