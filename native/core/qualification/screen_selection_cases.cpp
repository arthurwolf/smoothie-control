#include "internal.hpp"
#include "components.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
const JsonValue::Object& as_obj(const JsonValue& value){const auto* object=std::get_if<JsonValue::Object>(&value.data);if(!object)throw std::runtime_error("Selection fixture: object expected");return *object;}
const JsonValue::Array& as_arr(const JsonValue& value){const auto* array=std::get_if<JsonValue::Array>(&value.data);if(!array)throw std::runtime_error("Selection fixture: array expected");return *array;}
const std::string& as_str(const JsonValue& value){const auto* text=std::get_if<std::string>(&value.data);if(!text)throw std::runtime_error("Selection fixture: string expected");return *text;}
double as_num(const JsonValue& value){const auto* number=std::get_if<double>(&value.data);if(!number)throw std::runtime_error("Selection fixture: number expected");return *number;}
const JsonValue& member(const JsonValue::Object& object,const char* key){auto found=object.find(key);if(found==object.end())throw std::runtime_error(std::string("Selection fixture: missing ")+key);return found->second;}
std::vector<ScreenFileCandidate> candidates_of(const JsonValue& list){
 std::vector<ScreenFileCandidate> out;
 for(const auto& item:as_arr(list)){
  const auto& entry=as_obj(item);ScreenFileCandidate file;file.path=as_str(member(entry,"path"));
  if(entry.count("fallback")){file.fallback=true;out.push_back(file);continue;}
  file.shape=as_str(member(entry,"shape"))=="round"?Viewport::Shape::round:Viewport::Shape::rect;
  const auto& size=as_arr(member(entry,"size"));file.width=std::uint64_t(as_num(size.at(0)));file.height=file.shape==Viewport::Shape::round?file.width:std::uint64_t(as_num(size.at(1)));out.push_back(file);
 }
 return out;
}
}
// Shared selection cases (contracts/fixtures/screen-selection-v0.1.json), the same file packages/core checks.
int run_screen_selection_cases(const std::string& root){
 int checks=0,failures=0;
 std::ifstream input(root+"/contracts/fixtures/screen-selection-v0.1.json");if(!input)throw std::runtime_error("Missing screen selection fixture");
 const std::string text{std::istreambuf_iterator<char>(input),{}};auto parsed=parse_json_text(text);if(!parsed.ok)throw std::runtime_error("Invalid screen selection fixture: "+parsed.error.message);
 const auto& fixture=as_obj(parsed.value);const auto& sets=as_obj(member(fixture,"candidate_sets"));
 for(const auto& item:as_arr(member(fixture,"cases"))){
  const auto& entry=as_obj(item);const std::string& name=as_str(member(entry,"name"));++checks;
  const auto& set=member(entry,"set");const auto candidates=candidates_of(std::holds_alternative<std::string>(set.data)?member(sets,as_str(set).c_str()):member(entry,"candidates"));
  const auto& view=as_obj(member(entry,"viewport"));Viewport viewport;viewport.shape=as_str(member(view,"shape"))=="round"?Viewport::Shape::round:Viewport::Shape::rect;viewport.width=as_num(member(view,"width"));viewport.height=as_num(member(view,"height"));
  const auto result=select_screen_file(candidates,viewport);const auto& expect=member(entry,"expect");
  bool ok;std::string wanted;
  if(const auto* path=std::get_if<std::string>(&expect.data)){wanted=*path;ok=result.ok&&result.value==*path;}
  else{wanted="error "+as_str(member(as_obj(expect),"error"));ok=!result.ok&&result.error.code==as_str(member(as_obj(expect),"error"));}
  if(!ok){++failures;std::cerr<<"FAIL screen selection "<<name<<": expected "<<wanted<<", got "<<(result.ok?result.value:"error "+result.error.code)<<'\n';}
 }
 std::cout<<"Native screen selection: "<<(checks-failures)<<" passed, "<<failures<<" failed\n";return failures;
}
