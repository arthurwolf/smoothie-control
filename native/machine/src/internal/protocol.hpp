#pragma once
#include <smoothie_control/contracts.hpp>
#include <optional>
#include <algorithm>
#include <string_view>

namespace smoothie_control::machine_detail {
struct OperationSpec {std::string kind,capability,evidence,meaning;bool mutating=false;};
struct ProtocolProfile {MachineProfile::Generation generation;std::size_t command_bytes=128;std::string source_root;std::vector<OperationSpec> operations;};
struct WireCommand {std::string text,response_kind,meaning;bool mutating=false;};
struct BoardPath {std::string relative,absolute;};
struct JobEntry {std::string path,kind="unknown";std::optional<std::uint64_t> size;bool selectable=false;};
struct ReplyProgress {bool terminal=false,acknowledged=false;std::optional<Result<JsonValue>> result;};
ScError error(std::string code,std::string message);
bool starts(std::string_view text,std::string_view prefix);
std::vector<std::string> split(std::string_view text,char delimiter);
bool valid_utf8_text(std::string_view);
Result<double> parse_decimal(std::string_view text);
Result<std::string> format_decimal(double value);
Result<std::map<std::string,double>> numeric_fields(std::string_view line);
Result<BoardPath> board_path(const std::string& path,std::size_t max_bytes=120,MachineProfile::Generation generation=MachineProfile::Generation::unknown);
Result<JobEntry> parse_job_entry(const std::string& line,MachineProfile::Generation);
JsonValue listing_result(const std::vector<JobEntry>& entries,bool complete);
Result<double> convert_unit(double value,const std::string& from,const std::string& to);
std::vector<OperationSpec> supported_operations();
ProtocolProfile smoothieware_v1();
ProtocolProfile smoothieware_v2();
Result<ProtocolProfile> resolve_profile(const MachineProfile& profile);
Result<std::vector<WireCommand>> serialize(const MachineConfig&,const MachineIntent&,const MachineSnapshot&,const std::optional<std::string>& reported_build=std::nullopt);

class LineDecoder {
 std::vector<std::uint8_t> pending_;std::string line_;bool carriage_return_=false;std::size_t max_receive_,max_line_;bool file_transfer_=false;
public:
 LineDecoder(std::size_t receive,std::size_t line):max_receive_(receive),max_line_(line){}
 Result<void> append(const Bytes&);
 Result<std::vector<std::string>> drain(std::size_t lines,std::size_t bytes);
 void file_transfer(bool enabled){file_transfer_=enabled;}
 void clear(){file_transfer_=false;pending_.clear();line_.clear();carriage_return_=false;}
 void release(){std::vector<std::uint8_t>().swap(pending_);std::string().swap(line_);carriage_return_=false;}
 bool buffered() const{return !pending_.empty()||!line_.empty()||carriage_return_;}
};
class ResponseAssembler {
 JsonValue::Object probe_fields_;
 std::string config_text_,directory_;
 std::string console_reply_;
 // V2 ls counts the entire folder, even when only a prefix is retained.
 std::uint32_t listed_files_=0,listed_directories_=0,listed_bytes_=0;
 bool file_summary_seen_=false;
 std::optional<std::string> firmware_version_;
 std::string prefix_;
 void retain(JobEntry);
 std::optional<std::pair<std::string,std::uint64_t>> opened_file_;
 std::string deleted_reply_;
 std::string kind_;std::size_t bytes_=0,max_bytes_=65536,max_entries_=256;bool listing_=false,listing_ended_=false,listing_complete_=true,selected_=false,observed_=false;std::vector<JobEntry> entries_;std::optional<ScError> error_;
public:
 explicit ResponseAssembler(std::string kind="",std::size_t max_bytes=65536,std::size_t max_entries=256,std::string wire="",std::string prefix=""):prefix_(std::move(prefix)),kind_(std::move(kind)),max_bytes_(max_bytes),max_entries_(max_entries){
  if(kind_=="job_delete"&&starts(wire,"rm \"")){
   if(wire.back()=='\n')wire.pop_back();
   if(wire.size()>5&&wire.back()=='"')deleted_reply_="deleted "+wire.substr(4,wire.size()-5);
  }
  if(kind_=="job_list"&&starts(wire,"ls /sd")){
   if(wire.back()=='\n')wire.pop_back();
   directory_=wire.substr(3);
   if(directory_!="/sd")entries_.push_back({directory_.substr(0,directory_.rfind('/')+1),"directory",{},false});
  }
 }
 ReplyProgress accept(const std::string&,MachineProfile::Generation,bool observation);
 const std::vector<JobEntry>& listing_entries() const{return entries_;}
 bool listing_complete() const{return listing_complete_&&listing_ended_;}
};
}
