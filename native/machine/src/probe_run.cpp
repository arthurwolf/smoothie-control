#include <smoothie_control/probe_run.hpp>
#include "internal/protocol.hpp"
#include <algorithm>
#include <cmath>

namespace smoothie_control::probe {
namespace {
using S=Stage;
bool near(Point p,Point q){
 for(unsigned i=0;i<3;i++)if(!(std::abs(p[i]-q[i])<=.001))return false;
 return true;
}
bool inside(const Review& s,Point p){
 for(unsigned i=0;i<3;i++)
  if(!std::isfinite(p[i])||!(p[i]>=s.contact.minimum[i]&&p[i]<=s.contact.maximum[i]))return false;
 return true;
}
Point approach(const Review& s,const Target& target){
 auto p=target.surface;
 double correction=s.dimensions.ball;
 if(s.routine==Routine::z_plate)correction=s.dimensions.vertical_correction;
 if(catalogue[unsigned(s.routine)].group=="setter")correction=s.routine==Routine::tool_diameter?s.layout.diameter/2:0;
 for(unsigned j=0;j<3;j++)p[j]-=(correction+s.stand_off)*target.direction[j];
 return p;
}
bool ready(const WorkObservation& w){
 return w.authorized&&w.complete();
}
}
bool Run::fail(){
 result_.reset();work_.discard();command_.stage=S::fault;return false;
}
bool Run::stop(){
 fail();command_.stage=S::stopped;return true;
}
bool Run::review(const Review& s,const Clearance& clearance){
 if(unsigned(s.routine)>=unsigned(Routine::count)||command_.stage!=S::draft||!ready(s.before)||s.deadline<=s.before.observed_at||!inside(s,s.start)||
    !std::isfinite(s.safe_z)||s.safe_z<s.start[2]||s.safe_z>s.contact.maximum[2]||
    !std::isfinite(s.stand_off)||!std::isfinite(s.maximum_error)||s.maximum_error<0||
    !std::isfinite(s.margin)||s.margin<=.001||s.stand_off<=s.maximum_error+s.margin||
    s.contact.travel<=s.stand_off+s.maximum_error||s.system>6)return fail();

 const auto policy=catalogue[unsigned(s.routine)].output;
 if(policy!=Output::measure&&policy!=Output::tool&&policy!=Output::calibration&&!s.contact.techniques.measure_only&&
    (!s.before.bank||!s.system))return fail();
 if(s.routine==Routine::tool_diameter&&s.layout.diameter<=0)return fail();
 // Audit known transfers before Start, including the retreat from each
 // approach. A measured contact never authorizes a nominal return path.
 auto approach_clear=[&](S stage,Point from,Point to,unsigned tool,unsigned index){
  if(near(from,to))return true;
  return clearance.approves(s.before.owner,from,Command{stage,0,to,s.contact.feed,false,tool,index});
 };
 if(s.scan||s.bore){
  if(!prepare_adaptive(s))return fail();
  Touch validation;
  auto test=s.contact;
  test.start=s.start;
  test.direction={0,0,-1};
  test.travel=s.scan?s.scan->top_search:s.start[2]-s.bore->surface_z+s.bore->depth;
  if(!validation.begin(test))return fail();
  if(scan_){
   if(!approach_clear(S::search,s.start,scan_->leg().target,s.before.owner.tool,0))return fail();
  }else{
   const auto leg=bore_->leg();
   const auto stage=leg.phase==BorePhase::transfer?S::transfer:S::descend;
   if(!approach_clear(stage,s.start,leg.target,s.before.owner.tool,0))return fail();
  }
 }else{
 auto plan=targets(s.routine,s.dimensions,s.layout);
 if(!plan.ok)return fail();
 auto previous=s.start;
 previous[2]=s.safe_z;
 if(!approach_clear(S::lift,s.start,previous,s.before.owner.tool,0))return fail();
 for(const auto& item:plan.value){
  if(item.direction[2]==0&&s.routine!=Routine::tool_diameter&&
     !(s.shaft_radius>0&&s.shaft_radius+s.margin<s.dimensions.ball))return fail();
  auto test=s.contact;
  test.start=approach(s,item);
  test.direction=item.direction;
  test.allow_clear=s.routine==Routine::part_presence;
  Touch validation;
  if(!validation.begin(test)||test.start[2]>s.safe_z)return fail();
  auto above=test.start;
  above[2]=s.safe_z;
  const auto tool=item.tool?item.tool:s.before.owner.tool;
  if(!approach_clear(S::transfer,previous,above,tool,item.index_degrees)||
     !approach_clear(S::descend,above,test.start,tool,item.index_degrees)||
     !approach_clear(S::lift,test.start,above,tool,item.index_degrees))return fail();
  previous=above;
  Command bound;
  bound.stage=S::search;bound.feed=test.feed;bound.tool=tool;bound.index_degrees=item.index_degrees;
  for(unsigned i=0;i<3;i++)bound.target[i]=test.start[i]+item.direction[i]*test.travel;
  if(!clearance.approves(s.before.owner,test.start,bound))return fail();
 }
 plan_=std::move(plan.value);
 }
 setup_=s;position_=s.start;last_=s.before.observed_at;
 tool_=s.before.owner.tool;
 command_.stage=S::review;
 return true;
}
bool Run::observe(const Observation& o,bool contacting){
 const auto& w=o.work;
 auto identity=setup_.before.owner;
 identity.tool=command_.stage==S::exchange?command_.tool:tool_;
 if(!ready(w)||!identity.matches(w.owner)||o.sequence!=command_.sequence||w.active!=setup_.before.active||
    w.bank!=setup_.before.bank||
    w.observed_at<=last_||w.observed_at>setup_.deadline||!o.homed||!o.interlocked||!o.spindle_off||
    !o.laser_off||!o.tool_seated||!o.selected_input||!inside(setup_,o.position)||
    (!contacting&&!o.input_open)||o.response==Response::interrupted||
    o.contact.has_value()!=contacting||(contacting&&!near(*o.contact,o.position)))return fail();
 if(setup_.routine==Routine::eccentricity&&o.index_degrees!=(command_.stage==S::index?command_.index_degrees:index_))return fail();
 last_=w.observed_at;position_=o.position;tool_=w.owner.tool;index_=o.index_degrees;
 return true;
}
bool Run::start(const Observation& o,const Clearance& clearance){
 if(command_.stage!=S::review||o.response!=Response::arrived||!observe(o,false)||
    !near(o.position,setup_.start))return fail();
 return next(clearance);
}
bool Run::schedule(S stage,Point target,const Clearance& clearance){
 if(command_.sequence>=4096||!inside(setup_,target))return fail();
 const auto item=plan_.empty()?Target{}:plan_[std::min(readings_.size(),plan_.size()-1)];
 Command proposed{stage,command_.sequence+1,target,setup_.contact.feed,false,
                  stage==S::exchange?item.tool:tool_,stage==S::index?item.index_degrees:index_};
 if(stage==S::search||stage==S::withdraw){
  proposed.feed=touch_.next().feed;
  proposed.sample=touch_.next().sample;
 }
 auto owner=setup_.before.owner;
 owner.tool=tool_;
 if(!clearance.approves(owner,position_,proposed))return fail();
 command_=proposed;
 return true;
}
bool Run::next(const Clearance& clearance){
 if(bore_||scan_)return adaptive_next(clearance);
 const auto& s=setup_;
 if(position_[2]<s.safe_z-.001){
  auto raised=position_;raised[2]=s.safe_z;
  return schedule(S::lift,raised,clearance);
 }
 if(absent_){command_.stage=S::absent;return true;}
 if(readings_.size()==plan_.size())return finish();
 const auto& item=plan_[readings_.size()];
 if(item.tool&&item.tool!=tool_){
  if(s.routine!=Routine::measure_tool_rack)return fail();
  return schedule(S::exchange,position_,clearance);
 }
 if(s.routine==Routine::eccentricity&&item.index_degrees!=index_)return schedule(S::index,position_,clearance);
 anchor_=approach(s,item);
 auto above=anchor_;above[2]=s.safe_z;
 if(!near(above,position_))return schedule(S::transfer,above,clearance);
 if(!near(anchor_,position_))return schedule(S::descend,anchor_,clearance);
 return touch(clearance);
}
bool Run::touch(const Clearance& clearance){
 auto setup=setup_.contact;
 setup.start=position_;
 setup.direction=plan_[readings_.size()].direction;
 setup.allow_clear=setup_.routine==Routine::part_presence;
 touch_=Touch{};
 if(!touch_.begin(setup))return fail();
 return schedule(S::search,touch_.next().target,clearance);
}
bool Run::advance(const Observation& o,const Clearance& clearance){
 const auto stage=command_.stage;
 if(stage==S::draft||stage==S::review||stage==S::result||stage==S::fault||stage==S::stopped||stage==S::absent)return fail();
 if(!observe(o,o.response==Response::hit))return false;
 if(stage!=S::search&&stage!=S::withdraw){
  if(o.response!=Response::arrived||!near(position_,command_.target))return fail();
  if(bore_||scan_)return adaptive_report(ScanEvent::arrived,position_,clearance);
  if(stage==S::descend)return touch(clearance);
  return next(clearance);
 }
 if(!touch_.accept({touch_.next().sequence,o.response,o.contact.value_or(o.position),o.input_open}))return fail();
 if(o.contact)samples_.push_back(*o.contact);
 const auto leg=touch_.next();
 if(leg.stage==TouchStage::search)return schedule(S::search,leg.target,clearance);
 if(leg.stage==TouchStage::withdraw)return schedule(S::withdraw,leg.target,clearance);
 if(leg.stage==TouchStage::accepted)max_spread_=std::max(max_spread_,touch_.spread());
 if(bore_||scan_){
  if(leg.stage==TouchStage::missed)return adaptive_report(ScanEvent::clear,position_,clearance);
  const auto hit=touch_.reading();
  return hit?adaptive_report(ScanEvent::contact,hit->position,clearance):fail();
 }
 if(leg.stage==TouchStage::missed)absent_=true;
 else{
  auto reading=touch_.reading();
  if(!reading)return fail();
  reading->tool=tool_;
  if(setup_.routine!=Routine::measure_tool_rack)reading->reference_length=setup_.tool_reference;
  readings_.push_back(*reading);
 }
 if(!near(anchor_,position_))return schedule(S::return_anchor,anchor_,clearance);
 return next(clearance);
}
bool Run::finish(){
 auto solved=solve(setup_.routine,setup_.dimensions,readings_);
 if(!solved.ok||solved.value.metrics.empty())return fail();
 return complete(std::move(solved.value));
}
bool Run::complete(Measurement value){
 if(value.metrics.empty())return fail();
 const auto& t=setup_.contact.techniques;
 if(t.tolerance_check&&std::abs(value.metrics.front().value-t.target)>t.tolerance)value.outside_limit=true;
 // Preserve the primary metric and its units. Each spread compares
 // retained repeats at one site, excluding the initial coarse touch.
 if(t.readings>1)value.metrics.insert(value.metrics.begin()+1,{"Max repeat spread",max_spread_,false});
 result_=std::move(value);
 if(setup_.system)work_.prepare(setup_.before,setup_.system,*result_,t);
 command_.stage=S::result;
 return true;
}
Result<std::string> Run::apply(const WorkObservation& w){
 if(command_.stage!=S::result||w.observed_at<=last_||w.observed_at>setup_.deadline){
  work_.discard();
  return Result<std::string>::failure(machine_detail::error("invalid_state","No current result"));
 }
 return work_.issue(w);
}
WriteState Run::readback(const WorkObservation& w){return work_.verify(w);}
}

