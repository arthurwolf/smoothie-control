#include "internal/protocol.hpp"
#include <cmath>
namespace smoothie_control::machine_detail {
Result<double> parse_decimal(std::string_view text){
 if(text.empty()||text.size()>32)return Result<double>::failure(error("malformed_response","Invalid decimal field"));
 const auto exponent_at=text.find_first_of("eE");
 const auto mantissa=exponent_at==std::string_view::npos?text:text.substr(0,exponent_at);
 if(mantissa.empty())return Result<double>::failure(error("malformed_response","Empty decimal mantissa"));
 std::size_t i=0;if(mantissa[i]=='+'||mantissa[i]=='-')++i;bool digit=false,dot=false;double value=0,scale=1;
 for(;i<mantissa.size();++i){char c=mantissa[i];if(c=='.'&&!dot){dot=true;continue;}if(c<'0'||c>'9')return Result<double>::failure(error("malformed_response","Invalid decimal grammar"));digit=true;if(dot){scale*=10;value+=(c-'0')/scale;}else value=value*10+(c-'0');}
 if(!digit)return Result<double>::failure(error("malformed_response","Decimal requires digits"));
 if(exponent_at!=std::string_view::npos){auto exponent=text.substr(exponent_at+1);bool negative=false;std::size_t offset=0;if(!exponent.empty()&&(exponent[0]=='+'||exponent[0]=='-')){negative=exponent[0]=='-';offset++;}
  if(exponent.size()<=offset||exponent.size()-offset>2)return Result<double>::failure(error("malformed_response","Invalid exponent bound"));
  int power=0;
  for(;offset<exponent.size();++offset){char c=exponent[offset];
  if(c<'0'||c>'9')return Result<double>::failure(error("malformed_response","Invalid exponent grammar"));
  power=power*10+c-'0';
  }value*=std::pow(10.0,negative?-power:power);
 }
 if(!std::isfinite(value)||value>1e12)return Result<double>::failure(error("out_of_range","Decimal outside numeric bound"));
 return Result<double>::success(text.front()=='-'?-value:value);
}

Result<std::string> format_decimal(double value){
 if(!std::isfinite(value)||std::abs(value)>1e9)return Result<std::string>::failure(error("out_of_range","Command value outside numeric bound"));
 // Same rule as TypeScript: magnitude quantized to micro-units, half away from zero.
 const auto scaled=static_cast<std::uint64_t>(std::floor(std::abs(value)*1000000.0+0.5));
 auto text=std::to_string(scaled/1000000);auto fraction=std::to_string(scaled%1000000+1000000).substr(1);
 while(!fraction.empty()&&fraction.back()=='0')fraction.pop_back();
 if(!fraction.empty())text+="."+fraction;
 if(value<0&&scaled!=0)text="-"+text;
 return Result<std::string>::success(std::move(text));
}
Result<std::map<std::string,double>> numeric_fields(std::string_view line){
 std::map<std::string,double> fields;std::size_t i=0;
 while(i<line.size()){
  if(i>0&&line[i-1]!=' '&&line[i-1]!='\t'){++i;continue;}
  const auto begin=i;if(!((line[i]>='A'&&line[i]<='Z')||(line[i]>='a'&&line[i]<='z'))){++i;continue;}while(i<line.size()&&((line[i]>='A'&&line[i]<='Z')||(line[i]>='a'&&line[i]<='z')||(line[i]>='0'&&line[i]<='9')||line[i]=='_'))++i;
  if(i==begin||i>=line.size()||line[i]!=':'){i=begin+1;continue;}std::string name(line.substr(begin,i-begin));++i;while(i<line.size()&&(line[i]==' '||line[i]=='\t'))++i;
  const auto value_begin=i;while(i<line.size()&&((line[i]>='0'&&line[i]<='9')||line[i]=='+'||line[i]=='-'||line[i]=='.'||line[i]=='e'||line[i]=='E'))++i;
  if(i==value_begin)continue;
  if(i<line.size()&&line[i]!=' '&&line[i]!='\t'&&line[i]!='/')return Result<std::map<std::string,double>>::failure(error("malformed_response","Invalid numeric delimiter"));
  auto number=parse_decimal(line.substr(value_begin,i-value_begin));
  if(!number.ok)return Result<std::map<std::string,double>>::failure(number.error);
  if(fields.count(name))return Result<std::map<std::string,double>>::failure(error("malformed_response","Duplicate numeric field"));
  if(fields.size()>=128)return Result<std::map<std::string,double>>::failure(error("receive_overflow","Too many numeric fields"));
  fields.emplace(std::move(name),number.value);
 }
 return Result<std::map<std::string,double>>::success(std::move(fields));
}
}
