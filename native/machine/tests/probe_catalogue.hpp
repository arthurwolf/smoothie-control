#pragma once
#include <smoothie_control/probe_session.hpp>
#include "../../core/include/smoothie_control/probe_settings.hpp"
#include "../../core/include/smoothie_control/probe_archive.hpp"
#include <cmath>
#include <iostream>

namespace {
template<class Check>void probe_catalogue_test(Check check){
 using namespace smoothie_control::probe;
 using R=Routine;
 namespace prefs=smoothie_control::probe_settings;
 prefs::Values saved;
 for(const auto& item:catalogue)saved["p_"+std::string(item.key)]=prefs::Values{
  {"double",true},{"measure",false},{"target",-9.25},{"slow",30},{"reads",5},{"spread",.02}};
 const auto encoded=prefs::encode("machine-1/tool-2",saved);
 check(encoded&&encoded->size()<4096,"Bounded panel settings");
 const auto decoded=prefs::decode("machine-1/tool-2",*encoded);
 check(decoded&&decoded->size()==41&&prefs::encode("machine-1/tool-2",*decoded)==encoded,"Panel preference round trip");
 check(!prefs::decode("machine-1/tool-3",*encoded),"Cross-tool preferences");
 auto broken=*encoded;
 broken.front()=2;
 check(!prefs::decode("machine-1/tool-2",broken),"Future panel format");
 broken=*encoded;
 broken.pop_back();
 check(!prefs::decode("machine-1/tool-2",broken),"Truncated panel format");
 saved["p_z_plate"]=prefs::Values{{"run",2}};
 check(!prefs::encode("machine-1/tool-2",saved),"Persisted run");
 namespace archive=smoothie_control::probe_archive;
 {
  smoothie_control::ProbeRecord row{"hole_centre","mill",1,1,1,1,2,1,1,1234567890123ULL,"Measured",-2.85,4.125};
  archive::Rows earlier(40,row),current(40,row);
  for(unsigned i=0;i<40;i++){
   earlier[i].run=i+1;current[i].run=i+41;
   current[i].x.reset();current[i].y.reset();
  }
  auto points=archive::retain(earlier,current);
  check(points.size()==40&&points[0].report.empty()&&points[0].x==row.x,"Lost earlier XY");
  current.insert(current.end(),points.begin(),points.end());
  auto bytes=archive::encode("mill",current);
  check(bytes.has_value(),"Full history rejected");
  if(bytes){
   auto restored=archive::decode("mill",*bytes);
   check(restored&&archive::projection(*restored)==archive::projection(current),"History round trip");
   check(!archive::decode("other",*bytes),"Foreign archive");
   bytes->pop_back();
   check(!archive::decode("mill",*bytes),"Truncated archive");
  }
  current.back().report="Extra";
  check(!archive::encode("mill",current),"Retained too many reports");
  row.y.reset();
  check(!archive::encode("mill",{row}),"Incomplete XY pair");
 }
 struct Fixture final:Clearance{
  bool approves(const Identity&,Point, const Command& cmd)const override{
   return cmd.feed>0&&cmd.feed<=180;
  }
 } fixture;
 // Ideal contacts at the nominal stand-off exercise the whole lifecycle.
 // Independent displaced geometry and solver fixtures cover actual dimensions.
 for(const auto& item:catalogue)for(bool repeated:{false,true}){
  Context h;
  h.minimum={-150,-150,-150};h.maximum={150,150,150};
  h.feed_limit=180;h.margin=.2;h.shaft_radius=.4;h.ball=1;h.scan_extent=50;
  h.deadline=30000;h.floor_z=-30;h.pad_diameter=8;h.tool_reference=42;
  h.setter=item.group=="setter";h.lateral=h.exchange=h.indexable=true;
  h.qualified_clear=h.solid_stock=h.swept_clear=h.entry_verified=true;
  if(h.setter)h.reference[2]=-42;
  auto& o=h.observed;
  o.work={{1,1,1,1,1,1,"fixture"},10,1,true,true,true,true,OffsetBank{}};
  o.homed=o.input_open=o.interlocked=o.spindle_off=o.laser_off=o.tool_seated=o.selected_input=true;
  o.position={0,0,10};o.response=Response::arrived;
  smoothie_control::ProbeSelection input;
  input.routine=item.key;input.session=1;
  input.values={{"safe_z",10},{"error",2.3},{"reads",repeated?2.:1.}};
  if(item.routine==R::tool_length||item.routine==R::length_compensation)input.values["tool_length"]=42;
  input.options={{"double",repeated},{"progressive",repeated},{"measure",true},{"uncertainty",repeated}};
  Session session;
  const auto require=[&](bool ok,const char* why){
   if(!ok)std::cerr<<item.key<<" double="<<repeated<<" sequence="<<o.sequence<<" "<<why<<"\n";
   check(ok,why);
  };
  auto invalid=input;
  if(item.routine==R::z_plate){
   auto calibrated=h;
   calibrated.vertical_correction=1.5;
   require(!recipe(input,calibrated).ok,"Unconfirmed plate correction accepted");
   auto adjusted=input;
   adjusted.values["tip_correction"]=1.5;
   const auto planned=recipe(adjusted,calibrated);
   require(planned.ok&&planned.value.safe_z==11.5,"Plate lift did not clear the corrected tip");
  }
  if(item.routine==R::directional_calibration){
   auto shifted=h;
   shifted.reference={1,-1,0};
   const auto planned=recipe(input,shifted);
   require(planned.ok&&planned.value.layout.centre[0]==1&&planned.value.layout.centre[1]==-1,
           "Directional rays missed the calibrated centre");
   shifted.reference[0]=3;
   require(!session.review(input,shifted,fixture)&&!session.occupied(),"Remote ring centre accepted");
  }
  if(item.routine==R::length_compensation){
   auto unknown=h;
   unknown.tool_reference.reset();
   require(!session.review(input,unknown,fixture)&&!session.occupied(),"Unreferenced compensation offered");
  }
  invalid.values["safe_z"]=9;
  if(item.routine==R::z_plate)invalid.values["lift"]=9;
  require(!session.review(invalid,h,fixture)&&!session.occupied(),"Unsafe transfer plane accepted");
  require(session.review(input,h,fixture),"Catalogue review");
  const auto briefing=session.cycle().progress(o.position).review;
  require(briefing.find("Machine travel (mm)")!=std::string::npos&&briefing.find(" touches")!=std::string::npos,
          "Review missing machine bounds or maximum touches");
  input.run=1;o.work.observed_at++;
  auto edited=input;
  edited.values["safe_z"]=9;
  require(!session.start(edited,o,fixture),"Changed draft started");
  require(session.start(input,o,fixture),"Catalogue start");
  require(!session.discard(edited),"Discarded active run");
  const auto& cycle=session.cycle();
  const auto& review=cycle.reviewed();
  double remaining=0;
  auto previous=Stage::review;
  for(unsigned n=0;n<4096&&session.active();n++){
   auto cmd=cycle.command();
   const Point from=o.position;
   o.position=cmd.target;o.sequence=cmd.sequence;o.work.observed_at++;
   o.response=Response::arrived;o.input_open=true;o.contact.reset();
   if(cmd.stage==Stage::exchange||cmd.stage==Stage::index){
    auto stale=input;
    require(!session.confirms(stale),"Old Start accepted at checkpoint");
    stale.values["checkpoint"]=cycle.contacts().size()+1;
    require(!session.confirms(stale),"Wrong checkpoint accepted");
    stale.values["checkpoint"]=cycle.contacts().size();
    require(session.confirms(stale),"Current checkpoint rejected");
    auto wrong=session;
    require(!wrong.advance(h,fixture)&&!wrong.active()&&!wrong.cycle().result(),"Unverified change accepted");
   }
   if(cmd.stage==Stage::exchange){
    require(cycle.progress(o.position).review.find(" length 42 mm")!=std::string::npos,"Missing completed slot length");
    o.work.owner.tool=cmd.tool;
    for(const auto reference:{std::optional<double>{},std::optional<double>{45},std::optional<double>{39}}){
     auto invalid_tool=h;
     invalid_tool.tool_reference=reference;
     auto rejected=session;
     require(!rejected.advance(invalid_tool,fixture)&&!rejected.active()&&!rejected.cycle().result(),
             "Unqualified projection accepted at exchange");
    }
    h.tool_reference=cmd.tool%2?42.1:42.2;
   }else if(item.routine==R::measure_tool_rack){
    auto changed=h;
    changed.tool_reference=*h.tool_reference+.1;
    require(!session.still_qualified(changed),"Projection changed without exchange");
   }
   if(cmd.stage==Stage::index)o.index_degrees=cmd.index_degrees;
   if(cmd.stage==Stage::search){
    // Branch before each search, including later sides of a partial
    // measurement. A late report cannot undo Stop or loss of interlock.
    auto stopped=session;
    stopped.interrupt();
    require(!stopped.active()&&!stopped.advance(h,fixture)&&!stopped.cycle().result()&&
            stopped.history().records().empty(),"Stop retained a partial result");
    auto lost=session;
    auto unsafe=h;
    unsafe.observed.interlocked=false;
    require(!lost.advance(unsafe,fixture)&&!lost.active()&&!lost.cycle().result()&&
            !lost.apply(input,o.work).ok,"Interlock loss allowed an offset change");
    double distance=0;
    for(unsigned j=0;j<3;j++)distance=std::hypot(distance,cmd.target[j]-from[j]);
    require(distance>0,"Empty search");
    if(previous==Stage::withdraw)remaining=2;
    else if(previous!=Stage::search){
     remaining=review.stand_off;
     if(review.bore)remaining=item.routine==R::hole_centre?9:3.5;
     if(review.scan){
      const bool vertical=from[2]!=cmd.target[2];
      const double edge=std::max(std::abs(from[0]),std::abs(from[1]));
      remaining=vertical?(edge>15?100.:from[2]-1):edge-16;
     }
    }
    if(distance+1e-8<remaining){
     require(cmd.sample,"Required contact unreachable");
     o.response=Response::clear;remaining-=distance;
    }else{
     for(unsigned j=0;j<3;j++)o.position[j]=from[j]+(cmd.target[j]-from[j])*remaining/distance;
     o.response=Response::hit;o.input_open=false;o.contact=o.position;
    }
   }
   previous=cmd.stage;
   require(session.advance(h,fixture),"Catalogue advance");
  }
  require(cycle.result().has_value()&&!cycle.result()->metrics.empty(),"Missing catalogue result");
  const auto primary=primary_quantity(item.routine);
  const auto& measured=cycle.result()->metrics.front();
  const bool tool_length=item.routine==R::tool_length||item.routine==R::length_compensation||item.routine==R::measure_tool_rack;
  require((tool_length?measured.name=="T1 length":measured.name==primary.name)&&
          measured.degrees==primary.degrees,"Tolerance targets wrong quantity or units");
  require(cycle.contacts().size()==expected_contacts(item.routine,review.dimensions),"Wrong contact count");
  require(cycle.proposal().state()==WriteState::empty,"Measurement offered a write");
  require(session.history().records().size()==1,"Missing history record");
  const auto replay=session.history().reports();
  require(!replay.empty()&&replay.front().report.size()<=1024,"History display budget");
  require((replay.front().report.find("Max repeat spread")!=std::string::npos)==repeated,"Spread reporting");
  require((cycle.progress(o.position).review.find("Max repeat spread")!=std::string::npos)==repeated,"Result repeat spread");
  auto stale=edited;
  ++stale.run;
  require(!session.discard(stale),"Discarded unrelated run");
  require(session.discard(edited)&&!session.occupied(),"Discard did not release review");
 }
}
}
