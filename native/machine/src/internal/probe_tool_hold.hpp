#pragma once
#include <smoothie_control/probe_run.hpp>
#include <cmath>

namespace smoothie_control::machine_detail {
// Belongs to the service, not the current review or optional history.
// Clearing a report or reconnecting must not clear a broken-tool finding.
class ProbeToolHold {
 public:
 bool active() const{return slot_!=0;}
 bool accepts(const probe::Review& review) const{
  return !active()||(review.routine==probe::Routine::breakage_check&&
      review.before.owner.tool==slot_&&review.tool_reference==reference_&&
      review.before.owner.machine==machine_&&review.dimensions.datum==datum_&&
      review.dimensions.loss_limit<=limit_);
 }
 void completed(const probe::Review& review,const probe::Measurement& result){
  if(review.routine!=probe::Routine::breakage_check||!accepts(review)||
     !review.tool_reference||!result.length_loss)return;
  const auto loss=*result.length_loss;
  if(!std::isfinite(loss))return;
  if(loss>review.dimensions.loss_limit){
   slot_=review.before.owner.tool;
   machine_=review.before.owner.machine;
   datum_=review.dimensions.datum;
   reference_=*review.tool_reference;
   limit_=review.dimensions.loss_limit;
  }else if(!result.outside_limit&&std::abs(loss)<=review.dimensions.loss_limit){
   slot_=0;
  }
 }
 bool blocks(const MachineIntent& intent) const{
  if(!active())return false;
  using K=MachineIntent::Kind;
  switch(intent.kind){
   case K::job_start:case K::job_resume:case K::console_command:
   case K::move_absolute_xy:case K::probe_search:return true;
   case K::set_output:return intent.value!=0;
   default:return false;
  }
 }
 private:
 std::string machine_;
 probe::Point datum_{};
 unsigned slot_=0;
 double reference_=0,limit_=0;
};
}
