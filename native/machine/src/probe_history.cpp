#include <smoothie_control/probe_history.hpp>
#include <algorithm>
#include <cmath>
#include "internal/protocol.hpp"

namespace smoothie_control::probe {
namespace {
bool compatible(Identity owner,const Identity& current){
 owner.run=current.run;
 return owner.matches(current);
}
// Reserve room for the longest write outcome. Format measurements once
// when retained, not on every idle controller snapshot.
std::string describe(const Evidence& e,unsigned target){
 std::string text;
 if(target)text+=" · Target G"+std::to_string(53+target);
 if(e.measurement.outside_limit)text+=" · Outside tolerance";
 text+="\n"+std::to_string(e.contacts.size())+" contacts, "+std::to_string(e.samples.size())+" touches";
 for(const auto& m:e.measurement.metrics){
  const auto formatted=machine_detail::format_decimal(std::round(m.value*10000)/10000);
  const auto line="\n"+m.name+" "+(formatted.ok?formatted.value:"Unknown")+(m.degrees?"°":" mm");
  if(text.size()+line.size()>935){text+="\nAdditional measurements omitted";break;}
  text+=line;
 }
 // Keep the projection bounded even for a repeated 7 by 7 map. The
 // record retains every sample independently of the display limit.
 for(std::size_t i=0;i<e.samples.size();++i){
  std::string line="\nTouch "+std::to_string(i+1);
  for(unsigned axis=0;axis<3;++axis){
   const auto formatted=machine_detail::format_decimal(std::round(e.samples[i][axis]*10000)/10000);
   line+=" ";line+="XYZ"[axis];line+=formatted.ok?formatted.value:"?";
  }
  line+=" mm";
  if(text.size()+line.size()>970){
   text+="\n"+std::to_string(e.samples.size()-i)+" more touches";
   break;
  }
  text+=line;
 }
 return text;
}
}
bool History::save(const Run& cycle,std::uint64_t timestamp){
 const auto& setup=cycle.reviewed();
 if(!timestamp||!setup.contact.techniques.history||!cycle.result()||cycle.command().stage!=Stage::result)return false;
 const auto& identity=setup.before.owner;
 for(const auto& item:records_)if(item.key.owner.matches(identity))return false;
 RecordKey key{identity,timestamp,setup.routine,setup.before.active};
 const auto& value=*cycle.result();
 if(value.origin[0]&&value.origin[1]&&!value.outside_limit){
  if(points_.size()>=40)points_.pop_front();
  points_.push_back({key,*value.origin[0],*value.origin[1]});
 }
 if(records_.size()>=40)records_.pop_front();
 const auto outcome=cycle.proposal().state();
 Evidence data{value,cycle.contacts(),cycle.samples(),{}};
 data.details=describe(data,outcome==WriteState::empty?0:setup.system);
 records_.push_back({key,std::make_shared<const Evidence>(std::move(data)),outcome});
 return true;
}
bool History::reconcile(const Run& cycle){
 for(auto& record:records_){
  if(!record.key.owner.matches(cycle.reviewed().before.owner))continue;
  if(record.outcome!=WriteState::review&&record.outcome!=WriteState::awaiting_readback)return false;
  record.outcome=cycle.proposal().state();
  return true;
 }
 return false;
}
std::vector<ProbeRecord> History::reports() const{
 std::vector<ProbeRecord> out;
 out.reserve(records_.size()+points_.size());
 auto row=[](const RecordKey& key){
  const auto& id=key.owner;
  ProbeRecord entry;
  entry.machine=id.machine;entry.epoch=id.epoch;entry.configuration=id.configuration;
  entry.tool=id.tool;entry.calibration=id.calibration;entry.session=id.session;entry.run=id.run;
  entry.system=key.system;entry.timestamp=key.timestamp;
  entry.routine=catalogue[unsigned(key.routine)].key;
  return entry;
 };
 constexpr const char* outcomes[]={"Measured","Awaiting review","Write unverified","Offsets verified",
                                   "Offsets unchanged","Offset conflict","Discarded"};
 for(auto it=records_.rbegin();it!=records_.rend();++it){
  auto entry=row(it->key);
  entry.report=outcomes[unsigned(it->outcome)];
  entry.report+=it->evidence->details;
  out.push_back(std::move(entry));
 }
 // Non-XY reports can displace an older report without evicting its point.
 for(auto it=points_.rbegin();it!=points_.rend();++it){
  auto found=std::find_if(out.begin(),out.end(),[&](const auto& saved){
   return saved.session==it->key.owner.session&&saved.run==it->key.owner.run;
  });
  if(found==out.end()){
   out.push_back(row(it->key));found=out.end()-1;
  }
  found->x=it->x;found->y=it->y;
 }
 return out;
}
std::optional<double> History::distance(const Identity& current,unsigned first,unsigned second) const{
 if(first==second||first>=points_.size()||second>=points_.size())return {};
 const auto& a=points_[first];
 const auto& b=points_[second];
 if(!compatible(a.key.owner,current)||!compatible(b.key.owner,current)||a.key.owner.matches(b.key.owner))return {};
 return std::hypot(a.x-b.x,a.y-b.y);
}
}
