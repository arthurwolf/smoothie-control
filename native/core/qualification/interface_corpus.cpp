// Source qualification only: no display adapter or machine operations are executed.
#include <iomanip>
#include <sstream>
#include "internal.hpp"
#include "corpus_package.hpp"
#include "utility_routes.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
std::string quote(const std::string& s){std::string o="\"";for(char c:s){if(c=='\"'||c=='\\')o+='\\';if(c=='\n')o+="\\n";else o+=c;}return o+'\"';}
std::string read(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("Cannot read "+p.string());return {std::istreambuf_iterator<char>(f),{}};}
Bytes bytes(const std::string& s){return {s.begin(),s.end()};}
template<class T>T require(Result<T> r){if(!r.ok)throw std::runtime_error(r.error.code+": "+r.error.message);return std::move(r.value);}
struct Port:MeasurementPort {
 Result<TextMetrics> measure_text(const TextMeasureRequest& r)override{
  std::size_t units=0;for(unsigned char c:r.text)if((c&0xc0)!=0x80)units+=c>=0xf0?2:1;
  const double natural=double(units)*8;const bool wrap=r.wrap&&(*r.wrap=="word"||*r.wrap=="char");const double width=wrap?std::min(natural,std::max(0.0,r.max_width)):natural;
  const double lines=wrap?std::max(1.0,std::ceil(natural/std::max(1.0,r.max_width))):1;
  const double visible=r.max_lines?std::min(lines,double(*r.max_lines)):lines;
  return Result<TextMetrics>::success({width,visible*16,12,lines,16});
 }
 Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({24,24});}
};
MachineSnapshot machine(const std::string& name){MachineSnapshot m;m.timestamp=1;m.session_id=1;m.connection_state=MachineSnapshot::ConnectionState::connected;m.machine_state="Idle";m.job.state="idle";auto& p=m.interface_profile;p.status=name=="unknown"?"unknown":"known";p.source="labelled corpus qualification simulation";
 const bool all=name=="all";p.printer=all||name=="printer"||name=="hybrid";p.cnc=all||name=="cnc"||name=="hybrid";p.laser=all||name=="laser";p.plotter=all||name=="plotter";p.lathe=all||name=="lathe";
 p.extruder=p.printer;p.heated_bed=p.printer||name=="bed-only";p.spindle=p.cnc||p.lathe;p.probe=p.cnc;p.fan=p.printer;p.hotend_output="hotend";p.bed_output="bed";p.fan_output="fan";p.spindle_output="spindle";p.hotend_unit=p.bed_unit="degC";p.fan_unit="percent";p.spindle_unit="rpm";
 for(const auto& key:{"motion","job.start","job.pause","job.resume","job.cancel","stop","output","laser","spindle","probe"})m.capabilities[key]=name!="unknown";
 auto known=[](double value,const std::string& unit){return Measurement{value,unit,1,Measurement::Validity::known};};
 for(const auto& axis:{"x","y","z","a"}){const std::string unit=std::string(axis)=="a"?"deg":"mm";m.axes[axis]=known(12.5,unit);m.machine_axes[axis]=known(12.5,unit);m.work_axes[axis]=known(12.5,unit);m.homed[axis]="homed";m.endstops[axis]="open";}
 for(const auto& output:{"hotend","bed","fan","spindle"}){const std::string id=output;const std::string unit=id=="hotend"||id=="bed"?"degC":id=="spindle"?"rpm":"percent";m.outputs[output]=known(25,unit);m.targets[output]=known(30,unit);if(id=="hotend"||id=="bed")m.temperatures[output]=known(25,"degC");}
 m.job.progress=known(0.25,"ratio");m.job.percent=known(25,"percent");m.job.elapsed_s=known(60,"s");m.job.remaining_s=known(180,"s");m.job.path="qualification.gcode";return m;
}
struct Counts {std::size_t screens=0,decode_failed=0,activations=0,activation_failed=0,frames=0,empty=0,bad_geometry=0,overflow=0,diagnostics=0,forced_roots=0,forced_failed=0,variants=0,unselected=0,machine_effects=0,job_checks=0,job_failed=0,cancel_checks=0,cancel_failed=0,reveal_checks=0,reveal_failed=0,boundary_checks=0,boundary_failed=0;};
void emit(const std::string& stage,const std::string& path,const std::string& state,const std::string& message){std::cout<<"{\"type\":\"failure\",\"stage\":"<<quote(stage)<<",\"path\":"<<quote(path)<<",\"state\":"<<quote(state)<<",\"message\":"<<quote(message)<<"}\n";}

