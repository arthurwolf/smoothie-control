#include "internal/service.hpp"
namespace smoothie_control::machine_detail {
// Status and position decide whether a jog is allowed and go stale quickly, so they take two of every three slots; the other queries share the third.
std::optional<std::string> PollingScheduler::due(std::uint64_t now,std::uint64_t interval,const std::vector<std::string>& queries){
 if(interval==0||queries.empty()||now-last_poll_<interval)return {};
 last_poll_=now;
 std::vector<std::string> urgent,others;
 for(const auto& kind:queries)(kind=="status"||kind=="position"?urgent:others).push_back(kind);
 if(urgent.empty()||others.empty()){auto query=queries[cursor_%queries.size()];cursor_=(cursor_+1)%queries.size();return query;}
 auto slot=cursor_++;
 auto phase=slot%(urgent.size()+1);
 if(phase<urgent.size())return urgent[phase];
 return others[(slot/(urgent.size()+1))%others.size()];
}
}
