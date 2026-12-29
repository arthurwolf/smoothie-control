#include "internal.hpp"
#include "varint.hpp"
#include <smoothie_control/screen_pack.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
// Compiled screen pack SCPK v1 (plan Task 3.1, section 3.4). Run under ASan/UBSan by the sanitized native qualification
// and the host core-conformance suite, and as WebAssembly by native/wasm/conformance.sh.
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const std::string& message){if(!condition)throw std::runtime_error(message);}
std::array<std::uint8_t,32> filled(std::uint8_t value){std::array<std::uint8_t,32> out{};out.fill(value);return out;}
std::array<std::uint8_t,32> digest_of(const Bytes& bytes){
 const auto hex=sha256(bytes);std::array<std::uint8_t,32> out{};
 for(std::size_t k=0;k<32;k++)out[k]=std::uint8_t(std::stoul(hex.substr(2*k,2),nullptr,16));
 return out;}
Bytes read_file(const std::filesystem::path& path){std::ifstream file(path,std::ios::binary);if(!file)throw std::runtime_error("cannot read "+path.string());return {std::istreambuf_iterator<char>(file),{}};}
Viewport round360(){Viewport v;v.width=360;v.height=360;v.shape=Viewport::Shape::round;return v;}
template<class T> std::string outcome(const Result<T>& result){return result.ok?"ok":pack_error(result.error).code;}
std::uint32_t u32_at(const Bytes& bytes,std::size_t at){return read_u32_le(bytes.data()+at);}
void put_u32_at(Bytes& bytes,std::size_t at,std::uint32_t value){for(int k=0;k<4;k++)bytes[at+k]=std::uint8_t(value>>(8*k));}
/** Writes the correct digest of everything after the header, as a writer that tears nothing would. */
void reseal(Bytes& pack){
 const std::size_t header_bytes=std::size_t(pack[6]|pack[7]<<8),table=u32_at(pack,56);
 const auto digest=digest_of(Bytes(pack.begin()+std::ptrdiff_t(table),pack.end()));
 std::copy(digest.begin(),digest.end(),pack.begin()+std::ptrdiff_t(header_bytes-32));}

PackHeader header_for(const std::string& path,const Bytes& source,PackKind kind=PackKind::screen){
 PackHeader h;h.kind=kind;h.pc_stamps=true;h.registry_sha256=filled(0xA5);h.compiler_sha256=filled(0x11);
 h.target="round-360";h.source_path=path;h.source={source.size(),1763600000,digest_of(source)};
 h.dependencies={{"theme.yaml",{512,1763600001,filled(0x22)}},{"package.yaml",{113,-5,filled(0x33)}}};
 h.links={"home.yaml","files.yaml"};
 return h;}

const std::string& sample_path(){static const std::string path="demos/3d-printer/print-confirm.yaml";return path;}
/** A real demo screen, pruned for round-360 as the compiler will do. */
ScreenDefinition sample_screen(const std::string& root){
 const auto bytes=read_file(std::filesystem::path(root)/sample_path());
 const auto viewport=round360();
 auto decoded=decode_screen_bytes(bytes,Limits{},sample_path(),&generated_component_registry(),&viewport);
 check(decoded.ok,"sample screen does not decode: "+decoded.error.message);
 return decoded.value;}
Bytes sample_pack(const std::string& root){
 const auto source=read_file(std::filesystem::path(root)/sample_path());auto pack=encode_pack(header_for(sample_path(),source),sample_screen(root));
 check(pack.size()>64,"the sample screen does not encode");
 return pack;}

/** Screen fixtures of the plan: demos/3d-printer and examples/interface-sets (metadata and theme files excluded). */
std::vector<std::filesystem::path> fixture_screens(const std::filesystem::path& root){
 std::vector<std::filesystem::path> files;
 for(const char* folder:{"demos/3d-printer","examples/interface-sets","examples/shared-screens"}){
  check(std::filesystem::is_directory(root/folder),std::string("fixture folder missing: ")+folder);
  for(const auto& entry:std::filesystem::recursive_directory_iterator(root/folder)){
   const auto name=entry.path().filename().string();
   if(!entry.is_regular_file()||entry.path().extension()!=".yaml"||name=="package.yaml"||name=="interface.yaml"||name=="config.yaml"||name=="theme.yaml")continue;
   files.push_back(entry.path());
  }
 }
 std::sort(files.begin(),files.end());
 return files;}
