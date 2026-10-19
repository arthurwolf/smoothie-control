#include <smoothie_control/core.hpp>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace smoothie_control;
int run_package_cases(const std::string& root);
int main(int argc,char** argv){
 if(argc!=2)return 2;
 const std::string root=argv[1];int failures=run_package_cases(root);unsigned decoded=0;
 for(const auto* name:{"wifi.yaml","wifi-networks.yaml","interfaces.yaml"}){
  const std::string path=root+"/examples/shared-screens/device-v1/responsive/"+name;
  std::ifstream input(path,std::ios::binary);Bytes bytes{std::istreambuf_iterator<char>(input),{}};
  auto result=decode_screen(bytes,Limits{});
  if(!input||!result.ok){++failures;std::cerr<<"Shared screen decode failed "<<name<<": "<<(result.ok?"missing input":result.error.code+": "+result.error.message)<<"\n";}else ++decoded;
 }
 std::cout<<"{\"type\":\"result\",\"shared_screens_decoded\":"<<decoded<<",\"failures\":"<<failures<<"}\n";return failures?1:0;
}