namespace smoothie_control::probe {
bool Run::prepare_adaptive(const Review& s){
 if((s.scan&&s.bore)||s.safe_z!=s.start[2])return false;
 // The adapter owns the envelope and identity. A recipe cannot override them.
 auto common=[&](auto& geometry){
  geometry.routine=s.routine;geometry.dimensions=s.dimensions;
  geometry.start=s.start;geometry.minimum=s.contact.minimum;geometry.maximum=s.contact.maximum;
  geometry.shank_radius=s.shaft_radius;geometry.margin=s.margin;
 };
 if(s.scan){
  auto g=*s.scan;
  common(g);
  g.sample_supported=s.contact.qualified_clear;
  if(g.top_search>s.contact.travel||g.wall_search>s.contact.travel)return false;
  return scan_.emplace().start(g);
 }
 auto g=*s.bore;
 common(g);
 g.feed=s.contact.feed;g.feed_limit=s.contact.feed_limit;
 if(g.search>s.contact.travel)return false;
 return bore_.emplace().start(g);
}
bool Run::adaptive_report(ScanEvent event,Point point,const Clearance& clearance){
 if(bore_){
  const bool accepted=event==ScanEvent::contact?bore_->hit(point):
    event==ScanEvent::arrived&&bore_->arrive(point,true);
  if(!accepted)return fail();
  readings_=bore_->contacts();
 }else{
  if(!scan_->observe(event,point,event!=ScanEvent::contact))return fail();
  readings_=scan_->contacts();
 }
 return adaptive_next(clearance);
}
bool Run::adaptive_next(const Clearance& clearance){
 using B=BorePhase;
 using A=ScanPhase;
 // Withdrawal may already have reached the return point. Consume the observed
 // arrival instead of asking the transport to emit a zero-distance move.
 for(unsigned skipped=0;skipped<4;skipped++){
  Point target{};
  Stage stage=S::transfer;
  bool optional=false;
  if(bore_){
   const auto leg=bore_->leg();
   target=leg.target;
   switch(leg.phase){
   case B::complete:return finish();
   case B::search:stage=S::search;break;
   case B::return_to_entry:stage=S::return_anchor;break;
   case B::enter:stage=S::descend;break;
   case B::lift:stage=S::lift;break;
   case B::transfer:case B::home:case B::recentre:break;
   default:return fail();
   }
  }else{
   const auto leg=scan_->leg();
   target=leg.target;
   switch(leg.phase){
   case A::complete:return finish();
   case A::sample:optional=true;stage=S::search;break;
   case A::top:case A::wall:stage=S::search;break;
   case A::retract:stage=S::return_anchor;break;
   case A::descend:stage=S::descend;break;
   case A::lift:stage=S::lift;break;
   case A::advance:case A::overhang:case A::return_home:break;
   default:return fail();
   }
  }
  if(stage==S::search){
   auto leg=setup_.contact;
   leg.start=position_;leg.allow_clear=optional;
   auto& d=leg.direction;
   for(unsigned i=0;i<3;i++)d[i]=target[i]-position_[i];
   const double travel=std::hypot(d[0],d[1],d[2]);
   if(!(travel>.001&&travel<=leg.travel+.000001))return fail();
   for(auto& component:d)component/=travel;
   leg.travel=travel;
   touch_=Touch{};
   if(!touch_.begin(leg))return fail();
   return schedule(stage,touch_.next().target,clearance);
  }
  if(!near(position_,target))return schedule(stage,target,clearance);
  if(bore_?!bore_->arrive(position_,true):!scan_->observe(ScanEvent::arrived,position_,true))return fail();
 }
 return fail();
}
}