std::vector<std::filesystem::path> fixture_themes(const std::filesystem::path& root){
 std::vector<std::filesystem::path> files;
 for(const auto& entry:std::filesystem::directory_iterator(root/"themes"))if(entry.path().extension()==".yaml")files.push_back(entry.path());
 for(const auto& entry:std::filesystem::recursive_directory_iterator(root/"examples/interface-sets"))if(entry.path().filename()=="theme.yaml")files.push_back(entry.path());
 std::sort(files.begin(),files.end());
 return files;}

void round_trip_all_fixture_screens(const std::string& root_text){
 const std::filesystem::path root(root_text);const auto viewport=round360();
 std::size_t screens=0,largest=0,total=0,source_total=0;std::string largest_path;
 for(const auto& file:fixture_screens(root)){
  const auto path=std::filesystem::relative(file,root).generic_string();
  const auto source=read_file(file);
  auto decoded=decode_screen_bytes(source,Limits{},path,&generated_component_registry(),&viewport);
  check(decoded.ok,path+": fixture does not decode: "+decoded.error.code+": "+decoded.error.message);
  const auto pack=encode_pack(header_for(path,source),decoded.value);
  auto back=decode_screen_pack(pack.data(),pack.size(),Limits{});
  check(back.ok,path+": pack does not decode: "+back.error.code+": "+back.error.message);
  check(*back.value==decoded.value,path+": decoded pack differs from the YAML decode");
  // Independent oracle: the JSON projection written by content_encode.cpp, not by the pack field lists.
  check(screen_json(*back.value)==screen_json(decoded.value),path+": JSON projection of the decoded pack differs");
  ++screens;total+=pack.size();source_total+=source.size();
  if(pack.size()>largest){largest=pack.size();largest_path=path;}
 }
 check(screens>400,"too few fixture screens: "+std::to_string(screens));
 std::size_t themes=0;
 for(const auto& file:fixture_themes(root)){
  const auto path=std::filesystem::relative(file,root).generic_string();
  const auto source=read_file(file);
  auto decoded=decode_theme(source,Limits{},path);
  check(decoded.ok,path+": theme fixture does not decode: "+decoded.error.message);
  const auto pack=encode_pack(header_for(path,source,PackKind::theme),decoded.value);
  auto back=decode_theme_pack(pack.data(),pack.size(),Limits{});
  check(back.ok,path+": theme pack does not decode: "+back.error.code+": "+back.error.message);
  check(back.value==decoded.value&&theme_json(back.value)==theme_json(decoded.value),path+": decoded theme pack differs");
  check(outcome(decode_screen_pack(pack.data(),pack.size(),Limits{}))=="pack_kind",path+": a theme pack decoded as a screen");
  ++themes;
 }
 check(themes>=4,"too few fixture themes");
 std::cout<<"SCPK round trip: "<<screens<<" screens ("<<source_total<<" YAML bytes -> "<<total<<" pack bytes, largest "<<largest<<" "<<largest_path<<"), "<<themes<<" themes\n";}

void encoding_is_deterministic(const std::string& root){
 const auto def=sample_screen(root);const auto source=read_file(std::filesystem::path(root)/sample_path());
 const auto first=encode_pack(header_for(sample_path(),source),def),second=encode_pack(header_for(sample_path(),source),def);
 check(first==second,"two encodings of one definition differ");
 // Decoding and encoding again reproduces the bytes (sharing structure does not leak into the encoding).
 auto back=decode_screen_pack(first.data(),first.size(),Limits{});check(back.ok,"sample pack does not decode");
 check(encode_pack(header_for(sample_path(),source),*back.value)==first,"re-encoding a decoded pack changes its bytes");
 // A copy (no shared pointers in common) encodes identically, and decoding under other limits changes nothing.
 const ScreenDefinition copy=def;check(encode_pack(header_for(sample_path(),source),copy)==first,"a copied definition encodes differently");
 Limits roomy;roomy.max_document_bytes=4u<<20;roomy.max_nodes=4096;roomy.max_string_bytes=65536;
 auto again=decode_screen_pack(first.data(),first.size(),roomy);check(again.ok&&*again.value==*back.value,"decoding depends on the Limits instance");
 check(encode_pack(header_for(sample_path(),source),*again.value)==first,"re-encoding after a decode under other limits changes the bytes");
 // A second YAML decode (new Limits instance) yields the same pack.
 check(encode_pack(header_for(sample_path(),source),sample_screen(root))==first,"two YAML decodes encode differently");}

