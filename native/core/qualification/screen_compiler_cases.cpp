#include "internal.hpp"
#include <smoothie_control/screen_compiler.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>
// Screen compiler library sc_compiler (plan Task 3.3). Run under ASan/UBSan by the sanitized native qualification and
// the host core-conformance suite, and as WebAssembly by native/wasm/conformance.sh.
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const std::string& message){if(!condition)throw std::runtime_error(message);}
Bytes bytes_of(const std::string& text){return Bytes(text.begin(),text.end());}
Bytes read_file(const std::filesystem::path& path){std::ifstream file(path,std::ios::binary);if(!file)throw std::runtime_error("cannot read "+path.string());return {std::istreambuf_iterator<char>(file),{}};}
std::array<std::uint8_t,32> digest_of(const Bytes& bytes){
 const auto hex=sha256(bytes);std::array<std::uint8_t,32> out{};
 for(std::size_t k=0;k<32;k++)out[k]=std::uint8_t(std::stoul(hex.substr(2*k,2),nullptr,16));
 return out;}
std::string join(const std::vector<CompileDiagnostic>& list){std::string out;for(const auto& d:list)out+=d.path+":"+std::to_string(d.line)+":"+std::to_string(d.column)+" "+d.code+" "+d.message+"; ";return out;}

/** An in-memory `src/` tree; every file gets a distinct stamp so a recorded stamp can be traced to its file. */
struct Tree {
 std::map<std::string,Bytes> files;std::map<std::string,SourceStamp> stamps;mutable std::vector<std::string> reads;
 void put(const std::string& path,const std::string& text){files[path]=bytes_of(text);stamps[path]={files[path].size(),1763600000+std::int64_t(stamps.size())};}
 SourceReader reader()const{return [this](std::string_view path)->std::optional<SourceFile>{
  reads.emplace_back(path);auto at=files.find(std::string(path));if(at==files.end())return std::nullopt;
  return SourceFile{at->first,at->second,stamps.at(at->first)};};}
};

/** The targets of the supported S3 boards, as firmware/tools/list_targets.py writes them. */
std::vector<std::pair<std::string,Viewport>> board_targets(const std::filesystem::path& root){
 std::ifstream file(root/"tools/screen-compiler/targets.txt");check(bool(file),"tools/screen-compiler/targets.txt missing");
 std::vector<std::pair<std::string,Viewport>> out;std::string line;
 while(std::getline(file,line)){
  if(line.empty()||line[0]=='#')continue;
  const auto key=line.substr(0,line.find(' '));Viewport v;
  if(key.rfind("round-",0)==0){v.shape=Viewport::Shape::round;v.width=v.height=std::stod(key.substr(6));}
  else{check(key.rfind("rect-",0)==0,"bad target line "+line);const auto x=key.find('x');v.width=std::stod(key.substr(5,x-5));v.height=std::stod(key.substr(x+1));}
  check(target_key(v)==key,"target key does not round trip: "+key);
  out.emplace_back(key,v);
 }
 check(out.size()>=4,"too few board targets");
 return out;}

/** demos/3d-printer staged as the interface folder `3d-printer`, read straight from the repository. */
SourceReader demo_reader(const std::filesystem::path& root){
 return [root](std::string_view path)->std::optional<SourceFile>{
  const std::string text(path);const std::string prefix="3d-printer/";
  if(text.rfind(prefix,0)!=0)return std::nullopt;
  const auto file=root/"demos/3d-printer"/text.substr(prefix.size());
  if(!std::filesystem::is_regular_file(file))return std::nullopt;
  auto bytes=read_file(file);const SourceStamp stamp{bytes.size(),1763600000};
  return SourceFile{text,std::move(bytes),stamp};};}

