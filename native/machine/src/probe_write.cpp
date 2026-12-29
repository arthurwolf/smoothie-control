#include <smoothie_control/probe_write.hpp>
#include "internal/protocol.hpp"
#include <cmath>

namespace smoothie_control::probe {
bool WorkObservation::complete() const{
 if(!observed_at||!bank||active<1||active>6||!absolute_mm||!uncompensated||!idle||
    !owner.session||!owner.epoch||!owner.configuration||!owner.tool||!owner.calibration||
    !owner.run||owner.machine.empty())return false;
 for(const auto& row:*bank)for(double v:row)if(!std::isfinite(v))return false;
 return true;
}
namespace {
bool same_offsets(const OffsetBank& a,const OffsetBank& b,double tolerance){
 for(unsigned i=0;i<a.size();i++)for(unsigned j=0;j<3;j++)
  if(!(std::abs(a[i][j]-b[i][j])<=tolerance))return false;
 return true;
}
}
bool read_work_frame(WorkObservation& frame,std::string_view modal,const std::vector<std::string>& verbose){
 frame.bank.reset();
 frame.absolute_mm=frame.uncompensated=false;
 frame.active=0;
 if(modal.size()>192||modal.size()<10||modal.substr(0,4)!="[GC:"||modal.back()!=']'||verbose.size()!=15)return false;
 std::array<std::string_view,12> fields{};
 modal=modal.substr(4,modal.size()-5);
 for(auto& field:fields){
  const auto separator=modal.find(' ');
  field=modal.substr(0,separator);
  if(field.empty()||((&field==&fields.back())!=(separator==modal.npos)))return false;
  modal.remove_prefix(std::min(modal.size(),field.size()+1));
 }
 const auto system=fields[1];
 // V2 reports the integer group-one motion code (G0 through G3).
 // A generic decimal parser would also admit G-1 or G38.2 here.
 const auto motion=fields[0];
 if(system.size()!=3||system.substr(0,2)!="G5"||system[2]<'4'||system[2]>'9'||
    motion.size()!=2||motion[0]!='G'||motion[1]<'0'||motion[1]>'3'||
    (fields[2]!="G17"&&fields[2]!="G18"&&fields[2]!="G19")||fields[3]!="G21"||
    fields[4]!="G90"||fields[5]!="G94"||fields[6]!="M0"||fields[7]!="M5"||fields[8]!="M9"||
    fields[9]!="T0"||fields[10].front()!='F'||fields[11].front()!='S'||
    !machine_detail::parse_decimal(fields[10].substr(1)).ok||!machine_detail::parse_decimal(fields[11].substr(1)).ok||
    verbose.front()!="[current WCS: "+std::string(system)+"]")return false;
 // Smoothieware v2 prints a literal T0 even with a tool fitted.
 constexpr std::string_view prefixes[]={"[G54:","[G55:","[G56:","[G57:","[G58:","[G59:",
   "[G59.1:","[G59.2:","[G59.3:","[G28:","[G30:","[G92:","[Tool Offset:","[PRB:"};
 OffsetBank offsets{};
 for(unsigned i=0;i<14;i++){
  std::string_view line=verbose[i+1];
  const auto prefix=prefixes[i];
  if(line.size()>128||line.size()<=prefix.size()||line.substr(0,prefix.size())!=prefix||line.back()!=']')return false;
  line.remove_prefix(prefix.size());
  line.remove_suffix(1);
  // A dump contains historical probe data. It cannot satisfy a touch.
  if(i==13){
   if(line.size()<3||line[line.size()-2]!=':'||(line.back()!='0'&&line.back()!='1'))return false;
   line.remove_suffix(2);
  }
  for(unsigned axis=0;axis<3;axis++){
   const auto split=line.find(',');
   if((axis==2)!=(split==line.npos))return false;
   const auto number=machine_detail::parse_decimal(line.substr(0,split));
   if(!number.ok||((i==11||i==12)&&number.value!=0))return false;
   if(i<offsets.size())offsets[i][axis]=number.value;
   line.remove_prefix(std::min(line.size(),split==line.npos?line.size():split+1));
  }
 }
 frame.active=system[2]-'3';
 frame.absolute_mm=frame.uncompensated=true;
 frame.bank=offsets;
 return true;
}
bool Identity::matches(const Identity& other) const{
 return session==other.session&&epoch==other.epoch&&configuration==other.configuration&&
        tool==other.tool&&calibration==other.calibration&&run==other.run&&machine==other.machine;
}
bool WorkWrite::prepare(const WorkObservation& before,unsigned system,const Measurement& m,const Techniques& t){
 if(state_!=WriteState::empty||!before.complete()||!before.authorized||system<1||system>6||
    m.metrics.empty()||t.measure_only||m.outside_limit)return false;
 for(const auto& metric:m.metrics)if(!std::isfinite(metric.value))return false;
 if(t.tolerance_check&&!(std::abs(m.metrics.front().value-t.target)<=t.tolerance&&std::isfinite(t.tolerance)))return false;
 slot_=system-1;
 expected_=*before.bank;
 axes_={};
 for(unsigned i=0;i<3;i++){
  if(!m.origin[i])continue;
  const auto value=machine_detail::format_decimal(*m.origin[i]);
  if(!value.ok)return false;
  const auto parsed=machine_detail::parse_decimal(value.value);
  if(!parsed.ok)return false;
  expected_[slot_][i]=parsed.value;
  axes_[i]=true;
 }
 if(same_offsets(expected_,*before.bank,.0001))return false;
 before_=before;
 state_=WriteState::review;
 return true;
}
Result<std::string> WorkWrite::issue(const WorkObservation& now){
 if(state_!=WriteState::review||!now.complete()||!now.authorized||!now.owner.matches(before_.owner)||
    now.active!=before_.active||now.observed_at<=before_.observed_at||!same_offsets(*now.bank,*before_.bank,0)){
  discard();
  return Result<std::string>::failure(machine_detail::error("invalid_state","Review expired or work offsets changed"));
 }
 std::string line="G10 L2 P"+std::to_string(slot_+1);
 for(unsigned i=0;i<3;i++)if(axes_[i]){
  const auto value=machine_detail::format_decimal(expected_[slot_][i]);
  if(!value.ok){discard();return value;}
  line+=" ";line+="XYZ"[i];line+=value.value;
 }
 before_.observed_at=now.observed_at;
 state_=WriteState::awaiting_readback;
 return Result<std::string>::success(line+"\n");
}
WriteState WorkWrite::verify(const WorkObservation& now){
 if(state_!=WriteState::awaiting_readback||!now.complete()||!now.owner.matches(before_.owner)||
    now.observed_at<=before_.observed_at)return state_;
 if(now.active!=before_.active)return state_=WriteState::conflict;
 readback_=(*now.bank)[slot_];
 if(same_offsets(*now.bank,*before_.bank,0))return state_=WriteState::unchanged;
 // Only a newly written value is rounded by the controller. Unaddressed
 // coordinates were already read at controller precision and must match.
 for(unsigned slot=0;slot<expected_.size();slot++)for(unsigned axis=0;axis<3;axis++){
  const auto tolerance=slot==slot_&&axes_[axis]?.00005:0.;
  if(std::abs((*now.bank)[slot][axis]-expected_[slot][axis])>tolerance)
   return state_=WriteState::conflict;
 }
 return state_=WriteState::verified;
}
void WorkWrite::discard(){
 if(state_==WriteState::review)state_=WriteState::discarded;
}
}
