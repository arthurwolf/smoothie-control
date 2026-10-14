#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
Result<BoardPath> board_path(const std::string& path,std::size_t max_bytes,MachineProfile::Generation generation){
 const std::string relative=starts(path,"/sd/")?path.substr(4):path;
 if(relative.empty()||relative.size()>max_bytes)return Result<BoardPath>::failure(error("unrepresentable_path","Board path exceeds encoding bound"));
 for(char c:relative)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='.'||c=='-'||c=='/'||c==' '))return Result<BoardPath>::failure(error("unrepresentable_path","Board path cannot be represented losslessly"));
 if(relative.front()==' '||relative.back()==' '||relative.find(" -")!=std::string::npos||(generation==MachineProfile::Generation::v1&&relative.find_first_of("GM")!=std::string::npos))return Result<BoardPath>::failure(error("unrepresentable_path","Ambiguous option text or V1 G/M splitting in path"));
 auto parts=split(relative,'/');if(parts.size()>16)return Result<BoardPath>::failure(error("unrepresentable_path","Board path exceeds depth bound"));
 for(const auto& part:parts)if(part.empty()||part=="."||part=="..")return Result<BoardPath>::failure(error("unrepresentable_path","Invalid board path segment"));
 return Result<BoardPath>::success({relative,"/sd/"+relative});
}
}