void compiles_every_demo_screen_for_every_target(const std::string& root_text){
 const std::filesystem::path root(root_text);const auto demo=root/"demos/3d-printer";
 std::vector<std::string> screens;
 for(const auto& entry:std::filesystem::recursive_directory_iterator(demo)){
  const auto name=entry.path().filename().string();
  if(!entry.is_regular_file()||entry.path().extension()!=".yaml"||name=="package.yaml"||name=="interface.yaml"||name=="config.yaml")continue;
  screens.push_back("3d-printer/"+std::filesystem::relative(entry.path(),demo).generic_string());
 }
 std::sort(screens.begin(),screens.end());check(screens.size()>20,"too few demo screens");
 const auto package=read_file(demo/"package.yaml");std::size_t compiled=0,bytes=0;
 for(const auto& [key,viewport]:board_targets(root)){
  for(const auto& path:screens){
   CompileInput input;input.source_path=path;input.target=viewport;input.read=demo_reader(root);input.pc_stamps=true;
   input.registry=&generated_component_registry();input.registry_sha256=generated_registry_sha256_bytes();
   const auto result=compile_source(input);
   check(result.ok,path+" for "+key+": "+join(result.diagnostics));
   check(result.diagnostics.empty(),path+": a successful compile reported diagnostics");
   const auto& h=result.header;
   check(h.kind==PackKind::screen&&h.target==key&&h.source_path==path&&h.pc_stamps,path+": header kind/target/source path differ");
   const auto source=read_file(root/"demos"/path);
   check(h.source.size==source.size()&&h.source.sha256==digest_of(source),path+": source stamp differs");
   check(h.registry_sha256==generated_registry_sha256_bytes()&&h.compiler_sha256==compiler_identity_sha256(),path+": header digests differ");
   check(h.dependencies.size()==1&&h.dependencies[0].path=="3d-printer/package.yaml"&&h.dependencies[0].stamp.sha256==digest_of(package),path+": package.yaml dependency missing");
   // The pack header equals the one the result reports, and the body equals the direct decode for this viewport.
   const auto read=read_pack_header(result.pack.data(),result.pack.size(),Limits{});
   check(read.ok&&read.value.target==key&&read.value.source_path==path&&read.value.links==h.links,path+": pack header differs from the result");
   auto direct=decode_screen_bytes(source,Limits{},path,&generated_component_registry(),&viewport);
   check(direct.ok,path+": direct decode failed");
   auto back=decode_screen_pack(result.pack.data(),result.pack.size(),Limits{});
   check(back.ok,path+": pack does not decode: "+back.error.message);
   check(*back.value==direct.value,path+" for "+key+": decoded pack differs from the direct decode");
   for(const auto& link:h.links)check(link.rfind("3d-printer/",0)==0||link.rfind("shared/",0)==0,path+": unresolved link "+link);
   ++compiled;bytes+=result.pack.size();
  }
 }
 std::cout<<"Screen compiler: "<<compiled<<" demo packs ("<<screens.size()<<" screens x "<<board_targets(root).size()<<" targets, "<<bytes<<" bytes)\n";}

const char* kScreen=R"(schema_version: "0.1"
id: "home"
theme: "theme.yaml"
frame: "shared/frames/round.yaml"
root:
  kind: "container"
  id: "home-root"
  children:
    - {kind: "button", id: "jog", text: "Jog", events: {activate: [{kind: navigate, target: "jog.yaml"}]}}
    - {kind: "button", id: "gestures", text: "Gestures", events: {activate: [{kind: navigate, target: "shared/gestures-v1/settings.yaml"}]}}
)";
const char* kFrame=R"(schema_version: "0.1"
id: "round-frame"
root:
  kind: "container"
  id: "frame-root"
  children:
    - {kind: "container", id: "outlet", outlet: true}
)";
const char* kPackage=R"(schema_version: "0.1"
package_id: "test.cnc"
package_version: "1.0.0"
entry_screen: "home.yaml"
theme: "theme.yaml"
)";
/** A real theme with `extends:` inserted after its schema_version line. */
std::string theme_text(const std::filesystem::path& root,const std::string& id,const std::optional<std::string>& extends){
 const auto bytes=read_file(root/"themes/blueprint-dark.yaml");std::string text(bytes.begin(),bytes.end());
 const auto at=text.find("id: blueprint-dark");check(at!=std::string::npos,"theme fixture changed");
 text.replace(at,std::string("id: blueprint-dark").size(),"id: "+id+(extends?"\nextends: \""+*extends+"\"":""));
 return text;}
Tree cnc_tree(const std::filesystem::path& root){
 Tree t;t.put("cnc/package.yaml",kPackage);t.put("cnc/home.yaml",kScreen);t.put("cnc/theme.yaml",theme_text(root,"cnc",std::string("shared/themes/base.yaml")));
 t.put("shared/themes/base.yaml",theme_text(root,"base",std::nullopt));t.put("shared/frames/round.yaml",kFrame);
 return t;}
