#pragma once
#include <smoothie_control/probe_path.hpp>
namespace {
template<typename Check> void path_tests(Check check){
 using namespace smoothie_control::probe;
 using R=Routine;
 Layout l;
 l.width=30;l.height=20;l.span=12;l.diameter=24;l.level=5;l.sweep=90;
 l.gap=4;l.step_x=10;l.step_y=12;l.angle=15;l.centre={20,30,4};
 Dimensions d;
 d.ball=1;d.reference_diameter=16;d.datum=l.centre;d.datum[2]=-10;
 unsigned fixed=0;
 for(const auto& item:catalogue){
  const auto task=item.routine;
  const auto path=targets(task,d,l);
  if(task==R::box_centre||task==R::outside_width||task==R::stock_envelope||
     task==R::hole_centre||task==R::bolt_circle||task==R::two_hole_alignment||task==R::feature_distance){
   check(!path.ok,"Adaptive method received fixed path");continue;
  }
  check(path.ok,item.title.data());
  check(path.value.size()==expected_contacts(task,d),"Incorrect target count");
  ++fixed;
  auto bad=l;
  bad.x_sign=0;
  check(!targets(task,d,bad).ok,"Invalid setup accepted");
  if(task==R::surface_map){
   check(path.value[4].surface[0]>path.value[0].surface[0],"Missing first row");
   check(path.value[9].surface[0]<path.value[5].surface[0],"Missing reversed row");
  }
  if(task==R::eccentricity)check(path.value[4].index_degrees==180,"Missing index change");
  if(task==R::directional_calibration)
   check(path.value[0].direction==Point{1,0,0},"Part rotation changed machine calibration axes");
  if(task==R::measure_tool_rack)check(path.value.back().tool==6,"Missing last tool");
  std::vector<Reading> contacts;
  for(const auto& target:path.value){
   auto p=target.surface;
   const double radius=task==R::tool_diameter?3:item.group=="setter"?0:1;
   for(unsigned i=0;i<3;i++)p[i]-=radius*target.direction[i];
   contacts.push_back({p,target.direction,target.tool,14.});
  }
  auto solved=solve(task,d,contacts);
  check(solved.ok,item.title.data());
 }
 check(fixed==34,"Missing fixed routine");
}
}
