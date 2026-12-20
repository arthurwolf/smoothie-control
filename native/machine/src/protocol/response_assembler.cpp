#include "internal/protocol.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
namespace smoothie_control::machine_detail {
ReplyProgress ResponseAssembler::accept(const std::string& line,MachineProfile::Generation generation,bool observation){
 bytes_+=line.size()+1;if(bytes_>max_bytes_)return {true,false,Result<JsonValue>::failure(error("receive_overflow","Response exceeds configured bound"))};
 // Unsolicited job events update telemetry but are not replies to get status.
 const bool job_event=line=="File selected"||line=="Suspended"||line=="Done printing file"||line=="Done printing file.";
 observed_=observed_||(observation&&(kind_!="status"||!job_event));
 if(kind_=="installation_identity"){
  constexpr std::string_view prefix="sc-installation-v1:";
  if(generation==MachineProfile::Generation::v2 && line.size()==prefix.size()+32 &&
     line.compare(0,prefix.size(),prefix)==0 &&
     std::all_of(line.begin()+prefix.size(),line.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');}))
   return {true,true,Result<JsonValue>::success(JsonValue::Object{{"installation_id",line.substr(prefix.size())}})};
  if(line=="File not found: /sd/www/sc-installation-id.txt")
   return {true,false,Result<JsonValue>::failure(error("installation_identity_missing","Controller has no installation marker"))};
  return {true,false,Result<JsonValue>::failure(error("malformed_response","Invalid installation marker response"))};
 }
 if(kind_=="machine_config"){
  if(line==std::string(1,char(26)))return {true,true,Result<JsonValue>::success(JsonValue::Object{{"config_text",std::move(config_text_)}})};
  if(starts(line,"File not found: "))return {true,false,Result<JsonValue>::failure(error("config_not_found","Controller config file was not found"))};
  if(line=="cat aborted")return {true,false,Result<JsonValue>::failure(error("config_aborted","Controller config transfer was aborted"))};
  if(line=="you have 5 seconds to initiate the upload command on the host...")return {};
  config_text_+=line;config_text_+='\n';return {};
 }
 if(kind_=="halt_v2"){if(line=="ALARM: Abort during cycle")return {true,true,Result<JsonValue>::success(JsonValue::Object{{"halt_reported",true},{"physical_stop_verified",false}})};return {};}
 if(kind_=="firmware_identity" && starts(line,"FIRMWARE_NAME:")){
  const bool v1=generation==MachineProfile::Generation::v1;
  const bool v2=generation==MachineProfile::Generation::v2;
  if((!v1&&!v2) || !starts(line,v1?"FIRMWARE_NAME:Smoothieware,":"FIRMWARE_NAME:Smoothieware2,")){
   error_=error("firmware_identity_mismatch","Reported firmware does not match the configured Smoothieware generation");
   return {};
  }
  const std::string marker=", FIRMWARE_VERSION:";
  const auto at=line.find(marker);
  if(at==std::string::npos || firmware_version_){
   error_=error("malformed_response","Firmware identity is missing a version or was reported twice");
   return {};
  }
  const auto begin=at+marker.size();
  auto version=line.substr(begin,line.find(',',begin)-begin);
  if(version.empty() || version.size()>128 || std::any_of(version.begin(),version.end(),[](unsigned char c){return c<32||c>126;}))
   error_=error("malformed_response","Firmware reported an invalid version");
  else firmware_version_=std::move(version);
  return {};
 }
 if(kind_=="job_list"&&!directory_.empty()){
  const auto first=line.find_first_not_of(" 0123456789");
  if(first!=std::string::npos&&line.compare(first,6,"Dir(s)")==0){
   listing_ended_=true;
   return {true,true,Result<JsonValue>::success(listing_result(entries_,listing_complete_))};
  }
  if(first!=std::string::npos&&line.compare(first,7,"File(s)")==0)return {};
  if(line=="ok")return {true,true,Result<JsonValue>::failure(error("command_rejected","Could not read directory"))};
  // V2 ls prints five attributes, YYYY/MM/DD HH:MM, a right-aligned size and two spaces.
  if(line.size()<27||entries_.size()>=max_entries_||line[5]!=' '||line[10]!='/'||line[19]!=':'){listing_complete_=false;return {};}
  auto begin=line.find_first_not_of(' ',23);
  if(begin==std::string::npos){listing_complete_=false;return {};}
  std::uint64_t bytes=0;
  auto parsed=std::from_chars(line.data()+begin,line.data()+line.size(),bytes);
  auto offset=parsed.ptr-line.data();
  if(parsed.ec!=std::errc{}||line.compare(offset,2,"  ")){listing_complete_=false;return {};}
  auto name=line.substr(offset+2);
  auto path=directory_+"/"+name;
  if(name.find('/')!=std::string::npos||!board_path(path,120,generation).ok){listing_complete_=false;return {};}
  JobEntry entry;
  entry.path=path;
  entry.selectable=line.front()=='-';
  if(entry.selectable)entry.size=bytes;else entry.kind="directory";
  entries_.push_back(std::move(entry));
  return {};
 }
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
 if(starts(lower,"error:")||starts(lower,"error ")||line=="!!"||starts(lower,"file.open failed")||starts(lower,"no file loaded")||starts(lower,"currently printing")||(lower.find(" command ")!=std::string::npos&&lower.find("ignored")!=std::string::npos))error_=error("command_rejected","Controller rejected the request");
 if(kind_=="job_select"&&starts(line,"File opened:")){
  // V1 reports the absolute SD path. V2 reports the relative path.
  const std::string_view prefix=generation==MachineProfile::Generation::v1?"File opened:/sd/":"File opened:";
  constexpr std::string_view separator=" Size:";
  const auto at=line.rfind(separator);
  if(opened_file_||selected_||!starts(line,prefix)||at==std::string::npos||at<=prefix.size()||at-prefix.size()>120){
   error_=error("malformed_response","Invalid or repeated file-open report");
  }else{
   const auto* begin=line.data()+at+separator.size();
   const auto* end=line.data()+line.size();
   std::uint64_t size=0;
   const auto parsed=std::from_chars(begin,end,size);
   if(parsed.ec!=std::errc{}||parsed.ptr!=end||size>9007199254740991ULL)
    error_=error("malformed_response","Invalid size in file-open report");
   else opened_file_=std::make_pair(line.substr(prefix.size(),at-prefix.size()),size);
  }
 }
 if(line=="File selected")selected_=true;
 const bool ack=line=="ok"||starts(line,"ok ")||starts(line,"ok\t");
 bool terminal=ack;
 if(kind_=="status"&&generation==MachineProfile::Generation::v1&&starts(line,"<")&&!line.empty()&&line.back()=='>')terminal=true;
 if(kind_=="abort")terminal=generation==MachineProfile::Generation::v1?(starts(line,"Aborted playing or paused file.")||line=="Not currently playing"):ack;
 if(!terminal)return {};
 if(error_)return {true,ack,Result<JsonValue>::failure(*error_)};
 if(kind_=="firmware_identity"){
  if(!firmware_version_)return {true,ack,Result<JsonValue>::failure(error("malformed_response","Firmware identity was not reported"))};
  return {true,ack,Result<JsonValue>::success(JsonValue::Object{
   {"generation",generation==MachineProfile::Generation::v1?"v1":"v2"},{"firmware_version",*firmware_version_}})};
 }
 if(kind_=="job_list")return {true,ack,Result<JsonValue>::success(listing_result(entries_,listing_complete_&&listing_ended_))};
 if(kind_=="job_select"&&!selected_)return {true,ack,Result<JsonValue>::failure(error("malformed_response","The controller did not confirm file selection. Check the selected file before starting."))};
 if(kind_=="job_select"&&opened_file_)return {true,ack,Result<JsonValue>::success(JsonValue::Object{
  {"operation",kind_},{"observed",observed_},{"opened_path",opened_file_->first},{"opened_bytes",double(opened_file_->second)}})};
 if((kind_=="modal_state"||kind_=="status"||kind_=="position"||kind_=="temperature"||kind_=="endstops"||kind_=="homing"||kind_=="job_progress"||kind_=="job_time")&&!observed_)return {true,ack,Result<JsonValue>::failure(error("malformed_response","Query acknowledged without supported observation"))};
 return {true,ack,Result<JsonValue>::success(JsonValue::Object{{"operation",kind_},{"observed",observed_}})};
}
}