void reveal_controls(Runtime& runtime,std::uint64_t& now,const RenderFrame& initial,const NodeDefinition& root,Counts& counts,const std::string& path,const std::string& state){
 std::map<std::string,const NodeDefinition*> defs;std::map<std::string,std::string> parents;std::function<void(const NodeDefinition&)> inventory=[&](const NodeDefinition& n){defs[n.id]=&n;for(const auto& child:n.children){parents[child.id]=n.id;inventory(child);}};inventory(root);RenderFrame frame=initial;
 auto find=[&](const std::string& id)->const RenderNode*{for(const auto& node:frame.nodes)if(node.id==id)return &node;return nullptr;};
 auto complete=[](const RenderNode& n){return n.bounds.width>0&&n.bounds.height>0&&n.clip.x<=n.bounds.x+.02&&n.clip.y<=n.bounds.y+.02&&n.clip.x+n.clip.width>=n.bounds.x+n.bounds.width-.02&&n.clip.y+n.clip.height>=n.bounds.y+n.bounds.height-.02;};
 if(path=="examples/interface-sets/prusa/home.yaml"){
  const bool supported=state.find("/all")!=std::string::npos;const std::size_t expected=supported?8:6;std::size_t visible=0;for(const auto& id:{"n7","n8","n9","n10","n11","n12","n13","n14"}){if(!supported&&(std::string(id)=="n8"||std::string(id)=="n9"))continue;++counts.reveal_checks;const auto* node=find(id);if(node&&complete(*node))++visible;else{++counts.reveal_failed;emit("initial-menu",path,state,std::string(id)+" is not fully visible before scrolling");}}
  std::cout<<"{\"type\":\"initial-menu\",\"path\":"<<quote(path)<<",\"state\":"<<quote(state)<<",\"expected\":"<<expected<<",\"visible\":"<<visible<<"}\n";
 }
 std::vector<std::string> controls;for(const auto& n:initial.nodes)if((n.interactive||n.kind==PrimitiveKind::button||n.kind==PrimitiveKind::toggle||n.kind==PrimitiveKind::number_input||n.kind==PrimitiveKind::text_input||n.kind==PrimitiveKind::list||n.kind==PrimitiveKind::canvas)&&!n.decoration)controls.push_back(n.id);
 for(const auto& id:controls){++counts.reveal_checks;std::vector<std::string> scrolls;auto owner=id;while(parents.count(owner)){owner=parents.at(owner);if(defs.at(owner)->layout.overflow==LayoutDefinition::Overflow::scroll)scrolls.push_back(owner);}
 for(int pass=0;pass<2;pass++)for(const auto& container:scrolls){const auto* node=find(id);const auto* viewport=find(container);if(!node||!viewport||complete(*node)||viewport->clip.width<=0||viewport->clip.height<=0)continue;InputEvent event;event.kind=InputEvent::Kind::scroll;event.node_id=container;event.dx=node->bounds.x-viewport->clip.x;event.dy=node->bounds.y-viewport->clip.y;event.timestamp=now+1;auto effects=require(runtime.dispatch(CoreEvent{++now,CoreInput{event}}));for(const auto& effect:effects)if(auto rendered=std::get_if<Render>(&effect))frame=rendered->frame();}
 const auto* node=find(id);if(!node||!complete(*node)){++counts.reveal_failed;std::ostringstream reason;reason<<id<<" cannot be fully revealed by ancestor scrolling";if(node)reason<<" bounds="<<node->bounds.x<<','<<node->bounds.y<<','<<node->bounds.width<<','<<node->bounds.height<<" clip="<<node->clip.x<<','<<node->clip.y<<','<<node->clip.width<<','<<node->clip.height;emit("control-reveal",path,state,reason.str());}
 }
}
void frame_check(const RenderFrame& f,Counts& c,const std::string& path,const std::string& state){++c.frames;bool positive=false,bad=false,overflow=false;auto finite=[](const Rect& r){return std::isfinite(r.x)&&std::isfinite(r.y)&&std::isfinite(r.width)&&std::isfinite(r.height)&&r.width>=0&&r.height>=0;};for(const auto& n:f.nodes){if(n.kind!=PrimitiveKind::container&&n.clip.width>0&&n.clip.height>0&&n.bounds.width>0&&n.bounds.height>0)positive=true;if(!finite(n.bounds)||!finite(n.clip)||(n.clip.width>0&&n.clip.height>0&&(n.clip.x<-.01||n.clip.y<-.01||n.clip.x+n.clip.width>f.viewport.width+.01||n.clip.y+n.clip.height>f.viewport.height+.01)))bad=true;if(n.bounds.x<-.01||n.bounds.y<-.01||n.bounds.x+n.bounds.width>f.viewport.width+.01||n.bounds.y+n.bounds.height>f.viewport.height+.01)overflow=true;}
 if(!positive){++c.empty;emit("empty",path,state,"No positive clipped non-container node");}if(bad){++c.bad_geometry;emit("geometry",path,state,"Nonfinite/negative geometry or clip outside viewport");}if(overflow)++c.overflow;
}
bool contains_control(const NodeDefinition& root, const std::string& id) {
 if (root.id == id) return true;
 for (const auto& child : root.children) if (contains_control(child,id)) return true;
 return false;
}

