#include "internal/protocol.hpp"
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::machine_detail;
int main(){
 int total=0, failed=0;
 for(auto gen:{MachineProfile::Generation::v1,MachineProfile::Generation::v2}){
  for(const auto& name:{"gear-rev2.gcode","gear-rev2.gcode 1234","gear-rev2 1234.gcode","part 2.nc","folder/"}){
   auto entry=parse_job_entry(name,gen); ++total;
   const std::string expected="/sd/"+std::string(name);const bool directory=std::string(name).back()=='/';
   bool ok=entry.ok && entry.value.path==(directory?expected.substr(0,expected.size()-1):expected)
     && entry.value.kind==(directory?"directory":"unknown") && entry.value.selectable==!directory && !entry.value.size;
   std::cout<<(gen==MachineProfile::Generation::v1?"v1":"v2")<<"\t"<<name<<"\t"<<(entry.ok?entry.value.path:"REJECTED")<<"\t"<<(ok?"PASS":"FAIL")<<"\n";
   failed+=!ok;
  }
  for(const auto& bad:{"","..","Could not open directory /sd","aborted","a/b.nc","a\\b.nc"}){
   auto entry=parse_job_entry(bad,gen);++total;failed+=entry.ok;
   std::cout<<(gen==MachineProfile::Generation::v1?"v1":"v2")<<"\t"<<bad<<"\t"<<(entry.ok?"ACCEPTED":"REJECTED")<<"\t"<<(!entry.ok?"PASS":"FAIL")<<"\n";
  }
 }
 std::cout<<"total="<<total<<" failed="<<failed<<"\n";return failed?1:0;
}
