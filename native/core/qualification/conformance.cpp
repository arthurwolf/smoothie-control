#include "internal.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
std::string read_file(const std::string& path) {
 std::ifstream stream(path,std::ios::binary);
 if(!stream)throw std::runtime_error("Cannot open fixture: "+path);
 return {std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
}
Bytes bytes(const std::string& text){return {text.begin(),text.end()};}
Result<JsonValue> run_case(const Object& fixture,const std::string& root) {
 const auto op=string(field(fixture,"op")),input=string(field(fixture,"input"));Limits limits;
 if(op=="yaml")return read_restricted_yaml(bytes(input),limits,string(field(fixture,"id")));
 if(op=="path"){auto value=normalize_content_path(input);return value.ok?Result<JsonValue>::success(value.value):Result<JsonValue>::failure(value.error);}
 if(op=="binding"){
  auto expression=parse_binding(input,limits);if(!expression.ok)return Result<JsonValue>::failure(expression.error);
  BindingSnapshot snapshot;snapshot.screen={{"x",3},{"first",Object{{"a",1}}},{"second",Object{{"a",1}}}};snapshot.session={{"y",4}};snapshot.machine=Object{};snapshot.capabilities={{"motion",true}};
  auto value=evaluate_binding(expression.value,snapshot,limits);if(value.known)return Result<JsonValue>::success(value.value);value.reason.code="unknown";return Result<JsonValue>::failure(value.reason);
 }
 if(op=="number"){NodeDefinition node;node.id="number";node.kind=PrimitiveKind::number_input;node.min=-10;node.max=10;node.step=0.5;auto value=commit_number(input,node);return value.ok?Result<JsonValue>::success(value.value):Result<JsonValue>::failure(value.error);}
 if(op=="screen"){auto value=decode_screen(bytes(input),limits);return value.ok?Result<JsonValue>::success(value.value.id):Result<JsonValue>::failure(value.error);}
 if(op=="theme"){auto value=decode_theme(bytes(read_file(root+"/"+input)),limits,input);return value.ok?Result<JsonValue>::success(value.value.id):Result<JsonValue>::failure(value.error);}
 if(op=="sha256")return Result<JsonValue>::success(sha256(bytes(input)));
 throw std::runtime_error("Unknown fixture operation "+op);
}
}
int run_runtime_cases(const std::string& root);
int run_package_cases(const std::string& root);
int run_limits_cases();
int run_trace(const std::string& root);
int main(int argc,char** argv) {
 if(argc==3&&std::string(argv[2])=="--trace")return run_trace(argv[1]);
 if(argc!=2){std::cerr<<"Expected repository root\n";return 2;}
 try {
  std::ifstream fixtures(std::string(argv[1])+"/contracts/fixtures/runtime-v0.1.jsonl");if(!fixtures)throw std::runtime_error("Missing shared fixtures");
  std::string line;std::size_t passed=0,failed=0;
  while(std::getline(fixtures,line)){
   auto parsed=read_restricted_yaml(bytes(line),Limits{});if(!parsed.ok||!object(parsed.value))throw std::runtime_error("Invalid fixture envelope");
   const auto& fixture=*object(parsed.value);auto result=run_case(fixture,argv[1]);auto expected=field(fixture,"want");auto error=string(field(fixture,"error"));
   bool valid=error.empty()?result.ok&&expected&&result.value==*expected:!result.ok&&(error=="invalid"||result.error.code==error);
   if(!error.empty()&&string(field(fixture,"op"))=="yaml")valid=valid&&result.error.source_line&&*result.error.source_line>=1;
   if(valid)++passed;else{++failed;std::cerr<<"FAIL "<<string(field(fixture,"id"))<<": "<<(result.ok?"unexpected value/success":result.error.code+": "+result.error.message)<<"\n";}
  }
  std::cout<<"Native shared conformance: "<<passed<<" passed, "<<failed<<" failed\n";failed+=std::size_t(run_runtime_cases(argv[1]));failed+=std::size_t(run_package_cases(argv[1]));failed+=std::size_t(run_limits_cases());return failed?1:0;
 }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 2;}
}
