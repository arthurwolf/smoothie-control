#include "internal/service.hpp"
#include <algorithm>
namespace smoothie_control::machine_detail {
std::vector<std::string> PollingScheduler::automatic_queries(const std::vector<std::string>& eligible,bool supported,bool playback_pending,bool fresh_idle,bool halted){
 // A delayed or missing report cannot settle an already requested playback.
 unresolved_playback_=supported&&(playback_pending||(unresolved_playback_&&!fresh_idle));
 const bool prioritize=unresolved_playback_&&!halted;
 // First opportunity after entering playback goes to named timing, not an
 // old rotation cursor. Never bypass the ordinary due() cadence.
 if(prioritize!=prioritized_playback_)cursor_=0;
 prioritized_playback_=prioritize;
 if(!prioritize)return eligible;
 std::vector<std::string> ordered;
 for(const std::string query:{"job_time","job_progress","status"}){
  if(std::find(eligible.begin(),eligible.end(),query)!=eligible.end())ordered.push_back(query);
 }
 for(const auto& query:eligible){
  // G28.6 is read-only but shares the queued firmware dispatcher. No
  // automatic homing poll until fresh typed observations settle playback.
  if(query!="homing"&&std::find(ordered.begin(),ordered.end(),query)==ordered.end())ordered.push_back(query);
 }
 return ordered;
}
std::optional<std::string> PollingScheduler::due(std::uint64_t now,std::uint64_t interval,const std::vector<std::string>& queries){
 if(interval==0||queries.empty()||now-last_poll_<interval)return {};
 last_poll_=now;
 auto query=queries[cursor_%queries.size()];cursor_=(cursor_+1)%queries.size();return query;
}
}
