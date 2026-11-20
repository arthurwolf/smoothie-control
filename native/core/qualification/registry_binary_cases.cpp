#include "internal.hpp"
#include "components.hpp"
#include "varint.hpp"
#include "registry_binary.hpp"
#include "registry_json.hpp"
#include <smoothie_control/component_registry.inc>
#include <iostream>
#include <stdexcept>
#include <vector>
// Binary component registry (plan Tasks 2.1 and 2.2): the SCRG bytes compiled into the core must describe exactly the
// kinds of the JSON projection (component_registry.inc, kept as the oracle), unknown kinds stay unknown, corrupt
// bytes fail closed (run under ASan/UBSan by the host core-conformance suite), and a kind is decoded once per process.
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const std::string& message){if(!condition)throw std::runtime_error(message);}
std::vector<std::uint8_t> generated_bytes(){const auto bytes=generated_component_registry_bytes();return {bytes.data,bytes.data+bytes.size};}
const std::vector<std::string>& all_kinds(){
 static const std::vector<std::string> kinds=[]{std::vector<std::string> out;for(const auto& entry:component_registry::kIndex)out.emplace_back(entry.kind);return out;}();
 return kinds;}

void every_kind_equals_json_registry(){
 const auto bytes=generated_bytes();
 BinaryComponentRegistry binary(bytes.data(),bytes.size());
 check(binary.valid(),"the generated SCRG registry is rejected");
 check(binary.count()==component_registry::kComponentCount,"binary registry has "+std::to_string(binary.count())+" kinds, JSON has "+std::to_string(component_registry::kComponentCount));
 check(generated_component_registry().count()==component_registry::kComponentCount,"generated_component_registry() is not the full binary registry");
 for(const auto& entry:component_registry::kIndex){
  const std::string kind(entry.kind);
  const auto expected=component_from_json_text(kind,entry.json);
  check(expected.definition!=nullptr,kind+": JSON oracle rejected: "+expected.problem);
  check(binary.contains(kind),kind+": missing from the binary registry");
  const auto actual=binary.lookup(kind);
  check(actual.definition!=nullptr,kind+": binary lookup failed: "+actual.problem);
  check(*actual.definition==*expected.definition,kind+": binary definition differs from the JSON projection");
  check(generated_component_registry().find(kind)!=nullptr,kind+": generated_component_registry() cannot find it");
 }
 check(generated_component_registry_binary_sha256().size()==64,"binary registry digest missing");
 check(generated_component_registry_binary_sha256()!=generated_component_registry_sha256(),"binary digest must be the .screg digest, not the canonical JSON digest");}

void unknown_kind_returns_null(){
 const auto bytes=generated_bytes();
 BinaryComponentRegistry binary(bytes.data(),bytes.size());
 // Before the first kind, between kinds, after the last, a primitive, an empty and a prefix of a real kind.
 for(const char* kind:{"aaa","accordion_","card_x","zzzz","text","","accord","Accordion"}){
  check(!binary.contains(kind),std::string("unknown kind reported present: ")+kind);
  const auto found=binary.lookup(kind);
  check(found.definition==nullptr&&found.problem.empty(),std::string("unknown kind did not return null: ")+kind);
  check(binary.find(kind)==nullptr,std::string("find returned a definition for ")+kind);
 }
 check(binary.decode_count()==0,"looking up unknown kinds decoded records");}

/** Every kind either decodes to a definition the expander accepts or is null; nothing crashes. */
void lookup_all_safely(const BinaryComponentRegistry& registry){
 for(const auto& kind:all_kinds()){
  const auto found=registry.lookup(kind);
  if(found.definition)check(!component_definition_problem(kind,*found.definition),kind+": corrupt registry produced an invalid definition");
 }}

