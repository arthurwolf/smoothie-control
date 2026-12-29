#include "internal/probing.hpp"
#include <cmath>

namespace smoothie_control::machine_detail::probing {
namespace {
constexpr double resolution=0.001;
bool positive(double v){return std::isfinite(v) && v>=resolution;}
bool near(double a,double b){return std::abs(a-b)<=resolution;}
}
static Result<Point> report(std::string_view line,std::string_view suffix){
 if(!starts(line,"[PRB:") || line.size()<13 || line.substr(line.size()-3)!=suffix)
  return Result<Point>::failure(error("probe_contact_missing","No successful contact report"));
 auto values=split(line.substr(5,line.size()-8),',');
 if(values.size()!=3)return Result<Point>::failure(error("malformed_response","Expected three contact coordinates"));
 Point contact{};
 for(unsigned i=0;i<3;++i){
  auto parsed=parse_decimal(values[i]);
  if(!parsed.ok)return Result<Point>::failure(parsed.error);
  contact[i]=parsed.value;
 }
 return Result<Point>::success(contact);
}
Result<Point> contact_report(std::string_view line){return report(line,":1]");}
Result<Point> clear_report(std::string_view line){return report(line,":0]");}
bool Cycle::fail(){
 result_={};
 leg_={Phase::failed};
 return false;
}
bool Cycle::schedule(Phase phase,unsigned axis,double delta){
 const auto end=position_[axis]+delta;
 if(!positive(std::abs(delta)) || !std::isfinite(end) || end<setup_.minimum[axis] || end>setup_.maximum[axis])return fail();
 leg_={phase,axis,delta};
 return true;
}
bool Cycle::start(const Setup& setup){
 if(leg_.phase!=Phase::inactive)return false;
 setup_=setup;
 position_=setup.start;
 const auto& d=setup.direction;
 if(!positive(setup.travel)||!positive(setup.retract)||!positive(setup.feed)||
    !positive(setup.feed_limit)||setup.feed>setup.feed_limit||setup.system<1||setup.system>6)return fail();
 for(unsigned i=0;i<3;++i){
  if(d[i]<-1 || d[i]>1 || !std::isfinite(position_[i]))return fail();
  if(!d[i])continue;
  if(!std::isfinite(setup.minimum[i])||!std::isfinite(setup.maximum[i]))return fail();
  const double far=position_[i]+d[i]*setup.travel;
  const double back=position_[i]-d[i]*setup.retract;
  if(std::min(far,back)<setup.minimum[i]||std::max(far,back)>setup.maximum[i])return fail();
 }
 if(d[2]){
  if(d[2]!=-1 || d[0] || d[1] || setup.radius!=0 || !std::isfinite(setup.plate) ||
     !std::isfinite(setup.tip_correction) || setup.plate<0 || setup.tip_correction<0)return fail();
 }else if((!d[0]&&!d[1]) || !positive(setup.radius) || setup.plate!=0 || setup.tip_correction!=0)return fail();
 corner_=d[0] && d[1];
 if(corner_ && (!positive(setup.step_x)||!positive(setup.step_y)||
    setup.step_x<=setup.travel+setup.radius || setup.step_y<=setup.travel+setup.radius ||
    setup.step_x>setup.maximum[0]-setup.minimum[0] ||
    setup.step_y>setup.maximum[1]-setup.minimum[1]))return fail();
 if(corner_){
  for(unsigned axis=0;axis<2;++axis){
   const double end=position_[axis]+d[axis]*(axis==0?setup.step_x:setup.step_y);
   if(!std::isfinite(end)||end<setup.minimum[axis]||end>setup.maximum[axis])return fail();
  }
 }
 return next();
}
bool Cycle::next(){
 const auto& d=setup_.direction;
 if(!corner_){
  const unsigned axis=d[0]?0:d[1]?1:2;
  if(stage_++==0)return schedule(Phase::search,axis,d[axis]*setup_.travel);
 }else{
  switch(stage_++){
   case 0:return schedule(Phase::transfer,1,d[1]*setup_.step_y);
   case 1:return schedule(Phase::search,0,d[0]*setup_.travel);
   case 2:return schedule(Phase::transfer,1,setup_.start[1]-position_[1]);
   case 3:return schedule(Phase::transfer,0,setup_.start[0]+d[0]*setup_.step_x-position_[0]);
   case 4:return schedule(Phase::search,1,d[1]*setup_.travel);
  }
 }
 leg_={Phase::review};
 return true;
}
bool Cycle::hit(const Point& contact){
 if(leg_.phase!=Phase::search)return fail();
 const auto axis=leg_.axis;
 for(unsigned i=0;i<3;++i)if(i!=axis && !near(contact[i],position_[i]))return fail();
 const auto sign=setup_.direction[axis];
 const auto distance=sign*(contact[axis]-position_[axis]);
 if(!positive(distance) || distance>setup_.travel)return fail();
 const auto correction=axis==2?setup_.plate+setup_.tip_correction:setup_.radius;
 const auto origin=contact[axis]+sign*correction;
 if(!std::isfinite(origin)||origin<setup_.minimum[axis]||origin>setup_.maximum[axis])return fail();
 result_.contact[axis]=contact[axis];
 result_.origin[axis]=origin;
 result_.measured[axis]=true;
 position_=contact;
 return schedule(Phase::retract,axis,-sign*setup_.retract);
}
bool Cycle::arrived(const Point& observed,bool released){
 if(!released || (leg_.phase!=Phase::transfer && leg_.phase!=Phase::retract))return fail();
 position_[leg_.axis]+=leg_.delta;
 for(unsigned i=0;i<3;++i){
  if(!near(position_[i],observed[i]))return fail();
  if(setup_.direction[i] && (observed[i]<setup_.minimum[i] || observed[i]>setup_.maximum[i]))return fail();
 }
 position_=observed;
 return next();
}
std::optional<Proposal> Cycle::proposal() const{
 if(leg_.phase!=Phase::review && leg_.phase!=Phase::verifying && leg_.phase!=Phase::complete)return std::nullopt;
 return result_;
}
Result<std::string> Cycle::apply(unsigned system,bool absolute_mm){
 if(leg_.phase!=Phase::review || !absolute_mm || system!=setup_.system)
  return Result<std::string>::failure(error("invalid_state","Review the work system and absolute millimetre mode"));
 std::string command="G10 L2 P"+std::to_string(system);
 for(unsigned i=0;i<3;++i){
  if(!result_.measured[i])continue;
  auto value=format_decimal(result_.origin[i]);
  if(!value.ok)return value;
  command+=" ";
  command+="XYZ"[i];
  command+=value.value;
 }
 leg_={Phase::verifying};
 return Result<std::string>::success(command+"\n");
}
bool Cycle::verify(unsigned system,const Point& before,const Point& after,double tolerance){
 if(leg_.phase!=Phase::verifying || system!=setup_.system || !std::isfinite(tolerance) || tolerance<0)return fail();
 for(unsigned i=0;i<3;++i){
  const double expected=result_.measured[i]?result_.origin[i]:before[i];
  if(!(std::abs(after[i]-expected)<=tolerance))return fail();
 }
 leg_={Phase::complete};
 return true;
}
}
