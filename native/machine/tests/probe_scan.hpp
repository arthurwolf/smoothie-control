#pragma once
#include <smoothie_control/probe_scan.hpp>
namespace {
template<typename Check> void scan_tests(Check check){
 using namespace smoothie_control::probe;
 using P=ScanPhase;
 using E=ScanEvent;
 ScanSetup s;
 s.start={100,100,10};s.minimum={0,0,-30};s.maximum={200,200,30};
 s.dimensions.ball=1;s.margin=.25;s.shank_radius=.5;
 s.depth=3;s.top_search=12;s.wall_search=13;s.clearance=3;
 Scan unsafe;
 check(!unsafe.start(s),"Unqualified stock scan");
 s.solid_stock=s.swept_area_clear=s.sample_supported=true;
 for(auto task:{Routine::box_centre,Routine::stock_envelope,Routine::outside_width}){
  s.routine=task;
  s.dimensions.across=1;
  Scan scan;
  check(scan.start(s),"Stock setup rejected");
  const double limits[]={17,24,12,35};
  for(unsigned n=0;n<100&&scan.leg().phase!=P::complete;n++){
   const auto leg=scan.leg();
   check(!scan.result(),"Partial stock result");
   auto point=leg.target;
   const unsigned axis=task==Routine::outside_width?1:leg.side/2;
   const double edge=limits[leg.side];
   E event=E::arrived;
   if(leg.phase==P::top||leg.phase==P::sample){
    if(leg.interval*10<edge){
     point[2]=1;event=E::contact;
    }else{
     auto ambiguous=scan;
     check(!ambiguous.observe(E::arrived,point,true),"Ordinary completion established an edge");
     event=E::clear;
    }
   }
   if(leg.phase==P::wall){
    auto missing=scan;
    check(!missing.observe(E::clear,point,true)&&!missing.result(),"Wall miss accepted");
    point[axis]=100+(leg.side%2?1:-1)*(edge+1);
    event=E::contact;
   }
   check(scan.observe(event,point,event!=E::contact),"Stock scan failed");
   if(leg.phase==P::sample){
    const auto& samples=scan.samples();
    check(samples.size()==leg.side*2+(event==E::contact?1:2)&&samples.back().position==point&&
          samples.back().hit==(event==E::contact),"Lost top/clear bracket or retained intermediate hits");
    check(scan.contacts().size()==1+leg.side,"Top scan changed measurement inputs");
   }
  }
  const auto result=scan.result();
  check(result.has_value(),"No stock result");
  if(!result)continue;
  check(result->origin[1]==(task==Routine::outside_width?103.5:111.5),"Wrong stock Y");
  if(task!=Routine::outside_width)check(result->origin[0]==103.5,"Wrong stock X");
  check(result->origin[2].has_value()==(task==Routine::stock_envelope),"Wrong stock Z policy");
 }
}
}
