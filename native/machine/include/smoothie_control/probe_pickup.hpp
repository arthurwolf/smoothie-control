#pragma once
#include <smoothie_control/probe_write.hpp>
#include <cmath>

namespace smoothie_control::probe {
// Only the simulated mill_atc_300 six-fork profile can supply this
// evidence. The port verifies the physical model separately from G-code.
struct RackReading {
 std::string identity;
 bool occupied=false,clamped=false,selected=false;
};
class Pickup {
 struct Step { Point at; bool loaded,closed,selected; const char* title; const char* wire; };
 static constexpr Step steps[]={
  {{0,0,0},false,true,false,"Approach T1","G53 G0 X40 Y285\n"},
  {{40,285,0},false,true,false,"Open drawbar","M64\n"},
  {{40,285,0},false,false,false,"Select T1","M6 T1\n"},
  {{40,285,0},false,false,true,"Lower socket","G53 G0 Z-52\n"},
  {{40,285,-52},false,false,true,"Clamp T1","M65\n"},
  {{40,285,-52},true,true,true,"Leave fork","G53 G0 Y240\n"},
  {{40,240,-52},true,true,true,"Raise probe","G53 G0 Z0\n"},
  {{40,240,0},true,true,true,"Probe fitted",""}
 };
 std::string identity_;
 unsigned index_=0;
 bool failed_=false,started_=false;
 U32 session_=0,number_=0;
 unsigned active_=0;
 std::uint64_t deadline_=0;
 std::optional<OffsetBank> bank_;
public:
 bool occupied()const{return number_!=0;}
 bool moving()const{return occupied()&&started_&&!failed_&&index_+1<std::size(steps);}
 bool reviewed()const{return occupied()&&!started_&&!failed_;}
 bool matches(const ProbeSelection& s)const{return occupied()&&number_==s.run&&session_==s.session;}
 void interrupt(){if(occupied())failed_=true;}
 bool at_step(const RackReading& sensor,Point position,std::uint64_t now)const{
  const auto& expected=steps[index_];
  if(failed_||now>deadline_||sensor.identity!=identity_||sensor.occupied!=expected.loaded||
     sensor.clamped!=expected.closed||sensor.selected!=expected.selected)return false;
  for(unsigned i=0;i<3;i++)if(!(std::abs(position[i]-expected.at[i])<=.01))return false;
  return true;
 }
 bool accept(const RackReading& sensor,Point position,const WorkObservation& frame){
  if(!frame.bank||!frame.absolute_mm||!frame.uncompensated||!frame.active||sensor.identity.empty())return false;
  if(!occupied()){
   identity_=sensor.identity;active_=frame.active;bank_=frame.bank;
   number_=frame.owner.run;session_=frame.owner.session;deadline_=frame.observed_at+300000;
  }else{
   if(failed_||frame.active!=active_||frame.bank!=bank_||frame.owner.session!=session_||frame.owner.run!=number_)return false;
   if(started_){if(!moving())return false;++index_;}
   started_=true;
  }
  return at_step(sensor,position,frame.observed_at);
 }
 const char* wire()const{return moving()?steps[index_].wire:"";}
 bool dwell()const{return moving()&&(index_==1||index_==4);}
 ProbeProgress progress(bool cutter=false)const{
  ProbeProgress p;p.run=number_;p.session=session_;p.routine="fit_probe";
  p.stage=failed_?"Stopped":reviewed()?"Review":steps[index_].title;
  p.verified=!failed_&&!reviewed()&&!moving();
  if(p.verified&&cutter)p.stage="Cutter fitted";
  if(failed_)p.review="Check holder, fork and axes before moving";
  else if(reviewed()){
   p.review=cutter?"T1 end mill, 6 mm diameter, 36 mm projection. ":"T1 probe, 2 mm diameter. ";
   p.review+="Empty spindle at home. Pick up at X40 Y285 Z-52 mm. Exit at Y240 before lifting.";
  }
  else if(p.verified)p.review=cutter?"T1 cutter clamped. X40 Y240 Z0 mm":"T1 probe clamped. X40 Y240 Z0 mm";
  else p.review="Step "+std::to_string(index_+1)+"/7. Checking position and holder";
  return p;
 }
};
}
