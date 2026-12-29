#pragma once
#include <smoothie_control/probe_history.hpp>
namespace {
template<typename Check> void run_probe_tests(Check check){
 using namespace smoothie_control::probe;
 struct Fixture final:Clearance{
  bool enabled=true,planar=false;
  Stage blocked=Stage::draft;
  bool approves(const Identity& id,Point from,const Command& to) const override{
   return enabled&&to.stage!=blocked&&id.tool==4&&(planar||(to.target[0]==from[0]&&to.target[1]==from[1]));
  }
 } fixture;
 Review s;
 s.routine=Routine::z_plate;s.start={0,0,10};s.dimensions.plate=3;
 s.safe_z=10;s.stand_off=5;s.maximum_error=1;s.margin=.2;
 s.before={{1,2,3,4,5,6,"fixture"},100,1,true,true,true,true,OffsetBank{}};
 s.system=2;s.deadline=300;
 auto& c=s.contact;
 c.minimum={-30,-30,-30};c.maximum={30,30,30};
 c.feed=60;c.feed_limit=180;c.travel=10;c.retract=2;c.techniques.progressive=false;
 smoothie_control::probe::History history;
 Run cycle;
 check(!history.save(cycle,100)&&!history.distance(s.before.owner,0,1),"Incomplete record");
 {
  auto missing=s;
  missing.contact.techniques.measure_only=true;
  missing.before.bank.reset();
  Run guard;
  check(!guard.review(missing,fixture),"Measure only bypassed missing work bank");
 }
 for(auto blocked:{Stage::descend,Stage::lift,Stage::search}){
  auto restricted=fixture;
  restricted.blocked=blocked;
  Run guard;
  check(!guard.review(s,restricted),"Review passed a blocked approach or return");
 }
 check(cycle.review(s,fixture),"Plate review");
 const auto review_text=cycle.progress(s.start).review;
 check(review_text.find("Z -5 to 10")!=std::string::npos&&review_text.find("Search Z-")!=std::string::npos,
       "Plate review omitted the full downward range");
 Observation o;
 o.work=s.before;o.work.observed_at++;o.position=s.start;
 o.input_open=o.homed=o.interlocked=o.spindle_off=o.laser_off=o.selected_input=o.tool_seated=true;
 o.response=Response::arrived;
 auto unsafe=o;unsafe.spindle_off=false;
 auto refused=cycle;
 check(!refused.start(unsafe,fixture),"Spindle on");
 check(cycle.start(o,fixture),"Plate start");
 for(auto stage:{Stage::descend,Stage::search,Stage::withdraw,Stage::return_anchor,Stage::lift}){
  auto cmd=cycle.command();
  check(cmd.stage==stage,"Plate motion order");
  const auto display=cycle.progress(o.position);
  check(display.session==1&&display.position[2]==o.position[2]&&display.destination[2]==cmd.target[2],"Observed and target confused");
  const auto pending=cycle.progress({});
  auto midway=o.position;
  midway[2]=(midway[2]+cmd.target[2])/2;
  const auto moving=cycle.progress(midway);
  check(moving.leg_start==display.position&&moving.position[2]==midway[2]&&
        moving.destination==display.destination,"Live travel displaced the start of the leg");
  check(pending.position.empty()&&pending.leg_start==display.position&&pending.review.find("Last ")==0,
        "Leg start lost or presented as a fresh position");
  o.sequence=cmd.sequence;o.work.observed_at++;o.position=cmd.target;
  o.response=Response::arrived;o.input_open=true;o.contact.reset();
  if(stage==Stage::search){
   o.response=Response::hit;o.input_open=false;o.position={0,0,0};o.contact=o.position;
  }
  auto stopped=cycle;
  check(stopped.stop()&&!stopped.advance(o,fixture)&&!stopped.apply(o.work).ok,"Stopped plate accepted");
  auto stale=cycle;
  auto delayed=o;delayed.work.owner.epoch++;
  check(!stale.advance(delayed,fixture)&&!stale.result(),"Previous connection");
  auto missing=cycle,changed=cycle;
  auto incomplete=o,edited=o;
  incomplete.work.bank.reset();
  (*edited.work.bank)[5][0]+=1;
  check(!missing.advance(incomplete,fixture)&&!missing.result()&&!missing.apply(o.work).ok,"Offset report disappeared");
  check(!changed.advance(edited,fixture)&&!changed.result()&&!changed.apply(o.work).ok,"Unrelated work offset changed");
  if(stage!=Stage::lift){
   auto blocked=cycle;
   fixture.enabled=false;
   check(!blocked.advance(o,fixture)&&!blocked.result(),"Clearance revoked");
   fixture.enabled=true;
  }
  check(!cycle.result()&&cycle.advance(o,fixture),"Plate leg");
 }
 check(cycle.result()&&cycle.result()->origin[2]==-3&&cycle.samples().size()==1,"Released plate");
 o.work.observed_at++;
 check(history.save(cycle,200)&&!history.save(cycle,201),"Repeated record");
 const auto pending_history=history;
 const auto write=cycle.apply(o.work);
 check(write.ok&&write.value=="G10 L2 P2 Z-3\n","Plate write");
 o.work.bank=cycle.proposal().expected();o.work.observed_at++;
 check(cycle.readback(o.work)==WriteState::verified,"Plate verification");

 check(history.reconcile(cycle)&&history.records().front().outcome==WriteState::verified,"History lost write receipt");
 check(pending_history.records().front().outcome==WriteState::review&&
       history.records().front().evidence==pending_history.records().front().evidence,
       "Write reconciliation mutated a prior snapshot or copied readings");
 check(history.reports().front().system==1&&history.reports().front().report.find("Offsets verified · Target G55")==0,"Missing write destination");
 check(history.reports().front().report.find("Touch 1 X0 Y0 Z0 mm")!=std::string::npos,"Missing raw plate contact");
 fixture.planar=true;
 s.shaft_radius=.5;s.dimensions.ball=1;s.dimensions.plate=0;
 c.travel=15;c.qualified_clear=true;c.techniques.double_touch=true;
 s.deadline=3000;
 for(bool stock:{true,false}){
  s.before.owner.run++;
  s.routine=stock?Routine::box_centre:Routine::hole_centre;
  if(stock){
   auto& g=s.scan.emplace();
   g.solid_stock=g.swept_area_clear=true;
   g.extent=20;g.top_search=12;g.wall_search=13;g.clearance=3;g.depth=3;
  }else{
   s.scan.reset();
   auto& g=s.bore.emplace();
   g.bore_min=16;g.bore_max=24;g.centre_error=1;
   g.entry_verified=true;g.depth=4;g.floor_z=-10;g.search=15;
  }
  Run adaptive;
  o.work=s.before;o.work.observed_at++;o.sequence=0;o.position=s.start;
  check(adaptive.review(s,fixture)&&adaptive.start(o,fixture),"Adaptive review");
  for(unsigned n=0;n<200&&!adaptive.result();n++){
   auto cmd=adaptive.command();
   auto previous=o.position;
   o.position=cmd.target;o.sequence=cmd.sequence;o.work.observed_at++;
   o.response=Response::arrived;o.input_open=true;o.contact.reset();
   if(cmd.stage==Stage::search){
    if(cmd.sample&&(std::abs(previous[0])>15||std::abs(previous[1])>15)){
     o.response=Response::clear;
    }else{
     for(unsigned i=0;i<3;i++){
      if(previous[i]==cmd.target[i])continue;
      double sign=cmd.target[i]>previous[i]?1:-1;
      o.position[i]=i==2?1:sign*(stock?-16:9);
     }
     o.response=Response::hit;o.input_open=false;o.contact=o.position;
    }
   }
   check(adaptive.advance(o,fixture),"Adaptive motion");
  }
  check(adaptive.result()&&adaptive.result()->origin[0]==0&&adaptive.result()->origin[1]==0,
        "Incorrect adaptive centre");
  check(adaptive.samples().size()==(stock?18:12),"Adaptive raw contacts");
  check(history.save(adaptive,stock?300:400),"Adaptive history");
  const auto preview=adaptive.progress(o.position);
  check(preview.scan_samples.size()==(stock?32u:0u),"Missing scan brackets or leaked stock data");
  for(std::size_t i=0;i+7<preview.scan_samples.size();i+=8){
   const auto& samples=preview.scan_samples;
   check(samples[i+3]==1&&samples[i+7]==0&&samples[i+2]==1&&samples[i+6]<0,
         "Clear endpoint collapsed into a top hit");
   check(std::hypot(samples[i],samples[i+1])==10&&std::hypot(samples[i+4],samples[i+5])==20,
         "Preview used withdrawal coordinates");
  }
  check(preview.verified&&preview.contacts.size()==adaptive.contacts().size()*6,"Result preview");
 }
 check(history.records().size()==3&&history.points().size()==2,"Point eligibility");
 check(history.distance(s.before.owner,0,1)==0&&!history.distance(s.before.owner,1,1),"Distinct stationary points");
 auto changed=s.before.owner;changed.calibration++;
 check(!history.distance(changed,0,1),"Incompatible calibration");
 for(unsigned i=0;i<41;i++){
  Run plate;
  s.routine=Routine::z_plate;s.bore.reset();s.before.owner.run++;
  s.contact.techniques.double_touch=false;
  o.work=s.before;o.work.observed_at++;o.sequence=0;o.position=s.start;
  check(plate.review(s,fixture)&&plate.start(o,fixture),"History cycle start");
  for(unsigned j=0;j<10&&!plate.result();j++){
   const auto cmd=plate.command();
   o.position=cmd.target;o.sequence=cmd.sequence;o.work.observed_at++;
   o.response=Response::arrived;o.input_open=true;o.contact.reset();
   if(cmd.stage==Stage::search){
    o.position={0,0,0};o.contact=o.position;o.response=Response::hit;o.input_open=false;
   }
   check(plate.advance(o,fixture),"History cycle");
  }
  check(history.save(plate,500+i),"Retain result");
 }
 const auto reports=history.reports();
 check(reports.size()==42&&reports.front().timestamp==540&&reports.back().x&&reports.back().y&&
       reports.back().report.empty(),"Evicted reports lost eligible XY points");
 check(history.records().size()==40&&history.records().front().key.timestamp==501&&history.points().size()==2,"Independent history bounds");
}
}
