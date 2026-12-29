#pragma once
#include "internal.hpp"
#include <smoothie_control/probe.hpp>

namespace smoothie_control::detail::probe_records {
inline std::string key(const ProbeRecord& r){
 return std::to_string(r.session)+"."+std::to_string(r.epoch)+"."+std::to_string(r.run)+"."+std::to_string(r.timestamp);
}
inline std::string mm(double n){return format_number(n,4,true).value_or("Unknown");}
inline bool compatible(const ProbeRecord& a,const ProbeRecord& b){
 return a.session&&a.epoch&&a.configuration&&a.calibration&&a.tool&&!a.machine.empty()&&
        a.run!=b.run&&a.x&&b.x&&a.y&&b.y&&a.session==b.session&&a.machine==b.machine&&
        a.configuration==b.configuration&&a.epoch==b.epoch&&a.calibration==b.calibration&&a.tool==b.tool;
}
// Restored records are display-only. Keep them out of the machine snapshot
// and never allow a reused session or run number to qualify a comparison.
inline std::optional<ProbeRecord> archived(const JsonValue& row){
 const auto* data=object(row);
 if(!data)return {};
 auto n=[&](const char* name){return number(field(*data,name),-1);};
 for(auto id:{"tool","run","system","calibration","timestamp","configuration","epoch","session"}){
  if(!safe_integer(n(id))||n(id)<1||(std::string_view(id)!="timestamp"&&n(id)>4294967295.))return {};
 }
 ProbeRecord r;
 r.routine=string(field(*data,"routine"));
 r.machine=string(field(*data,"machine"));
 r.report=string(field(*data,"report"));
 if(!probe::find(r.routine)||r.machine.empty()||r.machine.size()>512||r.report.size()>1024||n("system")>6)return {};
 r.run=U32(n("run"));r.system=U32(n("system"));r.calibration=U32(n("calibration"));
 r.tool=U32(n("tool"));r.timestamp=std::uint64_t(n("timestamp"));
 if(field(*data,"x")||field(*data,"y")){
  for(auto axis:{"x","y"}){
   auto v=field(*data,axis);
   if(!v||!std::holds_alternative<double>(v->data)||!(std::abs(n(axis))<=1e8))return {};
  }
  r.x=n("x");r.y=n("y");
 }else if(r.report.empty())return {};
 return r;
}
inline JsonValue page(const std::vector<ProbeRecord>* records,const Object& state,const JsonValue* source=nullptr){
 const auto selection=string(field(state,"selected_run"));
 const auto reference=string(field(state,"reference_run"));
 const ProbeRecord *selected=nullptr,*first=nullptr;
 Array items;
 if(records)for(const auto& row:*records){
  const auto* spec=probe::find(row.routine);
  if(!spec)continue;
  const auto id=key(row);
  if(id==selection)selected=&row;
  if(id==reference)first=&row;
  auto label="#"+std::to_string(row.run)+"  "+std::string(spec->title);
  if(row.x)label+=" · XY";
  items.emplace_back(Object{{"key",id},{"text",std::move(label)}});
 }
 std::optional<ProbeRecord> saved;
 std::string heading=first?"From #"+std::to_string(first->run):"History";
 if(const auto* archive=source?object(*source):nullptr){
  const auto* value=field(*archive,"rows");
  const auto* rows=value?array(*value):nullptr;
  const auto warning=string(field(*archive,"warning"));
  if(!warning.empty()&&!first)heading=warning;
  const auto generation=number(field(*archive,"generation"));
  if(!first&&rows&&rows->size()<=80&&safe_integer(generation)&&generation>0){
   for(std::size_t i=0;i<rows->size()&&items.size()<80;i++){
    auto row=archived((*rows)[i]);
    if(!row)continue;
    const auto id="old."+std::to_string(std::uint64_t(generation))+"."+std::to_string(i);
    const auto label="Earlier #"+std::to_string(row->run)+"  "+std::string(probe::find(row->routine)->title);
    items.emplace_back(Object{{"key",id},{"text",label}});
    if(selection==id)saved=std::move(row);
   }
  }
 }
 if(saved)selected=&*saved;
 Object result{{"items",std::move(items)},{"selected",selected!=nullptr},{"point",!saved&&selected&&selected->x.has_value()},
               {"reference",heading}};
 if(selected){
  const auto& r=*selected;
  auto text=std::string(probe::find(r.routine)->title)+"  #"+std::to_string(r.run)+"\n"+r.machine+
   " · T"+std::to_string(r.tool)+" · Active G"+std::to_string(r.system+53)+"\nCalibration "+std::to_string(r.calibration)+
   " · "+std::to_string(r.timestamp)+" ms (host clock)";
  if(saved)text="Earlier session · Read only\n"+text;
  if(r.x&&r.y)text+="\nMachine XY  "+mm(*r.x)+", "+mm(*r.y)+" mm";
  if(first&&first!=selected){
   if(compatible(*first,r))text="XY distance "+mm(std::hypot(*first->x-*r.x,*first->y-*r.y))+" mm\n"+text;
   else text="Incompatible points\n"+text;
  }
  text+="\n"+(r.report.empty()?"Saved point only":r.report);
  result["detail"]=std::move(text);
 }
 return result;
}
}
