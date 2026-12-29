#include <smoothie_control/probe_touch.hpp>
#include <algorithm>
#include <cmath>

namespace smoothie_control::probe {
namespace {
constexpr double resolution=.001;
double distance3(Point a,Point b){
 return std::hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
}
Point along(const TouchSetup& s,double distance){
 auto p=s.start;
 for(unsigned i=0;i<3;i++)p[i]+=distance*s.direction[i];
 return p;
}
bool inside(const TouchSetup& s,Point p){
 for(unsigned i=0;i<3;i++)
  if(!std::isfinite(p[i])||!(s.minimum[i]<=p[i]&&p[i]<=s.maximum[i]))return false;
 return true;
}
}
bool Touch::stop(){
 command_.stage=TouchStage::fault;
 return false;
}
bool Touch::issue(TouchStage stage,double distance){
 const bool slow=coarse_.has_value()||!retained_.empty();
 const Point target=along(setup_,distance);
 if(command_.sequence>=128||!inside(setup_,target))return stop();
 target_=distance;
 command_={stage,command_.sequence+1,target,
           slow&&stage==TouchStage::search?setup_.techniques.slow_feed:setup_.feed,
           stage==TouchStage::search&&(distance<setup_.travel||setup_.allow_clear)};
 return true;
}
bool Touch::begin(const TouchSetup& s){
 const auto& t=s.techniques;
 if(command_.stage!=TouchStage::idle||!inside(s,s.start)||!t.readings||t.readings>5||
    !std::isfinite(t.spread)||t.spread<0||t.spread>1||!std::isfinite(t.target)||
    !std::isfinite(t.tolerance)||t.tolerance<0||!std::isfinite(t.slow_feed)||
    t.slow_feed<5||t.slow_feed>100||std::fmod(t.slow_feed,5)!=0||
    ((t.double_touch||t.readings>1)&&t.slow_feed>s.feed)||
    ((t.progressive||s.allow_clear)&&!s.qualified_clear))return stop();
 for(double v:{s.travel,s.retract,s.feed,s.feed_limit})if(!std::isfinite(v)||v<resolution)return stop();
 if(s.feed>s.feed_limit||s.direction[2]>0||!std::isfinite(distance3(s.direction,{}))||
    std::abs(distance3(s.direction,{})-1)>1e-8||!inside(s,along(s,s.travel)))return stop();
 for(unsigned i=0;i<3;i++)if(!std::isfinite(s.minimum[i])||!std::isfinite(s.maximum[i]))return stop();
 setup_=s;
 return issue(TouchStage::search,t.progressive?std::min(s.travel,1.):s.travel);
}
bool Touch::accept(const Report& report){
 const auto& s=setup_;
 const auto& t=s.techniques;
 const auto& point=report.position;
 if(report.sequence!=command_.sequence||!inside(s,point))return stop();
 if(command_.stage==TouchStage::withdraw){
  if(report.response!=Response::arrived||!report.released||distance3(command_.target,point)>resolution)return stop();
  if(retained_.size()==t.readings){command_.stage=TouchStage::accepted;return true;}
  progress_=target_;
  return issue(TouchStage::search,s.travel);
 }
 if(command_.stage!=TouchStage::search)return stop();
 if(report.response==Response::clear){
  if(!command_.sample||!report.released||distance3(command_.target,point)>resolution)return stop();
  if(target_>=s.travel){
   if(!s.allow_clear||coarse_||!retained_.empty())return stop();
   command_.stage=TouchStage::missed;
   return true;
  }
  progress_=target_;
  return issue(TouchStage::search,std::min(s.travel,2*target_+1));
 }
 if(report.response!=Response::hit)return stop();
 double displacement=0;
 for(unsigned i=0;i<3;i++)displacement+=(point[i]-s.start[i])*s.direction[i];
 if(!std::isfinite(displacement)||displacement<resolution||displacement<=progress_||
    displacement>target_||distance3(point,along(s,displacement))>resolution)return stop();
 if(t.double_touch&&!coarse_)coarse_=point;
 else{
  for(const auto& previous:retained_)spread_=std::max(spread_,distance3(previous,point));
  if(spread_>t.spread+1e-10)return stop();
  retained_.push_back(point);
 }
 return issue(TouchStage::withdraw,std::max(0.,displacement-s.retract));
}
std::optional<Reading> Touch::reading() const{
 if(command_.stage!=TouchStage::accepted)return {};
 Point mean{};
 for(const auto& p:retained_)for(unsigned i=0;i<3;i++)mean[i]+=p[i]/retained_.size();
 return Reading{mean,setup_.direction,0,{}};
}
}