void header_only_read_does_not_touch_body(const std::string& root){
 const auto pack=sample_pack(root);const std::size_t body_offset=u32_at(pack,48);
 check(body_offset>64&&body_offset<pack.size(),"body offset out of range");
 const Bytes head(pack.begin(),pack.begin()+std::ptrdiff_t(body_offset));
 auto header=read_pack_header(head.data(),head.size(),Limits{});
 check(header.ok,"header read needs body bytes: "+header.error.code+" "+header.error.message);
 const auto source=read_file(std::filesystem::path(root)/sample_path());const auto expected=header_for(sample_path(),source);
 const auto& h=header.value;
 check(h.kind==PackKind::screen&&h.pc_stamps&&h.target=="round-360"&&h.source_path==sample_path(),"header scalars differ");
 check(h.registry_sha256==expected.registry_sha256&&h.compiler_sha256==expected.compiler_sha256,"header digests differ");
 check(h.source.size==expected.source.size&&h.source.mtime==expected.source.mtime&&h.source.sha256==expected.source.sha256,"source stamp differs");
 check(h.dependencies.size()==2&&h.dependencies[1].path=="package.yaml"&&h.dependencies[1].stamp.mtime==-5&&h.dependencies[1].stamp.sha256==filled(0x33),"dependencies differ");
 check(h.links==expected.links,"links differ");
 check(outcome(decode_screen_pack(head.data(),head.size(),Limits{}))=="pack_truncated","a pack without its body decoded");
 // The header read is cheap but not blind: a truncated string table fails.
 check(outcome(read_pack_header(head.data(),body_offset-1,Limits{}))!="ok"||u32_at(pack,60)==0,"a truncated string table was accepted");}

void truncated_or_torn_pack_rejected(const std::string& root){
 const auto pack=sample_pack(root);
 for(std::size_t length=0;length<pack.size();length++){
  const Bytes prefix(pack.begin(),pack.begin()+std::ptrdiff_t(length));
  const auto code=outcome(decode_screen_pack(prefix.empty()?nullptr:prefix.data(),prefix.size(),Limits{}));
  check(code=="pack_truncated","prefix of "+std::to_string(length)+" bytes gave "+code);
  if(length<64)check(outcome(read_pack_header(prefix.data(),prefix.size(),Limits{}))=="pack_truncated","short header prefix accepted");
 }
 const std::size_t body_offset=u32_at(pack,48),table=u32_at(pack,56);
 for(std::size_t at:{body_offset,body_offset+1,(body_offset+pack.size())/2,pack.size()-1}){
  auto torn=pack;torn[at]^=0x40;
  check(outcome(decode_screen_pack(torn.data(),torn.size(),Limits{}))=="pack_body_digest","flipped body byte at "+std::to_string(at)+" not detected");
 }
 // A torn string table: either the UTF-8/layout check or the digest catches it.
 {auto torn=pack;torn[table+8*u32_at(pack,60)]^=0x01;const auto code=outcome(decode_screen_pack(torn.data(),torn.size(),Limits{}));check(code=="pack_body_digest"||code=="pack_string","torn string table gave "+code);}
 // Zero-filled tail (a write that reserved the size but never landed).
 {auto torn=pack;std::fill(torn.begin()+std::ptrdiff_t(body_offset),torn.end(),0);check(outcome(decode_screen_pack(torn.data(),torn.size(),Limits{}))=="pack_body_digest","zero-filled body accepted");}
 // Trailing bytes and an empty buffer.
 {auto longer=pack;longer.push_back(0);check(outcome(decode_screen_pack(longer.data(),longer.size(),Limits{}))=="pack_layout","trailing byte accepted");}
 check(outcome(decode_screen_pack(nullptr,0,Limits{}))=="pack_truncated","empty pack accepted");}

