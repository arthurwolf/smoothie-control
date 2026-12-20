#include "internal/service.hpp"
namespace smoothie_control::machine_detail {
std::optional<std::string> PollingScheduler::due(std::uint64_t now,std::uint64_t interval,const std::vector<std::string>& queries){
 if(interval==0||queries.empty()||now-last_poll_<interval)return {};
 last_poll_=now;
 auto query=queries[cursor_%queries.size()];cursor_=(cursor_+1)%queries.size();return query;
}
}