CompileInput input_for(const Tree& t,const std::string& path){CompileInput in;in.source_path=path;in.target.width=in.target.height=360;in.target.shape=Viewport::Shape::round;in.read=t.reader();
 in.registry=&generated_component_registry();in.registry_sha256=generated_registry_sha256_bytes();return in;}

void axis_parameter_declaration_survives_compilation(const std::string& root){
 auto tree=cnc_tree(root);
 const std::string path="cnc/home.yaml";
 const std::string parameters="\nparameters:\n  axis:\n    values: [X, Y, Z]\n    default: Z\n";
 tree.put(path,std::string(kScreen)+parameters);
 const auto compiled=compile_source(input_for(tree,path));
 check(compiled.ok,"screen with declared axis parameter: "+join(compiled.diagnostics));
 const auto decoded=decode_screen_pack(compiled.pack.data(),compiled.pack.size(),Limits{});
 check(decoded.ok,"compiled screen did not decode");
 const auto json=screen_json(*decoded.value);
 const auto& fields=std::get<Object>(json.data);
 check(fields.count("parameters")==1,"compiled screen lost the parameter declaration");
 const auto& definitions=std::get<Object>(fields.at("parameters").data);
 const auto& axis=std::get<Object>(definitions.at("axis").data);
 check(std::get<std::string>(axis.at("default").data)=="Z","compiled default differs");
 check(std::get<Array>(axis.at("values").data).size()==3,"compiled axis domain differs");
 tree.put(path,std::string(kScreen)+"\nparameters:\n  axis:\n    values: [X, Y, Z]\n    default: A\n");
 check(!compile_source(input_for(tree,path)).ok,"accepted a default outside the axis domain");
}

void preview_accepts_axis_readout_and_rejects_a_changed_action(const std::string& root){
 auto tree=cnc_tree(root);
 const std::string path="cnc/home.yaml";
 const auto input=input_for(tree,path);
 const auto& original=tree.files.at(path);
 const auto with_readout=std::string(kScreen)+
     "    - {kind: value, id: axis-position, bindings: {value: machine.axes.z.value}}\n";
 tree.put("shared/gestures-v1/settings.yaml","schema_version: \"0.1\"\nid: gestures\nroot: {id: root, kind: container}\n");
 const auto missing=compile_screen_edit_preview(input,original,bytes_of(with_readout));
 check(!missing.ok&&!missing.diagnostics.empty()&&missing.diagnostics.front().code=="dependency_missing",
       "admitted a missing linked screen");
 tree.put("cnc/jog.yaml","not-a-screen: true\n");
 const auto invalid=compile_screen_edit_preview(input,original,bytes_of(with_readout));
 check(!invalid.ok&&!invalid.diagnostics.empty()&&invalid.diagnostics.front().code=="edit_link_invalid",
       "admitted an invalid linked screen");
 tree.put("cnc/jog.yaml","schema_version: \"0.1\"\nid: jog\nroot: {id: root, kind: container}\n");
 const auto preview=compile_screen_edit_preview(input,original,bytes_of(with_readout));
 check(preview.ok,"axis readout preview rejected: "+join(preview.diagnostics));
 check(tree.files.at(path)==bytes_of(kScreen),"preview modified the original source");
 const auto decoded=decode_screen_pack(preview.pack.data(),preview.pack.size(),Limits{});
 check(decoded.ok&&decoded.value->root.children.back().id=="axis-position","preview pack did not contain the readout");


 const auto parameterized=std::string(kScreen)+"parameters:\n  axis: {values: [X, Y, Z], default: Z}\n";
 const std::string selector="parameters.axis == 'X' ? machine.axes.x.value : "
     "parameters.axis == 'Y' ? machine.axes.y.value : machine.axes.z.value";
 const auto with_selected_position=[&](const std::string& expression){
  return bytes_of(std::string(kScreen) +
      "    - id: selected-position\n      kind: value\n      bindings:\n        value: \""+expression+"\"\n"+
      parameterized.substr(std::string(kScreen).size()));
 };
 const auto selected=compile_screen_edit_preview(input,bytes_of(parameterized),with_selected_position(selector));
 check(selected.ok,"selected-axis readout preview rejected: "+join(selected.diagnostics));
 const auto incomplete=compile_screen_edit_preview(input,bytes_of(parameterized),
     with_selected_position("parameters.axis == 'X' ? machine.axes.x.value : machine.axes.z.value"));
 check(!incomplete.ok&&!incomplete.diagnostics.empty()&&incomplete.diagnostics.front().code=="screen_edit_policy",
       "axis selector routed Y to Z");
 const auto unrelated=compile_screen_edit_preview(input,bytes_of(parameterized),
     with_selected_position("parameters.axis == 'X' ? session.private : machine.axes.z.value"));
 check(!unrelated.ok&&!unrelated.diagnostics.empty()&&unrelated.diagnostics.front().code=="screen_edit_policy",
       "unrelated state lookup was admitted");
 auto changed=with_readout;
 const auto target=changed.find("target: \"jog.yaml\"");
 check(target!=std::string::npos,"missing navigation fixture");
 changed.insert(target,"if: \"false\", ");
 const auto rejected=compile_screen_edit_preview(input,original,bytes_of(changed));
 check(!rejected.ok&&!rejected.diagnostics.empty()&&rejected.diagnostics.front().code=="screen_edit_policy",
       "changed action guard was admitted");
}