void wrong_abi_or_magic_rejected(const std::string& root){
 const auto pack=sample_pack(root);
 {auto bad=pack;bad[0]='X';check(outcome(decode_screen_pack(bad.data(),bad.size(),Limits{}))=="pack_magic","bad magic accepted");check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))=="pack_magic","header read accepted bad magic");}
 {auto bad=pack;put_u32_at(bad,12,kCompilerAbi+1);check(outcome(decode_screen_pack(bad.data(),bad.size(),Limits{}))=="pack_abi","other ABI accepted");check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))=="pack_abi","header read accepted other ABI");}
 {auto bad=pack;bad[4]=255;check(outcome(decode_screen_pack(bad.data(),bad.size(),Limits{}))=="pack_version","other format version accepted");}
 {auto bad=pack;bad[8]=3;check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))=="pack_kind","reserved kind accepted");}
 {auto bad=pack;bad[9]=2;check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))=="pack_layout","unknown stamp origin accepted");}
 {auto bad=pack;bad[6]^=0x02;check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))!="ok","misaligned header size accepted");}
 {auto bad=pack;bad[10]=1;check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))=="pack_layout","reserved bytes accepted");}
 {auto bad=pack;put_u32_at(bad,16,0xFFFFFF);check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))=="pack_string","string index out of range accepted");}
 {auto bad=pack;put_u32_at(bad,40,u32_at(pack,40)+1);check(outcome(read_pack_header(bad.data(),bad.size(),Limits{}))!="ok","dependency count not matching the header size accepted");}
 // Library packs carry a header but no decoder body type yet.
 {auto lib=pack;lib[8]=5;reseal(lib);auto header=read_pack_header(lib.data(),lib.size(),Limits{});check(header.ok&&header.value.kind==PackKind::library,"library header rejected");check(outcome(decode_screen_pack(lib.data(),lib.size(),Limits{}))=="pack_kind","library pack decoded as a screen");}}

void restamp_changes_only_header(const std::string& root){
 const auto pack=sample_pack(root);const std::size_t body_offset=u32_at(pack,48),table=u32_at(pack,56);const std::size_t header_bytes=std::size_t(pack[6]|pack[7]<<8);
 const PackStamp source{4242,1763700000,filled(0x77)};
 std::vector<PackDependency> deps={{"theme.yaml",{600,1763700001,filled(0x88)}},{"package.yaml",{114,1763700002,filled(0x99)}}};
 const auto restamped=restamp_pack(pack,source,deps);
 check(!restamped.empty(),"restamp refused a valid pack");
 check(restamped.size()==pack.size()&&u32_at(restamped,48)==body_offset&&u32_at(restamped,56)==table,"restamp moved the string table or body");
 check(std::equal(pack.begin()+std::ptrdiff_t(table),pack.end(),restamped.begin()+std::ptrdiff_t(table)),"restamp changed the string table or body bytes");
 check(std::equal(pack.end()-0-std::ptrdiff_t(pack.size()-header_bytes)-32,pack.begin()+std::ptrdiff_t(header_bytes),restamped.begin()+std::ptrdiff_t(header_bytes-32)),"restamp changed body_sha256");
 auto header=read_pack_header(restamped.data(),restamped.size(),Limits{});check(header.ok,"restamped header unreadable");
 const auto& h=header.value;
 check(!h.pc_stamps,"restamp kept stamp_origin=pc");
 check(h.source.size==4242&&h.source.mtime==1763700000&&h.source.sha256==filled(0x77)&&h.source_path==sample_path(),"new source stamp not readable");
 check(h.dependencies.size()==2&&h.dependencies[0].stamp.size==600&&h.dependencies[1].stamp.sha256==filled(0x99),"new dependency stamps not readable");
 check(h.registry_sha256==filled(0xA5)&&h.links.size()==2,"restamp changed unrelated header fields");
 auto before=decode_screen_pack(pack.data(),pack.size(),Limits{}),after=decode_screen_pack(restamped.data(),restamped.size(),Limits{});
 check(before.ok&&after.ok&&*before.value==*after.value,"restamped pack decodes differently");
 // Fewer dependencies (a subset of known paths) is a header rewrite too; an unknown path or a broken pack is refused.
 const auto fewer=restamp_pack(pack,source,{deps[1]});
 check(!fewer.empty()&&std::equal(pack.begin()+std::ptrdiff_t(table),pack.end(),fewer.end()-std::ptrdiff_t(pack.size()-table)),"restamp to a dependency subset changed the body");
 auto fewer_header=read_pack_header(fewer.data(),fewer.size(),Limits{});check(fewer_header.ok&&fewer_header.value.dependencies.size()==1&&decode_screen_pack(fewer.data(),fewer.size(),Limits{}).ok,"restamp to a dependency subset unreadable");
 check(restamp_pack(pack,source,{{"shared/new.yaml",{}}}).empty(),"restamp invented a string");
 auto torn=pack;torn[body_offset]^=1;check(restamp_pack(torn,source,deps).empty(),"restamp accepted a torn pack");
 check(restamp_pack(Bytes(pack.begin(),pack.begin()+40),source,deps).empty(),"restamp accepted a truncated pack");}

