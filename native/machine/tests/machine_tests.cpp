#include <smoothie_control/machine.hpp>
#include "internal/service.hpp"
#include "internal/interface_profile.hpp"
#include "probing.hpp"
#include "probe_measurement.hpp"
#include "probe_scan.hpp"
#include "probe_bore.hpp"
#include "probe_touch.hpp"
#include "probe_write.hpp"
#include "probe_path.hpp"
#include "probe_run.hpp"
#include "probe_catalogue.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace smoothie_control;
using namespace smoothie_control::machine_detail;
namespace {
unsigned checks=0;
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
struct Authority final:AuthorizationPort{
 bool allowed=true;
 Result<AuthorizationDecision> authorize(const HostGrantRef&,const Origin&,const MachineIntent&,std::uint64_t)override{AuthorizationDecision d;d.allowed=allowed;return Result<AuthorizationDecision>::success(d);}
};
MachineConfig config(Authority& authority,MachineProfile::Generation generation=MachineProfile::Generation::v2){
 MachineConfig c;c.authorization_port=&authority;c.profile.id="regression-profile";c.profile.firmware_generation=generation;c.profile.axis_map={{"linear","X"},{"rotary","A"}};c.profile.units={{"linear","mm"},{"rotary","degree"}};
 for(const auto* key:{"query.modal_state","query.status","query.temperature","query.endstops","query.homing","query.position","query.job_progress","job.list","job.select","job.start","job.pause","job.resume","job.cancel","home","jog","console","stop"})c.profile.capabilities[key]=true;
 c.profile.capabilities["protocol.grbl_mode"]=false;c.limits.max_receive_bytes=4096;c.limits.max_write_bytes=128;c.limits.max_queue_depth=4;c.limits.max_receive_work_per_turn=4096;c.limits.connect_timeout_ms=100;c.limits.read_timeout_ms=100;c.limits.write_timeout_ms=50;c.telemetry_policy.stale_after_ms=100;c.telemetry_policy.poll_interval_ms=0;return c;
}
MachineIntent intent(MachineIntent::Kind kind,const std::string& text=""){MachineIntent i;i.kind=kind;if(kind==MachineIntent::Kind::query)i.query_kind=text;else i.text=text;return i;}
MachineRequest request(U32 id,MachineIntent i){MachineRequest r;r.key={1,id};r.intent=std::move(i);r.origin.service=Origin::Service::platform;r.origin.session_id=1;r.grant_ref={1,"test-only-host-grant"};return r;}
struct Harness{
 Authority authority;std::unique_ptr<MachineService> service;
 explicit Harness(MachineProfile::Generation generation=MachineProfile::Generation::v2,bool playback_time=false,bool work_offset=false){
  auto profile=config(authority,generation);
  if(playback_time)profile.profile.capabilities["query.job_time"]=true;
  if(work_offset)profile.profile.capabilities["work_offset"]=true;
  auto result=create_machine_service(profile);check(result.ok,"factory rejected valid config");service=std::move(result.value);
 }
 template<class E>std::vector<MachineEffect> dispatch(E e,std::uint64_t now=1){MachineEvent event;event.now_ms=now;event.data=std::move(e);auto result=service->dispatch(event);check(result.ok,"dispatch failed");return std::move(result.value);}
 std::vector<MachineEffect> send(U32 id,MachineIntent i,std::uint64_t now=1){return dispatch(MachineRequestEvent{request(id,std::move(i))},now);}
 RequestKey open(){auto effects=send(100,intent(MachineIntent::Kind::connect));for(const auto& effect:effects)if(auto p=std::get_if<OpenTransport>(&effect)){auto key=p->key;dispatch(TransportOpened{key});return key;}throw std::runtime_error("missing open effect");}
 std::vector<MachineEffect> data(RequestKey key,const std::string& text,std::uint64_t now=1){return dispatch(TransportData{key,Bytes(text.begin(),text.end())},now);}
};
std::vector<std::string> writes(const std::vector<MachineEffect>& effects){std::vector<std::string> out;for(const auto& effect:effects){if(auto p=std::get_if<WriteBytes>(&effect))out.emplace_back(p->bytes.begin(),p->bytes.end());if(auto p=std::get_if<WebsocketSend>(&effect))out.emplace_back(p->bytes.begin(),p->bytes.end());}return out;}
std::vector<MachineRequestCompleted> completions(const std::vector<MachineEffect>& effects){std::vector<MachineRequestCompleted> out;for(const auto& effect:effects)if(auto p=std::get_if<MachineRequestCompleted>(&effect))out.push_back(*p);return out;}
bool closes(const std::vector<MachineEffect>& effects){for(const auto& effect:effects)if(std::holds_alternative<CloseTransport>(effect))return true;return false;}
#include "probe_channel.hpp"
#include "playback_recovery.hpp"
void broken_tool_hold(){
 using K=MachineIntent::Kind;
 probe::Review review;
 review.routine=probe::Routine::breakage_check;
 review.before.owner.tool=3;
 review.before.owner.machine="mill";
 review.tool_reference=42;
 review.dimensions.loss_limit=1;
 review.dimensions.first_tool=3;
 ProbeToolHold hold;
 auto measure=[&](double length){
  auto result=probe::solve(review.routine,review.dimensions,{{{0,0,length},{0,0,-1},3,42}});
  check(result.ok,"Breakage measurement failed");
  return result.value;
 };
 hold.completed(review,measure(40.5));
 check(hold.active()&&hold.accepts(review),"Excessive tool loss must require recheck");
 for(auto kind:{K::job_start,K::job_resume,K::console_command,K::move_absolute_xy,K::probe_search})
  check(hold.blocks(intent(kind)),"Tool hold bypassed");
 for(auto kind:{K::job_cancel,K::stop,K::query,K::set_output,K::unlock,K::probe_cycle})
  check(!hold.blocks(intent(kind)),"Recovery blocked");
 auto output=intent(K::set_output);output.value=1;
 check(hold.blocks(output),"Tool hold allowed output on");
 auto valid=measure(42);
 for(unsigned change=0;change<6;++change){
  auto changed=review;
  switch(change){
   case 0:changed.before.owner.tool=4;break;
   case 1:changed.dimensions.loss_limit=2;break;
   case 2:changed.tool_reference=40;break;
   case 3:changed.routine=probe::Routine::tool_wear;break;
   case 4:changed.dimensions.datum[2]=1;break;
   case 5:changed.before.owner.machine="other";break;
  }
  hold.completed(changed,valid);
  check(hold.active()&&!hold.accepts(changed),"Unrelated check released tool hold");
 }
 hold.completed(review,measure(44));
 check(hold.active(),"Oversize replacement released tool hold");
 valid.outside_limit=true;
 hold.completed(review,valid);
 check(hold.active(),"Failed tolerance released tool hold");
 review.dimensions.loss_limit=.5;
 hold.completed(review,measure(41.5));
 check(!hold.active()&&!hold.blocks(intent(K::job_start)),"Valid replacement did not release hold");
}
void halted_probe_polling(){
 Harness h;
 auto cfg=config(h.authority);
 cfg.telemetry_policy.poll_interval_ms=10;
 cfg.telemetry_policy.stale_after_ms=5000;
 auto service=create_machine_service(cfg);
 check(service.ok,"Alarm polling service");
 h.service=std::move(service.value);
 const auto channel=h.open();
 h.data(channel,"ALARM: Probe fail\n",2);
 for(unsigned slot=0;slot<14;slot++){
  const auto now=20+slot*20;
  auto effects=h.dispatch(Tick{},now);
  const auto expected=std::vector<std::string>{"$G\n","M114\n","M105\n","M119\n","G28.6\n","M27\n"};
  const auto command=expected[slot<8?slot%4:slot-8];
  if(command=="M114\n"){
   check(writes(effects)==std::vector<std::string>{"$G\n"},"Position units query missing");
   effects=h.data(channel,"[GC:G21]\nok\n",now);
  }
  check(writes(effects)==std::vector<std::string>{command},"Unexpected poll during alarm or recovery");
  if(command=="$G\n"){
   effects=h.data(channel,"[GC:G21]\nok\n",now);
   check(writes(effects)==std::vector<std::string>{"get status\n"},"Alarm status query missing");
   h.data(channel,std::string(slot<8?"Alarm":"Idle")+"|MPos:1,0,0|WPos:1,0,0\nok\n",now);
  }else h.data(channel,"ok\n",now);
 }
}
void probe_input_replies(){
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  Harness h(generation);
  const auto channel=h.open();
  const std::string prefix=generation==MachineProfile::Generation::v2?"(Probe)PB10!^:":"Probe: ";
  const auto query=[&](U32 id){
   auto effects=h.send(id,intent(MachineIntent::Kind::query,"endstops"),id);
   check(writes(effects)==std::vector<std::string>{"M119\n"},"probe query missing");
  };
  const auto report=[&](const std::string& line,U32 at,std::optional<std::string> expected){
   const auto effects=h.data(channel,line,at);
   for(const auto& effect:effects)if(const auto* change=std::get_if<SnapshotChanged>(&effect)){
    check(change->snapshot.probe==expected,"unconfirmed or ambiguous probe reading");
    return;
   }
   check(false,"probe snapshot missing");
  };
  query(2);
  report(prefix+"1\n",3,{});
  report("ok\n",4,"triggered");
  query(5);
  report(prefix+"0\n",6,{});
  report("error: rejected\nok\n",7,{});
  query(8);
  report(prefix+"1\n"+prefix+"0\nok\n",9,{});
  query(10);
  report("ok "+prefix+"0\n",11,"open");
  query(12);
  report(prefix+"0X\nok\n",13,{});
  query(14);
  report(prefix+"1\n",15,{});
  report("ok\n",115,"unknown");
 }
}
void homing_replies(){
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  Harness h(generation);
  auto channel=h.open();
  const auto query=[&](U32 id){
   auto effects=h.send(id,intent(MachineIntent::Kind::query,"homing"),id);
   check(writes(effects)==std::vector<std::string>{"G28.6\n"},"homing query missing");
  };
  const auto state=[&](const std::string& line,U32 at,const char* x,const char* a){
   const auto effects=h.data(channel,line,at);
   for(const auto& effect:effects)if(const auto* change=std::get_if<SnapshotChanged>(&effect)){
    check(change->snapshot.homed.at("linear")==x&&change->snapshot.homed.at("rotary")==a,"unconfirmed homing state");
    return;
   }
   check(false,"homing snapshot missing");
  };
  query(2);
  state("X:1 A:1\n",3,"unknown","unknown");
  state("ok\n",4,"known_homed","known_homed");
  query(5);
  state("X:0\nok\n",6,"known_unhomed","unknown");
  query(7);
  state("X:0\nX:1\nok\n",8,"unknown","unknown");
  query(9);
  state("X:1\nerror: rejected\nok\n",10,"unknown","unknown");
  query(11);
  state("ok X:1 A:0\n",12,"known_homed","known_unhomed");
 }
}
void jog_reference_deadline(){
 using K=MachineIntent::Kind;
 for(const auto at:{102u,103u}){
  Harness h;
  auto cfg=config(h.authority);
  cfg.profile.capabilities["jog.machine_limits"]=true;
  cfg.profile.axis_limits["linear"]={0,20,120};
  auto result=create_machine_service(cfg);
  check(result.ok,"bounded jog configuration failed");
  h.service=std::move(result.value);
  const auto channel=h.open();
  h.send(2,intent(K::query,"homing"),2);
  h.data(channel,"X:1\n",3);
  h.data(channel,"ok\n",12);
  h.send(3,intent(K::query,"status"),80);
  h.data(channel,"[GC:G21]\nok\n",81);
  h.data(channel,"Idle|MPos:10,0,0\nok\n",82);
  h.send(4,intent(K::query,"status"),90);
  h.data(channel,"[GC:G21]\nok\n",91);
  auto jog=intent(K::jog);
  jog.axis="linear";jog.delta=5;jog.feed_rate=120;
  const auto queued=h.send(5,jog,92);
  check(writes(queued).empty()&&completions(queued).empty(),"jog did not queue behind status");
  const auto effects=h.data(channel,"Idle|MPos:10,0,0\nok\n",at);
  if(at==102)check(writes(effects)==std::vector<std::string>{"$J -r X5 F120\n"},"fresh homing rejected");
  else{
   check(writes(effects).empty(),"expired homing permitted jog");
   const auto replies=completions(effects);
   check(std::any_of(replies.begin(),replies.end(),[](const auto& reply){
    return reply.key.request_id==5&&!reply.result.ok&&reply.result.error.code=="busy"&&reply.delivery_state==DeliveryState::not_sent;
   }),"missing expired homing rejection");
  }
 }
}
void coordinated_move(){
 Authority authority;
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  auto c=config(authority,generation);
  c.profile.firmware_version="fixture-build";
  c.profile.capabilities["move_absolute_xy"]=true;
  c.profile.axis_map={{"x","X"},{"y","Y"}};
  c.profile.units={{"x","mm"},{"y","mm"}};
  for(const auto* axis:{"x","y"}){
   c.profile.axis_limits[axis].min=0;
   c.profile.axis_limits[axis].max=50;
  }
  MachineSnapshot s;
  s.session_id=7;s.connection_state=MachineSnapshot::ConnectionState::connected;
  s.machine_state="Idle";s.timestamp=101;s.status_observed_at=100;
  s.work_offset=Measurement{1,"index",100,Measurement::Validity::known};
  s.status_work_axes={{"x",{13,"mm",100,Measurement::Validity::known}},{"y",{23,"mm",100,Measurement::Validity::known}}};
  s.status_machine_axes={{"x",{23,"mm",100,Measurement::Validity::known}},{"y",{43,"mm",100,Measurement::Validity::known}}};
  auto move=intent(MachineIntent::Kind::move_absolute_xy);
  move.absolute_target=AbsoluteMoveTarget{25,30,10,20,7,1};
  move.feed_rate=120;
  check(!serialize(c,move,s).ok,"absolute move accepted without live identity");
  auto encoded=serialize(c,move,s,c.profile.firmware_version);
  check(encoded.ok&&encoded.value.size()==1&&encoded.value.front().text=="$J -r X12 Y7 F120\n","coordinated command differs");
  s.status_observed_at.reset();
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"absolute move accepted without status observation");
  s.status_observed_at=100;
  c.profile.axis_limits["y"].max_feed_rate=120.0000008;
  move.feed_rate=120.0000004;
  auto within_limit=serialize(c,move,s,c.profile.firmware_version);
  check(within_limit.ok&&within_limit.value.front().text=="$J -r X12 Y7 F120\n","in-range encoded absolute feed rejected");
  move.feed_rate=120.0000008;
  const auto rounded_over_limit=serialize(c,move,s,c.profile.firmware_version);
  check(!rounded_over_limit.ok&&rounded_over_limit.error.code=="out_of_range","absolute move accepted encoded feed above limit");
  move.feed_rate=120;
  c.profile.capabilities["jog.machine_limits"]=true;
  c.profile.axis_limits["x"].max_feed_rate=120;
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"unreferenced machine target accepted");
  s.homed={{"x","known_homed"},{"y","known_unhomed"}};
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"unreferenced Y accepted");
  s.homed["y"]="known_homed";
  check(serialize(c,move,s,c.profile.firmware_version).ok,"exact machine endpoint rejected");
  move.absolute_target->y=30.1;
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"work frame hid upper travel violation");
  move.absolute_target->y=30;
  s.status_machine_axes.at("y").value=43.005;
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"origin tolerance hid physical overtravel");
  s.status_machine_axes.at("y").value=43.0000002;
  s.status_work_axes.at("y").value=23.0000002;
  move.absolute_target->y=29.9999999;
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"rounded coordinated jog exceeded travel");
  s.status_work_axes.at("y").value=23;
  s.status_machine_axes.at("y").value=43;
  move.absolute_target->y=-20;
  check(serialize(c,move,s,c.profile.firmware_version).ok,"negative work coordinate inside machine limits rejected");
  move.absolute_target->y=-20.1;
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"work frame hid lower travel violation");
  move.absolute_target->y=30;
  s.status_machine_axes.clear();
  check(!serialize(c,move,s,c.profile.firmware_version).ok,"absolute move accepted without paired position");
 }
}
void linear_jog(){
 Authority authority;
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  auto c=config(authority,generation);
  c.profile.axis_map={{"x","X"}};
  c.profile.units={{"x","mm"}};
  auto& bounds=c.profile.axis_limits["x"];
  bounds.min=-5.0000007;bounds.max=5.0000007;bounds.max_feed_rate=60.0000007;
  MachineSnapshot s;
  s.connection_state=MachineSnapshot::ConnectionState::connected;
  s.machine_state="Idle";s.timestamp=100;s.status_observed_at=100;
  s.axes={{"x",{0,"mm",100,Measurement::Validity::known}}};
  auto jog=intent(MachineIntent::Kind::jog);
  jog.axis="x";jog.delta=5.0000004;jog.feed_rate=60.0000004;
  const auto within=serialize(c,jog,s);
  check(within.ok&&within.value.front().text=="$J -r X5 F60\n","in-range encoded linear jog rejected");
  s.timestamp=101;
  check(serialize(c,jog,s).ok,"unrelated telemetry invalidated current linear position");
  s.status_observed_at=101;
  check(!serialize(c,jog,s).ok,"bounded linear jog accepted position from an earlier status");
  s.status_observed_at.reset();
  check(!serialize(c,jog,s).ok,"bounded linear jog accepted without a status observation");
  s.status_observed_at=100;
  for(const double delta:{5.0000006,-5.0000006}){
   jog.delta=delta;
   const auto outside=serialize(c,jog,s);
   check(!outside.ok&&outside.error.code=="out_of_range","rounded linear jog exceeds travel bound");
  }
  jog.delta=1;jog.feed_rate=60.0000006;
  const auto outside=serialize(c,jog,s);
  check(!outside.ok&&outside.error.code=="out_of_range","rounded linear jog exceeds feed bound");
  c.profile.capabilities["jog.machine_limits"]=true;
  jog.feed_rate=60;
  check(!serialize(c,jog,s).ok,"machine travel accepted a work-only observation");
  s.status_machine_axes={{"x",{5,"mm",100,Measurement::Validity::known}}};
  jog.delta=-1;
  check(!serialize(c,jog,s).ok,"machine jog accepted without homing");
  s.homed["x"]="known_unhomed";
  check(!serialize(c,jog,s).ok,"machine jog accepted unreferenced axis");
  s.homed["x"]="known_homed";
  s.status_machine_axes.at("x").value=5.1;
  check(!serialize(c,jog,s).ok,"machine jog started outside travel");
  s.status_machine_axes.at("x").value=5;
  bounds.max_feed_rate.reset();
  check(!serialize(c,jog,s).ok,"machine jog accepted without feed limit");
  bounds.max_feed_rate=60;
  jog.delta=1;
  const auto beyond=serialize(c,jog,s);
  check(!beyond.ok&&beyond.error.code=="out_of_range","G54 concealed machine travel violation");
  s.axes.at("x").observed_at=101;
  s.axes.at("x").value=-5;
  jog.delta=-1;
  check(serialize(c,jog,s).ok,"later work report obscured machine position");
  s.status_observed_at=102;
  check(!serialize(c,jog,s).ok,"stale machine position accepted");
 }
}
void filament_jog(){
 Authority authority;
 auto c=config(authority);
 c.profile.firmware_version="feed-fixture";
 c.profile.capabilities["jog.extruder"]=true;
 OutputMapping hotend;hotend.id="T";hotend.kind=OutputMapping::Kind::heater;hotend.unit="celsius";
 hotend.max=260;hotend.readable=true;hotend.tool=0;hotend.write.on_code="M104";
 c.profile.units["T"]="celsius";c.profile.output_map={hotend};
 MachineSnapshot s;
 s.interface_profile=parse_interface_profile("[extruder]\nprimary.enable=true",c.profile,"fixture");
 s.connection_state=MachineSnapshot::ConnectionState::connected;
 s.timestamp=100;s.machine_state="Idle";s.job.state="unknown";
 s.capabilities=effective_capabilities(c.profile);
 s.temperatures["T"]={199,"celsius",100,Validity::known};
 s.targets["T"]={200,"celsius",100,Validity::known};
 auto move=intent(MachineIntent::Kind::jog);move.axis="E";move.delta=1;move.feed_rate=60;
 auto send=[&](){return serialize(c,move,s,c.profile.firmware_version);};
 check(!send().ok,"Unknown playback accepted a filament move");
 s.capabilities["jog.extruder.idle"]=true;
 check(!serialize(c,move,s,"other").ok,"Mismatched firmware allowed filament motion");
 for(const int delta:{-5,-1,1,5}){
  move.delta=delta;
  const auto result=send();
  check(result.ok&&result.value.size()==1&&result.value.front().text=="$J -r E"+std::to_string(delta)+" F60\n","Wrong filament jog");
 }
 move.delta=10;check(!send().ok,"Excessive filament distance accepted");
 move.delta=-1;move.feed_rate=120;check(!send().ok,"Excessive filament speed accepted");move.feed_rate=60;
 s.job.state="paused";check(!send().ok,"Paused file allowed filament motion");s.job.state="idle";
 s.temperatures["T"].value=22;check(!send().ok,"Cold filament motion accepted");s.temperatures["T"].value=199;
 s.targets["T"].validity=Validity::stale;check(!send().ok,"Stale hotend target accepted");s.targets["T"].validity=Validity::known;
 s.interface_profile.tool_count=2;check(!send().ok,"Ambiguous active tool accepted");s.interface_profile.tool_count=1;
 c.profile.firmware_generation=MachineProfile::Generation::v1;check(!send().ok,"V1 accepted E jog");
}
void rotary_jog(){
 Authority authority;
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  auto c=config(authority,generation);
  c.profile.firmware_version="rotary-fixture";
  c.profile.capabilities["jog.rotary"]=true;
  c.profile.axis_map={{"turn","A"}};
  c.profile.units={{"turn","degree"}};
  const auto without_bounds=effective_capabilities(c.profile);
  check(!without_bounds.at("jog")&&!without_bounds.at("jog.rotary"),"unbounded rotary-only profile exposes jogging");
  auto& bounds=c.profile.axis_limits["turn"];
  bounds.min=-45;bounds.max=45.0000007;bounds.max_feed_rate=60.0000007;
  const auto with_bounds=effective_capabilities(c.profile);
  check(with_bounds.at("jog")&&with_bounds.at("jog.rotary"),"bounded rotary-only profile cannot expose jogging");
  c.profile.capabilities["jog.rotary"]=false;
  const auto without_opt_in=effective_capabilities(c.profile);
  check(!without_opt_in.at("jog")&&!without_opt_in.at("jog.rotary"),"rotary-only profile exposes jogging without opt-in");
  c.profile.capabilities["jog.rotary"]=true;
  MachineSnapshot s;
  s.connection_state=MachineSnapshot::ConnectionState::connected;
  s.machine_state="Idle";s.timestamp=101;s.status_observed_at=100;
  s.status_machine_axes={{"turn",{40,"degree",100,Measurement::Validity::known}}};
  auto jog=intent(MachineIntent::Kind::jog);
  jog.axis="turn";jog.delta=1;jog.feed_rate=30;
  const auto encoded=serialize(c,jog,s,c.profile.firmware_version);
  check(encoded.ok&&encoded.value.size()==1&&encoded.value.front().text=="$J -r A1 F30\n","rotary command differs");
  s.status_observed_at.reset();
  check(!serialize(c,jog,s,c.profile.firmware_version).ok,"rotary jog accepted without status observation");
  s.status_observed_at=100;
  check(!serialize(c,jog,s).ok,"rotary jog accepted without matching identity");
  jog.delta=5.0000006;
  check(!serialize(c,jog,s,c.profile.firmware_version).ok,"rounded rotary target exceeds bound");
  jog.delta=1;jog.feed_rate=60.0000006;
  check(!serialize(c,jog,s,c.profile.firmware_version).ok,"rounded rotary feed exceeds bound");
  jog.feed_rate=30;
  s.status_machine_axes.clear();
  check(!serialize(c,jog,s,c.profile.firmware_version).ok,"rotary jog accepted without position");
 }
}
void protocol(){
 LineDecoder decoder(64,32);Bytes bytes={0x63,0x61,0x66,0xc3};check(decoder.append(bytes).ok,"append failed");bytes.assign(4,0);check(decoder.drain(2,64).value.empty(),"partial UTF8 emitted");decoder.append({0xa9,13});check(decoder.drain(2,64).value.empty(),"partial CRLF emitted");decoder.append({10});auto decoded=decoder.drain(2,64);check(decoded.ok&&decoded.value==std::vector<std::string>{"caf\xc3\xa9"},"fragmented UTF8 corrupted");
 for(const Bytes& input:std::vector<Bytes>{{13,65,10},{255,10},{0,10},{127,10}}){LineDecoder d(32,8);d.append(input);check(!d.drain(4,32).ok,"malformed framing accepted");}
 for(const auto* text:{"Infinity","NaN","0x10"," 1","1 ","1e100","1e999","1000000000001",""})check(!parse_decimal(text).ok,"invalid decimal accepted");
 check(parse_decimal("-.5").value==-0.5,"negative fraction parsed incorrectly");check(parse_decimal("1e2").value==100,"exponent parsed incorrectly");
 for(const auto& pair:std::vector<std::pair<double,std::string>>{{1.2345675,"1.234568"},{-1.2345675,"-1.234568"},{-0.0000001,"0"},{1e9,"1000000000"}}){auto formatted=format_decimal(pair.first);check(formatted.ok&&formatted.value==pair.second,"decimal serialization differs");}
 for(const auto* path:{"../file.nc","/sd/../file.nc","a//b","a\nb","a -x","file;M112","a/./b"})check(!board_path(path,120,MachineProfile::Generation::v2).ok,"ambiguous path accepted");
 auto path=board_path("/sd/parts/Tool one.nc",120,MachineProfile::Generation::v2);check(path.ok&&path.value.relative=="parts/Tool one.nc","board identity changed");check(!board_path("PartG.nc",120,MachineProfile::Generation::v1).ok,"V1 splitting accepted");
 ResponseAssembler temperature("temperature");auto missing=temperature.accept("ok",MachineProfile::Generation::v2,false);check(missing.terminal&&missing.result&&!missing.result->ok,"empty query acknowledged");
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  const auto* identity=generation==MachineProfile::Generation::v1
   ?"FIRMWARE_NAME:Smoothieware, FIRMWARE_VERSION:test-v1, PROTOCOL_VERSION:1.0"
   :"FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:test-v2, PROTOCOL_VERSION:1.0";
  ResponseAssembler matching("firmware_identity");
  check(!matching.accept(identity,generation,false).terminal,"firmware identity finished before acknowledgment");
  auto accepted=matching.accept("ok",generation,false);
  check(accepted.result&&accepted.result->ok,"matching firmware identity rejected");
  const auto other=generation==MachineProfile::Generation::v1?MachineProfile::Generation::v2:MachineProfile::Generation::v1;
  ResponseAssembler mismatched("firmware_identity");
  mismatched.accept(identity,other,false);
  auto rejected=mismatched.accept("ok",other,false);
  check(rejected.result&&!rejected.result->ok,"different firmware generation accepted");
 }
 ResponseAssembler identity("firmware_identity");auto absent=identity.accept("ok",MachineProfile::Generation::v1,false);
 check(absent.result&&!absent.result->ok,"bare acknowledgment accepted as firmware identity");
 const std::string marker="sc-installation-v1:626f1b82d25d354c2080f7ca681e0855";
 ResponseAssembler installation("installation_identity");
 const auto matched=installation.accept(marker,MachineProfile::Generation::v2,false);
 check(matched.terminal&&matched.acknowledged&&matched.result&&matched.result->ok,"valid installation marker rejected");
 for(const auto& invalid:{std::string("ok"),marker+" ",marker.substr(0,marker.size()-1),
                          std::string("File not found: /sd/www/sc-installation-id.txt")}){
  ResponseAssembler query("installation_identity");
  const auto rejected=query.accept(invalid,MachineProfile::Generation::v2,false);
  check(rejected.terminal&&!rejected.acknowledged&&rejected.result&&!rejected.result->ok,"invalid installation marker accepted");
 }
 ResponseAssembler abort("abort");check(!abort.accept("Suspend cleared",MachineProfile::Generation::v1,false).terminal,"suspend mistaken for abort");check(abort.accept("Not currently playing",MachineProfile::Generation::v1,false).terminal,"abort not recognized");
 ResponseAssembler status("status");check(status.accept("<Idle|MPos:0,0,0>",MachineProfile::Generation::v1,true).terminal,"V1 status requires invented ok");
 const std::pair<const char*,const char*> reports[]={
  {"status","<Idle|WPos:10,0,0>"},
  {"position","C: X:-5 Y:0 Z:0"},
  {"temperature","Head:20 /200"},
  {"endstops","X_min:1"},
  {"homing","X:1 A:0"},
  {"job_progress","SD printing byte 25/100"},
  {"job_time","SD print is paused at 25/100"},
  {"modal_state","[GC:G54 G21]"},
 };
 for(const auto& [kind,report]:reports){
  for(const auto* event:{"File selected","Suspended","Done printing file","Done printing file."}){
   ResponseAssembler pending(kind);
   check(!pending.accept(event,MachineProfile::Generation::v2,true).terminal,"job event ended unrelated query");
   const auto reply=pending.accept("ok",MachineProfile::Generation::v2,false);
   check(reply.result&&!reply.result->ok,"unsolicited job event satisfied unrelated query");
   ResponseAssembler matched(kind);
   matched.accept(event,MachineProfile::Generation::v2,true);
   matched.accept(report,MachineProfile::Generation::v2,true);
   const auto accepted=matched.accept("ok",MachineProfile::Generation::v2,false);
   check(accepted.result&&accepted.result->ok,"job event suppressed a matched reply");
  }
 }
 const auto v2=MachineProfile::Generation::v2;
 ResponseAssembler opened("job_select");
 check(!opened.accept("File opened:www/part one.gcode Size:42",v2,false).terminal,"opened file finished before acknowledgement");
 check(!opened.accept("File selected",v2,false).terminal,"selection finished before acknowledgement");
 const auto opened_reply=opened.accept("ok",v2,false);
 check(opened_reply.acknowledged&&opened_reply.result&&opened_reply.result->ok,"valid file-open report rejected");
 const auto& opened_fields=std::get<JsonValue::Object>(opened_reply.result->value.data);
 check(std::get<std::string>(opened_fields.at("opened_path").data)=="www/part one.gcode"&&
       std::get<double>(opened_fields.at("opened_bytes").data)==42,"file-open evidence was lost");
 const auto v1=MachineProfile::Generation::v1;
 ResponseAssembler opened_v1("job_select");
 opened_v1.accept("File opened:/sd/parts/part one.gcode Size:42",v1,false);
 opened_v1.accept("File selected",v1,false);
 const auto v1_reply=opened_v1.accept("ok",v1,false);
 check(v1_reply.acknowledged&&v1_reply.result&&v1_reply.result->ok,"V1 file-open report rejected");
 const auto& v1_fields=std::get<JsonValue::Object>(v1_reply.result->value.data);
 check(std::get<std::string>(v1_fields.at("opened_path").data)=="parts/part one.gcode"&&
       std::get<double>(v1_fields.at("opened_bytes").data)==42,"V1 file-open evidence was lost");
 for(const auto* bad:{"File opened:www/part.gcode Size:-1","File opened:www/part.gcode Size:9007199254740992",
                      "File opened:www/part.gcode Size:3x","File opened: Size:3"}){
  ResponseAssembler invalid_opened("job_select");
  invalid_opened.accept(bad,v2,false);
  invalid_opened.accept("File selected",v2,false);
  const auto reply=invalid_opened.accept("ok",v2,false);
  check(reply.result&&!reply.result->ok,"malformed file-open evidence accepted");
 }
 ResponseAssembler remove_file("job_delete",1024,8,"rm \"/sd/test.nc\"\n");
 auto removed=remove_file.accept("deleted /sd/test.nc",v2,false);
 check(removed.result&&removed.result->ok,"rm confirmation without ok");
 ResponseAssembler rename_file("job_move");
 rename_file.accept("Could not rename a to b",v2,false);
 auto refused=rename_file.accept("ok",v2,false);
 check(refused.result&&!refused.result->ok,"mv failure followed by ok");
 ResponseAssembler selection("job_select");auto selected=selection.accept("ok",MachineProfile::Generation::v2,false);check(selected.result&&!selected.result->ok,"selection accepted without evidence");
 for(const std::string prefix:{"","Face","Missing","F"}){
  ResponseAssembler folder("job_list",1024,1,"ls /sd/Programs",prefix);
  for(const std::string name:{"Other.nc","Face.nc","Finish.nc"})
   folder.accept("----A 2026/12/17 02:35      10  "+name,v2,false);
  folder.accept("3 File(s), 30 bytes total",v2,false);
  check(folder.accept("0 Dir(s)",v2,false).terminal,"one-row search did not finish");
  const bool found=prefix=="Face"||prefix=="F";
  const auto& rows=folder.listing_entries();
  check(rows.size()==1&&rows.front().path==(found?"/sd/Programs/Face.nc":"/sd/")&&rows.front().selectable==found,
        "one-row search lost match or parent");
  check(folder.listing_complete()==(prefix=="Face"||prefix=="Missing"),"one-row search concealed truncation");
 }
}
void machine_roles(){
 const std::string spindle="[switch]\nspindle.enable = true\nspindle.input_on_command = M3\n";
 const auto roles=[&](const std::string& type){return machine_detail::parse_interface_profile(spindle+type,MachineProfile{},"test");};
 check(roles("").cnc,"A spindle without a declared type is a mill");
 check(!roles("[ui]\nmachine_type = lathe\n").cnc,"A declared lathe is not offered milling");
 check(roles("[ui]\nmachine_type = lathe,cnc\n").cnc,"A declared lathe and mill keeps milling");
}
void probe_configuration(){
 for(const std::string action:{"review","start","apply","reconcile","discard"}){
  auto req=request(1,intent(MachineIntent::Kind::probe_cycle));
  req.origin.service=Origin::Service::core;
  req.origin.screen_instance_id=1;
  req.intent.target=action;
  auto& choice=req.intent.selection.emplace();
  choice.routine="z_plate";choice.session=1;choice.run=action=="review"?0:1;
  req.origin.node_id="probe_stop";
  check(!validate_request(req).ok,"Unrelated control requested probing");
  req.origin.node_id="probe_"+action;
  check(validate_request(req).ok,"Matching panel activation rejected");
  req.origin.plugin_id="foreign";
  check(!validate_request(req).ok,"Plugin origin requested probing");
 }
 probing_tests(check);
 measurement_tests(check);
 scan_tests(check);
 bore_tests(check);
 touch_tests(check);
 write_tests(check);
 path_tests(check);
 run_probe_tests(check);
 probe_catalogue_test(check);
 Authority authority;
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  TelemetryStore store(config(authority,generation));
  const bool v2=generation==MachineProfile::Generation::v2;
  check(store.observe(v2?"X_min:1 (Probe)PB10!^:0 ":"X_min:1 Probe: 0","endstops",10),"Open probe missing");
  check(store.export_snapshot().probe=="open","Wrong probe polarity");
  check(store.observe(v2?"(Probe)PB10!^:1":" Probe: 1","endstops",20),"Contact missing");
  check(store.export_snapshot().probe=="triggered","Contact ignored");
  store.stale(120);
  check(store.export_snapshot().probe=="unknown","Stale input retained");
  check(!store.observe(v2?"(Probe)PB10":"Probe: 2","endstops",130),"Missing state inferred");
 }

 MachineProfile profile{};
 struct Case { MachineProfile::Generation generation; const char* text; bool expected; };
 const Case cases[] = {
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\n[laser]\nenable=false\n[zprobe]\nprobe_pin=PB10", false},
  {MachineProfile::Generation::v2,"[ zprobe ]\nenable=true\nprobe_pin=PB10", false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true;disabled\nprobe_pin=PB10", false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true # note; note\nprobe_pin=PB10", true},
  {MachineProfile::Generation::v2,"[zprobe]\nenable = true\nprobe_pin = PB10",true},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=t\nprobe_pin=PK_15!^",true},
  {MachineProfile::Generation::v1,"zprobe.enable true\nzprobe.probe_pin 1.28!",true},
  {MachineProfile::Generation::v1,"zprobe.enable yes\nzprobe.probe_pin nc",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\n",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\nprobe_pin=nc",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\nprobe_pin=PB16",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\nprobe_pin=PL0",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\nprobe_pin=PB0bad",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\nprobe_pin=PB10\nenable=false",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\nprobe_pin=nc\nprobe_pin=PB10",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\n#probe_pin=PB10",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=true\nprobe_pin=PB10\nbroken",false},
  {MachineProfile::Generation::v2,"[probe]\nenable=true\nprobe_pin=PB10",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=false\nprobe_pin=PB10",false},
  {MachineProfile::Generation::v2,"[zprobe]\nenable=yes\nprobe_pin=PB10",false},
  {MachineProfile::Generation::v2,"zprobe.enable true\nzprobe.probe_pin PB10",false},
 };
 for(const auto& item:cases){
  profile.firmware_generation=item.generation;
  check(parse_interface_profile(item.text,profile,"fixture").probe==item.expected,item.text);
 }
}
void machine_devices(){
 probe_input_replies();
 probe_configuration();
 probe_channel_test();
 broken_tool_hold();
 halted_probe_polling();
 MachineProfile profile{};
 const auto add=[&](const char* id,OutputMapping::Kind kind,const char* code){OutputMapping o{};o.id=id;o.kind=kind;o.write.on_code=code;o.unit=kind==OutputMapping::Kind::heater?"celsius":"pwm";o.max=255;profile.output_map.push_back(o);};
 profile.capabilities["set_output"]=true;
 add("t0",OutputMapping::Kind::heater,"M104");add("t1",OutputMapping::Kind::heater,"M104");add("bed",OutputMapping::Kind::heater,"M140");add("f0",OutputMapping::Kind::fan,"M106");add("f1",OutputMapping::Kind::fan,"M106.1");
 profile.output_map[0].tool=0;profile.output_map[1].tool=1;
 const auto found=machine_detail::parse_interface_profile("extruder.a.enable true\nextruder.b.enable true\n",profile,"test");
 std::string listed;if(found.devices)for(const auto& d:*found.devices)listed+=d.kind+":"+d.id+" ";
 check(listed=="hotend:t0 hotend:t1 heater:bed fan:f0 fan:f1 ","Device list differs from the TypeScript one");
 check(found.tool_count==2,"Two extruders are two tools");
 const auto listed_for=[&](const std::string& text){const auto r=machine_detail::parse_interface_profile(text,profile,"test");std::string out;if(r.devices)for(const auto& d:*r.devices)out+=d.kind+":"+d.id+" ";return std::make_pair(out,r);};
 const auto module=[](const std::string& name,const std::string& code,const std::string& pin="2.4"){return "switch."+name+".enable true\nswitch."+name+".input_on_command "+code+"\nswitch."+name+".output_pin "+pin+"\n";};
 const auto mapped=[&](const char* id,OutputMapping::Kind kind,const char* on,const char* off){add(id,kind,on);profile.output_map.back().write.off_code=off;if(kind==OutputMapping::Kind::switch_){profile.output_map.back().unit="switch";profile.output_map.back().max=1;}};
 // Bed, chamber and three fans.
 profile.output_map.clear();add("bed",OutputMapping::Kind::heater,"M140");add("chamber",OutputMapping::Kind::heater,"M141");add("f0",OutputMapping::Kind::fan,"M106");add("f1",OutputMapping::Kind::fan,"M106.1");add("f2",OutputMapping::Kind::fan,"M106.2");
 check(listed_for("").first=="heater:bed heater:chamber fan:f0 fan:f1 fan:f2 ","Bed, chamber and three fans");
 // Light and coolant switches.
 profile.output_map.clear();mapped("light",OutputMapping::Kind::switch_,"M355","M356");mapped("coolant",OutputMapping::Kind::switch_,"M8","M9");
 check(listed_for(module("light","M355")+module("coolant","M8")).first=="switch:light switch:coolant ","Light and coolant switches");
 // Two spindles.
 profile.output_map.clear();mapped("s0",OutputMapping::Kind::spindle,"M3","M5");mapped("s1",OutputMapping::Kind::spindle,"M3.1","M5.1");
 check(listed_for(module("spindle0","M3")+module("spindle1","M3.1")).first=="spindle:s0 spindle:s1 ","Two spindles");
 // Unmapped modules are counted; a fan wired to nc is not listed.
 profile.output_map.clear();mapped("f0",OutputMapping::Kind::fan,"M106","M107");
 {const auto r=listed_for(module("light","M355")+module("misc","M42")+module("fan","M106","nc")).second;check(!r.devices&&r.unmapped_count==2,"Unmapped counted, nc fan not listed");}
 // M3 is a spindle unless a switch is mapped on it.
 profile.output_map.clear();check(listed_for(module("misc","M3")).second.spindle,"M3 module is a spindle");
 mapped("mist",OutputMapping::Kind::switch_,"M3","M5");check(!listed_for(module("misc","M3")).second.spindle,"Mapped switch on M3 is not a spindle");
}
void pinned_build_change(){
 using K=MachineIntent::Kind;
 for(const auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  for(const bool missing:{false,true}){
   Harness h(generation);
   auto cfg=config(h.authority,generation);
   cfg.profile.capabilities["query.firmware_identity.require_match"]=true;
   check(!create_machine_service(cfg).ok,"firmware pin accepted without version");
   cfg.profile.firmware_version="fixture";
   check(!create_machine_service(cfg).ok,"firmware pin accepted without M115");
   cfg.profile.capabilities["query.firmware_identity"]=true;
   auto result=create_machine_service(cfg);
   check(result.ok,"pinned profile refused");
   h.service=std::move(result.value);
   const auto channel=h.open();
   const std::string prefix=generation==MachineProfile::Generation::v1?
       "FIRMWARE_NAME:Smoothieware, FIRMWARE_VERSION:":"FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:";
   h.send(2,intent(K::query,"firmware_identity"),2);
   const auto initial=completions(h.data(channel,prefix+"fixture\nok\n",3));
   check(initial.size()==1&&initial.front().result.ok,"pinned firmware refused");
   h.send(3,intent(K::query,"firmware_identity"),4);
   const auto queued=h.send(4,intent(K::query,"temperature"),5);
   check(completions(queued).empty()&&writes(queued).empty(),"follow-up escaped identity check");
   const auto effects=h.data(channel,missing?"ok\n":prefix+"other\nok\n",6);
   const auto done=completions(effects);
   check(closes(effects)&&writes(effects).empty(),"firmware change did not close the channel");
   check(done.size()==2&&!done[0].result.ok&&done[0].result.error.code==(missing?"malformed_response":"firmware_version_mismatch")&&
         !done[1].result.ok&&done[1].key.request_id==4&&done[1].delivery_state==DeliveryState::not_sent,"queued request survived changed firmware");
  }
 }
}
void manual_discovery_interruption(){
 for(const std::string report:{"Welcome to Smoothie","start","Smoothie v2","ALARM: Abort during cycle","!!","Entering Alarm/Halt state",
                               "delayed","oversize","lost terminator","cat aborted","File not found: /sd/config.ini"}){
  Harness h;
  auto cfg=config(h.authority);
  for(auto key:{"query.machine_config","query.machine_config.manual_idle","query.firmware_identity"})cfg.profile.capabilities[key]=true;
  auto service=create_machine_service(cfg);
  check(service.ok,"Discovery profile rejected");
  h.service=std::move(service.value);
  const auto channel=h.open();
  const auto query=[&](U32 id,const char* name){return h.send(id,intent(MachineIntent::Kind::query,name),id);};
  check(writes(query(2,"firmware_identity"))==std::vector<std::string>{"M115\n"},"Discovery preceded firmware verification");
  h.data(channel,"FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:replay, PROTOCOL_VERSION:1.0\nok\n",3);
  query(4,"status");
  check(writes(h.data(channel,"[GC:G21 G90 G54]\nok\n",5))==std::vector<std::string>{"get status\n"},"Missing status request");
  h.data(channel,"Idle|MPos:0,0,0\nok\n",5);
  query(6,"job_progress");h.data(channel,"Not currently playing\nok\n",7);
  const auto request=query(8,"machine_config");
  check(writes(request)==std::vector<std::string>{"cat /sd/config.ini -d\n"},"No manual read");
  for(const auto& effect:request)if(const auto* wire=std::get_if<WriteBytes>(&effect))
   h.dispatch(TransportWriteCompleted{wire->key,wire->bytes.size(),DeliveryState::sent_unacknowledged},8);
  if(report=="delayed"){
   h.data(channel,"you have 5 seconds to initiate the upload command on the host...\n",9);
   const auto waiting=h.dispatch(Tick{},5009);
   check(!closes(waiting)&&writes(waiting).empty(),"Read did not survive the firmware delay");
   check(completions(h.data(channel,"[extruder]\nhotend.enable = true\n[temperature control]\nbed.enable = true",5010)).empty(),"Premature end of configuration");
   const auto done=completions(h.data(channel,"\x1a",5011));
   check(done.size()==1&&done.front().result.ok,"Split configuration terminator failed");
   const auto& fields=std::get<JsonValue::Object>(done.front().result.value.data);
   check(std::get<bool>(fields.at("heated_bed").data)&&std::get<bool>(fields.at("extruder").data)&&!fields.count("config_text"),"Incomplete equipment evidence");
   continue;
  }
  if(report=="cat aborted"||report=="File not found: /sd/config.ini"){
   const auto done=completions(h.data(channel,report+"\n",9));
   check(done.size()==1&&!done.front().result.ok,"Unavailable configuration accepted");
   continue;
  }
  std::vector<MachineEffect> effects;
  if(report=="oversize"){
   const auto chunk=";"+std::string(2047,'x')+"\n";
   check(completions(h.data(channel,chunk,9)).empty(),"First chunk should fit");
   effects=h.data(channel,chunk+"\x1a",10);
  }else if(report=="lost terminator"){
   h.data(channel,"[laser]\nenable = true\n",9);
   effects=h.dispatch(Tick{},15009);
  }else effects=h.data(channel,std::string("[laser]\nenable = true\n")+report+"\n\x1a",9);
  const auto done=completions(effects);
  check(done.size()==1&&!done.front().result.ok&&done.front().key.request_id==8,"Partial config accepted");
  check(closes(effects)&&writes(effects).empty(),"Interrupted config retained its channel");
 }
}
void greeting(){
 {Harness h;auto channel=h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));
  check(completions(h.data(channel,"Welcome to Smoothie\n")).empty(),"greeting completed query");
  check(completions(h.data(channel,"ok\n")).empty(),"greeting acknowledgement completed query");
  auto result=completions(h.data(channel,"T:20 /0\nok\n"));check(result.size()==1&&result[0].result.ok,"query failed after greeting");
  auto effects=h.data(channel,"Welcome to Smoothie\nok\n");bool closed=false;for(const auto& effect:effects)closed|=std::holds_alternative<CloseTransport>(effect);check(closed,"repeated greeting did not retire session");}
 {Harness h;auto channel=h.open();auto selection=intent(MachineIntent::Kind::job_select);selection.path="part.nc";h.send(2,selection);
  auto effects=h.data(channel,"Welcome to Smoothie\nok\n");auto result=completions(effects);check(result.size()==1&&result[0].delivery_state==DeliveryState::outcome_unknown,"greeting did not retire outstanding mutation");}
}
void lifecycle(){
 {Harness h;
  const auto opening=h.send(1,intent(MachineIntent::Kind::connect));
  const auto open=std::find_if(opening.begin(),opening.end(),[](const auto& effect){return std::holds_alternative<OpenTransport>(effect);});
  check(open!=opening.end(),"missing staged connection");
  const auto key=std::get<OpenTransport>(*open).key;
  const auto effects=h.dispatch(TransportError{key,{},DeliveryState::not_sent},1);
  const auto done=completions(effects);
  check(done.size()==1&&!done[0].result.ok&&done[0].delivery_state==DeliveryState::not_sent&&
        done[0].result.error.message=="Could not open the controller connection. No commands were sent.",
        "opening failure lost its no-command explanation");
  check(closes(effects)&&writes(effects).empty(),"refused connection did not retire without writing");
 }
 {Harness h;h.authority.allowed=false;auto effects=h.send(1,intent(MachineIntent::Kind::connect));auto completed=completions(effects);check(completed.size()==1&&!completed[0].result.ok&&completed[0].delivery_state==DeliveryState::not_sent,"denied connect escaped");check(writes(effects).empty(),"denied command written");}
 {Harness h;auto effects=h.send(1,intent(MachineIntent::Kind::connect));bool found=false;for(const auto& effect:effects)if(auto p=std::get_if<OpenTransport>(&effect)){found=true;check(p->key.request_id!=1||p->key.session_id!=1,"connect key collision");auto done=completions(h.dispatch(TransportOpened{p->key}));check(done.size()==1&&done[0].key.request_id==1,"connect parent lost");}check(found,"connect not opened");}
 for(auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  using K=MachineIntent::Kind;
  Harness full(generation);
  const auto channel=full.open();
  for(U32 id=2;id<=5;++id){
   const auto accepted=full.send(id,intent(K::query,"temperature"));
   check(completions(accepted).empty(),"Ordinary queue filled early");
  }
  const auto rejected=completions(full.send(6,intent(K::query,"temperature")));
  check(rejected.size()==1&&!rejected.front().result.ok&&rejected.front().result.error.code=="queue_full","Ordinary queue did not reach capacity");
  const auto stopped=full.send(7,intent(K::stop));
  const auto completions_at_stop=completions(stopped);
  for(U32 id=3;id<=5;++id)
   check(std::count_if(completions_at_stop.begin(),completions_at_stop.end(),[&](const auto& reply){
    return reply.key.request_id==id&&reply.delivery_state==DeliveryState::not_sent&&!reply.result.ok;
   })==1,"Stop did not retire each queued request once");
  if(generation==MachineProfile::Generation::v1){
   check(writes(stopped).empty(),"V1 Stop interrupted a reply");
   check(writes(full.data(channel,"T:20 /0\nok\n"))==std::vector<std::string>{"M112\n"},"Full V1 queue lost Stop");
  }else check(writes(stopped)==std::vector<std::string>{"\x18"},"Full V2 queue lost immediate Stop");
 }
 {Harness h;auto channel=h.open();check(writes(h.send(2,intent(MachineIntent::Kind::query,"temperature")))==std::vector<std::string>{"M105\n"},"wrong query");h.send(3,intent(MachineIntent::Kind::query,"endstops"));auto cancelled=completions(h.dispatch(CancelRequest{{1,2}}));check(cancelled.size()==1&&cancelled[0].delivery_state==DeliveryState::outcome_unknown,"active cancellation lied");auto effects=h.data(channel,"T:20 /0\nok\n");check(writes(effects)==std::vector<std::string>{"M119\n"},"cancel did not retain reply owner");check(completions(effects).empty(),"active cancel completed twice");}
 {Harness h;auto channel=h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));h.send(3,intent(MachineIntent::Kind::console_command,"version"));auto done=completions(h.dispatch(CancelRequest{{1,3}}));check(done.size()==1&&done[0].delivery_state==DeliveryState::not_sent,"queued cancel lied");check(writes(h.data(channel,"T:20 /0\nok\n")).empty(),"cancelled mutation written");}
 for(auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){Harness h(generation);auto channel=h.open();h.send(2,intent(MachineIntent::Kind::console_command,"version"));h.send(3,intent(MachineIntent::Kind::query,"temperature"));auto effects=h.data(channel,generation==MachineProfile::Generation::v1?"error: bad argument\nok\n":"error:Invalid statement\n");check(closes(effects)&&writes(effects).empty()&&completions(effects).size()==2,"console rejection did not retire channel");}
 {Harness h;auto channel=h.open();h.send(2,intent(MachineIntent::Kind::console_command,"version"));auto done=completions(h.dispatch(TransportClosed{channel},2));check(done.size()==1&&done[0].delivery_state==DeliveryState::outcome_unknown,"disconnect certainty invented");auto effects=h.send(3,intent(MachineIntent::Kind::connect),3);for(const auto& effect:effects)if(auto p=std::get_if<OpenTransport>(&effect))check(writes(h.dispatch(TransportOpened{p->key},3)).empty(),"mutation replayed");}
 {Harness h;h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));RequestKey retired{99,99};auto effects=h.dispatch(TransportData{retired,Bytes{'o','k','\n'}},1000);check(effects.size()==1&&std::holds_alternative<Diagnostic>(effects[0]),"retired callback changed state");h.dispatch(Tick{},2);}
 {Harness h;auto channel=h.open();auto effects=h.data(channel,"Entering Alarm/Halt state\n");bool alarm=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))alarm=p->snapshot.machine_state=="Alarm"&&!p->snapshot.alarms.empty()&&p->snapshot.alarms.back().message=="Entering Alarm/Halt state";check(alarm,"exact alarm telemetry lost");effects=h.data(channel,"ALARM: Hard limit\n");alarm=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))alarm=p->snapshot.machine_state=="Alarm"&&!p->snapshot.alarms.empty()&&p->snapshot.alarms.back().message=="ALARM: Hard limit";check(alarm,"alarm reason lost");check(writes(h.send(2,intent(MachineIntent::Kind::query,"status")))==std::vector<std::string>{"$G\n"},"status modal query missing");check(writes(h.data(channel,"[GC:G21]\nok\n"))==std::vector<std::string>{"get status\n"},"status query missing");effects=h.data(channel,"Idle|WPos:1,0,0\nok\n");bool idle=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))idle=p->snapshot.machine_state=="Idle"&&p->snapshot.alarms.empty();check(idle,"idle transition did not clear alarms");check(writes(h.send(3,intent(MachineIntent::Kind::query,"status")))==std::vector<std::string>{"$G\n"},"second modal query missing");check(writes(h.data(channel,"[GC:G21]\nok\n"))==std::vector<std::string>{"get status\n"},"second status query missing");effects=h.data(channel,"Alarm:1\nok\n");alarm=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))alarm=p->snapshot.machine_state=="Alarm:1"&&p->snapshot.alarms.empty();check(alarm,"later alarm retained old reason");h.service->dispose();h.service->dispose();MachineEvent e;e.now_ms=2;e.data=Tick{};check(!h.service->dispatch(e).ok,"disposed service accepted work");}
 {Harness h;auto channel=h.open();auto listing=intent(MachineIntent::Kind::job_list);listing.path="/sd/Programs";check(writes(h.send(2,listing))==std::vector<std::string>{"ls /sd/Programs\n"},"directory listing not sent");auto effects=h.data(channel,"ALARM: Hard limit\n");bool alarm=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))alarm=p->snapshot.machine_state=="Alarm"&&!p->snapshot.alarms.empty()&&p->snapshot.alarms.back().message=="ALARM: Hard limit";check(alarm,"directory listing suppressed alarm");}
 {Harness h;auto channel=h.open();h.data(channel,"ALARM: Hard limit\n");check(writes(h.send(2,intent(MachineIntent::Kind::unlock)))==std::vector<std::string>{"M999\n"},"typed unlock not sent");auto effects=h.data(channel,"ok\n");auto done=completions(effects);check(done.size()==1&&done[0].result.ok&&!closes(effects),"typed unlock did not acknowledge on live channel");check(writes(h.send(3,intent(MachineIntent::Kind::query,"status")))==std::vector<std::string>{"$G\n"},"unlock status modal query missing");check(writes(h.data(channel,"[GC:G21]\nok\n"))==std::vector<std::string>{"get status\n"},"unlock status query missing");effects=h.data(channel,"Idle\nok\n");bool idle=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))idle=p->snapshot.machine_state=="Idle"&&p->snapshot.alarms.empty();check(idle,"unlock lacked fresh idle observation");}
 {Harness h;auto channel=h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));h.send(3,intent(MachineIntent::Kind::console_command,"version"));h.authority.allowed=false;auto effects=h.data(channel,"T:20 /0\nok\n");check(writes(effects).empty(),"revoked queued mutation escaped");auto done=completions(effects);check(done.size()==2&&!done[1].result.ok,"revocation not completed");}
 {Harness h;auto channel=h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));h.send(3,intent(MachineIntent::Kind::query,"endstops"));auto effects=h.dispatch(TransportData{channel,{255,10}},2);check(closes(effects)&&writes(effects).empty()&&completions(effects).size()==2,"malformed reply did not retire work");}
 {Harness h;h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));auto effects=h.dispatch(Tick{},51);check(closes(effects)&&completions(effects)[0].delivery_state==DeliveryState::outcome_unknown,"receipt deadline invented certainty");}
 {Harness h;h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));RequestKey key{99,99};
  std::vector<MachineEvent> events;MachineEvent e;e.now_ms=1000;
  e.data=TransportOpened{key};events.push_back(e);e.data=TransportClosed{key};events.push_back(e);e.data=TransportWriteCompleted{key,1,DeliveryState::acknowledged};events.push_back(e);e.data=TransportResponseEvent{key,{}};events.push_back(e);e.data=TransportError{key,{},DeliveryState::outcome_unknown};events.push_back(e);
  for(const auto& event:events){auto result=h.service->dispatch(event);check(result.ok&&result.value.size()==1&&std::holds_alternative<Diagnostic>(result.value[0]),"retired callback advanced state");}h.dispatch(Tick{},2);
 }
 {Harness h;h.open();auto effects=h.send(2,intent(MachineIntent::Kind::query,"temperature"));for(const auto& effect:effects)if(auto p=std::get_if<WriteBytes>(&effect)){auto done=completions(h.dispatch(TransportWriteCompleted{p->key,1,DeliveryState::partially_sent},2));check(done.size()==1&&done[0].delivery_state==DeliveryState::partially_sent&&!done[0].result.ok,"partial write lost delivery evidence");}}
 {Harness h;h.open();h.send(2,intent(MachineIntent::Kind::query,"temperature"));h.send(3,intent(MachineIntent::Kind::query,"endstops"));auto effects=h.dispatch(Shutdown{},2);check(closes(effects)&&writes(effects).empty()&&completions(effects).size()==2,"shutdown did not retire admitted parents");}
}
void disconnect_cancellation(){
 Harness h;auto channel=h.open();h.send(2,intent(MachineIntent::Kind::disconnect));
 auto effects=h.dispatch(CancelRequest{{1,2}},2);auto done=completions(effects);
 check(done.size()==1&&!done[0].result.ok&&done[0].result.error.code=="canceled","disconnect caller cancellation omitted");
 effects=h.dispatch(TransportClosed{channel},3);check(completions(effects).empty(),"cancelled disconnect completed twice");
 bool disconnected=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))disconnected=p->snapshot.connection_state==MachineSnapshot::ConnectionState::disconnected;
 check(disconnected,"cancelled caller prevented channel closure");
}
void operations(){
 playback_recovery_tests();
 Authority authority;auto c=config(authority);TelemetryStore store(c);
 for(auto generation:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  auto profile=config(authority,generation);
  const bool legacy=generation==MachineProfile::Generation::v1;
  ResponseAssembler files("job_list",65536,1,legacy?"M20":"ls /sd","part 170");
  if(legacy)files.accept("Begin file list",generation,false);
  for(int index=1;index<=200;++index){
   auto name="part "+std::to_string(index)+".nc";
   files.accept(legacy?name:"----A 2026/12/17 02:35      6299  "+name,generation,false);
  }
  if(legacy)files.accept("End file list",generation,false);
  else files.accept(" 200 File(s),   1259800 bytes total",generation,false);
  files.accept(legacy?"ok":"   0 Dir(s),   202400 bytes free",generation,false);
  check(files.listing_complete()&&files.listing_entries().size()==1&&files.listing_entries()[0].path=="/sd/part 170.nc",
        "file 170 lost to retention before filtering");
  if(!legacy){
   ResponseAssembler filtered("job_list",1024,1,"ls /sd","part 170");
   filtered.accept("----A 2026/12/17 02:35      6299  other.nc",generation,false);
   for(const auto* summary:{"1 File(s), 6299 bytes total","2 File(s), 12598 bytes total","1 File(s), 6300 bytes total",""}){
    auto resumed=filtered;
    if(*summary)resumed.accept(summary,generation,false);
    auto missing_directory=resumed;
    check(missing_directory.accept("1 Dir(s)",generation,false).terminal&&!missing_directory.listing_complete(),
          "absent directory hidden by prefix");
    check(resumed.accept("0 Dir(s)",generation,false).terminal&&resumed.listing_entries().empty()&&
          resumed.listing_complete()==(std::string_view(summary)=="1 File(s), 6299 bytes total"),
          "folder counters lost before filtered search");
   }
  }
  for(const auto* state:{"selected","paused","running"}){
   for(const auto* alarm:{"!!","ALARM:2","<Alarm:2|MPos:0,0,0>"}){
    TelemetryStore interrupted(profile);
    interrupted.snapshot.job.state=state;
    interrupted.snapshot.job.path="/sd/part.nc";
    interrupted.paused_by_service=interrupted.snapshot.job.state=="paused";
    const auto revision=interrupted.playback_revision;
    check(interrupted.observe(alarm,"status",12)&&interrupted.observe("<Idle|MPos:0,0,0>","status",13)&&
          interrupted.playback_revision!=revision&&!interrupted.snapshot.job.path&&
          !interrupted.paused_by_service&&interrupted.playback_disputed,
          "Alarm recovery reused the prior file identity");
   }
  }
  if(!legacy){
   for(const auto* kind:{"job_progress","job_time"}){
    TelemetryStore selected(profile);
    selected.snapshot.job.state="selected";
    selected.snapshot.job.path="/sd/part.nc";
    check(selected.observe("SD printing byte 0/100","job_progress",8)&&
          selected.observe("SD print is paused at 0/100","job_time",9)&&
          selected.snapshot.job.state=="selected"&&selected.snapshot.job.path=="/sd/part.nc",
          "V2 open selection lost on matching zero-byte reports");
    const auto revision=selected.playback_revision;
    check(selected.observe("Not currently playing",kind,10)&&
          selected.snapshot.job.state=="unknown"&&!selected.snapshot.job.path&&!selected.job_total&&
          selected.playback_revision!=revision&&selected.playback_disputed&&!selected.playback_idle_observed_at,
          "V2 closed selection retained Start or supplied idle clearance");
    check(selected.observe("Not currently playing","job_progress",11)&&
          !selected.playback_disputed&&selected.playback_idle_observed_at==11,
          "V2 independent idle confirmation did not restore clearance");
   }
  }
  for(bool acknowledged:{false,true}){
   TelemetryStore playback(profile);
   playback.snapshot.job.state="pause_requested";
   playback.snapshot.job.path="/sd/part.nc";
   playback.paused_by_service=acknowledged;
   check(playback.observe("SD printing byte 25/100","job_progress",10),"byte progress rejected");
   const auto& job=playback.snapshot.job;
   check(job.state=="pause_requested"&&job.path=="/sd/part.nc"&&job.progress&&job.progress->value==25,
         "byte progress changed pending Pause");
   for(const auto* kind:{"job_time","job_progress"}){
    auto stopped=playback;
    check(stopped.observe("Not currently playing",kind,11),"negative playback report rejected");
    check(stopped.snapshot.job.state=="unknown"&&!stopped.snapshot.job.path&&
          !stopped.snapshot.job.progress&&!stopped.paused_by_service&&!stopped.playback_idle_observed_at,
          "negative playback report confirmed Pause or unlocked idle-only actions");
    check(stopped.export_snapshot().capabilities.count("job.playback_disputed")==1,"missing disputed playback indicator");
    stopped.observe("Not currently playing","job_progress",12);
    check(!stopped.export_snapshot().capabilities.count("job.playback_disputed"),"fresh idle did not release disputed playback");
   }
   auto confirmed=playback;
   check(confirmed.observe("SD print is paused at 26/100","job_time",11)&&
         confirmed.snapshot.job.state=="paused"&&confirmed.snapshot.job.path.has_value()==acknowledged,
         "pause report lost the distinction between observation and acknowledged pause");
   for(const auto* bytes:{"101/100","0/0","-1/100","1/9007199254740992"}){
    check(!playback.observe(std::string("SD print is paused at ")+bytes,"job_time",11)&&
          playback.snapshot.job.state=="pause_requested","invalid counters confirmed Pause");
   }
   for(const auto* bytes:{"4/100","26/101"}){
    auto paused=playback;
    check(paused.observe(std::string("SD print is paused at ")+bytes,"job_time",11)&&
          !paused.snapshot.job.path&&!serialize(profile,intent(MachineIntent::Kind::job_resume),paused.export_snapshot()).ok,
          "conflicting paused file enabled Resume");
    auto conflict=playback;
    conflict.observe(std::string("SD printing byte ")+bytes,"job_progress",11);
    const auto observed=conflict.export_snapshot().job;
    check(observed.state=="unknown"&&!observed.path&&observed.progress&&observed.total&&
          !conflict.paused_by_service&&conflict.playback_revision==playback.playback_revision+1,
          "conflicting byte count inherited the prior Pause");
   }
   if(generation==MachineProfile::Generation::v2){
    playback.observe("file: /sd/part.nc, 25 % complete, elapsed time: 00:01:00","job_time",11);
    check(job.state=="pause_requested"&&playback.paused_by_service==acknowledged,"late timing undid Pause");
    auto replay=playback;
    replay.observe("file: /sd/part.nc, 25 % complete, elapsed time: 00:01:00","job_time",12);
    check(replay.snapshot.job.path=="/sd/part.nc"&&replay.playback_revision==playback.playback_revision,
          "Duplicate timing invalidated the active file");
    replay.observe("file: /sd/part.nc, 3 % complete, elapsed time: 00:00:03","job_time",13);
    const auto reset=replay.export_snapshot().job;
    check(reset.state=="unknown"&&reset.reported_name=="/sd/part.nc"&&!reset.path&&!reset.progress&&!reset.total&&
          reset.percent&&reset.percent->value==3&&replay.playback_revision==playback.playback_revision+1,
          "Reversed clock retained the prior run");
    replay.observe("File selected","status",14);
    check(!replay.export_snapshot().job.percent&&!replay.export_snapshot().job.elapsed_s,"selection retained old job metrics");
    playback.observe("file: /sd/other.nc, 3 % complete, elapsed time: 00:00:03","job_time",12);
    const auto observed=playback.export_snapshot().job;
    check(observed.reported_name=="/sd/other.nc"&&!observed.path&&!observed.progress&&!observed.total&&observed.percent&&observed.percent->value==3,
          "changed file retained old progress or selection");
   }
  }
 }
 check(store.observe("[GC:G20 G90]","modal_state",1),"modal units not observed");check(store.observe("Idle|WPos:1,2,3,4|MPos:2,3,4,90","status",2),"status not observed");
 auto snapshot=store.export_snapshot();check(snapshot.axes.at("linear").value==25.4&&snapshot.axes.at("linear").unit=="mm","modal length conversion lost");check(snapshot.machine_axes.at("rotary").value==90&&snapshot.machine_axes.at("rotary").unit=="degree","rotary actuator dimension lost");
 store.observe("Head:20 /200","temperature",1);store.observe("Bed:30 /60","temperature",50);store.stale(101);snapshot=store.export_snapshot();check(snapshot.temperatures.at("Head").validity==Measurement::Validity::stale&&snapshot.temperatures.at("Bed").validity==Measurement::Validity::known,"per-field freshness lost");
 {
  for(const auto* alarm:{"!!","ALARM:1","Alarm:2|MPos:0,0,0,0"}){
   TelemetryStore interrupted(c);
   check(interrupted.observe("X:1 A:1","homing",1),"missing initial reference");
   check(interrupted.observe(alarm,"status",2),"alarm missed");
   check(interrupted.export_snapshot().homed.at("linear")=="unknown","alarm kept prior reference");
   interrupted.observe("X:1 A:1","homing",3);
   interrupted.observe("Idle|MPos:0,0,0,0","status",4);
   check(interrupted.export_snapshot().homed.at("rotary")=="unknown","alarm-time reference survived recovery");
   interrupted.observe("X:1 A:0","homing",5);
   check(interrupted.export_snapshot().homed.at("linear")=="known_homed","fresh reference after recovery lost");
  }
  TelemetryStore travel(c);
  const auto deadline=102+c.telemetry_policy.stale_after_ms;
  check(travel.observe("X:1 A:0","homing",102),"missing travel reference fixture");
  travel.stale(deadline-1);
  check(travel.export_snapshot().homed.at("linear")=="known_homed","homing expired before its deadline");
  travel.observe("X_min:1","endstops",deadline);
  travel.observe("Idle|WPos:0,0,0,0|MPos:0,0,0,0","status",deadline);
  travel.stale(deadline);
  check(travel.export_snapshot().homed.at("linear")=="unknown","fresh position or switch extended homing");
  travel.observe("X:0 A:1","homing",deadline+1);
  check(travel.export_snapshot().homed.at("linear")=="known_unhomed","lost updated homing report");
  travel.stale(deadline+1,true);
  check(travel.export_snapshot().homed.at("rotary")=="unknown","forced expiry retained a referenced axis");
 }
 store.observe("X_min:1","endstops",102);check(store.export_snapshot().homed.at("linear")=="unknown","endstop treated as homing proof");store.observe("X:1 A:0","homing",102);check(store.export_snapshot().homed.at("linear")=="known_homed","homing flags not observed");
 store.observe("[GC:G21]","modal_state",103);store.observe("Idle|WPos:10,0,0","status",103);auto jog=intent(MachineIntent::Kind::jog);jog.axis="linear";jog.delta=-2;jog.feed_rate=120;auto commands=serialize(c,jog,store.export_snapshot());check(commands.ok&&commands.value[0].text=="$J -r X-2 F120\n","relative jog serialization differs");jog.axis="rotary";check(!serialize(c,jog,store.export_snapshot()).ok,"degree axis admitted to mm jog");
 auto home=intent(MachineIntent::Kind::home);home.axes={"linear"};commands=serialize(c,home,store.export_snapshot());check(commands.ok&&commands.value[0].text=="G28 X0\n","non-GRBL home differs");
 c.profile.capabilities["set_output"]=true;c.profile.units["laser"]="normalized";OutputMapping mapping;mapping.id="laser";mapping.unit="normalized";mapping.max=1;mapping.write.on_code="M3";mapping.write.off_code="M5";c.profile.output_map={mapping};auto output=intent(MachineIntent::Kind::set_output);output.output_id="laser";output.unit="normalized";output.value=.25;commands=serialize(c,output,store.export_snapshot());check(commands.ok&&commands.value[0].text=="M3 S25\n","Switch scale differs");output.value=2;check(!serialize(c,output,store.export_snapshot()).ok,"out-of-range output admitted");
 Harness h(MachineProfile::Generation::v2,true);auto channel=h.open();auto selection=intent(MachineIntent::Kind::job_select);selection.path="part one.nc";check(writes(h.send(2,selection))==std::vector<std::string>{"M23 part one.nc\n"},"file identity changed");h.data(channel,"File selected\nok\n");check(writes(h.send(3,intent(MachineIntent::Kind::job_start)))==std::vector<std::string>{"M24\n"},"file not started");h.data(channel,"ok\n");h.send(4,intent(MachineIntent::Kind::query,"job_progress"));h.data(channel,"SD printing byte 20/100\nok\n");h.send(9,intent(MachineIntent::Kind::query,"job_time"));h.data(channel,"file: /sd/part one.nc, 20 % complete, elapsed time: 00:00:01\nok\n");check(writes(h.send(5,intent(MachineIntent::Kind::job_pause)))==std::vector<std::string>{"M25\n"},"file not paused");h.data(channel,"ok\n");h.send(6,intent(MachineIntent::Kind::query,"job_time"));h.data(channel,"SD print is paused at 20/100\nok\n");check(writes(h.send(7,intent(MachineIntent::Kind::job_resume)))==std::vector<std::string>{"M24\n"},"file not resumed");h.data(channel,"ok\n");check(writes(h.send(8,intent(MachineIntent::Kind::job_cancel)))==std::vector<std::string>{"abort\n"},"abort mapping changed");auto effects=h.data(channel,"ok\n");bool cancelling=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))cancelling=p->snapshot.job.state=="cancelling";check(cancelling,"V2 abort acceptance mistaken for completion");

 {
  using K=MachineIntent::Kind;
  Harness external(MachineProfile::Generation::v2,true);
  const auto connection=external.open();
  external.send(1,intent(K::query,"job_time"));
  external.data(connection,"file: /sd/ext.nc, 20 % complete, elapsed time: 00:00:01\nok\n");
  auto abort=intent(K::job_cancel);abort.path="/sd/ext.nc";
  check(writes(external.send(2,abort)).empty(),"Reported name authorized cancellation");
  external.send(3,intent(K::query,"job_time"));
  check(writes(external.send(4,intent(K::job_pause))).empty(),"Pause bypassed timing refresh");
  check(writes(external.data(connection,"file: /sd/other.nc, 2 % complete, elapsed time: 00:00:02\nok\n")).empty(),
        "Queued Pause reached a different external job");
 }

 {
  using K=MachineIntent::Kind;
  Harness replay(MachineProfile::Generation::v2,true);
  const auto connection=replay.open();
  replay.send(1,intent(K::query,"job_time"));
  replay.data(connection,"file: /sd/replay.nc, 80 % complete, elapsed time: 00:05:00\nok\n");
  replay.send(2,intent(K::query,"job_time"));
  check(completions(replay.send(3,intent(K::job_pause))).empty(),"Pause was not queued");
  const auto result=replay.data(connection,"file: /sd/replay.nc, 1 % complete, elapsed time: 00:00:02\nok\n");
  const auto replies=completions(result);
  check(writes(result).empty()&&std::any_of(replies.begin(),replies.end(),[](const auto& reply){
   return reply.key.request_id==3&&reply.delivery_state==DeliveryState::not_sent&&!reply.result.ok&&reply.result.error.code=="selection_changed";
  }),"Pause escaped across same-name timer reversal");
 }

 {
  using K=MachineIntent::Kind;
  Harness age(MachineProfile::Generation::v2,true);
  const auto channel=age.open();
  age.send(1,intent(K::query,"job_time"));
  age.data(channel,"file: /sd/test.nc, 40 % complete, elapsed time: 00:01:30\nok\n");
  age.send(2,intent(K::query,"temperature"),90);
  check(completions(age.send(3,intent(K::job_pause),100)).empty(),"premature playback expiry");
  const auto expired=age.data(channel,"T:20 /0\nok\n",101);
  const auto done=completions(expired);
  check(writes(expired).empty()&&std::any_of(done.begin(),done.end(),[](const auto& reply){
   return reply.key.request_id==3&&reply.delivery_state==DeliveryState::not_sent&&!reply.result.ok&&reply.result.error.code=="selection_changed";
  }),"temperature renewed playback authority");
  auto next=intent(K::job_select);next.path="/sd/test.nc";
  check(writes(age.send(4,next,102)).empty(),"expired job permitted replacement");
  check(writes(age.send(5,intent(K::stop),103))==std::vector<std::string>{"\x18"},"expiry blocked Stop");
 }

 for(const std::string modal:{"G54 G21","G55 G21","G54 G20","G21","G54 G20 G21","G55 G21]\n[GC:G54 G21","G54 G55 G21","","File selected"}){
  using K=MachineIntent::Kind;
  Harness fixture(MachineProfile::Generation::v2,false,true);
  const auto channel=fixture.open();
  fixture.send(1,intent(K::query,"status"));
  fixture.data(channel,"[GC:G54 G21]\nok\n");
  fixture.data(channel,"<Idle|WPos:10,0,0>\nok\n");
  check(writes(fixture.send(2,intent(K::query,"modal_state")))==std::vector<std::string>{"$G\n"},"modal check not sent");
  auto zero=intent(K::set_work_offset);
  zero.index=1;zero.zero_axes_present=true;zero.zero_axes={"linear"};
  const auto queued=fixture.send(3,zero);
  check(writes(queued).empty()&&completions(queued).empty(),"origin review did not queue");
  const auto result=fixture.data(channel,modal.empty()?"ok\n":modal=="File selected"?"File selected\nok\n":"[GC:"+modal+"]\nok\n");
  if(modal=="G54 G21")check(writes(result)==std::vector<std::string>{"G10 L20 P1 X0\n"},"valid reviewed origin lost");
  else {
   const auto done=completions(result);
   check(writes(result).empty()&&done.size()==2&&std::any_of(done.begin(),done.end(),[](const auto& reply){
    return reply.key.request_id==3&&reply.delivery_state==DeliveryState::not_sent&&!reply.result.ok&&reply.result.error.code=="selection_changed";
   }),"changed origin dispatched or incorrect refusal");
  }
 }
 for(const std::string scenario : {"confirmed","stale","replacement","wrong path","reported only","missing reply"}){
  using K=MachineIntent::Kind;
  Harness player(MachineProfile::Generation::v1,true);
  const auto connection=player.open();
  auto selected=intent(K::job_select);
  selected.path="/sd/reviewed.nc";
  if(scenario!="reported only"){
   check(writes(player.send(1,selected))==std::vector<std::string>{"M23 reviewed.nc\n"},"V1 selection missing");
   player.data(connection,"File selected\nok\n");
  }
  player.send(2,intent(K::query,"job_time"));
  player.data(connection,"file: /sd/reviewed.nc, 20 % complete, elapsed time: 00:00:01\nok\n");
  auto cancel=intent(K::job_cancel);
  cancel.path=scenario=="wrong path"?"/sd/other.nc":selected.path;
  if(scenario=="replacement")player.send(3,intent(K::query,"job_time"));
  const auto sent=player.send(4,cancel,scenario=="stale"?102:1);
  if(scenario=="replacement"){
   check(writes(sent).empty(),"Cancel overtook playback observation");
   check(writes(player.data(connection,"file: /sd/new.nc, 2 % complete, elapsed time: 00:00:02\nok\n")).empty(),
         "Cancel crossed a changed V1 playback");
  }else if(scenario=="confirmed"||scenario=="missing reply"){
   check(writes(sent)==std::vector<std::string>{"abort\n"},"V1 cancellation must send one abort");
   if(scenario=="missing reply"){
    const auto expired=player.dispatch(Tick{},200);
    check(closes(expired)&&writes(expired).empty(),"Cancel timeout replayed the request or kept the channel");
   }else{
    const auto replies=completions(player.data(connection,"Aborted playing or paused file.\n"));
    check(replies.size()==1&&replies.front().result.ok,"V1 abort response missing");
    check(writes(player.send(5,cancel)).empty(),"Repeat cancel reused retired selection");
   }
  }else check(writes(sent).empty(),"Cancel accepted an unverified V1 path");
 }
 {
  using K=MachineIntent::Kind;
  Harness alarmed(MachineProfile::Generation::v2,true);
  const auto connection=alarmed.open();
  auto file=intent(K::job_select);
  file.path="/sd/reviewed.nc";
  check(writes(alarmed.send(1,file))==std::vector<std::string>{"M23 reviewed.nc\n"},"missing open before alarm");
  const auto response=completions(alarmed.data(connection,"File opened:reviewed.nc Size:29\nALARM:2\nFile selected\nok\n"));
  check(response.size()==1&&!response.front().result.ok&&response.front().result.error.code=="selection_unconfirmed",
        "alarm during open accepted a late selection");
  check(writes(alarmed.send(2,file)).empty(),"selection sent while alarm active");
  check(writes(alarmed.send(3,intent(K::job_start))).empty(),"Start sent while alarm active");
 }
 for(const auto* report:{"job_time","job_progress"}){
  using K=MachineIntent::Kind;
  Harness closed(MachineProfile::Generation::v2,true);
  const auto connection=closed.open();
  auto file=intent(K::job_select);
  file.path="/sd/reviewed.nc";
  check(writes(closed.send(1,file))==std::vector<std::string>{"M23 reviewed.nc\n"},"missing file open");
  const auto opened=completions(closed.data(connection,"File opened:reviewed.nc Size:29\nFile selected\nok\n"));
  check(opened.size()==1&&opened.front().result.ok,"V2 open failed before closure test");
  check(!writes(closed.send(2,intent(K::query,report))).empty(),"missing player refresh");
  const auto queued=closed.send(3,intent(K::job_start));
  check(writes(queued).empty()&&completions(queued).empty(),"Start did not queue behind player refresh");
  const auto refreshed=closed.data(connection,"Not currently playing\nok\n");
  const auto answers=completions(refreshed);
  check(writes(refreshed).empty()&&answers.size()==2&&answers.front().result.ok&&
        answers.back().key.request_id==3&&!answers.back().result.ok&&
        answers.back().delivery_state==DeliveryState::not_sent,"queued Start reached a closed file");
  check(writes(closed.send(4,intent(K::job_start))).empty(),"retry reused a closed file");
 }
 for(const std::string action : {"explicit cancel","implicit cancel","pause","File selected","Done printing file","Done printing file."}) {
 Harness reviewed_cancel(MachineProfile::Generation::v2,true);
 const auto cancel_channel=reviewed_cancel.open();
 check(writes(reviewed_cancel.send(6,intent(MachineIntent::Kind::job_cancel))).empty(),"cancel sent without active file");
 auto reviewed_file=intent(MachineIntent::Kind::job_select);
 reviewed_file.path="/sd/reviewed.nc";
 check(writes(reviewed_cancel.send(5,reviewed_file))==std::vector<std::string>{"M23 reviewed.nc\n"},"reviewed file selection did not dispatch");
 reviewed_cancel.data(cancel_channel,"File selected\nok\n");
 reviewed_cancel.send(1,intent(MachineIntent::Kind::query,"job_time"));
 reviewed_cancel.data(cancel_channel,"file: /sd/reviewed.nc, 20 % complete, elapsed time: 00:00:01\nok\n");
 if(action=="File selected"||action=="Done printing file"||action=="Done printing file."){
  check(writes(reviewed_cancel.send(3,intent(MachineIntent::Kind::job_cancel)))==std::vector<std::string>{"abort\n"},"abort not sent");
  bool disputed=false;
  for(const auto& effect:reviewed_cancel.data(cancel_channel,action+"\nok\n")){
   if(const auto* change=std::get_if<SnapshotChanged>(&effect))
    disputed=change->snapshot.job.state=="unknown"&&change->snapshot.capabilities.count("job.playback_disputed");
  }
  check(disputed,"old abort erased a disputed job report");
  check(writes(reviewed_cancel.send(4,reviewed_file)).empty(),"disputed selection replaced before refresh");
  continue;
 }
 check(!writes(reviewed_cancel.send(2,intent(MachineIntent::Kind::query,"job_time"))).empty(),"playback refresh did not start");
 auto cancel=intent(action=="pause"?MachineIntent::Kind::job_pause:MachineIntent::Kind::job_cancel);
 if(action=="explicit cancel")cancel.path="/sd/reviewed.nc";
 check(writes(reviewed_cancel.send(3,cancel)).empty(),"queued cancellation wrote ahead of playback refresh");
 check(writes(reviewed_cancel.data(cancel_channel,"file: /sd/replacement.nc, 1 % complete, elapsed time: 00:00:02\nok\n")).empty(),"queued cancellation targeted replacement playback");
 }

 Harness replacement;
 auto replacement_channel=replacement.open();
 check(writes(replacement.send(2,selection))==std::vector<std::string>{"M23 part one.nc\n"},"initial selection not sent");
 replacement.data(replacement_channel,"File selected\nok\n");
 selection.path="missing.nc";
 check(writes(replacement.send(3,selection))==std::vector<std::string>{"M23 missing.nc\n"},"replacement not sent");
 replacement.data(replacement_channel,"file.open failed: missing.nc\nok\n");
 check(writes(replacement.send(4,intent(MachineIntent::Kind::job_start))).empty(),"failed replacement left old selection startable");
 selection.path="/sd/parts/requested.nc";
 check(writes(replacement.send(5,selection))==std::vector<std::string>{"M23 parts/requested.nc\n"},"requested path not sent");
 auto mismatch=completions(replacement.data(replacement_channel,"File opened:parts/other.nc Size:29\nFile selected\nok\n"));
 check(mismatch.size()==1&&!mismatch[0].result.ok&&mismatch[0].result.error.code=="malformed_response","wrong opened path accepted");
 check(writes(replacement.send(6,intent(MachineIntent::Kind::job_start))).empty(),"wrong file left startable");
 replacement.send(7,selection);
 auto match=completions(replacement.data(replacement_channel,"File opened:parts/requested.nc Size:29\nFile selected\nok\n"));
 check(match.size()==1&&match[0].result.ok,"matching relative path rejected");

 auto strict_select=[&](U32 id,const char* report){
  auto verified=request(id,selection);
  verified.expected_opened_bytes=29;
  check(writes(replacement.dispatch(MachineRequestEvent{std::move(verified)}))==
        std::vector<std::string>{"M23 parts/requested.nc\n"},"verified selection not sent");
  return completions(replacement.data(replacement_channel,report));
 };
 auto missing_size=strict_select(8,"File selected\nok\n");
 check(missing_size.size()==1&&!missing_size[0].result.ok,"verified selection accepted legacy acknowledgement");
 auto wrong_size=strict_select(9,"File opened:parts/requested.nc Size:30\nFile selected\nok\n");
 check(wrong_size.size()==1&&!wrong_size[0].result.ok,"verified selection accepted wrong size");
 check(writes(replacement.send(10,intent(MachineIntent::Kind::job_start))).empty(),"unverified selection left Start available");
 auto correct_size=strict_select(11,"File opened:parts/requested.nc Size:29\nFile selected\nok\n");
 check(correct_size.size()==1&&correct_size[0].result.ok,"verified selection rejected matching evidence");
 check(writes(replacement.send(12,intent(MachineIntent::Kind::query,"job_progress")))==std::vector<std::string>{"M27\n"},"missing progress query");
 replacement.data(replacement_channel,"SD printing byte 0/30\nok\n");
 check(writes(replacement.send(13,intent(MachineIntent::Kind::job_start))).empty(),"changed file size retained Start");
 Harness pending(MachineProfile::Generation::v2,true);
 const auto link=pending.open();
 pending.send(2,selection);
 pending.data(link,"File selected\nok\n");
 check(writes(pending.send(3,intent(MachineIntent::Kind::job_start)))==std::vector<std::string>{"M24\n"},"missing Start");
 pending.data(link,"ok\n",2);
 pending.send(4,intent(MachineIntent::Kind::query,"job_progress"),90);
 pending.data(link,"SD printing byte 1/29\nok\n",91);
 bool expired=false;
 for(const auto& effect:pending.dispatch(Tick{},101)){
  if(const auto* change=std::get_if<SnapshotChanged>(&effect)){
   const auto& state=change->snapshot;
   expired=state.job.state=="unknown"&&!state.job.path&&state.capabilities.count("job.playback_disputed");
  }
 }
 check(expired,"byte report prolonged an unconfirmed Start");
 check(writes(pending.send(5,selection,102)).empty(),"unconfirmed Start allowed replacement");
}
std::string encode(const JsonValue& value){
 return std::visit([](const auto& item)->std::string{
  using T=std::decay_t<decltype(item)>;
  if constexpr(std::is_same_v<T,std::nullptr_t>)return "null";
  else if constexpr(std::is_same_v<T,bool>)return item?"true":"false";
  else if constexpr(std::is_same_v<T,double>)return std::to_string(item);
  else if constexpr(std::is_same_v<T,std::string>){std::string out="\"";const char* hex="0123456789abcdef";for(unsigned char c:item){if(c=='"'||c=='\\'){out+='\\';out+=char(c);}else if(c<32){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}else out+=char(c);}return out+"\"";}
  else if constexpr(std::is_same_v<T,JsonValue::Array>){std::string out="[";bool first=true;for(const auto& v:item){if(!first)out+=",";first=false;out+=encode(v);}return out+"]";}
  else {std::string out="{";bool first=true;for(const auto& pair:item){if(!first)out+=",";first=false;out+=encode(JsonValue(pair.first))+":"+encode(pair.second);}return out+"}";}
 },value.data);
}
const char* delivery_name(DeliveryState state){switch(state){case DeliveryState::not_sent:return "not_sent";case DeliveryState::partially_sent:return "partially_sent";case DeliveryState::sent_unacknowledged:return "sent_unacknowledged";case DeliveryState::acknowledged:return "acknowledged";default:return "outcome_unknown";}}
JsonValue trace_effects(const std::vector<MachineEffect>& effects){
 JsonValue::Array output;
 for(const auto& effect:effects)std::visit([&](const auto& item){
  using T=std::decay_t<decltype(item)>;JsonValue::Object result;
  if constexpr(std::is_same_v<T,OpenTransport>||std::is_same_v<T,CloseTransport>||std::is_same_v<T,WriteBytes>||std::is_same_v<T,WebsocketSend>||std::is_same_v<T,MachineRequestCompleted>){result["key"]=JsonValue::Object{{"session_id",double(item.key.session_id)},{"request_id",double(item.key.request_id)}};}
  if constexpr(std::is_same_v<T,OpenTransport>)result["kind"]="open_transport";
  else if constexpr(std::is_same_v<T,CloseTransport>)result["kind"]="close_transport";
  else if constexpr(std::is_same_v<T,WriteBytes>||std::is_same_v<T,WebsocketSend>){result["kind"]=std::is_same_v<T,WriteBytes>?"write_bytes":"websocket_send";result["text"]=std::string(item.bytes.begin(),item.bytes.end());}
  else if constexpr(std::is_same_v<T,MachineRequestCompleted>){result["kind"]="request_completed";result["ok"]=item.result.ok;result["error"]=item.result.ok?JsonValue(nullptr):JsonValue(item.result.error.code);result["delivery_state"]=delivery_name(item.delivery_state);}
  else if constexpr(std::is_same_v<T,Diagnostic>){result["kind"]="diagnostic";result["error"]=item.error.code;}
  else if constexpr(std::is_same_v<T,SnapshotChanged>){result["kind"]="snapshot_changed";const auto state=item.snapshot.connection_state;result["connection_state"]=state==MachineSnapshot::ConnectionState::disconnected?"disconnected":state==MachineSnapshot::ConnectionState::connecting?"connecting":state==MachineSnapshot::ConnectionState::connected?"connected":state==MachineSnapshot::ConnectionState::closing?"closing":"error";result["machine_state"]=item.snapshot.machine_state;result["job_state"]=item.snapshot.job.state;result["session_id"]=double(item.snapshot.session_id);result["job_path"]=item.snapshot.job.path?JsonValue(*item.snapshot.job.path):JsonValue(nullptr);}
  else throw std::runtime_error("unexpected trace effect");
  output.emplace_back(std::move(result));
 },effect);
 return output;
}
void trace(){
 Harness h;JsonValue::Array turns;
 auto effects=h.send(1,intent(MachineIntent::Kind::connect));RequestKey channel{};for(const auto& effect:effects)if(auto p=std::get_if<OpenTransport>(&effect))channel=p->key;
 turns.push_back(trace_effects(effects));turns.push_back(trace_effects(h.dispatch(TransportOpened{channel})));
 turns.push_back(trace_effects(h.send(2,intent(MachineIntent::Kind::query,"temperature"))));
 auto selection=intent(MachineIntent::Kind::job_select);selection.path="part one.nc";turns.push_back(trace_effects(h.send(3,selection)));
 turns.push_back(trace_effects(h.dispatch(CancelRequest{{1,2}})));
 turns.push_back(trace_effects(h.data(channel,"T:20 /0\nok\n")));
 turns.push_back(trace_effects(h.data(channel,"File selected\nok\n")));
 turns.push_back(trace_effects(h.send(4,intent(MachineIntent::Kind::job_start))));turns.push_back(trace_effects(h.data(channel,"ok\n")));
 turns.push_back(trace_effects(h.send(5,intent(MachineIntent::Kind::query,"job_progress"))));turns.push_back(trace_effects(h.data(channel,"SD printing byte 20/100\nok\n")));
 turns.push_back(trace_effects(h.send(6,intent(MachineIntent::Kind::disconnect))));turns.push_back(trace_effects(h.dispatch(CancelRequest{{1,6}})));
 turns.push_back(trace_effects(h.dispatch(TransportClosed{channel})));
 turns.push_back(trace_effects(h.dispatch(TransportOpened{channel})));
 std::cout<<encode(JsonValue(std::move(turns)))<<"\n";
}

}
void intent_parity_tests();
void telemetry_parity_tests();
int main(int argc,char** argv){try{if(argc==2&&std::string(argv[1])=="--trace"){trace();return 0;}protocol();machine_roles();machine_devices();pinned_build_change();manual_discovery_interruption();greeting();lifecycle();operations();homing_replies();jog_reference_deadline();coordinated_move();linear_jog();filament_jog();rotary_jog();disconnect_cancellation();intent_parity_tests();telemetry_parity_tests();std::cout<<"{\"type\":\"summary\",\"suite\":\"machine-cpp17\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";return 0;}catch(const std::exception& e){std::cerr<<"machine regression failed: "<<e.what()<<"\n";return 1;}}
