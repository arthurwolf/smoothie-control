#include "witness.hpp"
#include <cassert>
#include <iostream>
#include <functional>
#include <vector>
using namespace f01_v4;
using K=Kind; using S=Source;
static unsigned checks=0;
static void ck(bool p){assert(p); ++checks;}
static Scope scope(){
 Scope s; s.exact_private_runner=s.pinned_backend_verified=s.exclusive_single_job=s.independent_pose_source=true;
 auto& i=s.identity; i.runner_instance="private-test-instance"; i.board="generic_corexy_pen_plotter_400_item_5";
 i.firmware_sha="97ed8364300f9075685e7f0913df896118ca05ae92bc3a230e28743528e8defe";
 i.backend_instance="private-test-backend"; i.host_clock="test-monotonic-domain";
 i.server_sha="03099690eb428050478990095b38b6a8dd53d577a86f877d4ab7a2e952d1da6a";
 i.sim_sha="36f425e8a5784a82f2f8be15fa52fb236a50b5b267014a06186eb50ababe1867";
 i.build_sha="9e0f2ffc28165d0d7c8ff4ada3f96896c228f6b9df90ff86adfe6b739e9b259b";
 i.images_sha="4f7cad696ba2a428bb0bb304632d240719937831d2b1424d11b777c9580e470a";
 i.backend_pid=123;i.backend_start=50;i.panel_session=101;i.connection_epoch=42;
 s.expected_file={"/sd/gcode/plotter-reference.gcode",std::string(64,'a'),1200};
 return s;
}
static Event event(K k,S source,uint64_t seq,uint64_t ms){
 Event e{};e.kind=k;e.source=source;e.seq=seq;e.ms=ms;e.exact=true;e.identity=scope().identity; e.file=scope().expected_file;e.request=12;e.named_path=e.file.path;e.elapsed_s=1;e.mode="Idle";e.simulator_sample_seq=8;e.simulator_sample_ms=ms;e.quiet_ms=250;e.simulator_fresh=e.pose_valid=e.expected_park_verified=true;return e;
}
static std::vector<Event> timeline(){return{
 event(K::selected,S::controller_typed,1,200),
 event(K::start_submitted,S::verified_local_dispatch,2,1000),
 event(K::start_acked,S::controller_typed,3,1059),
 event(K::named_timing,S::controller_typed,4,1080),
 event(K::machine_mode,S::controller_typed,5,1230),
 event(K::soft_stale,S::internal_guard,6,4100),
 event(K::done,S::controller_async_eof,7,31569),
 event(K::not_playing,S::controller_typed,8,39349),
 event(K::machine_mode,S::controller_typed,9,39854),
 event(K::quiet,S::independent_simulator,10,39950)};}