void target_key_grammar(){
 Viewport round;round.shape=Viewport::Shape::round;round.width=360;round.height=360;
 check(target_key(round)=="round-360","round target key: "+target_key(round));
 Viewport rect;rect.width=800;rect.height=480;check(target_key(rect)=="rect-800x480","rect target key: "+target_key(rect));
 Viewport bar;bar.width=172;bar.height=640;check(target_key(bar)=="rect-172x640","bar target key");
 Viewport half;half.width=320.5;half.height=240;check(target_key(half)=="rect-320.5x240","fractional target key: "+target_key(half));}

/** Every field of every record type set to a non-default value. */
Action full_action(Action::Kind kind,int seed){
 Action a;a.kind=kind;a.gesture.kind=GestureAction::Kind::reorder;a.gesture.levels=3;a.gesture.path="p"+std::to_string(seed);a.gesture.macro_id="m";a.gesture.reorder_id="r";a.gesture.reorder_operation=GestureAction::ReorderOperation::save;a.gesture.value=-2.5;a.gesture.values={1,2.25,-3};
 a.target="t.yaml";a.mode=Action::NavigationMode::replace;a.scope=Action::Scope::session;a.key="k";a.plugin_id="plug";a.entry="main";a.dialog_id="dlg";
 a.value=JsonValue::Object{{"n",1.5},{"s","x"},{"a",JsonValue::Array{JsonValue(true),JsonValue(nullptr),JsonValue(-0.0)}}};a.payload=JsonValue("pay");a.result=JsonValue(7.0);a.asset="sounds/beep.wav";a.tone=Tone{440,120};
 auto& i=a.intent;i.kind=MachineIntent::Kind::set_work_offset;i.query_kind="q";i.axis="x";i.output_id="o";i.unit="mm";i.path="/sd/a.g";i.text="G0";i.axes={"x","y"};i.zero_axes={"z"};i.delta=0.1;i.feed_rate=1200;i.value=3;i.percent=50;i.tool=2;i.index=4;i.target="t";i.zero_axes_present=true;
 a.dialog.id="d";a.dialog.text="Sure?";a.dialog.choices={{"yes","Yes"},{"no","No"}};a.dialog.cancelable=true;a.dialog.input=DialogInput{DialogInput::Kind::number,std::size_t(12),-1.0,99.0};
 a.value_expr="screen.v + 1";a.expressions={{"axis","screen.axis"},{"value","screen.value"}};a.condition="screen.ok";a.delay_ms=250;a.repeat=true;
 if(seed<2){Action inner=full_action(Action::Kind::cancel_timer,seed+1);a.then={inner};}
 return a;}
NodeDefinition full_node(const std::string& id,int depth,const std::shared_ptr<const std::map<std::string,PartStyle>>& parts){
 NodeDefinition n;n.id=id;n.kind=PrimitiveKind::canvas;
 auto& l=n.layout;l.direction=LayoutDefinition::Direction::row;l.width=Length::fixed(120);l.height=Length::percent(50);l.basis=Length::fixed(3);l.grow=1;l.shrink=0;l.min_width=10;l.min_height=11;l.shrink_explicit=true;l.max_width=500;l.max_height=400;
 l.min_width_percent=5;l.max_width_percent=95;l.min_height_percent=6;l.max_height_percent=94;l.padding={1,2,3,4};l.margin={5,6,7,8};l.aspect_ratio=1.5;l.gap=9;l.align=LayoutDefinition::Align::end;l.justify=LayoutDefinition::Justify::space_between;l.wrap=true;l.overflow=LayoutDefinition::Overflow::scroll;
 l.outer_circle=true;l.focus_order=2;l.position=LayoutDefinition::Position::absolute;l.top=Inset{true,10};l.right=Inset{false,4};l.bottom=Inset{true,0};l.left=Inset{false,-3};l.z=2;l.overlay=true;
 n.style={"fg","bg","border","body",2.0,8.0,0.5};n.visible_when="screen.visible";n.enabled_when="screen.enabled";n.a11y={"label","desc","reason","button"};
 n.bindings={{"text","screen.label"},{"value","machine.x"}};n.events={{"activate",{full_action(Action::Kind::navigate,0),full_action(Action::Kind::start_timer,1)}},{"long_press",{full_action(Action::Kind::gesture,1)}}};
 n.on_change={ChangeTrigger{"t1","screen.v",true,{full_action(Action::Kind::set_state,1)}}};
 n.text="Hello é ✓";n.asset="icons/a.png";n.text_wrap="word";n.overflow="ellipsis";n.text_align="center";n.max_lines=3;
 n.component=std::make_shared<const ComponentOrigin>(ComponentOrigin{"card","header",std::string("compact"),parts});
 auto& w=n.widget.edit();w.outlet=true;w.placeholder="type";w.value=JsonValue(5.0);w.min=0;w.max=10;w.step=0.5;w.max_length=40;w.secret=true;w.charset="password";w.animate_fps=5;
 w.items={{"a","Alpha",JsonValue(1.0)},{"b","Beta",std::nullopt}};w.window_start=1;w.window_size=8;w.selected_key="b";
 w.draw=std::make_shared<const JsonValue>(JsonValue::Array{JsonValue::Object{{"kind","rect"},{"x",1.0},{"color","accent"}}});w.view_box=std::array<double,4>{0,0,24,24};w.fit="contain";w.extensions={{"x-vendor",JsonValue::Object{{"k",true}}}};
 if(depth<2)n.children={full_node(id+"a",depth+1,parts),full_node(id+"b",depth+1,parts)};
 return n;}