void records_theme_and_library_dependencies_with_sha(const std::string& root){
 const auto t=cnc_tree(root);
 const auto screen=compile_source(input_for(t,"cnc/home.yaml"));
 check(screen.ok,"home does not compile: "+join(screen.diagnostics));
 // Dependencies are sorted by path; the theme's extends chain and the shared frame (the shared library) are included.
 std::vector<std::string> paths;for(const auto& d:screen.header.dependencies)paths.push_back(d.path);
 const std::vector<std::string> expected{"cnc/package.yaml","cnc/theme.yaml","shared/frames/round.yaml","shared/themes/base.yaml"};
 check(paths==expected,"screen dependencies differ");
 for(const auto& d:screen.header.dependencies){
  check(d.stamp.sha256==digest_of(t.files.at(d.path)),d.path+": dependency digest differs");
  check(d.stamp.size==t.stamps.at(d.path).size&&d.stamp.mtime==t.stamps.at(d.path).mtime,d.path+": dependency stamp differs");
 }
 check(screen.header.source.mtime==t.stamps.at("cnc/home.yaml").mtime&&screen.header.source.sha256==digest_of(t.files.at("cnc/home.yaml")),"source stamp differs");
 check((screen.header.links==std::vector<std::string>{"cnc/jog.yaml","shared/gestures-v1/settings.yaml"}),"links differ");
 // The interface theme named by package.yaml compiles as a theme pack depending on its parent.
 const auto theme=compile_source(input_for(t,"cnc/theme.yaml"));
 check(theme.ok,"theme does not compile: "+join(theme.diagnostics));
 check(theme.header.kind==PackKind::theme,"package theme did not compile as a theme pack");
 paths.clear();for(const auto& d:theme.header.dependencies)paths.push_back(d.path);
 check((paths==std::vector<std::string>{"cnc/package.yaml","shared/themes/base.yaml"}),"theme dependencies differ");
 auto decoded=decode_theme_pack(theme.pack.data(),theme.pack.size(),Limits{});
 check(decoded.ok&&decoded.value.id=="cnc"&&decoded.value.extends==std::optional<std::string>("shared/themes/base.yaml"),"theme pack body differs");
 // A shared frame compiles as a screen with no package dependency (shared/ has no package.yaml).
 const auto frame=compile_source(input_for(t,"shared/frames/round.yaml"));
 check(frame.ok&&frame.header.kind==PackKind::screen&&frame.header.dependencies.empty(),"shared frame: "+join(frame.diagnostics));
 // Same input, same bytes: the compiler is deterministic.
 check(compile_source(input_for(t,"cnc/home.yaml")).pack==screen.pack,"two compiles differ");}

void syntax_error_yields_diagnostic_with_line_and_column(const std::string&){
 Tree t;t.put("cnc/bad.yaml","schema_version: \"0.1\"\nid: \"bad\"\nroot:\n  kind: \"container\"\n  children:\n    - kind: \"text\"\n   text: \"misindented\"\n");
 const auto result=compile_source(input_for(t,"cnc/bad.yaml"));
 check(!result.ok&&result.pack.empty(),"a bad indent compiled");
 check(result.diagnostics.size()==1,"expected one diagnostic: "+join(result.diagnostics));
 const auto& d=result.diagnostics[0];
 check(d.path=="cnc/bad.yaml"&&d.line==7&&d.column>0&&!d.code.empty()&&!d.message.empty(),"diagnostic position differs: "+join(result.diagnostics));}