static void prefix(Witness& w,const std::vector<Event>& t,size_t count){for(size_t i=0;i<count;++i)ck(!w.observe(t[i]));}
static void no_complete(std::vector<Event> t){Witness w(scope());for(auto& e:t)ck(!w.observe(e));ck(w.phase()!=Phase::verified);}
int main(){
 const auto t=timeline();
 {Witness w(scope());prefix(w,t,6);ck(w.phase()==Phase::named);ck(w.correlation_only_after_soft_stale(4100));ck(!w.correlation_only_after_soft_stale(91000));ck(!w.correlation_only_after_soft_stale(4099));prefix(w,{t.begin()+6,t.begin()+9},3);auto p=w.observe(t[9]);ck(bool(p)&&p->identity==scope().identity&&p->file==scope().expected_file&&p->start_request==12&&p->eof_ms==31569&&p->not_playing_ms==39349&&p->idle_ms==39854&&p->quiet_sample_ms==39950);ck(!w.observe(t[9])&&w.phase()==Phase::verified);}
 std::vector<std::function<void(Scope&)>> disabled={
 [](Scope&s){s.exact_private_runner=false;},[](Scope&s){s.pinned_backend_verified=false;},[](Scope&s){s.exclusive_single_job=false;},[](Scope&s){s.independent_pose_source=false;},
 [](Scope&s){s.identity.server_sha="wrong";},[](Scope&s){s.identity.sim_sha="wrong";},[](Scope&s){s.identity.build_sha="wrong";},[](Scope&s){s.identity.images_sha="wrong";},[](Scope&s){s.identity.firmware_sha="wrong";},[](Scope&s){s.identity.board="wrong";},[](Scope&s){s.identity.host_clock="";},[](Scope&s){s.identity.backend_pid=0;},[](Scope&s){s.identity.backend_start=0;},[](Scope&s){s.identity.panel_session=0;},[](Scope&s){s.identity.connection_epoch=0;},[](Scope&s){s.expected_file.path="wrong";},[](Scope&s){s.expected_file.digest="wrong";},[](Scope&s){s.expected_file.bytes=0;}};
 for(auto& mutate:disabled){auto s=scope();mutate(s);Witness w(s);ck(w.phase()==Phase::disabled);prefix(w,t,t.size());ck(w.phase()==Phase::disabled);}
 std::vector<std::function<void(Event&)>> wrong={
 [](Event&e){e.identity.runner_instance="wrong";},[](Event&e){e.identity.board="wrong";},[](Event&e){e.identity.firmware_sha="wrong";},[](Event&e){e.identity.backend_instance="wrong";},[](Event&e){e.identity.host_clock="wrong";},[](Event&e){e.identity.server_sha="wrong";},[](Event&e){e.identity.sim_sha="wrong";},[](Event&e){e.identity.build_sha="wrong";},[](Event&e){e.identity.images_sha="wrong";},[](Event&e){++e.identity.backend_pid;},[](Event&e){++e.identity.backend_start;},[](Event&e){++e.identity.panel_session;},[](Event&e){++e.identity.connection_epoch;},[](Event&e){e.exact=false;},[](Event&e){e.seq=0;},[](Event&e){e.ms=0;}};
 for(auto& mutate:wrong){for(size_t i=1;i<t.size();++i){auto c=t;mutate(c[i]);no_complete(c);}}
 for(auto k:{K::mutation,K::alarm,K::stop,K::cancel,K::disconnect,K::timeout,K::ownership_lost,K::hard_stale})for(size_t i=1;i<t.size();++i){auto c=t;c[i].kind=k;c[i].source=S::internal_guard;no_complete(c);}
 for(size_t i:{0u,1u,2u}){for(int j=0;j<3;++j){auto c=t;if(j==0)c[i].file.path="wrong";if(j==1)c[i].file.digest=std::string(64,'b');if(j==2)++c[i].file.bytes;no_complete(c);}}
 {auto c=t;c[2].request=13;no_complete(c);}
 {auto c=t;c[1].request=0;no_complete(c);}
 {auto c=t;c[3].named_path="/different";no_complete(c);}
 {auto c=t;c[3].source=S::unchecked;no_complete(c);}
 {auto c=t;c[6].source=S::controller_typed;no_complete(c);}
 {auto c=t;c[7].source=S::unchecked;no_complete(c);}
 {auto c=t;c[8].mode="Run";no_complete(c);}
 {auto c=t;c[8].mode="Alarm:stop";no_complete(c);}
 for(size_t i:{0u,1u,2u,3u,6u,7u,8u,9u}){auto c=t;c.erase(c.begin()+i);no_complete(c);}
 {auto c=t;c[5]=event(K::named_timing,S::controller_typed,6,4100);c[5].elapsed_s=0;no_complete(c);}
 {auto c=t;c[5].kind=K::not_playing;c[5].source=S::controller_typed;no_complete(c);}
 {auto c=t;c[7].kind=K::done;c[7].source=S::controller_async_eof;no_complete(c);}
 {auto c=t;c[9].ms=91000;c[9].simulator_sample_ms=91000;no_complete(c);}
 {auto c=t;c[9].ms=42349;c[9].simulator_sample_ms=42349;no_complete(c);}
 for(auto mutate:std::vector<std::function<void(Event&)>>{
 [](Event&e){e.simulator_fresh=false;},[](Event&e){e.pose_valid=false;},[](Event&e){e.expected_park_verified=false;},[](Event&e){e.quiet_ms=249;},[](Event&e){e.simulator_sample_seq=0;},[](Event&e){e.simulator_sample_ms=39853;},[](Event&e){++e.simulator_sample_ms;},[](Event&e){e.source=S::controller_typed;}
 }){auto c=t;mutate(c[9]);no_complete(c);}
 {auto c=t;c[9].kind=K::soft_stale;c[9].source=S::internal_guard;c.push_back(event(K::quiet,S::independent_simulator,11,40000));no_complete(c);}
 {Witness w(scope());prefix(w,t,9);auto e=t[9];e.pose_valid=false;ck(!w.observe(e));auto q=event(K::quiet,S::independent_simulator,11,40000);q.simulator_sample_seq=9;ck(bool(w.observe(q))); }
 // Contradictory fresh mode invalidates both previous terminal observations.
 {Witness w(scope());prefix(w,t,8);auto e=event(K::machine_mode,S::controller_typed,9,39500);e.mode="Run";ck(!w.observe(e));auto idle=event(K::machine_mode,S::controller_typed,10,39854);ck(!w.observe(idle));auto q=event(K::quiet,S::independent_simulator,11,39950);ck(!w.observe(q));auto np=event(K::not_playing,S::controller_typed,12,40000);ck(!w.observe(np));q=event(K::quiet,S::independent_simulator,13,40100);q.simulator_sample_seq=9;ck(bool(w.observe(q)));}
 // Quiet interval itself must begin after actual EOF, not merely sample later.
 {auto c=t;c[7].ms=31600;c[8].ms=31700;c[9].ms=31750;c[9].simulator_sample_ms=31750;no_complete(c);}
 {auto c=t;c[9].quiet_ms=40000;no_complete(c);}
 // A failed independent sample cannot be replayed or moved backward.
 for(unsigned mode=0;mode<3;++mode){Witness w(scope());prefix(w,t,9);auto e=t[9];e.pose_valid=false;ck(!w.observe(e));auto q=event(K::quiet,S::independent_simulator,11,40000);if(mode==1)q.simulator_sample_seq=7;if(mode==2){q.simulator_sample_seq=9;q.simulator_sample_ms=39949;}ck(!w.observe(q));ck(w.phase()==Phase::invalid);}
 std::cout<<"PASS synthetic witness assertions="<<checks<<" (private diagnostic only; no product/transport/actuation)\n";
}