ScreenDefinition full_screen(){
 auto parts=std::make_shared<const std::map<std::string,PartStyle>>(std::map<std::string,PartStyle>{{"body",PartStyle{std::string("surface"),std::string("fg"),std::string("b"),std::string("body"),PartLength{true,0,"thin"},PartLength{false,4,""},0.75}},{"empty",PartStyle{}}});
 ScreenDefinition s;s.schema_version="0.1";s.id="full";s.root=full_node("r",0,parts);s.title="Full";s.theme="themes/light.yaml";s.frame="frames/main.yaml";
 ScreenVariant v;v.priority=-3;v.min_width=100;v.max_width=900;v.min_height=50;v.max_height=700;v.density=2;v.shape=Viewport::Shape::round;v.root=full_node("v",1,parts);v.when="screen.compact";
 s.variants={v,ScreenVariant{}};s.initial_focus="ra";s.state_defaults={{"v",1.0},{"label","x"}};s.session_defaults={{"status","idle"}};s.animate_fps=10;
 for(auto kind:{Action::Kind::navigate,Action::Kind::back,Action::Kind::set_state,Action::Kind::run_plugin,Action::Kind::machine_request,Action::Kind::play_sound,Action::Kind::show_dialog,Action::Kind::close_dialog,Action::Kind::start_timer,Action::Kind::cancel_timer,Action::Kind::set_setting,Action::Kind::gesture,Action::Kind::invoke_entry})s.on_enter.push_back(full_action(kind,1));
 s.on_leave={full_action(Action::Kind::back,2)};s.on_change={ChangeTrigger{"c","session.status",false,{}}};s.extensions={{"x-a",JsonValue::Array{}},{"x-b",JsonValue::Object{}}};
 s.source_locations={{"/root",SourceLocation{"cnc/home.yaml",10,2,3,std::size_t(40),U32(4),U32(9)}},{"/title",SourceLocation{"cnc/home.yaml",0,1,1,std::nullopt,std::nullopt,std::nullopt}}};
 return s;}
ThemeTokens full_theme(){
 ThemeTokens t;t.schema_version="0.1";t.id="full";t.extends="themes/light.yaml";t.colors={{"accent","#ff0000"},{"bg","#000"}};t.text={{"body",TextToken{15,500,1.4}}};
 t.spacing={{"s",4}};t.radii={{"r",8}};t.borders={{"thin",1}};t.sizing={{"icon",24}};t.focus={"#00ff00",3};t.states={0.4,"Wait","Oops"};t.sound={true,0.25};
 ThemePartStyle part;part.background="bg";part.radius=PartLength{true,0,"r"};part.opacity=0.9;part.variants={{"danger",PartStyle{std::string("red"),std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt}}};
 t.components={{"card",{{"body",part},{"title",ThemePartStyle{}}}}};t.ramps={{"heat",{"#000","#f00","#ff0"}}};
 return t;}

