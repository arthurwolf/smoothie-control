#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
ScError error(std::string code,std::string message){return sc_error(std::move(code),message.substr(0,240));}
bool starts(std::string_view text,std::string_view prefix){return text.substr(0,prefix.size())==prefix;}
std::vector<std::string> split(std::string_view text,char delimiter){std::vector<std::string> result;std::size_t begin=0;for(std::size_t i=0;i<=text.size();++i)if(i==text.size()||text[i]==delimiter){result.emplace_back(text.substr(begin,i-begin));begin=i+1;}return result;}
}
