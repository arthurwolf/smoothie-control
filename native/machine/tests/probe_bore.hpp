#pragma once
#include <smoothie_control/probe_bore.hpp>
namespace {
template<typename Check> void bore_tests(Check check){
 using namespace smoothie_control::probe;
 using B=BorePhase;
 BoreSetup s;
 s.start={50,50,5};s.minimum={0,0,-20};s.maximum={100,100,10};
 s.surface_z=0;s.depth=4;s.floor_z=-10;
 s.shank_radius=.5;s.dimensions.ball=1;s.margin=.2;s.runout=.01;
 s.centre_error=3;s.bore_min=16;s.bore_max=24;s.search=15;s.feed=s.feed_limit=180;
 s.entry_verified=true;
 for(unsigned failure=0;failure<5;failure++){
  auto bad=s;
  if(failure==0)bad.floor_z=-5;
  if(failure==1)bad.centre_error=7;
  if(failure==2)bad.entry_verified=false;
  if(failure==3)bad.search=8;
  if(failure==4)bad.shank_radius=1;
  Bore rejected;
  check(!rejected.start(bad),"Unsafe bore accepted");
 }
 // The permitted 3 mm entry error makes each of these individual
 // contacts possible. Fitting the complete section must still stop here.
 for(double radius:{6.,12.}){
  Bore wrong;
  check(wrong.start(s),"Size test setup");
  unsigned touches=0;
  bool failed=false;
  for(unsigned n=0;n<12&&!failed;n++){
   const auto leg=wrong.leg();
   auto point=leg.target;
   if(leg.phase==B::search){
    const auto axis=leg.pair_index/2%2;
    point[axis]=s.start[axis]+(leg.pair_index%2?-radius:radius);
    check(wrong.hit(point),"Individual stroke should fit entry uncertainty");
    ++touches;
   }else failed=!wrong.arrive(point,true);
  }
  check(failed&&touches==4&&!wrong.result(),"Out-of-range bore allowed another stroke");
 }
 // Each individual bore fits the entry margin. The second bore can
 // disprove the pattern even before a third transfer can be attempted.
 for(auto task:{Routine::two_hole_alignment,Routine::feature_distance,Routine::bolt_circle})
 for(bool clockwise:{false,true})for(unsigned fault=0;fault<3;fault++){
  auto pattern=s;
  pattern.routine=task;pattern.dimensions.clockwise=clockwise;
  pattern.pitch=24;pattern.pitch_error=.1;pattern.angle=359.75;pattern.angle_error=1;
  pattern.centre_error=1;pattern.bore_min=8.9;pattern.bore_max=9.1;
  Bore cycle;
  check(cycle.start(pattern),"Pattern test entry refused");
  auto point=pattern.start;
  for(unsigned k=0;k<32&&cycle.leg().hole<2&&cycle.leg().phase!=B::failed;k++){
   const auto leg=cycle.leg();
   if(leg.phase!=B::search){
    point=leg.target;
    cycle.arrive(point,true);
    continue;
   }
   const double angle=((fault==2?3.:.25)+(clockwise?-360.:360.)*leg.hole/cycle.hole_count())*std::acos(-1.)/180.;
   const double pitch=fault==1?25.:24.08;
   const Point centre={50.1+pitch*.5*std::cos(angle),50.1+pitch*.5*std::sin(angle),-4};
   const unsigned axis=leg.pair_index/2;
   const double delta=point[1-axis]-centre[1-axis];
   point[axis]=centre[axis]+(leg.pair_index%2?-1:1)*std::sqrt(3.5*3.5-delta*delta);
   check(cycle.hit(point),"Pattern contact outside single-hole bounds");
  }
  check(cycle.contacts().size()==8,"Pattern did not measure two complete bores");
  check(fault?cycle.leg().phase==B::failed&&cycle.leg().hole==1&&!cycle.result():
              cycle.leg().hole==2,"Pitch or rotation check failed");
 }
 for(auto task:{Routine::hole_centre,Routine::two_hole_alignment,Routine::feature_distance,Routine::bolt_circle}){
  s.routine=task;
  if(task!=Routine::hole_centre){
   s.pitch=24;s.angle=8;s.angle_error=1;s.pitch_error=.1;
   s.centre_error=1;s.bore_min=8.9;s.bore_max=9.1;
  }
  Bore cycle;
  check(cycle.start(s),"Entry rejected");
  auto point=s.start;
  const bool single=task==Routine::hole_centre;
  const unsigned n=single?1:task==Routine::bolt_circle?6:2;
  for(unsigned k=0;k<100&&cycle.leg().phase!=B::complete;k++){
   const auto leg=cycle.leg();
   if(leg.phase==B::search){
    auto lost=cycle;
    check(!lost.arrive(leg.target,true)&&!lost.result(),"Missing bore hit accepted");
    const double a=(8.+360.*leg.hole/n)*std::acos(-1.)/180.;
    const Point c=single?Point{52,48,-4}:Point{50.5+12*std::cos(a),49.5+12*std::sin(a),-4};
    const unsigned i=leg.pair_index/2%2;
    const double r=single?9:3.5,delta=point[1-i]-c[1-i];
    point[i]=c[i]+(leg.pair_index%2?-1:1)*std::sqrt(r*r-delta*delta);
    check(cycle.hit(point),"Bore contact rejected");
   }else{
    point=leg.target;
    check(cycle.arrive(point,true),"Bore transfer rejected");
   }
  }
  const auto answer=cycle.result();
  check(answer.has_value(),"Missing bore result");
  if(answer&&task!=Routine::feature_distance){
   check(std::abs(answer->origin[0].value_or(0)-(single?52:50.5))<1e-6,"Off-centre X");
   check(std::abs(answer->origin[1].value_or(0)-(single?48:49.5))<1e-6,"Off-centre Y");
  }
 }
}
}