void every_field_round_trips(){
 auto screen=full_screen();
 Action open_context;
 open_context.kind=Action::Kind::gesture;
 open_context.gesture.kind=GestureAction::Kind::screen_context_menu;
 screen.root.events["activate"].push_back(open_context);
 PackHeader h;h.target="rect-800x480";h.source_path="cnc/full.yaml";
 const auto pack=encode_pack(h,screen);
 auto back=decode_screen_pack(pack.data(),pack.size(),Limits{});
 check(back.ok,"every-field screen does not decode: "+back.error.code+" "+back.error.message);
 check(*back.value==screen,"every-field screen differs after the round trip");
 check(screen_json(*back.value)==screen_json(screen),"every-field screen JSON projection differs");
 // Equal component parts are shared again after decoding (device RAM), and widgets stay out of line.
 const auto& r=back.value->root;
 check(r.component&&r.children.size()==2&&r.children[0].component&&r.component->parts&&r.component->parts==r.children[0].component->parts,"component parts are not shared after decoding");
 check(r.widget.allocated()&&!back.value->variants[1].root.widget.allocated(),"widget allocation not preserved");
 // Equality is deep and notices one changed leaf anywhere.
 auto changed=screen;changed.root.children[1].children[0].events["activate"][0].intent.zero_axes.push_back("a");check(!(changed==screen),"equality missed a nested action change");
 auto parts_changed=screen;auto other=std::map<std::string,PartStyle>(*screen.root.component->parts);other["body"].opacity=0.5;
 parts_changed.root.component=std::make_shared<const ComponentOrigin>(ComponentOrigin{"card","header",std::string("compact"),std::make_shared<const std::map<std::string,PartStyle>>(other)});
 check(!(parts_changed==screen),"equality compared shared parts by pointer");
 auto draw_changed=screen;draw_changed.root.widget.edit().draw=std::make_shared<const JsonValue>(JsonValue::Array{});check(!(draw_changed==screen),"equality missed a draw change");
 auto same_draw=screen;same_draw.root.widget.edit().draw=std::make_shared<const JsonValue>(*screen.root.widget->draw);check(same_draw==screen,"equality compared draw lists by pointer");
 const auto theme=full_theme();
 const auto theme_pack=encode_pack(h,theme);
 auto theme_back=decode_theme_pack(theme_pack.data(),theme_pack.size(),Limits{});
 check(theme_back.ok,"every-field theme does not decode: "+theme_back.error.code+" "+theme_back.error.message);
 check(theme_back.value==theme&&same_theme_tokens(theme_back.value,theme),"every-field theme differs after the round trip");
 auto theme_changed=theme;theme_changed.components["card"]["body"].variants["danger"].foreground="x";check(!(theme_changed==theme),"theme equality missed a part variant change");
 auto header=read_pack_header(theme_pack.data(),theme_pack.size(),Limits{});check(header.ok&&header.value.kind==PackKind::theme,"theme pack kind not recorded");}

void limits_fail_closed(const std::string& root){
 const auto pack=sample_pack(root);
 Limits few_nodes;few_nodes.max_nodes=2;few_nodes.max_expanded_nodes=1;check(outcome(decode_screen_pack(pack.data(),pack.size(),few_nodes))=="pack_limits","node limit not enforced");
 Limits small;small.max_document_bytes=pack.size()-1;check(outcome(decode_screen_pack(pack.data(),pack.size(),small))=="pack_limits","pack size limit not enforced");
 check(outcome(read_pack_header(pack.data(),pack.size(),small))=="pack_limits","header read ignored the pack size limit");
 Limits short_strings;short_strings.max_string_bytes=4;check(outcome(read_pack_header(pack.data(),pack.size(),short_strings))=="pack_limits","string length limit not enforced");
 Limits shallow;shallow.max_depth=1;check(outcome(decode_screen_pack(pack.data(),pack.size(),shallow))=="pack_limits","depth limit not enforced");
 // Invalid limits are refused rather than trusted.
 Limits zero;zero.max_nodes=0;check(!decode_screen_pack(pack.data(),pack.size(),zero).ok,"invalid limits accepted");}

/** The fuzzer's view: corrupt the body, then repair the digest so the record decoder itself is exercised. */
void corrupt_body_with_valid_digest_fails_closed(const std::string& root){
 const auto pack=sample_pack(root);const std::size_t body_offset=u32_at(pack,48);
 std::size_t rejected=0,accepted=0;
 const std::size_t step=std::max<std::size_t>(1,(pack.size()-body_offset)/509);
 for(std::size_t at=body_offset;at<pack.size();at+=step)for(std::uint8_t mask:{std::uint8_t(0x01),std::uint8_t(0x80),std::uint8_t(0xFF)}){
  auto bad=pack;bad[at]^=mask;reseal(bad);
  auto decoded=decode_screen_pack(bad.data(),bad.size(),Limits{});
  if(decoded.ok){++accepted;check(decoded.value!=nullptr,"accepted pack without a definition");}
  else{++rejected;const auto code=pack_error(decoded.error).code;check(code=="pack_record"||code=="pack_limits"||code=="pack_string"||code=="pack_layout","corrupt body gave "+code);}
 }
 check(rejected>0,"no corrupt body was rejected");
 // Forged record content: an out-of-range enum and an unknown record tag, each with a valid digest.
 const auto full=encode_pack(PackHeader{},full_screen());const std::size_t full_body=u32_at(full,48);
 {auto bad=full;bad[full_body]=0x7F;reseal(bad);check(outcome(decode_screen_pack(bad.data(),bad.size(),Limits{}))=="pack_record","unknown record tag accepted");}
 {auto bad=full;bad.push_back(0);put_u32_at(bad,52,u32_at(full,52)+1);reseal(bad);check(outcome(decode_screen_pack(bad.data(),bad.size(),Limits{}))=="pack_record","trailing body byte accepted");}
 std::cout<<"SCPK corrupt bodies with valid digests: "<<rejected<<" rejected, "<<accepted<<" decoded (no crash)\n";}
}