void unknown_component_kind_is_a_diagnostic_not_a_crash(const std::string&){
 Tree t;t.put("cnc/odd.yaml","schema_version: \"0.1\"\nid: \"odd\"\nroot:\n  kind: \"container\"\n  children:\n    - {kind: \"no_such_component_kind\", id: \"x\"}\n");
 const auto result=compile_source(input_for(t,"cnc/odd.yaml"));
 check(!result.ok&&result.diagnostics.size()==1,"unknown kind: "+join(result.diagnostics));
 check(result.diagnostics[0].path=="cnc/odd.yaml"&&result.diagnostics[0].line==6,"unknown kind diagnostic position: "+join(result.diagnostics));}

void missing_dependency_is_a_diagnostic(const std::string& root){
 for(const char* missing:{"cnc/theme.yaml","shared/frames/round.yaml","shared/themes/base.yaml"}){
  auto t=cnc_tree(root);t.files.erase(missing);
  const auto result=compile_source(input_for(t,"cnc/home.yaml"));
  check(!result.ok&&!result.diagnostics.empty(),std::string(missing)+": compiled without its dependency");
  const auto found=std::find_if(result.diagnostics.begin(),result.diagnostics.end(),[&](const CompileDiagnostic& d){return d.code=="dependency_missing"&&d.path==missing;});
  check(found!=result.diagnostics.end(),std::string(missing)+": no dependency_missing diagnostic: "+join(result.diagnostics));
 }
 // A missing source is a diagnostic too, and so is a reference escaping the source tree.
 Tree t;const auto none=compile_source(input_for(t,"cnc/none.yaml"));
 check(!none.ok&&none.diagnostics.size()==1&&none.diagnostics[0].code=="source_missing","missing source: "+join(none.diagnostics));
 auto escape=cnc_tree(root);escape.put("cnc/home.yaml",std::string(kScreen).replace(std::string(kScreen).find("theme.yaml"),10,"../x.yaml"));
 const auto bad=compile_source(input_for(escape,"cnc/home.yaml"));
 check(!bad.ok,"a theme reference outside the source tree compiled: "+join(bad.diagnostics));}

void pc_stamps_flag_written(const std::string& root){
 const auto t=cnc_tree(root);
 for(bool pc:{true,false}){
  auto in=input_for(t,"cnc/home.yaml");in.pc_stamps=pc;
  const auto result=compile_source(in);check(result.ok,"home does not compile");
  check(result.pack.size()>9&&result.pack[9]==(pc?1:0),"stamp_origin byte differs");
  auto header=read_pack_header(result.pack.data(),result.pack.size(),Limits{});
  check(header.ok&&header.value.pc_stamps==pc&&result.header.pc_stamps==pc,"pc_stamps not written");
 }
 // A caller-supplied compiler identity and registry digest are written verbatim; another registry needs its digest.
 auto in=input_for(t,"cnc/home.yaml");std::array<std::uint8_t,32> id{};id.fill(0x42);in.compiler_sha256=id;
 const auto result=compile_source(in);check(result.ok&&result.header.compiler_sha256==id,"compiler identity not written");
 std::array<std::uint8_t,32> other{};other.fill(0x24);in.registry_sha256=other;
 check(compile_source(in).header.registry_sha256==other,"registry digest not written");
 in.registry_sha256.reset();
 const auto missing=compile_source(in);check(!missing.ok&&missing.diagnostics.size()==1&&missing.diagnostics[0].code=="registry_missing","a compile without a registry digest succeeded");
 check(compiled_format_line(generated_registry_sha256_bytes())=="scpk "+std::to_string(kPackFormatVersion)+" abi "+std::to_string(kCompilerAbi)+" registry "+std::string(generated_component_registry_binary_sha256()),"FORMAT line differs");}

void customize_source_wraps_customize_screen_yaml(const std::string& root){
 const auto bytes=read_file(std::filesystem::path(root)/"demos/3d-printer/print-confirm.yaml");
 ScreenCustomization c;c.screen_id="nope";c.node_id="nope";
 const auto wrapped=customize_source(bytes,bytes,c,Limits{},&generated_component_registry());
 const auto direct=customize_screen_yaml(bytes,bytes,c,Limits{},&generated_component_registry());
 check(wrapped.ok==direct.ok&&(!direct.ok||wrapped.value==direct.value.bytes)&&(direct.ok||wrapped.error.code==direct.error.code),"customize_source differs from customize_screen_yaml");}

