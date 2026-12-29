#include "internal.hpp"
#include "components.hpp"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
template<class T>T required(Result<T> value){if(!value.ok)throw std::runtime_error(value.error.code+": "+value.error.message);return std::move(value.value);}
}
int run_adaptive_variant_cases(const std::string& root){
 int checks=0,failures=0;auto check=[&](bool ok,const char* name){++checks;if(!ok){++failures;std::cerr<<"FAIL adaptive "<<name<<'\n';}};
 auto decode=[](const std::string& text){return decode_screen_value(required(parse_json_text(text)),Limits{});};
 const auto definition=required(decode(R"JSON({"schema_version":"0.1","id":"conditional","root":{"id":"base","kind":"container"},"variants":[{"when":"screen.enabled","min_width":400,"priority":2,"root":{"id":"wide","kind":"container"}},{"when":"screen.enabled","priority":1,"root":{"id":"first","kind":"container"}},{"when":"screen.enabled","priority":1,"root":{"id":"second","kind":"container"}}]})JSON"));
 RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;BindingSnapshot snapshot;snapshot.screen={{"enabled",true}};
 check(select_screen_variant(definition,config.viewport,snapshot,config.limits)==2,"declaration tie");
 config.viewport.width=500;check(select_screen_variant(definition,config.viewport,snapshot,config.limits)==1,"viewport conjunction");
 for(const auto& value:{JsonValue(false),JsonValue(1),JsonValue()}){snapshot.screen={{"enabled",value}};check(select_screen_variant(definition,config.viewport,snapshot,config.limits)==0,"strict true fallback");}
 check(!decode(R"JSON({"schema_version":"0.1","id":"invalid","root":{"id":"root","kind":"container"},"variants":[{"when":"screen.(","root":{"id":"root","kind":"container"}}]})JSON").ok,"invalid condition rejected");
 snapshot.screen={{"key","job.pause"},{"map",Object{{"job.pause",true},{"job.resume",false}}}};
 auto lookup=evaluate_binding(required(parse_binding("at(screen.map, screen.key)",config.limits)),snapshot,config.limits);check(lookup.known&&lookup.value==JsonValue(true),"dynamic dotted key");
 lookup=evaluate_binding(required(parse_binding("at(screen.map, 'job.resume')",config.limits)),snapshot,config.limits);check(lookup.known&&lookup.value==JsonValue(false),"false mapping value");
 lookup=evaluate_binding(required(parse_binding("at(screen.map, 'missing')",config.limits)),snapshot,config.limits);check(!lookup.known,"missing mapping unknown");
 snapshot.screen["preview"]=Object{{"path",Array{1,2,3}}};
 snapshot.session["coords"]=Array{4,5};
 const auto last=required(parse_binding("at(screen.preview.path, len(session.coords))",config.limits));
 const auto coordinate=evaluate_binding(last,snapshot,config.limits);
 check(coordinate.known&&coordinate.value==JsonValue(3),"borrowed list index and length");
 auto limited=config.limits;
 limited.max_binding_operations=3;
 const auto rejected=evaluate_binding(last,snapshot,limited);
 check(!rejected.known&&rejected.reason.code=="limit_exceeded","borrowed lookup operation budget");
 limited=config.limits;limited.max_binding_depth=1;
 check(!evaluate_binding(last,snapshot,limited).known,"borrowed lookup depth budget");
 for(const auto* index:{"-1","1.5","3","'0'","screen.unknown"}){
  auto invalid=required(parse_binding(std::string("at(screen.preview.path, ")+index+")",config.limits));
  check(!evaluate_binding(invalid,snapshot,config.limits).known,"invalid borrowed list index");
 }
 BindingCache cache;snapshot.machine=Object{{"capabilities",Object{{"laser",false}}}};
 const auto machine_definition=required(decode(R"JSON({"schema_version":"0.1","id":"machine","root":{"id":"root","kind":"container"},"variants":[{"when":"at(machine.capabilities, 'laser')","root":{"id":"root","kind":"container"}}]})JSON"));
 check(select_screen_variant(machine_definition,config.viewport,snapshot,config.limits)==0,"machine base");snapshot.machine=Object{{"capabilities",Object{{"laser",true}}}};check(select_screen_variant(machine_definition,config.viewport,snapshot,config.limits)==1,"machine update");
 check(cache.evaluate("value","10",snapshot,config.limits).value==JsonValue(10)&&cache.evaluate("value","20",snapshot,config.limits).value==JsonValue(20),"reused binding expression");
 struct Port:MeasurementPort{Result<TextMetrics> measure_text(const TextMeasureRequest& r)override{return Result<TextMetrics>::success({double(r.text.size()*8),16,12});}Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}} port;
 std::ifstream theme_file(root+"/themes/light.yaml");std::string theme_text{std::istreambuf_iterator<char>(theme_file),{}};config.theme=required(decode_theme(Bytes(theme_text.begin(),theme_text.end()),config.limits));config.measurement_port=&port;auto runtime=required(create_runtime(config));std::uint64_t now=0;
 auto send=[&](auto event){return required(runtime->dispatch(CoreEvent{++now,std::move(event)}));};
 auto effects=send(CoreStart{"adaptive","machine.yaml"});ReadContent read;for(const auto& effect:effects)if(auto item=std::get_if<ReadContent>(&effect))read=*item;
 const std::string authored=R"JSON({"schema_version":"0.1","id":"machine","root":{"id":"root","kind":"container","children":[{"id":"value","kind":"value","bindings":{"value":"10"}}]},"variants":[{"when":"at(machine.capabilities, 'laser')","root":{"id":"root","kind":"container","children":[{"id":"value","kind":"value","bindings":{"value":"20"}}]}}]})JSON";
 auto rendered=[](const std::vector<CoreEffect>& values){for(const auto& effect:values)if(auto render=std::get_if<Render>(&effect))for(const auto& node:render->frame().nodes)if(node.id=="value")return node.value.value_or(JsonValue());return JsonValue();};
 check(rendered(send(ContentLoaded{read.key,read.path,Bytes(authored.begin(),authored.end())}))==JsonValue(10),"runtime initial root");const auto instance=runtime->get_snapshot().screen_instance_id;
 MachineSnapshot machine;machine.session_id=1;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.capabilities={{"laser",true}};check(rendered(send(CoreMachineSnapshot{machine}))==JsonValue(20),"runtime machine switches root");machine.capabilities["laser"]=false;machine.timestamp=2;check(rendered(send(CoreMachineSnapshot{machine}))==JsonValue(10)&&runtime->get_snapshot().screen_instance_id==instance,"runtime machine restores without reload");
 ScreenSession screen;screen.definition=std::make_shared<const ScreenDefinition>(required(decode(R"JSON({"schema_version":"0.1","id":"retirement","state_defaults":{"version":0,"stale":0},"root":{"id":"root","kind":"container","children":[{"id":"owner","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[{"kind":"set_state","scope":"screen","key":"version","value":1},{"kind":"set_state","scope":"screen","key":"stale","value":99}]}]},{"id":"queued","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[{"kind":"set_state","scope":"screen","key":"stale","value":98}]}]}]},"variants":[{"when":"screen.version == 1","root":{"id":"root","kind":"container","children":[{"id":"owner","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[]}]},{"id":"queued","kind":"text","on_change":[{"id":"watch","watch":"screen.version","initial":true,"then":[{"kind":"set_state","scope":"screen","key":"stale","value":7}]}]}]}}]})JSON")));
 screen.state=screen.definition->state_defaults;std::size_t actions=0;auto error=settle_change_triggers(screen,config,[&]{return BindingSnapshot{screen.state,{},JsonValue(),{},{}};},[&](Action::Scope,const std::string& key,const JsonValue& value){std::uint64_t revision=0;return set_state(screen.state,revision,key,value,config.limits);},[&]{return ++actions<100;});
 check(!error&&*field(screen.state,"stale")==JsonValue(7),"retire queued and remaining actions");
 // Pruning for a fixed viewport (RuntimeConfig::prune_unreachable_variants): excluded variants are validated, then emptied in place.
 {const std::string text=R"JSON({"schema_version":"0.1","id":"pruned","root":{"id":"root","kind":"container"},"variants":[{"min_width":700,"root":{"id":"root","kind":"container","children":[{"id":"wide","kind":"text","text":"w"}]}},{"shape":"round","root":{"id":"root","kind":"container","children":[{"id":"round","kind":"text","text":"r"}]}},{"max_width":400,"root":{"id":"root","kind":"container","children":[{"id":"small","kind":"text","text":"s"}]}}]})JSON";
  const Bytes bytes(text.begin(),text.end());Viewport panel;panel.width=320;panel.height=240;panel.shape=Viewport::Shape::rect;
  auto pruned=decode_screen_bytes(bytes,Limits{},"pruned.yaml",nullptr,&panel);auto whole=decode_screen_bytes(bytes,Limits{},"pruned.yaml",nullptr,nullptr);
  check(pruned.ok&&whole.ok&&pruned.value.variants.size()==3,"pruning keeps variant indices");
  if(pruned.ok&&whole.ok){check(pruned.value.variants[0].root.id.empty()&&pruned.value.variants[1].root.id.empty()&&pruned.value.variants[2].root.children.size()==1,"pruning empties only unreachable variants");
   BindingSnapshot none;check(select_screen_variant(pruned.value,panel,none,Limits{})==select_screen_variant(whole.value,panel,none,Limits{})&&select_screen_variant(pruned.value,panel,none,Limits{})==3,"pruning keeps the selection");}
  const std::string invalid=R"JSON({"schema_version":"0.1","id":"pruned","root":{"id":"root","kind":"container"},"variants":[{"min_width":700,"root":{"id":"root","kind":"no_such_kind"}}]})JSON";
  check(!decode_screen_bytes(Bytes(invalid.begin(),invalid.end()),Limits{},"pruned.yaml",nullptr,&panel).ok,"pruned variants are still validated");
  std::string triggers;for(int i=0;i<32;i++)triggers+=std::string(i?",":"")+R"({"id":"t)"+std::to_string(i)+R"(","watch":"screen.x","then":[]})";
  const std::string many=R"JSON({"schema_version":"0.1","id":"pruned","on_change":[{"id":"s","watch":"screen.y","then":[]}],"root":{"id":"root","kind":"container"},"variants":[{"min_width":700,"root":{"id":"root","kind":"container","on_change":[)JSON"+triggers+"]}}]}";
  check(!decode_screen_bytes(Bytes(many.begin(),many.end()),Limits{},"pruned.yaml",nullptr,&panel).ok,"pruned variants still count change triggers");
  RuntimeConfig fixed=config;fixed.prune_unreachable_variants=true;auto pinned=required(create_runtime(fixed));
  Viewport same=fixed.viewport;check(pinned->dispatch(CoreEvent{++now,ViewportChanged{same}}).ok,"unchanged viewport accepted while pruning");
  Viewport wider=fixed.viewport;wider.width+=10;auto refused=pinned->dispatch(CoreEvent{++now,ViewportChanged{wider}});check(!refused.ok&&refused.error.code=="invalid_config","resized viewport refused while pruning");}
 {
  const std::string source=R"YAML(schema_version: "0.1"
id: short-rail-test
initial_focus: stop
extensions:
  smoothie-control:short-display-rail: {home: home.yaml, icons: icons/, machine_status: true}
root:
  id: root
  kind: container
  children:
    - {id: title, kind: text, text: Observations}
    - {id: position_stale, kind: text, text: "Position ancienne", visible_when: screen.stale}
    - id: footer
      kind: container
      children:
        - id: back
          kind: button
          text: Retour
          events: {activate: [{kind: back}]}
        - {id: apply, kind: button, text: Apply}
        - id: stop
          kind: button
          text: Stop
          enabled_when: screen.authorized
          events: {activate: [{kind: navigate, target: stop.yaml}]}
)YAML";
  const Bytes bytes(source.begin(),source.end());
  const auto screen=required(decode_screen_bytes(bytes,Limits{},"rail.yaml",nullptr));
  const auto& footer=screen.root.children.back().children;
  check(footer.back().text=="Stop…"&&footer.back().a11y.label=="Stop…","Stop review caption");
  RenderNode stop_review;
  stop_review.kind=PrimitiveKind::button;
  stop_review.text=footer.back().text;
  stop_review.asset=AssetReference{"","shared/icons/player-stop.png"};
  const auto measure_stop=[](const std::string&,const std::string&){
   TextMetrics metrics;metrics.width=47;metrics.height=21;
   return Result<TextMetrics>::success(metrics);
  };
  stop_review.bounds={0,0,61.25,34};
  apply_content_boxes(stop_review,ThemeTokens{},measure_stop,0);
  check(stop_review.label_box&&stop_review.label_box->width>=47&&stop_review.icon_box&&stop_review.icon_box->width==0,
        "Stop review keeps its full caption on the round footer");
  stop_review.bounds.width=150;
  apply_content_boxes(stop_review,ThemeTokens{},measure_stop,0);
  check(stop_review.label_box&&stop_review.label_box->width>=47&&stop_review.icon_box&&stop_review.icon_box->width>0,
        "Stop review retains the icon when both fit");
  check(footer.size()==3&&footer[0].id=="back"&&footer[1].text=="Home"&&footer[2].id=="stop","bottom navigation order");
  auto show=required(parse_binding(footer.back().visible_when.value(),config.limits));
  BindingSnapshot live;
  auto visible=[&](bool expected){
   auto value=evaluate_binding(show,live,config.limits);
   return value.known&&value.value==JsonValue(expected);
  };
  check(visible(true),"missing state exposes Stop");
  live.machine=Object{{"machine_state","Idle"},{"timestamp",1.0},{"connection_state","connected"},
                      {"job",Object{{"state","unknown"}}},{"capabilities",Object{{"job.playback_disputed",true}}}};
  check(visible(true),"idle motion cannot hide Stop while playback is disputed");
  for(const auto& job:{"idle","running","paused","starting","complete"}){
   live.machine=Object{{"machine_state","Idle"},{"timestamp",1.0},{"connection_state","connected"},{"job",Object{{"state",job}}}};
   check(visible(std::string(job)!="idle"&&std::string(job)!="complete"),"job activity overrides idle motion");
  }
  live.machine=Object{{"machine_state","Jog"},{"timestamp",1.0},{"connection_state","connected"}};
  check(visible(true),"jogging exposes Stop");
  Viewport short_panel;short_panel.width=480;short_panel.height=220;short_panel.shape=Viewport::Shape::rect;
  const auto short_index=select_screen_variant(screen,short_panel,BindingSnapshot{},Limits{});
  check(short_index>0,"short rail selected at 480 x 220");
  if(short_index){
   const auto& rail=screen.variants[short_index-1].root.children.back();
   const auto& control=rail.children.back();
   check(rail.children.size()==3&&control.id=="stop"&&control.visible_when==footer.back().visible_when&&control.text_rotation==-90&&
         control.text=="Stop…"&&control.events.at("activate").front().target=="stop.yaml"&&control.enabled_when=="screen.authorized",
         "rail keeps original Stop identity, action and guard");
   check(rail.children[1].events.at("activate").front().target=="home.yaml",
         "rail Home targets interface home");
   check(screen.variants[short_index-1].root.children[0].children[1].children.back().children[0].id=="apply",
         "task action remains in content");
  }
  short_panel.height=221;
  check(!select_screen_variant(screen,short_panel,BindingSnapshot{},Limits{}),"rail limited to exact viewport");
  const auto fixed=required(decode_screen_bytes(bytes,Limits{},"rail.yaml",nullptr,&short_panel));
  check(fixed.variants.empty(),"other fixed viewport does not materialize rail");
  check(decode(R"JSON({"schema_version":"0.1","id":"rotation","root":{"id":"button","kind":"button","text":"Home","text_rotation":-90}})JSON").ok,
        "authored button supports rotation");
 }
 {
  const std::string source=R"YAML(schema_version: "0.1"
id: demo-return
extensions:
  smoothie-control:short-display-rail: {home: home.yaml, icons: icons/, machine_status: false}
  smoothie-control:simulated-print: true
root:
  kind: container
  id: root
  children:
    - {kind: text, id: title, text: Demo}
    - kind: container
      id: footer
      children:
        - {kind: button, id: demo-back, text: Back, events: {activate: [{kind: navigate, target: home.yaml, mode: replace}]}}
        - {kind: button, id: demo-home, text: Home, events: {activate: [{kind: navigate, target: home.yaml, mode: replace}]}}
)YAML";
  const auto screen=required(decode_screen_bytes(Bytes(source.begin(),source.end()),Limits{},"demo-return.yaml",nullptr));
  Viewport viewport;viewport.width=480;viewport.height=220;viewport.shape=Viewport::Shape::rect;
  const auto selected=select_screen_variant(screen,viewport,BindingSnapshot{},Limits{});
  check(selected>0,"demo short rail selected");
  if(selected){
   const auto& rail=screen.variants[selected-1].root.children.back();
   check(rail.children.size()==3&&rail.children[0].id=="demo-back"&&rail.children[1].id=="demo-home"&&
         rail.children[0].events.at("activate").front().kind==Action::Kind::navigate&&
         rail.children[1].events.at("activate").front().kind==Action::Kind::navigate&&
         rail.children[0].events.at("activate").front().mode==Action::NavigationMode::replace&&
         rail.children[1].events.at("activate").front().mode==Action::NavigationMode::replace&&
         rail.children[0].events.at("activate").front().target=="home.yaml"&&
         rail.children[1].events.at("activate").front().target=="home.yaml",
         "short rail preserves distinct demo return controls to the same target");
  }
 }
 // Inspect the materialized tree, including generated rails, for every packaged layout.
 std::size_t pages=0,layouts=0;
 for(const auto* folder:{"examples/interface-sets","examples/shared-screens","demos/3d-printer"}){
  for(const auto& file:std::filesystem::recursive_directory_iterator(root+"/"+folder)){
   if(file.path().extension()!=".yaml")continue;
   std::ifstream input(file.path());std::string text{std::istreambuf_iterator<char>(input),{}};
   if(text.find("smoothie-control:short-display-rail")==std::string::npos)continue;
   auto result=decode_screen_bytes(Bytes(text.begin(),text.end()),Limits{},file.path().filename().string(),&generated_component_registry());
   if(!result.ok){std::cerr<<file.path()<<": "<<result.error.message<<"\n";check(false,"navigation decode");continue;}
   ++pages;
   auto inspect=[&](const NodeDefinition& tree){
    if(folder==std::string("demos/3d-printer")){
     const auto& id=result.value.id;
     if(id=="printing"||id=="paused"||id=="stop-confirm"){
      int reviews=0;
      auto inspect_review=[&](const auto& self,const NodeDefinition& node)->void{
       const auto actions=node.events.find("activate");
       if(actions!=node.events.end())for(const auto& step:actions->second){
        if(step.kind!=Action::Kind::navigate)continue;
        if(step.target=="stop.yaml")
         check(id=="stop-confirm"&&node.visible_when=="false","no redundant demo Stop link");
        if(step.target!="stop-confirm.yaml")continue;
        ++reviews;
        const auto origin=step.arguments.find("job_screen");
        check(origin!=step.arguments.end()&&origin->second==id&&step.mode==Action::NavigationMode::replace,
              "demo Stop keeps the reviewed job and return mode");
        check(node.visible_when.has_value()&&node.id!="operator-Stop","demo Stop keeps the authored control identity");
       }
       for(const auto& child:node.children)self(self,child);
      };
      inspect_review(inspect_review,tree);
      check(reviews==(id=="stop-confirm"?0:1),"one demo Stop review from each playback layout");
     }
    }
    auto count=[](const auto& self,const NodeDefinition& node)->int{
     const auto& row=node.children;
     int bars=row.size()==3&&row[0].text=="Back"&&row[1].text=="Home"&&
       (row[2].text=="Stop…"||row[2].text=="Send stop")&&row[2].visible_when.has_value();
     for(const auto& child:row)bars+=self(self,child);
     return bars;
    };
    if(count(count,tree)!=1){std::cerr<<file.path()<<" "<<tree.id<<"\n";check(false,"one adaptive navigation bar");}
    ++layouts;
   };
   inspect(result.value.root);
   for(const auto& variant:result.value.variants)inspect(variant.root);
  }
 }
 check(pages>0&&layouts>pages,"packaged navigation coverage");
 std::cout<<"Operator navigation: "<<pages<<" screens, "<<layouts<<" layouts\n";
 std::cout<<"Native adaptive variants: "<<(checks-failures)<<" passed, "<<failures<<" failed\n";return failures;
}
