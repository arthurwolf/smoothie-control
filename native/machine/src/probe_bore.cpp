#include <smoothie_control/probe_bore.hpp>
#include <algorithm>
#include <cmath>

namespace smoothie_control::probe {
namespace {
using B=BorePhase;
using R=Routine;
constexpr double radians=3.14159265358979323846/180;
constexpr double resolution=.001;
bool within(const BoreSetup& s,Point point){
 for(unsigned i=0;i<3;i++)
  if(!std::isfinite(point[i])||!(point[i]>=s.minimum[i]&&point[i]<=s.maximum[i]))return false;
 return true;
}
Point entry_for(const BoreSetup& s,unsigned index,unsigned count){
 Point p=s.start;
 if(count==1)return p;
 const double a=(s.angle+(s.dimensions.clockwise?-360.:360.)*index/count)*radians;
 p[0]+=s.pitch*.5*std::cos(a);
 p[1]+=s.pitch*.5*std::sin(a);
 return p;
}
// A common translation cancels between two holes. Compare the measured
// chord with the nearest allowed chord, including pitch and rotation
// uncertainty only once. atan2 handles crossing the zero-degree seam.
bool chord_allowed(const BoreSetup& s,Point a,Point b,Point nominal_a,Point nominal_b){
 const double x=b[0]-a[0],y=b[1]-a[1];
 const double u=nominal_b[0]-nominal_a[0],v=nominal_b[1]-nominal_a[1];
 const double length=std::hypot(u,v),actual=std::hypot(x,y);
 if(length<=resolution||actual<=resolution)return false;
 const double turn=std::abs(std::atan2(u*y-v*x,u*x+v*y));
 const double excess=std::max(0.,turn-s.angle_error*radians);
 const double along=actual*std::cos(excess);
 const double spread=length*s.pitch_error/s.pitch;
 const double closest=std::clamp(along,length-spread,length+spread);
 return std::hypot(along-closest,actual*std::sin(excess))<=2*(s.dimensions.agreement+s.runout);
}
}
bool Bore::abort(){
 result_.reset();leg_.phase=B::failed;return false;
}
bool Bore::issue(B phase,Point point){
 if(!within(setup_,point))return abort();
 leg_.phase=phase;leg_.target=point;return true;
}
bool Bore::start(const BoreSetup& s){
 if(leg_.phase!=B::idle||!s.entry_verified||!within(s,s.start))return abort();
 switch(s.routine){
 case R::hole_centre:count_=1;break;
 case R::two_hole_alignment:case R::feature_distance:count_=2;break;
 case R::bolt_circle:
  if(!expected_contacts(s.routine,s.dimensions))return abort();
  count_=s.dimensions.holes;break;
 default:return abort();
 }
 for(double v:{s.bore_min,s.bore_max,s.shank_radius,s.margin,s.dimensions.ball,s.dimensions.agreement,
               s.depth,s.search,s.feed,s.feed_limit})
  if(!std::isfinite(v)||v<=resolution)return abort();
 for(double v:{s.centre_error,s.runout,s.pitch_error,s.angle_error,s.pitch})
  if(!std::isfinite(v)||v<0)return abort();
 for(unsigned i=0;i<3;i++)if(!std::isfinite(s.minimum[i])||!std::isfinite(s.maximum[i]))return abort();
 const double envelope=s.dimensions.ball+s.runout+s.margin;
 if(!std::isfinite(s.angle)||!std::isfinite(s.surface_z)||!std::isfinite(s.floor_z)||
    s.feed>s.feed_limit||s.shank_radius+s.runout+s.margin>=s.dimensions.ball||
    s.bore_min>s.bore_max||s.start[2]-s.surface_z<=envelope||s.depth<=envelope||
    s.surface_z-s.depth<=s.floor_z+envelope||s.surface_z-s.depth<s.minimum[2])return abort();
 error_=s.centre_error;
 if(count_>1){
  if(s.angle_error>180||std::abs(s.angle)>360||
     (s.pitch-s.pitch_error)*std::sin(180*radians/count_)<=s.bore_max+2*s.margin)return abort();
  error_+=s.pitch_error*.5+s.pitch*std::sin(s.angle_error*.5*radians);
 }
 if(s.bore_min*.5<=error_+envelope||s.search<s.bore_max*.5+error_-s.dimensions.ball+s.runout)return abort();
 setup_=s;position_=s.start;
 Point low,high;
 review_bounds(low,high);
 if(!within(s,low)||!within(s,high))return abort();
 return next_hole();
}
void Bore::review_bounds(Point& low,Point& high) const{
 const auto& s=setup_;
 low=high=s.start;
 low[2]=s.surface_z-s.depth;
 const double reach=s.search+(count_==1?error_+s.dimensions.agreement:0);
 for(unsigned i=0;i<count_;i++){
  const Point p=entry_for(s,i,count_);
  for(unsigned j=0;j<2;j++){
   low[j]=std::min(low[j],p[j]-reach);
   high[j]=std::max(high[j],p[j]+reach);
  }
 }
}
bool Bore::next_hole(){
 entry_=anchor_=entry_for(setup_,leg_.hole,count_);
 leg_.pair_index=0;
 if(count_>1)return issue(B::transfer,entry_);
 anchor_[2]=setup_.surface_z-setup_.depth;
 return issue(B::enter,anchor_);
}
bool Bore::search(){
 auto target=position_;
 const unsigned axis=leg_.pair_index/2%2;
 target[axis]+=(leg_.pair_index%2?-1:1)*setup_.search;
 return issue(B::search,target);
}
bool Bore::hit(const Point& contact){
 if(leg_.phase!=B::search||!within(setup_,contact))return abort();
 const unsigned axis=leg_.pair_index/2%2;
 const int sign=leg_.pair_index%2?-1:1;
 for(unsigned i=0;i<3;i++)if(i!=axis&&std::abs(contact[i]-position_[i])>resolution)return abort();
 if(sign*(contact[axis]-position_[axis])<=resolution||sign*(leg_.target[axis]-contact[axis])<0)return abort();
 const double radius=std::hypot(contact[0]-entry_[0],contact[1]-entry_[1])+setup_.dimensions.ball;
 if(radius<setup_.bore_min*.5-error_-setup_.runout||radius>setup_.bore_max*.5+error_+setup_.runout)return abort();
 Point direction{};
 direction[axis]=sign;
 contacts_.push_back({contact,direction,0,{}});
 position_=contact;
 return issue(B::return_to_entry,anchor_);
}
bool Bore::arrive(const Point& observed,bool released){
 if(!released||!within(setup_,observed))return abort();
 for(unsigned i=0;i<3;i++)if(std::abs(observed[i]-leg_.target[i])>resolution)return abort();
 position_=observed;
 switch(leg_.phase){
 case B::transfer:
  anchor_[2]=setup_.surface_z-setup_.depth;
  return issue(B::enter,anchor_);
 case B::enter:case B::recentre:return search();
 case B::return_to_entry:{
  ++leg_.pair_index;
  if(leg_.pair_index%2)return search();
  const unsigned axis=(leg_.pair_index/2-1)%2;
  const double mid=(contacts_.back().position[axis]+contacts_[contacts_.size()-2].position[axis])*.5;
  if(std::abs(mid-entry_[axis])>error_+setup_.dimensions.agreement)return abort();
  if(leg_.pair_index==4){
   // Entry uncertainty bounds a single stroke. Once two chords locate the
   // centre it cannot also excuse an undersized hole or a diagonal miss.
   const auto& d=setup_.dimensions;
   const auto fit=bore_section(contacts_,4*leg_.hole,d.agreement);
   if(!fit||std::hypot(fit->centre[0]-entry_[0],fit->centre[1]-entry_[1])>error_+d.agreement)return abort();
   const double radius=fit->radius+d.ball;
   const double allowance=setup_.runout+d.agreement;
   if(radius<setup_.bore_min*.5-allowance||radius>setup_.bore_max*.5+allowance)return abort();
   for(unsigned i=0;i<leg_.hole;i++){
    const auto previous=bore_section(contacts_,4*i,d.agreement);
    if(!previous||!chord_allowed(setup_,previous->centre,fit->centre,entry_for(setup_,i,count_),entry_))
     return abort();
   }
  }
  if(count_==1&&leg_.pair_index<6){
   anchor_[axis]=mid;
   if(std::hypot(anchor_[0]-entry_[0],anchor_[1]-entry_[1])>error_+setup_.dimensions.agreement)return abort();
   if(std::abs(mid-position_[axis])>resolution)return issue(B::recentre,anchor_);
   return search();
  }
  if(leg_.pair_index<4)return search();
  Point raised=position_;
  raised[2]=setup_.start[2];
  return issue(B::lift,raised);
 }
 case B::lift:
  if(++leg_.hole<count_)return next_hole();
  return count_==1?finish():issue(B::home,setup_.start);
 case B::home:return finish();
 default:return abort();
 }
}
bool Bore::finish(){
 auto solved=solve(setup_.routine,setup_.dimensions,contacts_);
 if(!solved.ok)return abort();
 result_=std::move(solved.value);
 leg_.phase=B::complete;
 return true;
}
}
