#pragma once
#include <smoothie_control/contracts.hpp>
#include <smoothie_control/probe.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace smoothie_control::probe_archive {
// Inert, display-only rows. No command, settings or write authority is
// reconstructible from this format. Storage supplies an integrity digest.
using Rows=std::vector<ProbeRecord>;
constexpr std::size_t limit=128*1024;
inline bool valid(const Rows& rows){
 if(rows.size()>80)return false;
 unsigned reports=0,points=0;
 for(const auto& r:rows){
  if(!r.run||!r.session||!r.epoch||!r.configuration||!r.tool||!r.calibration||!r.system||r.system>6||
     !r.timestamp||r.timestamp>9007199254740991ULL||r.machine.empty()||r.machine.size()>512||
     r.report.size()>1024||r.routine.size()>48||!probe::find(r.routine)||
     bool(r.x)!=bool(r.y)||(!r.x&&r.report.empty()))return false;
  if(r.x&&(!(std::abs(*r.x)<=1e8&&std::abs(*r.y)<=1e8)||++points>40))return false;
  if(!r.report.empty()&&++reports>40)return false;
 }
 return true;
}
inline Rows retain(const Rows& previous,const Rows& current){
 unsigned reports=0,points=0;
 for(const auto& row:current){
  reports+=!row.report.empty();
  points+=row.x.has_value();
 }
 Rows kept;
 for(auto row:previous){
  if(!row.report.empty()&&reports++>=40)row.report.clear();
  if(row.x&&points++>=40){row.x.reset();row.y.reset();}
  if(row.x||!row.report.empty())kept.push_back(std::move(row));
 }
 return kept;
}
inline JsonValue projection(const Rows& previous){
 JsonValue::Array out;
 out.reserve(previous.size());
 for(const auto& r:previous){
  JsonValue::Object row{{"machine",r.machine},{"routine",r.routine},{"report",r.report},
   {"run",double(r.run)},{"session",double(r.session)},{"epoch",double(r.epoch)},
   {"configuration",double(r.configuration)},{"calibration",double(r.calibration)},
   {"system",double(r.system)},{"tool",double(r.tool)},{"timestamp",double(r.timestamp)}};
  if(r.x&&r.y){row["x"]=*r.x;row["y"]=*r.y;}
  out.emplace_back(std::move(row));
 }
 return out;
}
inline std::optional<Bytes> encode(const std::string& owner,const Rows& rows){
 if(owner.empty()||owner.size()>128||!valid(rows))return {};
 Bytes bytes{'S','C','P',1};
 auto put=[&](uint64_t v,unsigned n){
  for(unsigned i=0;i<n;++i,v>>=8)bytes.push_back(uint8_t(v));
 };
 auto text=[&](const std::string& v){
  put(v.size(),2);bytes.insert(bytes.end(),v.begin(),v.end());
 };
 auto coordinate=[&](double v){
  uint64_t bits;
  static_assert(sizeof(bits)==sizeof(v));
  std::memcpy(&bits,&v,sizeof(v));put(bits,8);
 };
 text(owner);put(rows.size(),1);
 for(const auto& r:rows){
  text(r.machine);text(r.routine);text(r.report);
  for(auto id:{r.run,r.session,r.epoch,r.configuration,r.calibration,r.system,r.tool})put(id,4);
  put(r.timestamp,8);put(r.x.has_value(),1);
  if(r.x){coordinate(*r.x);coordinate(*r.y);}
 }
 if(bytes.size()>limit-64)return {};
 return bytes;
}
inline std::optional<Rows> decode(const std::string& owner,const Bytes& bytes){
 if(owner.empty()||owner.size()>128||bytes.size()<7||bytes.size()>limit-64||
    std::memcmp(bytes.data(),"SCP\1",4)!=0)return {};
 std::size_t pos=4;
 bool ok=true;
 auto take=[&](unsigned n)->uint64_t{
  if(n>bytes.size()-pos){ok=false;return 0;}
  uint64_t v=0;
  for(unsigned i=0;i<n;i++)v|=uint64_t(bytes[pos++])<<(8*i);
  return v;
 };
 auto text=[&](unsigned maximum)->std::string{
  const auto n=take(2);
  if(n>maximum||n>bytes.size()-pos){ok=false;return {};}
  pos+=n;
  return {bytes.begin()+pos-n,bytes.begin()+pos};
 };
 auto coordinate=[&](){
  auto bits=take(8);
  double v;
  std::memcpy(&v,&bits,sizeof(v));return v;
 };
 if(text(128)!=owner)return {};
 const auto n=take(1);
 if(!ok||n>80)return {};
 Rows rows(n);
 for(auto& r:rows){
  r.machine=text(512);r.routine=text(48);r.report=text(1024);
  for(auto* id:{&r.run,&r.session,&r.epoch,&r.configuration,&r.calibration,&r.system,&r.tool})*id=U32(take(4));
  r.timestamp=take(8);
  const auto point=take(1);
  if(!ok||point>1)return {};
  if(point){r.x=coordinate();r.y=coordinate();}
 }
 if(!ok||pos!=bytes.size()||!valid(rows))return {};
 return rows;
}
}
