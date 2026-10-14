#include "internal/protocol.hpp"
#include <cmath>
namespace smoothie_control::machine_detail {
Result<double> convert_unit(double value,const std::string& from,const std::string& to){
 if(!std::isfinite(value))return Result<double>::failure(error("out_of_range","Nonfinite physical value"));
 if(from==to)return Result<double>::success(value);
 const std::map<std::string,double> length{{"mm",1},{"cm",10},{"m",1000},{"in",25.4}},rate{{"mm/min",1},{"mm/s",60},{"in/min",25.4}};
 const auto* table=length.count(from)&&length.count(to)?&length:rate.count(from)&&rate.count(to)?&rate:nullptr;
 if(!table)return Result<double>::failure(error("invalid_unit","Incompatible or unsupported dimensions"));
 const double converted=value*table->at(from)/table->at(to);
 return std::isfinite(converted)?Result<double>::success(converted):Result<double>::failure(error("out_of_range","Converted value overflow"));
}
}
