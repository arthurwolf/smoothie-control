#include "internal/service.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using smoothie_control::machine_detail::PollingScheduler;
using Queries=std::vector<std::string>;
unsigned checks=0;
void check(bool ok,const char* explanation){++checks;if(!ok)throw std::runtime_error(explanation);}
int main(){
 const Queries normal{"status","position","temperature","endstops","homing","job_progress","job_time"};
 const Queries prioritized{"job_time","job_progress","status","position","temperature","endstops"};
 const Queries alarm{"status","position","temperature","endstops","job_time"};
 PollingScheduler p;p.reset(0);
 check(p.automatic_queries(normal,true,false,false,false)==normal,"startup did not preserve normal order");
 check(p.due(100,100,normal)==std::optional<std::string>("status"),"ordinary status slot");
 check(p.due(200,100,normal)==std::optional<std::string>("position"),"ordinary position slot");
 check(p.due(300,100,normal)==std::optional<std::string>("temperature"),"ordinary temperature slot");
 check(p.due(400,100,normal)==std::optional<std::string>("endstops"),"ordinary endstop slot before homing");
 // The captured F01 cursor would next have hit homing. Enter unresolved
 // playback without submitting any command or touching a transport.
 auto q=p.automatic_queries(normal,true,true,false,false);
 check(q==prioritized,"known playback changes only automatic order");
 check(p.due(450,100,q)==std::nullopt,"priority bypassed configured cadence");
 check(p.due(500,100,q)==std::optional<std::string>("job_time"),"named timing not first after pending playback");
 check(p.due(600,100,p.automatic_queries(normal,true,false,false,false))==std::optional<std::string>("job_progress"),"lost freshness incorrectly dropped unresolved priority");
 check(p.due(700,100,p.automatic_queries(normal,true,false,false,false))==std::optional<std::string>("status"),"missing positive Idle keeps fresh status slot");
 check(p.automatic_queries(normal,true,false,false,false)==prioritized,"Not playing alone incorrectly resumed homing");
 check(p.due(800,100,p.automatic_queries(normal,true,false,false,false))==std::optional<std::string>("position"),"position starved");
 check(p.due(900,100,p.automatic_queries(normal,true,false,false,false))==std::optional<std::string>("temperature"),"temperature starved");
 check(p.due(1000,100,p.automatic_queries(normal,true,false,false,false))==std::optional<std::string>("endstops"),"endstop starved");
 check(p.due(1100,100,p.automatic_queries(normal,true,false,false,false))==std::optional<std::string>("job_time"),"named timing rotation did not recur");
 check(p.automatic_queries(alarm,true,true,false,true)==alarm,"halted eligibility/order changed");
 check(p.automatic_queries(normal,true,false,false,false)==prioritized,"alarm transition lost unresolved playback latch");
 check(p.due(1200,100,prioritized)==std::optional<std::string>("job_time"),"post alarm transition did not resume named priority");
 check(p.automatic_queries(normal,true,false,true,false)==normal,"positive typed Idle did not restore homing eligibility");
 check(p.due(1300,100,normal)==std::optional<std::string>("status"),"normal rotation reset");
 check(p.automatic_queries(normal,false,true,false,false)==normal,"unsupported or V1 profile changed");
 check(p.automatic_queries(normal,true,true,true,false)==prioritized,"pending playback improperly ignored because older Idle existed");
 check(p.automatic_queries(normal,true,false,false,false)==prioritized,"pending latch cleared on ambiguous report");
 p.reset(2000);
 check(p.automatic_queries(normal,true,false,false,false)==normal,"reconnect did not reset per-session priority");
 check(p.due(2000,0,prioritized)==std::nullopt,"disabled polling bypassed");
 check(normal==Queries({"status","position","temperature","endstops","homing","job_progress","job_time"}),"caller eligibility vector mutated");
 // EOF before first eligible tick: submission sets the latch, even when
 // the transient starting state has already been replaced by complete and
 // no independent positive Idle evidence is present.
 PollingScheduler early;early.reset(0);
 for(unsigned i=1;i<=4;i++)check(early.due(i*100,100,normal)==std::optional<std::string>(normal[i-1]),"early EOF prior cursor");
 early.note_playback_submission();
 check(early.automatic_queries(normal,true,false,false,false)==prioritized,"early EOF discarded submitted playback priority");
 check(early.due(500,100,prioritized)==std::optional<std::string>("job_time"),"early EOF allowed old homing cursor");
 check(early.automatic_queries(normal,true,false,true,false)==normal,"early EOF typed idle failed to restore ordinary cadence");
 // No fabricated states, parser results or physical actions are asserted here.
 std::cout<<checks<<" scheduler assertions passed (no transport)\n";
}
