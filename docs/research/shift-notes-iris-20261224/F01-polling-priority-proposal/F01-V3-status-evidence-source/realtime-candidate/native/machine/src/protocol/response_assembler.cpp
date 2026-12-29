#include "internal/protocol.hpp"
#include "internal/probing.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
namespace smoothie_control::machine_detail {
namespace {
// CommandShell prints unsigned decimal counters with optional left padding.
bool listing_number(std::string_view& text,std::uint32_t& number){
 const auto first=text.find_first_not_of(' ');
 if(first==std::string_view::npos)return false;
 const auto result=std::from_chars(text.data()+first,text.data()+text.size(),number);
 if(result.ec!=std::errc{})return false;
 text.remove_prefix(result.ptr-text.data());
 return true;
}
bool listing_summary(std::string_view text,std::string_view label,std::uint32_t& count,std::uint32_t& bytes){
 if(!listing_number(text,count)||!starts(text,label))return false;
 text.remove_prefix(label.size());
 if(label==" Dir(s)"&&text.empty())return true;
 if(text.empty()||text.front()!=',')return false;
 text.remove_prefix(1);
 return listing_number(text,bytes)&&text==(label==" Dir(s)"?" bytes free":" bytes total");
}
}
void ResponseAssembler::retain(JobEntry entry){
 if(entry.path.compare(entry.path.rfind('/')+1,prefix_.size(),prefix_)!=0)return;
 // With one slot, Find shows the first match. Refresh restores the parent row.
 if(max_entries_==1&&!prefix_.empty()&&entries_.size()==1&&entries_.front().kind=="directory"&&
    !entries_.front().path.empty()&&entries_.front().path.back()=='/')entries_.clear();
 if(entries_.size()>=max_entries_)listing_complete_=false;
 else entries_.push_back(std::move(entry));
}
ReplyProgress ResponseAssembler::accept(const std::string& line,MachineProfile::Generation generation,bool observation){
 bytes_+=line.size()+1;if(bytes_>max_bytes_)return {true,false,Result<JsonValue>::failure(error("receive_overflow","Response exceeds configured bound"))};
 // Unsolicited job events update telemetry without satisfying the outstanding read.
 const bool job_event=line=="File selected"||line=="Suspended"||line=="Done printing file"||line=="Done printing file.";
 if(kind_=="status_realtime"){
  // On the qualified V2 WebSocket a bare ? replies with one <...> line
  // and NO ok. Async alarm/job notifications are never its terminal reply.
  const bool alarm_event=line=="!!"||line=="Entering Alarm/Halt state"||starts(line,"ok Emergency Stop Requested")||starts(line,"ALARM:")||starts(line,"error:Alarm lock");
  if(job_event||alarm_event||line.empty())return {};
  if(generation==MachineProfile::Generation::v2&&observation&&line.size()>2&&line.front()=='<'&&line.back()=='>')
   return {true,false,Result<JsonValue>::success(JsonValue::Object{{"operation",kind_},{"observed",true}})};
  return {true,false,Result<JsonValue>::failure(error("malformed_realtime_status","Unexpected realtime status reply; command stream retired"))};
 }
 if(kind_=="console_command"&&!job_event){
  // Keep the tail, including the final acknowledgement, on a UTF-8 boundary.
  if(!console_reply_.empty())console_reply_+='\n';
  console_reply_+=line;
  if(console_reply_.size()>768){
   auto start=console_reply_.size()-764;
   while((console_reply_[start]&0xc0)==0x80)++start;
   console_reply_.replace(0,start,"...\n");
  }
 }
 if(kind_=="modal_state"){
  if(starts(line,"[GC:")){
   if(observed_||!observation)error_=error("malformed_response","Invalid or repeated modal report");
   observed_=true;
  }
 }else if(kind_=="homing"&&!job_event&&!line.empty()&&line!="ok"){
  if(observed_||!observation)error_=error("malformed_response","Invalid or repeated homing report");
  observed_=observation;
 }else observed_=observed_||(observation&&!job_event);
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
  std::uint32_t count=0,summary_bytes=0;
  if(listing_summary(line," Dir(s)",count,summary_bytes)){
   if(!file_summary_seen_||count!=listed_directories_)listing_complete_=false;
   listing_ended_=true;
   return {true,true,Result<JsonValue>::success(listing_result(entries_,listing_complete_))};
  }
  if(file_summary_seen_)listing_complete_=false;
  if(listing_summary(line," File(s)",count,summary_bytes)){
   file_summary_seen_=true;
   if(count!=listed_files_||summary_bytes!=listed_bytes_)listing_complete_=false;
   return {};
  }
  if(line=="ok")return {true,true,Result<JsonValue>::failure(error("command_rejected","Could not read directory"))};
  // V2 ls prints five attributes, YYYY/MM/DD HH:MM, a right-aligned size and two spaces.
  if(line.size()<27||line[5]!=' '||line[10]!='/'||line[13]!='/'||line[16]!=' '||line[19]!=':'||line[22]!=' '||
     (line[0]!='-'&&line[0]!='D')||(line[1]!='-'&&line[1]!='R')||(line[2]!='-'&&line[2]!='H')||
     (line[3]!='-'&&line[3]!='S')||(line[4]!='-'&&line[4]!='A')){listing_complete_=false;return {};}
  for(const int index:{6,7,8,9,11,12,14,15,17,18,20,21}){
   if(line[index]<'0'||line[index]>'9'){listing_complete_=false;return {};}
  }
  auto begin=line.find_first_not_of(' ',23);
  if(begin==std::string::npos){listing_complete_=false;return {};}
  std::uint32_t bytes=0;
  auto parsed=std::from_chars(line.data()+begin,line.data()+line.size(),bytes);
  auto offset=parsed.ptr-line.data();
  if(parsed.ec!=std::errc{}||line.compare(offset,2,"  ")){listing_complete_=false;return {};}
  auto name=line.substr(offset+2);
  auto path=directory_+"/"+name;
  if(name.find('/')!=std::string::npos||!board_path(path,120,generation).ok){listing_complete_=false;return {};}
  JobEntry entry;
  entry.path=path;
  entry.selectable=line.front()=='-';
  if(entry.selectable){++listed_files_;listed_bytes_+=bytes;entry.size=bytes;}
  else{++listed_directories_;entry.kind="directory";}
  retain(std::move(entry));
  return {};
 }
 if(kind_=="job_list"){
  if(line=="Begin file list"){if(listing_||listing_ended_)listing_complete_=false;listing_=true;return {};}
  if(line=="End file list"){if(!listing_||listing_ended_)listing_complete_=false;listing_ended_=listing_;listing_=false;return {};}
  if(listing_){auto entry=parse_job_entry(line,generation);if(entry.ok)retain(std::move(entry.value));else listing_complete_=false;return {};}
  if(listing_ended_&&!line.empty()&&line!="ok"&&!starts(line,"ok ")&&!starts(line,"ok\t"))listing_complete_=false;
 }
 if(kind_=="stop"&&generation==MachineProfile::Generation::v1){if(line=="ok Emergency Stop Requested - reset or M999 required to exit HALT state")return {true,true,Result<JsonValue>::success(JsonValue::Object{{"halt_reported",true},{"physical_stop_verified",false}})};return {};}
 if((line=="!!"||line=="error:Alarm lock")&&!(generation==MachineProfile::Generation::v2&&kind_=="jog"))return {true,false,Result<JsonValue>::failure(error("command_rejected","Controller alarm lock rejected command"))};
 if(generation==MachineProfile::Generation::v2&&(line=="error:Invalid statement"||starts(line,"error:Unsupported command - ")||line=="Entering Alarm/Halt state"))return {true,false,Result<JsonValue>::failure(error("command_rejected","Controller rejected command without trailing acknowledgment"))};
 if(kind_=="job_delete"){
  if(!deleted_reply_.empty()&&line==deleted_reply_&&!error_)return {true,true,Result<JsonValue>::success(JsonValue::Object{})};
  if(starts(line,"Could not delete ")||starts(line,"deleted ")||starts(line,"ok"))return {true,false,Result<JsonValue>::failure(error("command_rejected","Deletion not confirmed"))};
 }
 if(kind_=="job_move"&&(starts(line,"Could not rename ")||line=="from and to files required"))error_=error("command_rejected","Move rejected");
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
 const bool searching=kind_=="probe_search" || kind_=="probe_sample";
 if(searching && starts(line,"[PRB:")){
  const bool clear=kind_=="probe_sample" && line.size()>=3 && line.substr(line.size()-3)==":0]";
  const auto point=clear?probing::clear_report(line):probing::contact_report(line);
  if(!point.ok || !probe_fields_.empty())error_=error("probe_contact_missing","Expected one successful contact");
  else probe_fields_[clear?"clear":"contact"]=JsonValue::Array{point.value[0],point.value[1],point.value[2]};
 }
 if((searching || kind_=="work_systems") && starts(line,"ALARM:"))error_=error("probe_alarm","Controller reported a probe alarm");
 // The PRB in a coordinate dump is historical and cannot confirm a move.
 if(kind_=="work_systems" && line.size()>4 && starts(line,"[G5") && line[3]>='4' && line[3]<='9' && line[4]==':'){
  const auto system=line.substr(1,3);
  const auto coordinates=split(line.substr(5,line.size()-6),',');
  JsonValue::Array point;
  for(const auto& coordinate:coordinates){
   const auto parsed=parse_decimal(coordinate);
   if(!parsed.ok)break;
   point.emplace_back(parsed.value);
  }
  if(line.back()!=']' || coordinates.size()!=3 || point.size()!=3 || probe_fields_.count(system))
   error_=error("malformed_response","Invalid or duplicate work system");
  else probe_fields_[system]=std::move(point);
 }
 if(line=="File selected")selected_=true;
 const bool ack=line=="ok"||starts(line,"ok ")||starts(line,"ok\t");
 bool terminal=ack;
 if(kind_=="status"&&generation==MachineProfile::Generation::v1&&starts(line,"<")&&!line.empty()&&line.back()=='>')terminal=true;
 if(kind_=="abort")terminal=generation==MachineProfile::Generation::v1?(starts(line,"Aborted playing or paused file.")||line=="Not currently playing"):ack;
 if(!terminal)return {};
 if(error_)return {true,ack,Result<JsonValue>::failure(*error_)};
 if(searching || kind_=="work_systems"){
  const std::size_t count=searching?1:6;
  if(probe_fields_.size()!=count)return {true,ack,Result<JsonValue>::failure(error("malformed_response","Incomplete probing reply"))};
  return {true,ack,Result<JsonValue>::success(std::move(probe_fields_))};
 }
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
 if(kind_=="console_command")return {true,ack,Result<JsonValue>::success(JsonValue::Object{
  {"operation",kind_},{"observed",observed_},{"console_reply",std::move(console_reply_)}})};
 return {true,ack,Result<JsonValue>::success(JsonValue::Object{{"operation",kind_},{"observed",observed_}})};
}
}
