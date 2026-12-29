#include <smoothie_control/probe_scan.hpp>
#include <algorithm>
#include <cmath>

namespace smoothie_control::probe {
namespace {
using P=ScanPhase;
constexpr double resolution=.001;
bool near(double a,double b){return std::abs(a-b)<=resolution;}
bool inside(Point p,const ScanSetup& s){
 for(unsigned i=0;i<3;i++)
  if(!std::isfinite(p[i])||!(p[i]>=s.minimum[i]&&p[i]<=s.maximum[i]))return false;
 return true;
}
}
bool Scan::fail(){
 result_.reset();
 leg_.phase=P::failed;
 return false;
}
bool Scan::issue(P phase,Point target){
 if(!inside(target,setup_))return fail();
 leg_.phase=phase;
 leg_.target=target;
 return true;
}
bool Scan::start(const ScanSetup& s){
 if(leg_.phase!=P::idle)return false;
 if(s.routine!=Routine::box_centre&&s.routine!=Routine::stock_envelope&&s.routine!=Routine::outside_width)return fail();
 if(!s.solid_stock||!s.swept_area_clear||!s.sample_supported||!inside(s.start,s)||s.dimensions.across>1)return fail();
 for(double v:{s.spacing,s.extent,s.top_search,s.wall_search,s.depth,s.clearance,s.dimensions.ball,
               s.shank_radius,s.margin,s.dimensions.agreement})
  if(!std::isfinite(v)||v<=resolution)return fail();
 for(unsigned i=0;i<3;i++)
  if(!std::isfinite(s.minimum[i])||!std::isfinite(s.maximum[i]))return fail();
 guard_=s.dimensions.ball+s.margin;
 // A larger shank can strike the side before the ball.
 if(s.shank_radius+s.margin>s.dimensions.ball||s.extent<s.spacing||s.extent/s.spacing>256||
    s.margin<=s.dimensions.agreement||s.clearance<=s.margin||s.top_search<=s.clearance||
    s.depth<=guard_||s.wall_search<s.spacing+guard_||s.start[2]-s.top_search-s.dimensions.ball-s.depth<s.minimum[2])return fail();
 setup_=s;
 for(unsigned i=0;i<2;i++){
  if(s.routine==Routine::outside_width&&i!=s.dimensions.across)continue;
  const double reach=s.extent+guard_;
  if(s.start[i]-reach<s.minimum[i]||s.start[i]+reach>s.maximum[i])return fail();
 }
 position_=s.start;
 auto target=position_;
 target[2]-=s.top_search;
 return issue(P::top,target);
}
bool Scan::next_sample(){
 const double travel=++leg_.interval*setup_.spacing;
 if(travel>setup_.extent)return fail();
 auto target=setup_.start;
 target[axis()]+=sign()*travel;
 return issue(P::advance,target);
}
bool Scan::observe(ScanEvent event,const Point& observed,bool released){
 const auto phase=leg_.phase;
 if(phase==P::idle||phase==P::failed||phase==P::complete||event==ScanEvent::abort||!inside(observed,setup_))return fail();
 const auto& s=setup_;
 const unsigned i=axis();
 const bool hit=event==ScanEvent::contact;
 const bool clear=event==ScanEvent::clear;
 if(hit){
  if(phase!=P::top&&phase!=P::wall&&phase!=P::sample)return fail();
  const unsigned moving=phase==P::wall?i:2;
  for(unsigned j=0;j<3;j++){
   if(j!=moving&&!near(observed[j],position_[j]))return fail();
  }
  const int dir=moving==2?-1:-sign();
  if(dir*(observed[moving]-position_[moving])<=resolution||dir*(leg_.target[moving]-observed[moving])<0)return fail();
 }else{
  if(!released||phase==P::top||phase==P::wall||clear!=(phase==P::sample))return fail();
  for(unsigned j=0;j<3;j++)if(!near(observed[j],leg_.target[j]))return fail();
 }
 position_=observed;
 Point target=observed;
 switch(phase){
 case P::top:
  top_=observed[2]-s.dimensions.ball;
  if(s.start[2]-observed[2]<s.clearance)return fail();
  contacts_.push_back({observed,{0,0,-1},0,{}});
  break;
 case P::advance:
  target[2]=top_-s.margin;
  return issue(P::sample,target);
 case P::sample:
  if(hit&&std::abs(observed[2]-contacts_.front().position[2])>s.dimensions.agreement)return fail();
  // A clear ends the current side. Replace intermediate top hits so the
  // preview stays bounded even at the 256-interval search limit.
  if(hit&&!samples_.empty()&&samples_.back().hit)samples_.back().position=observed;
  else samples_.push_back({observed,hit});
  break;
 case P::lift:
  if(lifted_from_==P::retract){
   target[i]=s.start[i];
   return issue(P::return_home,target);
  }
  if(lifted_from_!=P::sample)return next_sample();
  target[i]+=sign()*guard_;
  return issue(P::overhang,target);
 case P::overhang:
  target[2]=top_-s.depth;
  return issue(P::descend,target);
 case P::descend:
  target[i]-=sign()*(s.spacing+guard_);
  return issue(P::wall,target);
 case P::wall:{
  const double edge=sign()*(observed[i]-s.start[i])-s.dimensions.ball;
  const double bracket=leg_.interval*s.spacing;
  if(edge<=bracket-s.spacing-s.dimensions.agreement||edge>bracket+s.dimensions.agreement)return fail();
  Point direction{};
  direction[i]=-sign();
  contacts_.push_back({observed,direction,0,{}});
  target[i]=s.start[i]+sign()*(bracket+guard_);
  return issue(P::retract,target);
 }
 case P::retract:break;
 case P::return_home:{
  if(++leg_.side<(s.routine==Routine::outside_width?2u:4u)){
   leg_.interval=0;
   return next_sample();
  }
  auto solved=solve(s.routine,s.dimensions,contacts_);
  if(!solved.ok)return fail();
  result_=std::move(solved.value);
  leg_.phase=P::complete;
  return true;
 }
 default:return fail();
 }
 lifted_from_=hit&&phase==P::sample?P::advance:phase;
 target[2]=s.start[2];
 return issue(P::lift,target);
}
}