void check_utility(const std::string& path, const ScreenDefinition& screen) {
 for (const auto* route : utilities::routes) {
  if (!route->matches(path) || !route->list) continue;
  const auto check = [&](const NodeDefinition& node) {
   if (!contains_control(node,route->list))
    throw std::runtime_error(path+" needs control "+route->list);
  };
  check(screen.root);
  for (const auto& variant : screen.variants) check(variant.root);
 }
}

void check_indicators(const corpus::Package& package, Port& port, Counts& counts) {
 for (const auto& viewport : std::vector<std::pair<int,int>>{{256,144},{360,360},{1280,720}}) {
  RuntimeConfig config;
  config.theme=package.theme;
  config.measurement_port=&port;
  config.registry=&generated_component_registry();
  config.viewport.width=viewport.first;
  config.viewport.height=viewport.second;
  config.viewport.shape=viewport.first==viewport.second?Viewport::Shape::round:Viewport::Shape::rect;
  for (const std::string path : {"axis-info.yaml","diagnostics.yaml"}) {
   const auto state=std::to_string(viewport.first)+"x"+std::to_string(viewport.second);
   ++counts.activations;
   auto runtime=require(create_runtime(config));
   std::uint64_t now=0;
   auto snapshot=machine("all");
   snapshot.machine_axes.at("x").validity=Measurement::Validity::stale;
   snapshot.sd_present.emplace(false);
   require(runtime->dispatch(CoreEvent{++now,CoreMachineSnapshot{snapshot}}));
   auto effects=package.resolve(*runtime,now,require(runtime->dispatch(CoreEvent{++now,CoreStart{package.family,path,package.manifest.frame}})));
   bool rendered=false;
   for (const auto& effect : effects) {
    if (const auto* render=std::get_if<Render>(&effect)) {
     frame_check(render->frame(),counts,package.family+"/"+path,state);
     rendered=true;
    }
    if (std::holds_alternative<MachineRequestEffect>(effect))
     throw std::runtime_error("Unexpected machine request from "+package.family+"/"+path);
   }
   if (!rendered) {
    ++counts.activation_failed;
    emit("indicator",package.family+"/"+path,state,"No frame");
   }
  }
 }
}

}
int main(int argc,char** argv){if(argc<2||argc>4)return 2;const bool job_only=argc>=3&&std::string(argv[2])=="--job-only";const bool micro_delta=argc>=3&&std::string(argv[2])=="--micro-delta";const bool delta=job_only||micro_delta||(argc>=3&&std::string(argv[2])=="--final-delta");try{const std::filesystem::path root=argv[1];Port port;Counts counts;const auto fixture=machine("all");if(fixture.axes.size()!=4||fixture.outputs.size()!=4)throw std::runtime_error("All-feature fixture missing axes/outputs");for(const auto& mapping:{fixture.interface_profile.hotend_output,fixture.interface_profile.bed_output,fixture.interface_profile.fan_output,fixture.interface_profile.spindle_output})if(!fixture.outputs.count(mapping)||!fixture.targets.count(mapping))throw std::runtime_error("All-feature fixture output mapping missing");std::map<std::string,corpus::Package> packages;
 for(const auto& entry:std::filesystem::directory_iterator(root/"examples/interface-sets")){
  if(std::filesystem::is_regular_file(entry.path()/"package.yaml"))
   packages.try_emplace(entry.path().filename().string(), entry.path());
 }
 if(packages.empty())throw std::runtime_error("No interface packages");
 const bool navigation_only=argc>=3&&std::string(argv[2])=="--navigation";
 std::map<std::string,std::size_t> families,reveal_coverage,operating,unavailable;std::set<std::string> changed_paths;if(argc==4){std::ifstream list(argv[3]);if(!list)throw std::runtime_error("Missing changed-screen list");std::string line;while(std::getline(list,line))changed_paths.insert(line);}
 for(const auto& item:packages){
 const auto& package=item.second;
 const auto& theme=package.theme;
 for (const auto* role : utilities::routes)
  if (!package.screens.count(role->path)) throw std::runtime_error(package.family+" missing "+role->path);
 if (navigation_only) check_indicators(package,port,counts);
 families[package.family]=0;
 for(const auto& member:package.screens){
 const auto& file=member.second;
 const std::string path=std::filesystem::relative(file,root).generic_string();
 if(job_only&&!changed_paths.count(path))continue;
 ++counts.screens;++families[package.family];
 const auto source=bytes(read(file));const auto decoded=decode_screen(source,Limits{},path,&generated_component_registry());if(!decoded.ok){++counts.decode_failed;emit("decode",path,"",decoded.error.code+": "+decoded.error.message);continue;}
 const auto alias=require(screen_route_alias(decoded.value,Limits{}));
 const auto& expected=alias?alias->target:member.first;
 std::optional<ScreenDefinition> destination;
 if (alias) {
  const auto target=package.screens.find(expected);
  if (target==package.screens.end()) throw std::runtime_error(path+" missing "+expected);
  destination=require(decode_screen(corpus::read_document(target->second),Limits{},expected,&generated_component_registry()));
  if (require(screen_route_alias(*destination,Limits{}))) throw std::runtime_error(path+" chains aliases");
 }
 const auto& definition=destination?*destination:decoded.value;
 check_utility(member.first,definition);
 if (navigation_only) continue;
 counts.variants+=definition.variants.size();std::set<std::size_t> selected;
 const bool changed=argc==4?changed_paths.count(path)>0:file.filename()=="home.yaml"||file.filename()=="settings.yaml";const std::vector<std::pair<double,double>> dimensions_list=micro_delta?std::vector<std::pair<double,double>>{{256,144},{320,159},{320,160}}:delta&&!changed?std::vector<std::pair<double,double>>{{256,144}}:std::vector<std::pair<double,double>>{{360,360},{256,144},{1280,720},{360,-360},{320,159},{320,160},{699,720},{700,720}};for(const auto& dimensions:dimensions_list){RuntimeConfig config;config.theme=theme;config.measurement_port=&port;config.registry=&generated_component_registry();config.capabilities={{"motion",true}};config.viewport.width=dimensions.first;config.viewport.height=std::abs(dimensions.second);config.viewport.shape=dimensions.second<0?Viewport::Shape::round:Viewport::Shape::rect;config.viewport.orientation=dimensions.first>=dimensions.second?Viewport::Orientation::landscape:Viewport::Orientation::portrait;auto runtime=require(create_runtime(config));std::uint64_t now=0;bool loaded=false;
 for(const auto& profile:{"unknown","printer","cnc","laser","plotter","lathe","hybrid","bed-only","all","unavailable","job-idle","job-selected","job-running","job-paused","job-complete","job-unknown"}){if(job_only&&std::string(profile).rfind("job-",0)!=0)continue;if(delta&&!changed&&std::string(profile)!="unknown"&&std::string(profile)!="all"&&std::string(profile)!="unavailable")continue;const std::string state=std::to_string(int(dimensions.first))+"x"+std::to_string(int(dimensions.second))+"/"+profile;auto snapshot=machine(std::string(profile).rfind("job-",0)==0?"all":profile);if(std::string(profile).rfind("job-",0)==0){snapshot.job.state=std::string(profile).substr(4);if(snapshot.job.state=="selected")snapshot.job.state="idle";if(std::string(profile)=="job-idle")snapshot.job.path.reset();}auto sent=runtime->dispatch(CoreEvent{++now,CoreMachineSnapshot{snapshot}});++counts.activations;if(!sent.ok){++counts.activation_failed;emit("snapshot",path,state,sent.error.code+": "+sent.error.message);continue;}std::vector<CoreEffect> effects=std::move(sent.value);
 if(!loaded){
  auto started=require(runtime->dispatch(CoreEvent{++now,CoreStart{package.family,member.first,package.manifest.frame}}));
  effects=package.resolve(*runtime,now,std::move(started));
  loaded=runtime->get_snapshot().screen_path==expected;
 }
 bool rendered=false;for(const auto& e:effects){if(auto r=std::get_if<Render>(&e)){rendered=true;frame_check(r->frame(),counts,path,state);if(std::string(profile)=="all"&&config.viewport.width==256&&config.viewport.height==144){bool shell=false;std::size_t controls=0;for(const auto& node:r->frame().nodes){if(node.text&&*node.text=="Unavailable")shell=true;if(node.kind==PrimitiveKind::button||node.kind==PrimitiveKind::number_input||node.kind==PrimitiveKind::toggle)++controls;}const auto family=package.family;if(shell)++unavailable[family];else ++operating[family];std::cout<<"{\"type\":\"operating-view\",\"path\":"<<quote(path)<<",\"profile\":\"all\",\"unavailable_shell\":"<<(shell?"true":"false")<<",\"controls\":"<<controls<<"}\n";}if(std::string(profile).rfind("job-",0)==0){const auto index=select_screen_variant(definition,config.viewport,BindingSnapshot{definition.state_defaults,definition.session_defaults,machine_json(snapshot),config.capabilities,{}},config.limits);const auto& chosen=index?definition.variants[index-1].root:definition.root;std::function<void(const NodeDefinition&)> inspect=[&](const NodeDefinition& n){for(const auto& event:n.events)for(const auto& action:event.second)if(action.kind==Action::Kind::machine_request&&(action.intent.kind==MachineIntent::Kind::job_pause||action.intent.kind==MachineIntent::Kind::job_resume)){for(const auto& rendered:r->frame().nodes)if(rendered.id==n.id){++counts.job_checks;const bool expected=action.intent.kind==MachineIntent::Kind::job_pause?snapshot.job.state=="running":snapshot.job.state=="paused";if(rendered.interaction.enabled!=expected){++counts.job_failed;emit("job-state",path,state,n.id+" unexpected enabled state");}}}for(const auto& child:n.children)inspect(child);};inspect(chosen);}}if(auto d=std::get_if<Diagnostic>(&e)){++counts.diagnostics;emit("diagnostic",path,state,d->error.code+": "+d->error.message);}if(std::holds_alternative<MachineRequestEffect>(e))++counts.machine_effects;}
 if(!loaded||!rendered){++counts.activation_failed;emit("activate",path,state,"Screen not committed or no frame");}
 BindingSnapshot bindings{definition.state_defaults,definition.session_defaults,machine_json(snapshot),config.capabilities,{}};const auto winner=select_screen_variant(definition,config.viewport,bindings,config.limits);selected.insert(winner);
 if(file.filename()=="home.yaml"&&package.family.rfind("universal",0)==0&&config.viewport.shape==Viewport::Shape::rect&&std::string(profile)!="unknown"&&std::string(profile)!="bed-only"&&std::string(profile)!="unavailable"){
 ++counts.boundary_checks;const bool semantic=winner&&definition.variants[winner-1].priority>=100;const double minimum=file.parent_path().filename()=="universal-large"?700:320;const bool expected=config.viewport.width>=minimum&&config.viewport.height>=160;if(semantic!=expected){++counts.boundary_failed;emit("boundary",path,state,"Unexpected compact/semantic home root selection");}}
 if(config.viewport.width==256&&config.viewport.height==144&&(std::string(profile)=="unknown"||std::string(profile)=="all"||std::string(profile)=="unavailable")){const auto& chosen=winner?definition.variants[winner-1].root:definition.root;for(const auto& effect:effects)if(auto rendered=std::get_if<Render>(&effect)){const auto before=counts.reveal_checks;reveal_controls(*runtime,now,rendered->frame(),chosen,counts,path,state);reveal_coverage[package.family+"/"+profile]+=counts.reveal_checks-before;}}

 }
 // Force each authored root through scene layout, independent of its condition reachability.
 for(std::size_t index=0;!job_only&&(!delta||changed)&&index<=definition.variants.size();++index){auto copy=definition;if(index)copy.root=definition.variants[index-1].root;if(micro_delta&&!std::any_of(copy.root.children.begin(),copy.root.children.end(),[](const NodeDefinition& node){const auto& inset=node.layout.padding;return node.id=="n2"&&inset.left==3&&inset.right==3&&inset.top==0&&inset.bottom==0;}))continue;++counts.forced_roots;copy.variants.clear();ScreenSession session;session.id=1;session.definition=std::make_shared<const ScreenDefinition>(std::move(copy));session.state=definition.state_defaults;BindingSnapshot bindings{session.state,definition.session_defaults,machine_json(machine("all")),config.capabilities,{}};auto scene=build_scene(session,config,bindings,1,1,{});const auto state="forced-root-"+std::to_string(index)+"/"+std::to_string(int(dimensions.first))+"x"+std::to_string(int(dimensions.second));if(!scene.ok){++counts.forced_failed;emit("forced",path,state,scene.error.code+": "+scene.error.message);}else frame_check(scene.value.frame,counts,path,state);}
 }
 for(std::size_t index=1;!job_only&&(!delta||changed)&&index<=definition.variants.size();++index)if(!selected.count(index)){++counts.unselected;emit("unselected",path,std::to_string(index),definition.variants[index-1].when.value_or("viewport only"));}
 }

 }
 for(const auto& family:families){const auto& package=packages.at(family.first);const auto& theme=package.theme;++counts.cancel_checks;const std::string path="examples/interface-sets/"+family.first+"/cancel-confirm.yaml";try{RuntimeConfig config;config.theme=theme;config.measurement_port=&port;config.registry=&generated_component_registry();config.viewport.width=360;config.viewport.height=360;auto runtime=require(create_runtime(config));std::uint64_t now=0;auto send=[&](auto event){return require(runtime->dispatch(CoreEvent{++now,std::move(event)}));};auto snapshot=machine("all");snapshot.job.state="running";send(CoreMachineSnapshot{snapshot});
 auto load=[&](const std::string& target,bool first){
  auto initial=first?send(CoreStart{package.family,target,package.manifest.frame}):send(CoreNavigate{target,Action::NavigationMode::push,std::nullopt});
  return package.resolve(*runtime,now,std::move(initial));
 };
 load(package.manifest.entry_screen,true);
 const auto before=runtime->get_snapshot();
 if(!before.screen_instance_id||before.stack_depth!=1)throw std::runtime_error("Missing caller");
 auto effects=load("cancel-confirm.yaml",false);
 const std::string keep="dismiss-cancellation";
 bool found=false;
 for(const auto& effect:effects)if(auto render=std::get_if<Render>(&effect))
  for(const auto& node:render->frame().nodes)if(node.id==keep&&node.interaction.enabled)found=true;
 if(!found||runtime->get_snapshot().stack_depth!=2)throw std::runtime_error("Dismissal control or confirmation stack missing");
 InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id=keep;focus.timestamp=now+1;send(CoreInput{focus});InputEvent activate;activate.kind=InputEvent::Kind::activate;activate.timestamp=now+1;effects=send(CoreInput{activate});const auto after=runtime->get_snapshot();if(after.stack_depth!=1||after.screen_instance_id!=before.screen_instance_id)throw std::runtime_error("Keep job did not restore prior home instance");for(const auto& effect:effects)if(std::holds_alternative<ReadContent>(effect)||std::holds_alternative<MachineRequestEffect>(effect))throw std::runtime_error("Keep job pushed navigation or machine action");
 }catch(const std::exception& error){++counts.cancel_failed;emit("cancel-return",path,"running/360x360",error.what());}}
 if(!job_only&&!navigation_only)for(const auto& f:families)std::cout<<"{\"type\":\"operating-family\",\"family\":"<<quote(f.first)<<",\"operating\":"<<operating[f.first]<<",\"unavailable\":"<<unavailable[f.first]<<"}\n";
 if(!job_only&&!navigation_only)for(const auto& f:families)for(const auto& profile:{"unknown","all","unavailable"}){const auto key=f.first+"/"+profile;const auto count=reveal_coverage[key];std::cout<<"{\"type\":\"reveal-coverage\",\"family_profile\":"<<quote(key)<<",\"checks\":"<<count<<"}\n";if(!count){++counts.reveal_failed;emit("harness-coverage",f.first,profile,"No controls checked for complete reveal");}}
 for(const auto& f:families)std::cout<<"{\"type\":\"family\",\"name\":"<<quote(f.first)<<",\"screens\":"<<f.second<<"}\n";
 const auto& c=counts;std::cout<<"{\"type\":\"summary\",\"screens\":"<<c.screens<<",\"decode_failed\":"<<c.decode_failed<<",\"activations\":"<<c.activations<<",\"activation_failed\":"<<c.activation_failed<<",\"frames\":"<<c.frames<<",\"empty\":"<<c.empty<<",\"bad_geometry\":"<<c.bad_geometry<<",\"overflow_frames\":"<<c.overflow<<",\"diagnostics\":"<<c.diagnostics<<",\"variants\":"<<c.variants<<",\"unselected_variants\":"<<c.unselected<<",\"forced_roots\":"<<c.forced_roots<<",\"forced_failed\":"<<c.forced_failed<<",\"machine_effects_not_executed\":"<<c.machine_effects<<",\"job_checks\":"<<c.job_checks<<",\"job_failed\":"<<c.job_failed<<",\"cancel_checks\":"<<c.cancel_checks<<",\"cancel_failed\":"<<c.cancel_failed<<",\"reveal_checks\":"<<c.reveal_checks<<",\"reveal_failed\":"<<c.reveal_failed<<",\"boundary_checks\":"<<c.boundary_checks<<",\"boundary_failed\":"<<c.boundary_failed<<"}\n";return c.decode_failed||c.activation_failed||c.empty||c.bad_geometry||c.forced_failed||c.job_failed||c.cancel_failed||c.reveal_failed||c.boundary_failed?1:0;
 }catch(const std::exception& e){emit("harness","","",e.what());return 2;}}
