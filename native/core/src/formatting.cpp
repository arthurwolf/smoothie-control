#include "internal.hpp"
namespace smoothie_control::detail {
std::optional<std::string> format_number(double value,unsigned precision,bool trim){
 if(!std::isfinite(value)||precision>6)return {};
 double factor=std::pow(10.0,double(precision));
 if(std::abs(value)*factor>9007199254740990.0)return {};
 auto scaled=std::uint64_t(std::floor(std::abs(value)*factor+0.5));
 std::string digits=std::to_string(scaled);if(digits.size()<precision+1)digits.insert(0,precision+1-digits.size(),'0');
 if(precision)digits.insert(digits.size()-precision,1,'.');
 if(trim&&precision){while(digits.back()=='0')digits.pop_back();if(digits.back()=='.')digits.pop_back();}
 if(value<0&&scaled)digits.insert(digits.begin(),'-');
 return digits;
}
std::string scalar_text(const JsonValue& value){if(auto s=std::get_if<std::string>(&value.data))return *s;if(auto b=std::get_if<bool>(&value.data))return *b?"true":"false";if(auto n=std::get_if<double>(&value.data))return format_number(*n,6,true).value_or("Unknown");if(std::holds_alternative<std::nullptr_t>(value.data))return "null";return "Unknown";}
}