void references_resolve_against_the_interface_folder(const std::string&){
 check(resolve_source_reference("cnc/sub/home.yaml","jog.yaml")=="cnc/jog.yaml","relative reference");
 check(resolve_source_reference("cnc/home.yaml","shared/a/b.yaml")=="shared/a/b.yaml","shared reference");
 check(resolve_source_reference("shared/a/b.yaml","shared/a/c.yaml")=="shared/a/c.yaml","shared to shared");
 check(resolve_source_reference("shared/a/b.yaml","c.yaml").empty(),"relative reference inside shared/ resolved");
 check(resolve_source_reference("cnc/home.yaml","../x.yaml").empty()&&resolve_source_reference("cnc/home.yaml","/x.yaml").empty(),"escaping reference resolved");}

void fixed_rail_jog_pack(const std::string& root) {
 for (const std::string path : {"interface-sets/lathe/jog-axis.yaml",
                                "interface-sets/universal-small/jog-axis.yaml",
                                "shared-screens/machine-v1/motion/jog-axis.yaml"}) {
  CompileInput input;
  input.source_path = path;
  input.target.width = 640;
  input.target.height = 172;
  input.registry = &generated_component_registry();
  input.registry_sha256 = generated_registry_sha256_bytes();
  Tree tree;
  tree.files[path] = read_file(std::filesystem::path(root)/"examples"/path);
  tree.stamps[path] = {tree.files[path].size(), 0};
  input.read = tree.reader();
  const auto compiled = compile_source(input);
  check(compiled.ok, path + ": " + join(compiled.diagnostics));
  const auto decoded = decode_screen_pack(compiled.pack.data(), compiled.pack.size(), input.limits);
  check(decoded.ok, path + ": " + decoded.error.message);
  const auto original = decode_screen_bytes(tree.files[path], input.limits, path, input.registry, &input.target);
  check(original.ok, path + ": " + original.error.message);
  check(original.value.variants.size() == decoded.value->variants.size(),
        path + ": changed variant indices");
  auto expected = original.value;
  for (std::size_t i = 0; i < expected.variants.size(); ++i) {
   auto& variant = expected.variants[i];
   if (!variant.root.id.empty() && decoded.value->variants[i].root.id.empty()) {
    check(variant.priority < 28, path + ": pruned a possible winner");
    variant.root = NodeDefinition{};
   }
  }
  check(expected == *decoded.value, path + ": changed retained controls or variant metadata");
  for (int priority : {29, 28}) {
   const auto& variants = original.value.variants;
   const auto found = std::find_if(variants.begin(), variants.end(),
                                   [priority](const auto& v){ return v.priority == priority; });
   check(found != variants.end() && !decoded.value->variants[found - variants.begin()].root.id.empty(),
         path + ": lost rail layout or fallback");
  }
 }
}