namespace smoothie_control::probe {
ProbeProgress Run::progress(const std::optional<Point>& fresh) const{
 ProbeProgress update;
 if(setup_.routine==Routine::count)return update;
 const auto& spec=catalogue[unsigned(setup_.routine)];
 update.routine=spec.key;
 update.session=setup_.before.owner.session;
 update.run=setup_.before.owner.run;
 constexpr const char* labels[]={"Draft","Review","Transfer","Descend","Search","Withdraw","Return","Lift",
                                "Index","Change tool","Result","Part absent","Stopped","Fault"};
 const auto stage=command_.stage;
 update.stage=labels[unsigned(stage)];
 update.verified=stage==Stage::result&&result_.has_value();
 if(scan_){
  update.scan_samples.reserve(scan_->samples().size()*4);
  for(const auto& sample:scan_->samples()){
   update.scan_samples.insert(update.scan_samples.end(),sample.position.begin(),sample.position.end());
   update.scan_samples.push_back(sample.hit?1.:0.);
  }
 }
 update.contacts.reserve(readings_.size()*6);
 for(const auto& hit:readings_){
  update.contacts.insert(update.contacts.end(),hit.position.begin(),hit.position.end());
  update.contacts.insert(update.contacts.end(),hit.direction.begin(),hit.direction.end());
 }
 auto fmt=[](double v){
  auto text=machine_detail::format_decimal(std::round(v*10000)/10000);
  return text.ok?text.value:std::string("Unknown");
 };
 auto& text=update.review;
 if(stage>=Stage::transfer&&stage<=Stage::lift)
  update.leg_start.assign(position_.begin(),position_.end());
 if(fresh&&inside(setup_,*fresh)){
  update.position.assign(fresh->begin(),fresh->end());
  text="X "+fmt((*fresh)[0])+"  Y "+fmt((*fresh)[1])+"\nZ "+fmt((*fresh)[2])+" mm";
 }else if(stage>=Stage::transfer&&stage<=Stage::lift){
  text="Last X "+fmt(position_[0])+" Y "+fmt(position_[1])+"\nZ "+fmt(position_[2])+" mm";
 }else text="No current position";
 if(stage==S::exchange){
  text="Fit T"+std::to_string(command_.tool)+" and clear the machine\n"+text;
  if(!readings_.empty()){
   const auto& last=readings_.back();
   text+="\nT"+std::to_string(last.tool)+" length "+fmt(last.position[2]-setup_.dimensions.datum[2])+" mm";
  }
 }
 else if(stage==S::index)text="Index to "+std::to_string(command_.index_degrees)+" degrees and stand clear\n"+text;
 else text+="\nMachine  T"+std::to_string(tool_);
 if(stage>=Stage::transfer&&stage<=Stage::lift){
  update.destination.assign(command_.target.begin(),command_.target.end());
  text+="  "+fmt(command_.feed)+" mm/min";
  text+="\nLeg "+std::to_string(command_.sequence);
  for(unsigned i=0;i<3;i++){
   const auto delta=command_.target[i]-position_[i];
   if(std::abs(delta)<.000001)continue;
   text+=" ";text+="XYZ"[i];text+=delta>0?"+":"-";
  }
 }
 if(stage==S::review){
  const auto& s=setup_;
  const auto& techniques=s.contact.techniques;
  const auto contacts=expected_contacts(s.routine,s.dimensions);
  Point low=s.start,high=s.start;
  high[2]=s.safe_z;
  unsigned sites=contacts;
  if(scan_){
   const auto& g=*s.scan;
   const bool width=s.routine==Routine::outside_width;
   const auto intervals=unsigned(std::floor(g.extent/g.spacing));
   sites+=(width?2u:4u)*intervals;
   text+="\nTop, then ";
   text+=width?(s.dimensions.across?"Y- Y+":"X- X+"):"X- X+ Y- Y+";
   text+="\nUp to "+std::to_string(intervals)+" samples per side";
   for(unsigned j=0;j<2;j++){
    if(width&&j!=s.dimensions.across)continue;
    const auto reach=g.extent+s.dimensions.ball+s.margin;
    low[j]-=reach;high[j]+=reach;
   }
   low[2]-=g.top_search+s.dimensions.ball+g.depth;
  }else if(bore_){
   bore_->review_bounds(low,high);
   text+=bore_->hole_count()==1?"\nX+ X- Y+ Y- X+ X-":"\nEach hole X+ X- Y+ Y-";
  }else{
   text+="\nSearch";
   unsigned index=0;
   for(const auto& item:plan_){
    auto start=approach(s,item);
    if(index==6)text+=" then "+std::to_string(plan_.size()-index)+" more";
    for(unsigned j=0;j<3;j++){
     const auto end=start[j]+item.direction[j]*s.contact.travel;
     low[j]=std::min({low[j],start[j],end});high[j]=std::max({high[j],start[j],end});
     if(index<6&&std::abs(item.direction[j])>1e-8){
      text+=" ";text+="XYZ"[j];text+=item.direction[j]>0?"+":"-";
     }
    }
    ++index;
   }
  }
  text+="\nMachine travel (mm)";
  for(unsigned j=0;j<3;j++){
   text+="\n";text+="XYZ"[j];text+=" "+fmt(low[j])+" to "+fmt(high[j]);
  }
  text+="\n"+std::to_string(techniques.readings)+" retained per point";
  text+="\nUp to "+std::to_string(sites*(techniques.readings+unsigned(techniques.double_touch)))+" touches";
 }
 if(scan_){
  const auto leg=scan_->leg();
  const auto sides=setup_.routine==Routine::outside_width?2u:4u;
  text+="\nSides "+std::to_string(leg.side)+"/"+std::to_string(sides);
  if(leg.side<sides)text+="  Sample "+std::to_string(leg.interval);
 }else if(bore_&&stage!=Stage::result){
  const unsigned total=bore_->hole_count();
  text+="\nHole "+std::to_string(std::min(total,bore_->leg().hole+1))+"/"+std::to_string(total);
 }
 text+="\nContacts "+std::to_string(readings_.size())+"/"+std::to_string(expected_contacts(setup_.routine,setup_.dimensions));
 if(!samples_.empty()){
  const auto& hit=samples_.back();
  text+="\nLast hit "+fmt(hit[0])+", "+fmt(hit[1])+", "+fmt(hit[2])+" mm";
 }
 if(setup_.routine==Routine::surface_map&&!readings_.empty())
  text+="\nSmall blue: low Z\nLarge orange: high Z\nGreen: middle or flat";
 // On short panels the first two lines must show the measurement or
 // write outcome, not the position after withdrawal.
 std::string details;
 if(result_){
  details=std::move(text);text.clear();
  if(result_->outside_limit)text="Outside tolerance";
  if(setup_.routine==Routine::breakage_check||setup_.routine==Routine::tool_wear){
   // The optional target tolerance is separate from the tool's loss limit.
   const bool exceeded=result_->metrics.front().value>setup_.dimensions.loss_limit;
   if(exceeded)text=setup_.routine==Routine::breakage_check?"Breakage limit exceeded":"Wear limit exceeded";
  }
  if(setup_.routine==Routine::length_compensation||setup_.routine==Routine::measure_tool_rack){
   if(!text.empty())text+="\n";
   text+="Tool table unchanged";
  }
  for(const auto& metric:result_->metrics){
   if(text.size()>850){text+="\nMore readings in report";break;}
   if(!text.empty())text+="\n";
   text+=metric.name+" "+fmt(metric.value)+(metric.degrees?"°":" mm");
  }
 }
 auto metrics=std::move(text);
 text.clear();
 switch(work_.state()){
 case WriteState::review:{
  const auto slot=setup_.system-1;
  text+="\nProposed G"+std::to_string(54+slot)+" mm";
  for(unsigned i=0;i<3;i++){
   text+="\n";text+="XYZ"[i];
   text+=" "+fmt((*setup_.before.bank)[slot][i]);
   text+=result_->origin[i]?" to "+fmt(work_.expected()[slot][i]):" unchanged";
  }
  break;
 }
 case WriteState::verified:text+="\nOffsets verified\nRecheck after reset";break;
 case WriteState::awaiting_readback:text+="\nOffset write unverified";break;
 case WriteState::conflict:text+="\nOffset conflict. Check registers";break;
 case WriteState::unchanged:text+="\nNo offset change";break;
 default:break;
 }
 if(work_.readback()){
  const auto slot=setup_.system-1;
  text+="\nG"+std::to_string(54+slot)+" readback (mm)";
  for(unsigned axis=0;axis<3;++axis){
   text+="\n";text+="XYZ"[axis];
   const auto actual=(*work_.readback())[axis];
   text+=" "+fmt(actual);
   if(actual==(*setup_.before.bank)[slot][axis])text+=" unchanged";
   if(actual!=work_.expected()[slot][axis])text+=" (requested "+fmt(work_.expected()[slot][axis])+")";
  }
  text+="\nActive G"+std::to_string(53+setup_.before.active);
 }
 if(!text.empty())text=text.substr(1)+"\n";
 text+=metrics;
 if(!details.empty())text+="\nMachine position\n"+details;
 return update;
}
}
