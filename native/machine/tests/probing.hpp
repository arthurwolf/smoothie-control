#pragma once
#include "internal/probing.hpp"

namespace {
template<typename Check> void probing_tests(Check verify){
 using namespace smoothie_control::machine_detail::probing;
 const auto reply=[](std::string kind,std::vector<std::string> lines){
  smoothie_control::machine_detail::ResponseAssembler assembler(kind);
  for(const auto& line:lines)assembler.accept(line,smoothie_control::MachineProfile::Generation::v2,false);
  return assembler.accept("ok",smoothie_control::MachineProfile::Generation::v2,false).result;
 };
 const std::string hit="[PRB:159.000,105.000,-45.000:1]";
 const std::string miss="[PRB:159.000,105.000,-48.000:0]";
 verify(reply("probe_sample",{miss})->ok,"Explicit clear sample rejected");
 verify(reply("probe_sample",{hit})->ok,"Sample contact rejected");
 verify(!reply("probe_search",{miss})->ok,"Ordinary search accepted a miss");
 verify(!reply("probe_sample",{})->ok,"Missing sample accepted");
 verify(!reply("probe_sample",{hit,miss})->ok,"Conflicting sample accepted");
 verify(!reply("probe_sample",{miss,"ALARM: Probe fail"})->ok,"Alarm accepted as clear");
 verify(!reply("probe_sample",{"[PRB:1,2,nan:0]"})->ok,"Nonfinite sample accepted");
 verify(reply("probe_search",{hit})->ok,"Successful hit lost");
 verify(!reply("probe_search",{})->ok,"Bare acknowledgement accepted");
 verify(!reply("probe_search",{hit,hit})->ok,"Duplicate contact accepted");
 verify(!reply("probe_search",{hit,"ALARM: Probe fail"})->ok,"Alarm ignored");
 verify(!reply("work_systems",{hit})->ok,"Historical hit accepted as readback");
 std::vector<std::string> dump{hit};
 for(int g=54;g<=59;++g)dump.push_back("[G"+std::to_string(g)+":160,100,-40]");
 verify(reply("work_systems",dump)->ok,"Offset dump rejected");
 dump.push_back(dump.back());
 verify(!reply("work_systems",dump)->ok,"Duplicate offsets accepted");
 Setup setup;
 setup.start={155,95,-45};
 setup.minimum={0,0,-100};
 setup.maximum={300,300,0};
 setup.travel=8;
 setup.retract=2;
 setup.radius=1;
 setup.step_x=setup.step_y=10;
 setup.feed=50;
 setup.feed_limit=100;
 setup.system=1;
 verify(!contact_report("[PRB:1,2,3:0]").ok,"A miss cannot establish contact");
 verify(!contact_report("[PRB:1,2,nan:1]").ok,"Malformed contact accepted");
 verify(contact_report("[PRB:159.000,105.000,-45.000:1]").ok,"Missing contact coordinates");
 for(int x:{-1,0,1})for(int y:{-1,0,1}){
  if(!x&&!y)continue;
  setup.direction={x,y,0};
  Cycle cycle;
  verify(cycle.start(setup),"Edge or corner rejected");
  auto point=setup.start;
  unsigned hits=0;
  for(unsigned i=0;i<8 && cycle.leg().phase!=Phase::review;++i){
   const auto leg=cycle.leg();
   verify(!cycle.proposal(),"Partial corner available");
   if(leg.phase==Phase::search){
    point[leg.axis]+=4*setup.direction[leg.axis];
    verify(cycle.hit(point),"Contact rejected");
    ++hits;
   }else{
    point[leg.axis]+=leg.delta;
    verify(cycle.arrived(point,true),"Transfer or retract rejected");
   }
  }
  verify(hits==unsigned((x!=0)+(y!=0)),"Missing edge");
  auto result=cycle.proposal();
  verify(result.has_value(),"Missing review");
  verify(!result->measured[2],"Corner affects Z");
  if(x)verify(result->origin[0]==155+x*5,"Wrong X correction");
  if(y)verify(result->origin[1]==95+y*5,"Wrong Y correction");
  verify(!cycle.apply(2,true).ok && !cycle.apply(1,false).ok,"Changed context accepted");
  const auto command=cycle.apply(1,true);
  verify(command.ok && !cycle.apply(1,true).ok,"Repeated offset write");
  if(x==1&&y==1)verify(command.value=="G10 L2 P1 X160 Y100\n","Wrong corner command");
  verify(cycle.verify(1,{155,95,-40},{155.0+x*5,95.0+y*5,-40},0.001),"Readback failed");
 }
 auto clipped=setup;
 clipped.maximum[1]=104;
 verify(!Cycle{}.start(clipped),"First transfer beyond Y limit");
 clipped=setup;
 clipped.maximum[0]=164;
 verify(!Cycle{}.start(clipped),"Second transfer beyond X limit");
 clipped=setup;
 clipped.maximum[1]=105;
 Cycle drift;
 verify(drift.start(clipped) && !drift.arrived({155,105.0005,-45},true),"Out-of-bounds endpoint accepted within tolerance");
 Cycle missed;
 verify(missed.start(setup) && missed.arrived({155,105,-45},true) &&
        missed.hit({159,105,-45}) && missed.arrived({157,105,-45},true) &&
        missed.arrived({157,95,-45},true) && missed.arrived({165,95,-45},true),"Second search missing");
 missed.fail();
 verify(!missed.proposal() && !missed.apply(1,true).ok,"Partial corner escaped failure");
 setup.start={170,110,-32};
 setup.direction={0,0,-1};
 setup.radius=0;
 setup.plate=3;
 Cycle plate;
 verify(plate.start(setup)&&plate.hit({170,110,-37})&&plate.arrived({170,110,-35},true),"Plate measurement failed");
 verify(plate.apply(1,true).value=="G10 L2 P1 Z-40\n","Plate correction after retract");
 verify(!plate.verify(1,{160,100,0},{160,101,-40},0.001),"Changed Y undetected");
 Cycle stuck;
 verify(stuck.start(setup)&&stuck.hit({170,110,-37})&&!stuck.arrived({170,110,-35},false),"Stuck probe ignored");
 setup.travel=100;
 verify(!Cycle{}.start(setup),"Search beyond limit");
}
}