void adaptive_pack_retains_all_viewport_variants(const std::string& root) {
 const std::filesystem::path directory(root);
 CompileInput input;
 input.source_path = "3d-printer/demo-move-axis.yaml";
 input.read = demo_reader(directory);
 input.registry = &generated_component_registry();
 input.registry_sha256 = generated_registry_sha256_bytes();
 input.retain_adaptive_variants = true;
 const auto current = compile_source(input);
 check(current.ok && current.header.target == kAdaptivePackTarget, join(current.diagnostics));
 const auto definition = decode_screen_pack(current.pack.data(), current.pack.size(), input.limits);
 const auto source = read_file(directory / "demos" / input.source_path);
 const auto full = decode_screen(source, input.limits, input.source_path, input.registry);
 check(full.ok && !full.value.variants.empty() && full.value.parameters.count("axis"),
       "Fixture must have adaptive variants and an axis parameter");
 check(definition.ok && *definition.value == full.value, "Adaptive pack differs from full YAML decode");
 AdaptiveScreenPackAdmission admission{input.source_path, sha256(current.pack),
     *input.registry_sha256, {}};
 for (const auto& dependency : current.header.dependencies) {
  auto file = input.read(dependency.path);
  check(file.has_value(), "Pack dependency was absent from the fixture");
  admission.dependencies.emplace(dependency.path, PackStamp{file->bytes.size(), 0, digest_of(file->bytes)});
 }
 const auto admitted = admit_adaptive_screen_pack(current.pack, source, admission, input.limits);
 check(admitted.ok && *admitted.value == full.value, "Trusted adaptive pack did not admit");
 auto reject = [&](const Bytes& pack, const Bytes& bytes, const AdaptiveScreenPackAdmission& request,
                   const std::string& code) {
  const auto result = admit_adaptive_screen_pack(pack, bytes, request, input.limits);
  check(!result.ok && result.error.code == code, "Pack admission did not reject " + code);
 };
 auto modified = current.pack;
 modified.back() ^= 1;
 reject(modified, source, admission, "pack_identity");
 auto edited_source = source;
 edited_source.back() = ' ';
 reject(current.pack, edited_source, admission, "pack_source");
 auto stale = admission;
 stale.registry_sha256.front() ^= 1;
 reject(current.pack, source, stale, "pack_identity");
 stale = admission;
 stale.source_path = "3d-printer/another-screen.yaml";
 reject(current.pack, source, stale, "pack_identity");
 stale = admission;
 stale.dependencies["3d-printer/extra.yaml"] = {};
 reject(current.pack, source, stale, "pack_dependency");
 check(!admission.dependencies.empty(), "Fixture must have a package dependency");
 stale = admission;
 stale.dependencies.begin()->second.sha256.front() ^= 1;
 reject(current.pack, source, stale, "pack_dependency");
 input.target.width = input.target.height = 360;
 input.target.shape = Viewport::Shape::round;
 check(compile_source(input).pack == current.pack, "Adaptive pack depended on a fixed viewport");

 auto tree = cnc_tree(root);
 tree.put("cnc/home.yaml", std::string(kScreen) + R"(variants:
  - min_width: 1000
    root:
      kind: button
      id: wide-only
      text: Wide destination
      events:
        activate: [{kind: navigate, target: wide.yaml}]
)");
 auto fixed_input = input_for(tree, "cnc/home.yaml");
 const auto fixed = compile_source(fixed_input);
 fixed_input.retain_adaptive_variants = true;
 const auto adaptive = compile_source(fixed_input);
 check(fixed.ok && adaptive.ok, join(adaptive.diagnostics));
 const std::string wide = "cnc/wide.yaml";
 check(std::find(fixed.header.links.begin(), fixed.header.links.end(), wide) == fixed.header.links.end(),
       "Fixed pack listed a route outside its viewport");
 check(std::find(adaptive.header.links.begin(), adaptive.header.links.end(), wide) != adaptive.header.links.end(),
       "Adaptive pack dropped an alternate layout route");
}
}

int run_screen_compiler_cases(const std::string& root){
 int failed=0,passed=0;
 const std::pair<const char*,std::function<void()>> cases[]={
  {"compiles_every_demo_screen_for_every_target",[&]{compiles_every_demo_screen_for_every_target(root);}},
  {"axis_parameter_declaration_survives_compilation",[&]{axis_parameter_declaration_survives_compilation(root);}},
  {"preview_accepts_axis_readout_and_rejects_a_changed_action",[&]{preview_accepts_axis_readout_and_rejects_a_changed_action(root);}},
  {"records_theme_and_library_dependencies_with_sha",[&]{records_theme_and_library_dependencies_with_sha(root);}},
  {"syntax_error_yields_diagnostic_with_line_and_column",[&]{syntax_error_yields_diagnostic_with_line_and_column(root);}},
  {"unknown_component_kind_is_a_diagnostic_not_a_crash",[&]{unknown_component_kind_is_a_diagnostic_not_a_crash(root);}},
  {"missing_dependency_is_a_diagnostic",[&]{missing_dependency_is_a_diagnostic(root);}},
  {"pc_stamps_flag_written",[&]{pc_stamps_flag_written(root);}},
  {"customize_source_wraps_customize_screen_yaml",[&]{customize_source_wraps_customize_screen_yaml(root);}},
  {"references_resolve_against_the_interface_folder",[&]{references_resolve_against_the_interface_folder(root);}},
  {"fixed_rail_jog_pack",[&]{fixed_rail_jog_pack(root);}},
  {"adaptive_pack_retains_all_viewport_variants",[&]{adaptive_pack_retains_all_viewport_variants(root);}},
 };
 for(const auto& [name,run]:cases){
  try{run();++passed;}
  catch(const std::exception& error){++failed;std::cerr<<"FAIL screen_compiler "<<name<<": "<<error.what()<<"\n";}
 }
 std::cout<<"Native screen compiler cases: "<<passed<<" passed, "<<failed<<" failed\n";
 return failed;}
