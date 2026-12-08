#include "internal.hpp"
#include <algorithm>
namespace smoothie_control::plugins {
namespace {
struct Signature {std::vector<std::uint8_t> parameters,results;bool operator==(const Signature& o)const{return parameters==o.parameters&&results==o.results;}};
struct Inspector {
 const Bytes& bytes;const Budgets& limits;ModuleProfile profile=ModuleProfile::plugin;std::size_t at=8,end=0;bool valid=true;std::string reason;
 bool fail(const char* message){valid=false;reason=message;return false;}
 std::uint8_t byte(){if(at>=end){fail("Truncated module section");return 0;}return bytes[at++];}
 U32 u32(){U32 value=0;for(unsigned n=0;n<5;++n){auto b=byte();if(!valid)return 0;if(n==4&&b>15){fail("LEB overflow");return 0;}value|=U32(b&127)<<(n*7);if(!(b&128))return value;}fail("Invalid LEB");return 0;}
 std::string name(){auto size=u32();if(size>256||size>end-at){fail("Module name limit");return {};}std::string s(bytes.begin()+at,bytes.begin()+at+size);at+=size;if(!utf8(s))fail("Invalid UTF-8 module name");return s;}
 std::vector<std::uint8_t> vector(){auto count=u32();if(count>16){fail("Function signature limit");return {};}std::vector<std::uint8_t> out;for(U32 n=0;n<count&&valid;++n)out.push_back(byte());return out;}
 bool member(unsigned value,std::initializer_list<unsigned> values){return std::find(values.begin(),values.end(),value)!=values.end();}
 void raw(std::size_t size){if(size>end-at){fail("Truncated instruction");return;}at+=size;}
 void signed_leb(unsigned maximum){for(unsigned n=0;n<maximum&&valid;++n)if(!(byte()&128))return;fail("Signed LEB overflow");}
 void zero_index(){if(u32()!=0)fail("Only memory/table zero supported");}
 void instruction(unsigned opcode){
  if(member(opcode,{2,3,4})){signed_leb(5);return;}
  if(member(opcode,{0x0c,0x0d,0x10,0x20,0x21,0x22,0x23,0x24,0xd2})){u32();return;}
  if(opcode==0x0e){auto count=u32();if(count>4096){fail("Branch table limit");return;}for(U32 n=0;n<=count&&valid;++n)u32();return;}
  if(opcode==0x11){u32();zero_index();return;}
  if(opcode==0x1c){if(u32()!=1||!member(byte(),{0x7f,0x7e,0x7d,0x7c}))fail("Typed select type");return;}
  if(member(opcode,{0x25,0x26,0x3f,0x40})){zero_index();return;}
  if(opcode>=0x28&&opcode<=0x3e){u32();u32();return;}
  if(opcode==0x41){signed_leb(5);return;}if(opcode==0x42){signed_leb(10);return;}if(opcode==0x43){raw(4);return;}if(opcode==0x44){raw(8);return;}
  if(opcode==0xd0){if(byte()!=0x70)fail("Only funcref supported");return;}
  if(opcode==0xfc){auto extension=u32();if(extension<=7)return;if(extension==8||extension==12){u32();zero_index();return;}if(extension==9||extension==13){u32();return;}if(extension==10||extension==14){zero_index();zero_index();return;}if(member(extension,{11,15,16,17})){zero_index();return;}fail("Unsupported bulk instruction");return;}
  if(member(opcode,{0,1,5,0x0b,0x0f,0x1a,0x1b,0xd1})||(opcode>=0x45&&opcode<=0xc4))return;
  fail("Unsupported instruction: SIMD, threads, GC, exceptions and tail calls disabled");
 }
 bool run(){
  const Bytes magic={0,97,115,109,1,0,0,0};if(bytes.size()<8||!std::equal(magic.begin(),magic.end(),bytes.begin()))return fail("Expected Wasm v1 bytecode");
  std::vector<Signature> types;std::vector<U32> functions;std::map<std::string,std::pair<unsigned,U32>> exports;
  const bool tool=profile==ModuleProfile::system_tool;
  // Plugin imports are keyed by field (module smoothie_control_v1); system tool imports by "module.field", exactly the
  // audited list of native/compiler-wasm/IMPORTS.md.
  const std::map<std::string,Signature> imports=tool?std::map<std::string,Signature>{
    {"smoothie_compiler_v1.source_size",{{0x7f,0x7f},{0x7e}}},{"smoothie_compiler_v1.source_mtime",{{0x7f,0x7f},{0x7e}}},
    {"smoothie_compiler_v1.source_read",{{0x7f,0x7f,0x7e,0x7f,0x7f},{0x7f}}},{"smoothie_compiler_v1.output_write",{{0x7f,0x7f},{0x7f}}},
    {"smoothie_compiler_v1.log",{{0x7f,0x7f,0x7f},{0x7f}}},{"wasi_snapshot_preview1.fd_write",{{0x7f,0x7f,0x7f,0x7f},{0x7f}}},
    {"wasi_snapshot_preview1.fd_seek",{{0x7f,0x7e,0x7f,0x7f},{0x7f}}},{"wasi_snapshot_preview1.fd_close",{{0x7f},{0x7f}}}}
   :std::map<std::string,Signature>{{"host_request",{{0x7f,0x7f},{0x7f}}},{"host_read_event",{{0x7f,0x7f},{0x7f}}},{"host_log",{{0x7f,0x7f,0x7f},{0x7f}}},{"host_now_ms",{{},{0x7c}}}};
  const std::map<std::string,Signature> required=tool?std::map<std::string,Signature>{
    {"_initialize",{{},{}}},{"scc_abi_version",{{},{0x7f}}},{"scc_alloc",{{0x7f},{0x7f}}},{"scc_free",{{0x7f},{}}},
    {"scc_compile",{{0x7f,0x7f},{0x7f}}},{"scc_customize",{{0x7f,0x7f},{0x7f}}}}
   :std::map<std::string,Signature>{{"sc_abi_version",{{},{0x7f}}},{"sc_alloc",{{0x7f},{0x7f}}},{"sc_free",{{0x7f,0x7f},{}}},{"sc_init",{{0x7f,0x7f},{0x7f}}},{"sc_on_event",{{0x7f,0x7f},{0x7f}}},{"sc_shutdown",{{},{0x7f}}}};
  const U32 max_imports=tool?U32(imports.size()):4;
  std::set<unsigned> seen;unsigned previous=0,memories=0;U32 defined_functions=0,code_bodies=0;
  while(valid&&at<bytes.size()){
   end=bytes.size();auto section=byte();auto size=u32();if(size>end-at)return fail("Truncated section");end=at+size;
   if(section){if(seen.count(section))return fail("Duplicate section");seen.insert(section);if(section!=12&&section<previous)return fail("Section order");if(section!=12)previous=section;}
   if(section==8)return fail("Start section prohibited");
   if(section>12)return fail("Unsupported extension");
   if(section==0){auto custom=name();if(custom.rfind("dylink",0)==0)return fail("Dynamic linking prohibited");at=end;}
   else if(section==1){auto count=u32();if(count>4096)return fail("Type count");for(U32 n=0;n<count&&valid;++n){if(byte()!=0x60)return fail("Unsupported type");auto parameters=vector();auto results=vector();for(auto type:parameters)if(!member(type,{0x7f,0x7e,0x7d,0x7c}))return fail("Unsupported value type");for(auto type:results)if(!member(type,{0x7f,0x7e,0x7d,0x7c}))return fail("Unsupported value type");types.push_back({std::move(parameters),std::move(results)});}}
   else if(section==2){auto count=u32();if(count>max_imports)return fail("Import count");std::set<std::string> names;for(U32 n=0;n<count&&valid;++n){auto module=name(),field=name();auto kind=byte();auto key=tool?module+"."+field:field;auto expected=imports.find(key);if((!tool&&module!="smoothie_control_v1")||kind!=0||expected==imports.end()||names.count(key))return fail("Unsupported import");names.insert(key);auto index=u32();if(index>=types.size()||!(types[index]==expected->second))return fail("Import signature");functions.push_back(index);}}
   else if(section==3){auto count=u32();defined_functions=count;if(count>16384)return fail("Function count");for(U32 n=0;n<count&&valid;++n)functions.push_back(u32());}
   else if(section==4){auto count=u32();if(count>1)return fail("Table count limit");for(U32 n=0;n<count&&valid;++n){if(byte()!=0x70||u32()!=1)return fail("Bounded funcref table required");auto initial=u32(),maximum=u32();if(initial>maximum||maximum>4096)return fail("Table element budget");}}
   else if(section==5){memories=u32();if(memories!=1||u32()!=1)return fail("One unshared bounded wasm32 memory required");auto initial=u32(),maximum=u32();if(initial>maximum||maximum>limits.memory_pages)return fail("Memory page budget");}
   else if(section==6){auto count=u32();if(count>4096)return fail("Global count");for(U32 n=0;n<count&&valid;++n){if(!member(byte(),{0x7f,0x7e,0x7d,0x7c,0x70})||byte()>1)return fail("Global type");auto opcode=byte();while(valid&&opcode!=0x0b){if(!member(opcode,{0x41,0x42,0x43,0x44,0x23,0xd0,0xd2}))return fail("Unsupported constant expression");instruction(opcode);opcode=byte();}}}
   else if(section==10){auto count=u32();code_bodies=count;if(count>16384)return fail("Code count");auto section_end=end;for(U32 n=0;n<count&&valid;++n){auto size=u32();if(size>end-at)return fail("Code body size");end=at+size;auto groups=u32();if(groups>4096)return fail("Local groups");std::uint64_t locals=0;for(U32 group=0;group<groups&&valid;++group){locals+=u32();if(locals>4096||!member(byte(),{0x7f,0x7e,0x7d,0x7c,0x70}))return fail("Local budget/type");}while(valid&&at<end)instruction(byte());end=section_end;}}
   else if(section==7){auto count=u32();if(count>4096)return fail("Export count");for(U32 n=0;n<count&&valid;++n){auto field=name();if(exports.count(field))return fail("Duplicate export");auto kind=byte();auto index=u32();exports.emplace(std::move(field),std::make_pair(kind,index));}}
   else at=end;
   if(at!=end)return fail("Section trailing bytes");
  }
  if(!valid)return false;
  if(defined_functions!=code_bodies)return fail("Function/code count mismatch");
  if(memories!=1||!exports.count("memory")||exports["memory"]!=std::make_pair(2u,U32(0)))return fail("Missing memory export");
  for(const auto& pair:required){auto entry=exports.find(pair.first);if(entry==exports.end()||entry->second.first!=0||entry->second.second>=functions.size())return fail("Missing ABI export");auto index=functions[entry->second.second];if(index>=types.size()||!(types[index]==pair.second))return fail("Export signature");}return true;
 }
};
}
Result<void> inspect_module(const Bytes& bytes,const Budgets& limits,ModuleProfile profile){if(bytes.size()>limits.module_bytes)return Result<void>::failure(sc_error("resource_exhausted","Module bytes"));Inspector inspector{bytes,limits,profile};if(!inspector.run())return Result<void>::failure(sc_error("unsupported_module",inspector.reason));return Result<void>::success();}
}