void corrupt_offsets_fail_closed(){
 const auto pristine=generated_bytes();
 const std::size_t kind_index=read_u32_le(pristine.data()+20),records=read_u32_le(pristine.data()+24),kinds=read_u32_le(pristine.data()+8),strings=read_u32_le(pristine.data()+12);
 const std::size_t middle=kind_index+12*(kinds/2),last=kind_index+12*(kinds-1);
 // Twenty structural bytes: every header field, string-table ends, kind-index entries. Each flip is one the layout check
 // must detect (high bytes of ids/ends, exact offsets), so each must empty the registry.
 const std::size_t structural[20]={0,3,4,6,7,8,15,16,20,24,28,31,32+3,32+4*(strings-1)+3,kind_index+3,kind_index+4,kind_index+8,middle+3,middle+7,last+11};
 for(std::size_t at:structural){
  auto bytes=pristine;bytes[at]^=0xFF;
  BinaryComponentRegistry registry(bytes.data(),bytes.size());
  check(!registry.valid()&&registry.count()==0,"flip at "+std::to_string(at)+" was not rejected");
  for(const auto& kind:all_kinds())check(registry.find(kind)==nullptr&&!registry.contains(kind),"flip at "+std::to_string(at)+" still finds "+kind);
 }
 // A bad record makes only its kind unusable, with a problem the expander reports.
 {
  auto bytes=pristine;bytes[records]=0xEE;
  BinaryComponentRegistry registry(bytes.data(),bytes.size());
  const auto& first=all_kinds().front();
  const auto found=registry.lookup(first);
  check(registry.valid()&&found.definition==nullptr&&!found.problem.empty(),"corrupt record of "+first+" was not refused");
  check(registry.find(all_kinds().back())!=nullptr,"a corrupt first record broke other kinds");
 }
 // Truncation, an empty buffer and a null pointer.
 {BinaryComponentRegistry registry(pristine.data(),pristine.size()-1);check(!registry.valid(),"truncated registry accepted");}
 {BinaryComponentRegistry registry(pristine.data(),0);check(!registry.valid(),"empty registry accepted");}
 {BinaryComponentRegistry registry(nullptr,pristine.size());check(!registry.valid(),"null registry accepted");}
 // Payload sweep: flip bytes across the strings and records. Nothing may crash (ASan/UBSan); any decoded definition must validate.
 const std::size_t step=pristine.size()/251+1;
 for(std::size_t at=32;at<pristine.size();at+=step){
  auto bytes=pristine;bytes[at]^=0x5A;
  BinaryComponentRegistry registry(bytes.data(),bytes.size(),RegistryCacheLimits{4,64*1024});
  if(registry.valid())lookup_all_safely(registry);
 }}

/** Little-endian u32 append. */
void put_u32(std::vector<std::uint8_t>& out,std::uint32_t value){for(int k=0;k<4;k++)out.push_back(std::uint8_t(value>>(8*k)));}

/** A one-kind SCRG registry whose only record is `record` (layout of contracts/components/lib/registry_binary.ts). */
std::vector<std::uint8_t> single_record_registry(const std::string& kind,const std::vector<std::uint8_t>& record){
 std::vector<std::uint8_t> out={'S','C','R','G',1,0,0,0};
 const std::uint32_t string_table=32,kind_index=string_table+4+std::uint32_t(kind.size()),records=kind_index+12;
 for(std::uint32_t value:{1u,1u,string_table,kind_index,records,records+std::uint32_t(record.size())})put_u32(out,value);
 put_u32(out,std::uint32_t(kind.size()));out.insert(out.end(),kind.begin(),kind.end());
 put_u32(out,0);put_u32(out,0);put_u32(out,std::uint32_t(record.size()));
 out.insert(out.end(),record.begin(),record.end());
 return out;}

/** Follow-up to Task 2.1: an array count is bounded by the bytes left, but reserving that many elements at every nesting
 *  level multiplied a corrupt record (1 MiB here: about 97 x 1 Mi x sizeof(JsonValue), several GiB, which exhausts the
 *  32-bit Wasm heap). The reservation is now capped and the record still fails closed. */
