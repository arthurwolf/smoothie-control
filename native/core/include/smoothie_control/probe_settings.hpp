#pragma once
#include <smoothie_control/contracts.hpp>
#include <smoothie_control/probe.hpp>
#include <cmath>
#include <algorithm>

namespace smoothie_control::probe_settings {
using Values=JsonValue::Object;
inline bool valid(std::string_view key,const JsonValue& v){
 for(const auto* name:{"double","progressive","protected","measure","check","history","uncertainty"})
  if(key==name)return std::holds_alternative<bool>(v.data);
 const auto* n=std::get_if<double>(&v.data);
 if(!n||!std::isfinite(*n))return false;
 if(key=="reads")return *n>=1&&*n<=5&&std::floor(*n)==*n;
 if(key=="slow")return *n>=5&&*n<=100&&std::fmod(*n,5)==0;
 if(std::abs(*n*100-std::round(*n*100))>1e-7)return false;
 return (key=="target"&&std::abs(*n)<=9999)||(key=="tolerance"&&*n>=0&&*n<=999)||
        (key=="spread"&&*n>=0&&*n<=1);
}
// Stable on-disk tags. Keep the routine name instead of its catalogue index.
// Each number is stored as signed hundredths with a positive bias.
inline constexpr const char* names[]={"double","progressive","protected","measure","check","history",
                                      "uncertainty","reads","slow","target","tolerance","spread"};
inline bool routine_key(const std::string& key){
 return key.size()>2&&key.size()<64&&key.compare(0,2,"p_")==0&&probe::find(key.substr(2));
}
inline bool allowed(const Values& fields){
 if(fields.size()>12)return false;
 for(const auto& [name,value]:fields)if(!valid(name,value))return false;
 return true;
}
inline std::optional<Bytes> encode(const std::string& owner,const Values& routines){
 if(owner.empty()||owner.size()>128||routines.size()>41)return {};
 Bytes bytes{1,uint8_t(owner.size())};
 bytes.insert(bytes.end(),owner.begin(),owner.end());
 bytes.push_back(uint8_t(routines.size()));
 for(const auto& [key,record]:routines){
  const auto* fields=std::get_if<Values>(&record.data);
  if(!routine_key(key)||!fields||!allowed(*fields))return {};
  bytes.push_back(uint8_t(key.size()));
  bytes.insert(bytes.end(),key.begin(),key.end());
  bytes.push_back(uint8_t(fields->size()));
  for(unsigned i=0;i<12;i++){
   auto it=fields->find(names[i]);
   if(it==fields->end())continue;
   bytes.push_back(uint8_t(i));
   if(i<7)bytes.push_back(std::get<bool>(it->second.data)?1:0);
   else{
    auto n=uint32_t(1000000+std::round(std::get<double>(it->second.data)*100));
    for(unsigned j=0;j<3;j++,n>>=8)bytes.push_back(uint8_t(n));
   }
  }
 }
 return bytes;
}
inline std::optional<Values> decode(const std::string& owner,const Bytes& bytes){
 if(owner.empty()||owner.size()>128||bytes.size()<3+owner.size()||bytes[0]!=1||
    bytes[1]!=owner.size()||!std::equal(owner.begin(),owner.end(),bytes.begin()+2))return {};
 size_t pos=2+owner.size();
 const unsigned count=bytes[pos++];
 if(count>41)return {};
 Values result;
 for(unsigned i=0;i<count;i++){
  if(pos>=bytes.size())return {};
  const unsigned length=bytes[pos++];
  if(pos+length>=bytes.size())return {};
  const std::string key(bytes.begin()+pos,bytes.begin()+pos+length);
  pos+=length;
  if(!routine_key(key)||result.count(key))return {};
  Values fields;
  const unsigned n=bytes[pos++];
  if(n>12)return {};
  for(unsigned j=0;j<n;j++){
   if(pos+2>bytes.size())return {};
   const auto tag=bytes[pos++];
   if(tag>=12||fields.count(names[tag]))return {};
   if(tag<7){
    if(bytes[pos]>1)return {};
    fields[names[tag]]=bool(bytes[pos++]);
   }else{
    if(pos+3>bytes.size())return {};
    const int value=bytes[pos]+256*bytes[pos+1]+65536*bytes[pos+2];
    pos+=3;
    fields[names[tag]]=double(value-1000000)/100;
   }
  }
  if(!allowed(fields))return {};
  result[key]=std::move(fields);
 }
 if(pos!=bytes.size())return {};
 return result;
}
}
