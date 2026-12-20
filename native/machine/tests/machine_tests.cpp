#include <smoothie_control/machine.hpp>
#include "internal/service.hpp"
#include "internal/interface_profile.hpp"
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
 explicit Harness(MachineProfile::Generation generation=MachineProfile::Generation::v2,bool playback_time=false){auto profile=config(authority,generation);if(playback_time)profile.profile.capabilities["query.job_time"]=true;auto result=create_machine_service(profile);check(result.ok,"factory rejected valid config");service=std::move(result.value);}
 template<class E>std::vector<MachineEffect> dispatch(E e,std::uint64_t now=1){MachineEvent event;event.now_ms=now;event.data=std::move(e);auto result=service->dispatch(event);check(result.ok,"dispatch failed");return std::move(result.value);}
 std::vector<MachineEffect> send(U32 id,MachineIntent i,std::uint64_t now=1){return dispatch(MachineRequestEvent{request(id,std::move(i))},now);}
 RequestKey open(){auto effects=send(100,intent(MachineIntent::Kind::connect));for(const auto& effect:effects)if(auto p=std::get_if<OpenTransport>(&effect)){auto key=p->key;dispatch(TransportOpened{key});return key;}throw std::runtime_error("missing open effect");}
 std::vector<MachineEffect> data(RequestKey key,const std::string& text,std::uint64_t now=1){return dispatch(TransportData{key,Bytes(text.begin(),text.end())},now);}
};
std::vector<std::string> writes(const std::vector<MachineEffect>& effects){std::vector<std::string> out;for(const auto& effect:effects){if(auto p=std::get_if<WriteBytes>(&effect))out.emplace_back(p->bytes.begin(),p->bytes.end());if(auto p=std::get_if<WebsocketSend>(&effect))out.emplace_back(p->bytes.begin(),p->bytes.end());}return out;}
std::vector<MachineRequestCompleted> completions(const std::vector<MachineEffect>& effects){std::vector<MachineRequestCompleted> out;for(const auto& effect:effects)if(auto p=std::get_if<MachineRequestCompleted>(&effect))out.push_back(*p);return out;}
bool closes(const std::vector<MachineEffect>& effects){for(const auto& effect:effects)if(std::holds_alternative<CloseTransport>(effect))return true;return false;}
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
  s.machine_state="Idle";s.timestamp=100;
  s.work_offset=Measurement{1,"index",100,Measurement::Validity::known};
  s.status_work_axes={{"x",{13,"mm",100,Measurement::Validity::known}},{"y",{23,"mm",100,Measurement::Validity::known}}};
  s.status_machine_axes={{"x",{23,"mm",100,Measurement::Validity::known}},{"y",{43,"mm",100,Measurement::Validity::known}}};
  auto move=intent(MachineIntent::Kind::move_absolute_xy);
  move.absolute_target=AbsoluteMoveTarget{25,30,10,20,7,1};
  move.feed_rate=120;
  check(!serialize(c,move,s).ok,"absolute move accepted without live identity");
  auto encoded=serialize(c,move,s,c.profile.firmware_version);
  check(encoded.ok&&encoded.value.size()==1&&encoded.value.front().text=="$J -r X12 Y7 F120\n","coordinated command differs");
  c.profile.axis_limits["y"].max_feed_rate=120.0000008;
  move.feed_rate=120.0000004;
  auto within_limit=serialize(c,move,s,c.profile.firmware_version);
  check(within_limit.ok&&within_limit.value.front().text=="$J -r X12 Y7 F120\n","in-range encoded absolute feed rejected");
  move.feed_rate=120.0000008;
  const auto rounded_over_limit=serialize(c,move,s,c.profile.firmware_version);
  check(!rounded_over_limit.ok&&rounded_over_limit.error.code=="out_of_range","absolute move accepted encoded feed above limit");
  move.feed_rate=120;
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
  s.machine_state="Idle";s.timestamp=100;
  s.axes={{"x",{0,"mm",100,Measurement::Validity::known}}};
  auto jog=intent(MachineIntent::Kind::jog);
  jog.axis="x";jog.delta=5.0000004;jog.feed_rate=60.0000004;
  const auto within=serialize(c,jog,s);
  check(within.ok&&within.value.front().text=="$J -r X5 F60\n","in-range encoded linear jog rejected");
  for(const double delta:{5.0000006,-5.0000006}){
   jog.delta=delta;
   const auto outside=serialize(c,jog,s);
   check(!outside.ok&&outside.error.code=="out_of_range","rounded linear jog exceeds travel bound");
  }
  jog.delta=1;jog.feed_rate=60.0000006;
  const auto outside=serialize(c,jog,s);
  check(!outside.ok&&outside.error.code=="out_of_range","rounded linear jog exceeds feed bound");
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
  s.machine_state="Idle";s.timestamp=100;
  s.status_machine_axes={{"turn",{40,"degree",100,Measurement::Validity::known}}};
  auto jog=intent(MachineIntent::Kind::jog);
  jog.axis="turn";jog.delta=1;jog.feed_rate=30;
  const auto encoded=serialize(c,jog,s,c.profile.firmware_version);
  check(encoded.ok&&encoded.value.size()==1&&encoded.value.front().text=="$J -r A1 F30\n","rotary command differs");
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
 for(const auto* event:{"File selected","Suspended","Done printing file","Done printing file."}) {
  ResponseAssembler pending_status("status");
  pending_status.accept(event,MachineProfile::Generation::v2,true);
  const auto reply=pending_status.accept("ok",MachineProfile::Generation::v2,false);
  check(reply.result&&!reply.result->ok,"unsolicited job event satisfied status query");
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
 ResponseAssembler selection("job_select");auto selected=selection.accept("ok",MachineProfile::Generation::v2,false);check(selected.result&&!selected.result->ok,"selection accepted without evidence");
}
void machine_roles(){
 const std::string spindle="[switch]\nspindle.enable = true\nspindle.input_on_command = M3\n";
 const auto roles=[&](const std::string& type){return machine_detail::parse_interface_profile(spindle+type,MachineProfile{},"test");};
 check(roles("").cnc,"A spindle without a declared type is a mill");
 check(!roles("[ui]\nmachine_type = lathe\n").cnc,"A declared lathe is not offered milling");
 check(roles("[ui]\nmachine_type = lathe,cnc\n").cnc,"A declared lathe and mill keeps milling");
}
void machine_devices(){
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
 Authority authority;auto c=config(authority);TelemetryStore store(c);
 check(store.observe("[GC:G20 G90]","modal_state",1),"modal units not observed");check(store.observe("Idle|WPos:1,2,3,4|MPos:2,3,4,90","status",2),"status not observed");
 auto snapshot=store.export_snapshot();check(snapshot.axes.at("linear").value==25.4&&snapshot.axes.at("linear").unit=="mm","modal length conversion lost");check(snapshot.machine_axes.at("rotary").value==90&&snapshot.machine_axes.at("rotary").unit=="degree","rotary actuator dimension lost");
 store.observe("Head:20 /200","temperature",1);store.observe("Bed:30 /60","temperature",50);store.stale(101);snapshot=store.export_snapshot();check(snapshot.temperatures.at("Head").validity==Measurement::Validity::stale&&snapshot.temperatures.at("Bed").validity==Measurement::Validity::known,"per-field freshness lost");
 store.observe("X_min:1","endstops",102);check(store.export_snapshot().homed.at("linear")=="unknown","endstop treated as homing proof");store.observe("X:1 A:0","homing",102);check(store.export_snapshot().homed.at("linear")=="known_homed","homing flags not observed");
 store.observe("[GC:G21]","modal_state",103);store.observe("Idle|WPos:10,0,0","status",103);auto jog=intent(MachineIntent::Kind::jog);jog.axis="linear";jog.delta=-2;jog.feed_rate=120;auto commands=serialize(c,jog,store.export_snapshot());check(commands.ok&&commands.value[0].text=="$J -r X-2 F120\n","relative jog serialization differs");jog.axis="rotary";check(!serialize(c,jog,store.export_snapshot()).ok,"degree axis admitted to mm jog");
 auto home=intent(MachineIntent::Kind::home);home.axes={"linear"};commands=serialize(c,home,store.export_snapshot());check(commands.ok&&commands.value[0].text=="G28 X0\n","non-GRBL home differs");
 c.profile.capabilities["set_output"]=true;c.profile.units["laser"]="normalized";OutputMapping mapping;mapping.id="laser";mapping.unit="normalized";mapping.max=1;mapping.write.on_code="M3";mapping.write.off_code="M5";c.profile.output_map={mapping};auto output=intent(MachineIntent::Kind::set_output);output.output_id="laser";output.unit="normalized";output.value=.25;commands=serialize(c,output,store.export_snapshot());check(commands.ok&&commands.value[0].text=="M3 S25\n","Switch scale differs");output.value=2;check(!serialize(c,output,store.export_snapshot()).ok,"out-of-range output admitted");
 Harness h(MachineProfile::Generation::v2,true);auto channel=h.open();auto selection=intent(MachineIntent::Kind::job_select);selection.path="part one.nc";check(writes(h.send(2,selection))==std::vector<std::string>{"M23 part one.nc\n"},"file identity changed");h.data(channel,"File selected\nok\n");check(writes(h.send(3,intent(MachineIntent::Kind::job_start)))==std::vector<std::string>{"M24\n"},"file not started");h.data(channel,"ok\n");h.send(4,intent(MachineIntent::Kind::query,"job_progress"));h.data(channel,"SD printing byte 20/100\nok\n");h.send(9,intent(MachineIntent::Kind::query,"job_time"));h.data(channel,"file: /sd/part one.nc, 20 % complete, elapsed time: 00:00:01\nok\n");check(writes(h.send(5,intent(MachineIntent::Kind::job_pause)))==std::vector<std::string>{"M25\n"},"file not paused");h.data(channel,"ok\n");h.send(6,intent(MachineIntent::Kind::query,"job_time"));h.data(channel,"SD print is paused at 20/100\nok\n");check(writes(h.send(7,intent(MachineIntent::Kind::job_resume)))==std::vector<std::string>{"M24\n"},"file not resumed");h.data(channel,"ok\n");check(writes(h.send(8,intent(MachineIntent::Kind::job_cancel)))==std::vector<std::string>{"abort\n"},"abort mapping changed");auto effects=h.data(channel,"ok\n");bool cancelling=false;for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect))cancelling=p->snapshot.job.state=="cancelling";check(cancelling,"V2 abort acceptance mistaken for completion");

 Harness reviewed_cancel(MachineProfile::Generation::v2,true);
 const auto cancel_channel=reviewed_cancel.open();
 auto reviewed_file=intent(MachineIntent::Kind::job_select);
 reviewed_file.path="/sd/reviewed.nc";
 check(writes(reviewed_cancel.send(5,reviewed_file))==std::vector<std::string>{"M23 reviewed.nc\n"},"reviewed file selection did not dispatch");
 reviewed_cancel.data(cancel_channel,"File selected\nok\n");
 reviewed_cancel.send(1,intent(MachineIntent::Kind::query,"job_time"));
 reviewed_cancel.data(cancel_channel,"file: /sd/reviewed.nc, 20 % complete, elapsed time: 00:00:01\nok\n");
 check(!writes(reviewed_cancel.send(2,intent(MachineIntent::Kind::query,"job_time"))).empty(),"playback refresh did not start");
 auto cancel=intent(MachineIntent::Kind::job_cancel);
 cancel.path="/sd/reviewed.nc";
 check(writes(reviewed_cancel.send(3,cancel)).empty(),"queued cancellation wrote ahead of playback refresh");
 check(writes(reviewed_cancel.data(cancel_channel,"file: /sd/replacement.nc, 1 % complete, elapsed time: 00:00:02\nok\n")).empty(),"queued cancellation targeted replacement playback");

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
int main(int argc,char** argv){try{if(argc==2&&std::string(argv[1])=="--trace"){trace();return 0;}protocol();machine_roles();machine_devices();greeting();lifecycle();operations();coordinated_move();linear_jog();filament_jog();rotary_jog();disconnect_cancellation();intent_parity_tests();telemetry_parity_tests();std::cout<<"{\"type\":\"summary\",\"suite\":\"machine-cpp17\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";return 0;}catch(const std::exception& e){std::cerr<<"machine regression failed: "<<e.what()<<"\n";return 1;}}
