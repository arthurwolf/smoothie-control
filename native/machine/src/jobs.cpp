#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
Result<JobEntry> parse_job_entry(const std::string& line,MachineProfile::Generation generation){
 if(line.empty()||line.size()>120||!valid_utf8_text(line)||line=="."||line==".."||starts(line,"Could not open directory ")||line=="aborted")return Result<JobEntry>::failure(error("malformed_response","Invalid board listing entry"));
 for(unsigned char c:line)if(c<32||c==127||c=='\\')return Result<JobEntry>::failure(error("malformed_response","Invalid board listing text"));
 const bool directory=line.back()=='/';auto name=directory?line.substr(0,line.size()-1):line;
 if(name.empty()||name.find('/')!=std::string::npos)return Result<JobEntry>::failure(error("malformed_response","Root listing entry is not a filename"));
 JobEntry entry;entry.path="/sd/"+name;entry.kind=directory?"directory":"unknown";entry.selectable=!directory&&board_path(name,120,generation).ok;return Result<JobEntry>::success(std::move(entry));
}
JsonValue listing_result(const std::vector<JobEntry>& entries,bool complete){JsonValue::Array values;for(const auto& entry:entries)values.emplace_back(JsonValue::Object{{"path",entry.path},{"kind",entry.kind},{"selectable",entry.selectable}});return JsonValue::Object{{"entries",std::move(values)},{"complete",complete},{"size_available",false}};}
}