void corrupt_array_count_reserves_bounded(){
 check(bounded_reserve(0)==0&&bounded_reserve(5)==5&&bounded_reserve(64)==64&&bounded_reserve(1u<<20)==64&&bounded_reserve(~std::uint64_t(0))==64,"bounded_reserve does not cap the reservation");
 check(bounded_reserve(1000,8)==8,"bounded_reserve ignores its cap");
 constexpr std::size_t record_bytes=1u<<20;
 std::vector<std::uint8_t> record;record.reserve(record_bytes);
 // 97 nested arrays (one more than the depth limit), each claiming as many items as bytes remain, then invalid tags.
 for(int level=0;level<97;level++){record.push_back(6);write_varint(record,record_bytes-record.size()-3);}
 record.resize(record_bytes,0xFF);
 const auto bytes=single_record_registry("deep_arrays",record);
 BinaryComponentRegistry registry(bytes.data(),bytes.size());
 check(registry.valid()&&registry.contains("deep_arrays"),"crafted registry layout rejected");
 const auto found=registry.lookup("deep_arrays");
 check(found.definition==nullptr&&!found.problem.empty(),"corrupt nested array counts were not refused");
 // A wide (not deep) corrupt count: one array claiming every remaining byte (all nulls but an invalid last tag).
 std::vector<std::uint8_t> wide={6};write_varint(wide,record_bytes-4);wide.resize(record_bytes,0);wide.back()=0xEE;
 const auto wide_bytes=single_record_registry("wide_array",wide);
 BinaryComponentRegistry wide_registry(wide_bytes.data(),wide_bytes.size());
 check(wide_registry.valid()&&wide_registry.lookup("wide_array").definition==nullptr,"corrupt wide array count was not refused");}

void kind_decoded_once_across_two_screen_decodes(){
 const auto bytes=generated_bytes();
 BinaryComponentRegistry registry(bytes.data(),bytes.size());
 const std::string text=R"({"schema_version":"0.1","id":"twice","root":{"id":"root","kind":"container","children":[
  {"id":"d","kind":"drawer","open":true,"open_key":"quick_open","title":"Quick settings","children":[{"id":"a","kind":"label","text":"Light on"},{"id":"b","kind":"label","text":"Fan"}]},
  {"id":"c","kind":"label","text":"Below"}]}})";
 const auto parsed=parse_json_text(text);
 check(parsed.ok,"test screen is not JSON: "+parsed.error.message);
 auto first=decode_screen_value(parsed.value,Limits{},&registry);
 check(first.ok,"first decode failed: "+first.error.message);
 const std::size_t after_first=registry.decode_count();
 check(after_first>=2,"expected drawer and label to be decoded, got "+std::to_string(after_first));
 auto second=decode_screen_value(parsed.value,Limits{},&registry);
 check(second.ok,"second decode failed: "+second.error.message);
 check(registry.decode_count()==after_first,"second decode re-decoded kinds: "+std::to_string(after_first)+" -> "+std::to_string(registry.decode_count()));
 check(registry.retained_bytes()>0,"decoded kinds were not retained");}

void cache_evicts_least_recently_used(){
 const auto bytes=generated_bytes();
 BinaryComponentRegistry registry(bytes.data(),bytes.size(),RegistryCacheLimits{2,1024*1024});
 auto held=registry.find("accordion");
 registry.find("badge");registry.find("card");
 check(registry.decode_count()==3,"three distinct kinds must decode three times");
 registry.find("card");registry.find("badge");
 check(registry.decode_count()==3,"recently used kinds were evicted");
 registry.find("accordion");
 check(registry.decode_count()==4,"the least recently used kind was kept beyond max_kinds");
 check(held&&std::get_if<JsonValue::Object>(&held->data)&&*held==*registry.find("accordion"),"an evicted definition held by a caller changed");
 BinaryComponentRegistry uncached(bytes.data(),bytes.size(),RegistryCacheLimits{64,1});
 uncached.find("card");uncached.find("card");
 check(uncached.decode_count()==2&&uncached.retained_bytes()==0,"a kind above the byte budget was cached");}
}

int run_registry_binary_cases(){
 int failed=0,passed=0;
 const std::pair<const char*,void(*)()> cases[]={
  {"every_kind_equals_json_registry",every_kind_equals_json_registry},
  {"unknown_kind_returns_null",unknown_kind_returns_null},
  {"corrupt_offsets_fail_closed",corrupt_offsets_fail_closed},
  {"kind_decoded_once_across_two_screen_decodes",kind_decoded_once_across_two_screen_decodes},
  {"cache_evicts_least_recently_used",cache_evicts_least_recently_used},
  {"corrupt_array_count_reserves_bounded",corrupt_array_count_reserves_bounded},
 };
 for(const auto& [name,run]:cases){
  try{run();++passed;}
  catch(const std::exception& error){++failed;std::cerr<<"FAIL registry_binary "<<name<<": "<<error.what()<<"\n";}
 }
 std::cout<<"Native binary registry cases: "<<passed<<" passed, "<<failed<<" failed\n";
 return failed;}
