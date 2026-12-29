#pragma once
#include <smoothie_control/probe_touch.hpp>
namespace {
template<typename Check> void touch_tests(Check check){
 using namespace smoothie_control::probe;
 TouchSetup s;
 s.start={0,0,10};s.minimum={-1,-1,-10};s.maximum={1,1,20};s.direction={0,0,-1};
 s.travel=15;s.retract=2;s.feed=100;s.feed_limit=180;
 s.techniques.double_touch=true;s.techniques.readings=2;
 Touch unqualified;
 check(!unqualified.begin(s),"Unqualified optional sample");
 s.qualified_clear=true;
 Touch cycle;
 check(cycle.begin(s),"Initial touch setup");
 for(double distance:{1,3,7}){
  const auto leg=cycle.next();
  check(leg.sample&&leg.target[2]==10-distance,"Incorrect progressive endpoint");
  check(cycle.accept({leg.sequence,Response::clear,leg.target,true}),"Clear segment");
 }
 for(double z:{2.,1.5,1.51}){
  auto leg=cycle.next();
  check(!leg.sample&&leg.feed==(z==2?100:30),"Slow pass feed");
  auto stale=cycle;
  check(!stale.accept({leg.sequence-1,Response::hit,{0,0,z},false}),"Stale report");
  if(z==1.51){
   auto divergent=cycle;
   check(!divergent.accept({leg.sequence,Response::hit,{0,0,1.6},false}),"Excess spread");
  }
  check(cycle.accept({leg.sequence,Response::hit,{0,0,z},false}),"Contact failed");
  check(!cycle.reading(),"Value before release");
  leg=cycle.next();
  auto stuck=cycle;
  check(!stuck.accept({leg.sequence,Response::arrived,leg.target,false}),"Stuck contact");
  check(cycle.accept({leg.sequence,Response::arrived,leg.target,true}),"Release failed");
 }
 const auto mean=cycle.reading();
 check(mean&&std::abs(mean->position[2]-1.505)<1e-8,"Coarse sample included");
 check(cycle.retained().size()==2&&cycle.coarse().has_value(),"Missing raw contacts");
}
}