void listing_prefix_round_trips(){
 const std::string source=R"json({"schema_version":"0.1","id":"files","root":{"kind":"button","id":"list","text":"List","events":{"activate":[{"kind":"machine_request","intent":{"kind":"job_list","path":"/sd","prefix":"part"}}]}}})json";
 const auto decoded=decode_screen(Bytes(source.begin(),source.end()),Limits{});
 check(decoded.ok,"file listing action cannot be decoded");
 PackHeader header;header.target="rect-800x480";header.source_path="cnc/files.yaml";
 const auto packed=encode_pack(header,decoded.value);
 const auto restored=decode_screen_pack(packed.data(),packed.size(),Limits{});
 check(restored.ok,"file listing action cannot be read from its pack");
 const auto& intent=restored.value->root.events.at("activate").front().intent;
 check(intent.prefix=="part"&&intent.text.empty(),"packed listing lost its prefix");
}

void reviewed_cancel_round_trips(){
 const std::string source=R"json({"schema_version":"0.1","id":"cancel","root":{"kind":"button","id":"confirm","text":"Cancel","events":{"activate":[{"kind":"machine_request","intent":{"kind":"job_cancel","path":{"expr":"screen.cancel_path"}}}]}}})json";
 const auto decoded=decode_screen(Bytes(source.begin(),source.end()),Limits{});
 check(decoded.ok,"reviewed Cancel action cannot be decoded");
 PackHeader header;header.target="rect-800x480";header.source_path="cnc/cancel-confirm.yaml";
 const auto packed=encode_pack(header,decoded.value);
 const auto restored=decode_screen_pack(packed.data(),packed.size(),Limits{});
 check(restored.ok,"reviewed Cancel action cannot be read from its pack");
 const auto& action=restored.value->root.events.at("activate").front();
 check(action.intent.kind==MachineIntent::Kind::job_cancel,"packed action lost its Cancel intent");
 check(action.expressions.at("path")=="screen.cancel_path","packed action lost the reviewed-job path binding");
 check(screen_json(*restored.value)==screen_json(decoded.value),"packed Cancel projection differs from source");
}

int run_screen_pack_cases(const std::string& root){
 int failed=0,passed=0;
 const std::pair<const char*,std::function<void()>> cases[]={
  {"listing_prefix_round_trips",listing_prefix_round_trips},
  {"round_trip_all_fixture_screens",[&]{round_trip_all_fixture_screens(root);}},
  {"encoding_is_deterministic",[&]{encoding_is_deterministic(root);}},
  {"header_only_read_does_not_touch_body",[&]{header_only_read_does_not_touch_body(root);}},
  {"truncated_or_torn_pack_rejected",[&]{truncated_or_torn_pack_rejected(root);}},
  {"wrong_abi_or_magic_rejected",[&]{wrong_abi_or_magic_rejected(root);}},
  {"restamp_changes_only_header",[&]{restamp_changes_only_header(root);}},
  {"target_key_grammar",target_key_grammar},
  {"every_field_round_trips",every_field_round_trips},
  {"reviewed_cancel_round_trips",reviewed_cancel_round_trips},
  {"limits_fail_closed",[&]{limits_fail_closed(root);}},
  {"corrupt_body_with_valid_digest_fails_closed",[&]{corrupt_body_with_valid_digest_fails_closed(root);}},
 };
 for(const auto& [name,run]:cases){
  try{run();++passed;}
  catch(const std::exception& error){++failed;std::cerr<<"FAIL screen_pack "<<name<<": "<<error.what()<<"\n";}
 }
 std::cout<<"Native screen pack cases: "<<passed<<" passed, "<<failed<<" failed\n";
 return failed;}
