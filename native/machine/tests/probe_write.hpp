#pragma once
#include <smoothie_control/probe_write.hpp>
namespace {
template<typename Check> void write_tests(Check check){
 using namespace smoothie_control::probe;
 WorkObservation before{{1,2,3,4,5,6,"fixture"},100,2,true,true,true,true,OffsetBank{}};
 const std::string modal="[GC:G0 G55 G17 G21 G90 G94 M0 M5 M9 T0 F120.0000 S0.0000]";
 std::vector<std::string> dump={"[current WCS: G55]"};
 for(const std::string key:{"G54","G55","G56","G57","G58","G59","G59.1","G59.2","G59.3","G28","G30","G92","Tool Offset"})
  dump.push_back("["+key+":0.0000,0.0000,0.0000]");
 dump.push_back("[PRB:24.0000,-8.0000,2.0000:1]");
 auto frame=before;
 check(read_work_frame(frame,modal,dump)&&frame.active==2&&frame.bank==before.bank&&frame.owner.tool==4,"V2 work frame");
 for(const auto mode:{"G0","G1","G2","G3"}){
  auto valid=modal;
  valid.replace(4,2,mode);
  check(read_work_frame(frame,valid,dump),"Rejected a valid motion group");
 }
 for(const auto mode:{"G-1","G4","G38.2","G1e0","G01","G1.0","G"}){
  auto invalid=modal;
  invalid.replace(4,2,mode);
  check(!read_work_frame(frame,invalid,dump)&&!frame.bank&&!frame.active,"Invalid motion group retained offsets");
 }
 for(unsigned slot=6;slot<9;++slot){
  auto extended=dump;
  extended[slot+1]="[G59."+std::to_string(slot-5)+":1,2,-3]";
  check(read_work_frame(frame,modal,extended)&&frame.bank&&(*frame.bank)[slot]==Point{1,2,-3},"Extended offset omitted");
 }
 for(auto mode:{"G21","G90","M5","G55"}){
  auto invalid=modal;
  invalid[modal.find(mode)+1]='1';
  check(!read_work_frame(frame,invalid,dump)&&!frame.bank,"Unsafe modal response");
 }
 for(unsigned i=0;i<dump.size();i++){
  auto truncated=dump;
  truncated.erase(truncated.begin()+i);
  check(!read_work_frame(frame,modal,truncated)&&!frame.bank,"Incomplete work register response");
 }
 dump[13]="[Tool Offset:0,0,-0.01]";
 check(!read_work_frame(frame,modal,dump),"Unaccounted tool compensation");
 Techniques t;
 smoothie_control::probe::Measurement m;
 m.origin[0]=160;m.origin[1]=100;
 m.metrics.push_back({"X",160,false});
 for(auto field:{&Identity::session,&Identity::epoch,&Identity::configuration,
                 &Identity::tool,&Identity::calibration,&Identity::run}){
  auto incomplete=before;
  incomplete.owner.*field=0;
  WorkWrite denied;
  check(!incomplete.complete()&&!denied.prepare(incomplete,1,m,t),"Unknown identity accepted");
 }
 for(unsigned slot=6;slot<9;++slot){
  WorkWrite guard;
  check(!guard.prepare(before,slot+1,m,t),"Extended system cannot be targeted");
  check(guard.prepare(before,1,m,t),"Guarded write");
  auto now=before;
  ++now.observed_at;
  (*now.bank)[slot][0]=.0001;
  auto pending=guard;
  check(!pending.issue(now).ok,"Extended offset changed before Apply");
  now.bank=before.bank;
  check(guard.issue(now).ok,"Guarded issuance");
  ++now.observed_at;
  now.bank=guard.expected();
  (*now.bank)[slot][1]=.0001;
  check(guard.verify(now)==WriteState::conflict,"Extended offset changed after Apply");
 }
 for(unsigned system=1;system<=6;system++){
  WorkWrite w;
  check(w.prepare(before,system,m,t),"Work proposal");
  auto now=before;
  ++now.observed_at;
  auto stale=w;
  check(!stale.issue(before).ok&&!stale.issue(now).ok,"Stale issuance");
  auto wrong=now;
  wrong.owner.tool++;
  auto changed=w;
  check(!changed.issue(wrong).ok,"Changed tool");
  const auto receipt=w.issue(now);
  check(receipt.ok&&receipt.value=="G10 L2 P"+std::to_string(system)+" X160 Y100\n","Incorrect destination");
  check(!w.issue(now).ok&&w.verify(now)==WriteState::awaiting_readback,"Repeated write or stale verification");
  ++now.observed_at;
  auto unchanged=w;
  check(unchanged.verify(now)==WriteState::unchanged,"No change mistaken for success");
  now.bank=w.expected();
  auto partial=w;
  auto unexpected=now;
  (*unexpected.bank)[system%6][2]=.0001;
  auto same_slot=w;
  auto extra=now;
  (*extra.bank)[system-1][2]=-.0001;
  check(same_slot.verify(extra)==WriteState::conflict,"Unaddressed axis drift");
  check(partial.verify(unexpected)==WriteState::conflict,"Untouched register changed");
  check(w.verify(now)==WriteState::verified,"Work readback");
 }
 WorkWrite refused;
 t.measure_only=true;
 check(!refused.prepare(before,1,m,t),"Measure only");
 t.measure_only=false;t.tolerance_check=true;
 check(!refused.prepare(before,1,m,t),"Outside tolerance");
}
}
