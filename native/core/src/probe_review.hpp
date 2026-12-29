#pragma once
#include "internal.hpp"
#include <smoothie_control/probe.hpp>

namespace smoothie_control::detail::probe_review {
// Only display fields owned by the selected routine. Session state also
// holds edits for other operations, including previous work destinations.
inline std::string summary(const probe::Descriptor& spec,const Object& draft){
 const auto prefix="p_"+std::string(spec.key)+"_";
 auto n=[&](std::string_view key,double fallback){
  return number(field(draft,prefix+std::string(key)),fallback);
 };
 auto on=[&](const char* key,bool fallback=false){return boolean(field(draft,prefix+key),fallback);};
 auto fmt=[&](std::string_view key,double fallback){
  return format_number(n(key,fallback),3,true).value_or("Invalid");
 };
 std::string result(spec.title);
 auto line=[&](const std::string& value){result+="\n"+value;};
 using O=probe::Output;
 const auto across=n("across",0)==1?"Y":"X";
 const auto output=spec.output;
 if(output==O::measure||on("measure"))line("Measure only");
 else if(output==O::calibration)line("Calibration measurement only");
 else if(output==O::tool)line("Tool table unchanged");
 else{
  const auto axes=output==O::x?"X":output==O::y?"Y":output==O::z?"Z":output==O::xy?"XY":output==O::xyz?"XYZ":across;
  line("Review G"+fmt("system",54)+" "+axes+" before applying");
 }
 auto keys=spec.fields;
 while(!keys.empty()){
  const auto stop=keys.find(' ');
  const auto key=keys.substr(0,stop);
  keys.remove_prefix(stop==keys.npos?keys.size():stop+1);
  if(key=="clockwise"){line(on("clockwise")?"Clockwise":"Counterclockwise");continue;}
  if(key=="across"){line(std::string("Across ")+across);continue;}
  if(key=="side"){
   const auto side=n(key,0);
   std::string approach="Approach";
   if(spec.routine!=probe::Routine::y_edge)approach+=side==1||side==3?" X-":" X+";
   if(spec.routine!=probe::Routine::x_edge)approach+=(spec.routine==probe::Routine::y_edge?side==1:side>=2)?" Y-":" Y+";
   line(approach);continue;
  }
  std::string label(key);
  std::replace(label.begin(),label.end(),'_',' ');
  label[0]=char(label[0]-'a'+'A');
  const bool degrees=key=="angle"||key=="corner_angle"||key=="first_angle"||key=="sweep";
  const bool count=key=="bolts"||key=="samples"||key=="grid"||key=="rack_start"||key=="rack_end"||key=="tool";
  double initial=probe::nominal_value(key,10);
  if(key=="x_spot"||key=="y_spot"||key=="angle"||key.substr(0,5)=="datum")initial=0;
  if(key=="tool"||key=="rack_start")initial=1;
  if(key=="rack_end"||key=="bolts")initial=6;
  if(key=="samples"||key=="first_angle")initial=8;
  if(key=="grid")initial=5;
  if(key=="bore_size")initial=20;
  if(key=="pitch")initial=24;
  if(key=="hole")initial=9;
  if(key=="plate")initial=3;
  if(key=="tip_correction")initial=0;
  if(key=="loss_limit")initial=spec.routine==probe::Routine::breakage_check?1:.05;
  line(label+" "+fmt(key,initial)+(count?"":degrees?"°":" mm"));
 }
 if(spec.group!="setter"&&spec.routine!=probe::Routine::z_plate)line("Ball radius "+fmt("ball",1)+" mm");
 line("Search "+fmt("travel",15)+" mm at "+fmt("feed",60)+" mm/min");
 line("Retract "+fmt("retract",2)+" mm");
 line("Clearance Z "+fmt("safe_z",0)+" mm");
 const auto shape=spec.preview;
 if(shape!="setter"&&shape!="rack"&&shape!="surface"&&shape!="plate"&&shape!="step"&&
    shape!="grid"&&shape!="plane"&&shape!="sphere")line("Depth "+fmt("depth",4)+" mm");
 line("Start uncertainty ±"+fmt("error",3)+" mm");
 if(on("progressive",true))line("Progressive search");
 if(on("protected",true))line("Protected positioning");
 if(on("double")||n("reads",1)>1){
  line((on("double")?"Double touch, ":"")+fmt("reads",1)+" retained at "+fmt("slow",30)+" mm/min");
  line("Max spread "+fmt("spread",.02)+" mm");
 }
 if(on("check")){
  const auto primary=probe::primary_quantity(spec.routine);
  line(std::string(primary.name)+" target "+fmt("target",0)+" ±"+fmt("tolerance",.05)+(primary.degrees?"°":" mm"));
 }
 line(on("history",true)?"Save to history":"History off");
 return result;
}
}
