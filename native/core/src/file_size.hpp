#pragma once
#include <string>

namespace smoothie_control::detail {
// Controller byte counts arrive as decimal strings. Keep the full precision for sorting.
inline std::string byte_digits(const std::string& value){
 if(value.empty()||value.find_first_not_of("0123456789")!=std::string::npos)return {};
 const auto first=value.find_first_not_of('0');
 return first==std::string::npos?"0":value.substr(first);
}

inline std::string file_size_label(const std::string& value){
 const auto digits=byte_digits(value);
 if(digits.empty())return "—";
 if(digits.size()<4)return digits+"B";
 constexpr const char* units[]={"B","kB","MB","GB","TB","PB","EB","ZB","YB"};
 auto unit=(digits.size()-1)/3;
 if(unit>8)return digits+"B";
 const auto cut=digits.size()-3*unit;
 // At most three whole digits and a tenth. Carry rounding across SI boundaries.
 unsigned tenths=0;
 for(std::size_t i=0;i<=cut;++i)tenths=10*tenths+(digits[i]-'0');
 if(digits[cut+1]>='5')++tenths;
 if(tenths==10000&&unit<8){tenths=10;++unit;}
 auto label=std::to_string(tenths/10);
 if(tenths%10)label+="."+std::to_string(tenths%10);
 return label+units[unit];
}
}
