#include "internal.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const std::string& message){if(!condition)throw std::runtime_error(message);}
Bytes encode(const std::string& text){return {text.begin(),text.end()};}
std::string file_text(const std::string& path){std::ifstream input(path);check(bool(input),"Missing fixture "+path);return {std::istreambuf_iterator<char>(input),{}};}
template<class T>T require(Result<T> value){if(!value.ok)throw std::runtime_error(value.error.code+": "+value.error.message);return std::move(value.value);}
template<class E,class V>const E* find_effect(const V& effects){for(const auto& effect:effects)if(auto found=std::get_if<E>(&effect))return found;return nullptr;}
template<class E,class V>const E& require_effect(const V& effects){const auto* found=find_effect<E>(effects);if(!found)throw std::runtime_error("Missing expected effect");return *found;}
const RenderNode& find_node(const RenderFrame& frame,const std::string& id){for(const auto& node:frame.nodes)if(node.id==id)return node;throw std::runtime_error("Missing rendered node "+id);}
struct Port final:MeasurementPort {
 Result<TextMetrics> measure_text(const TextMeasureRequest& request)override{return Result<TextMetrics>::success({double(request.text.size()*8),16,12});}
 Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}
};
struct Driver {
 Port port;std::unique_ptr<Runtime> runtime;std::uint64_t now=0;
 explicit Driver(const std::string& root,std::uint64_t timeout=30000,double width=320,double height=240,bool motion=true,bool wheel_without_back=false,std::size_t max_draw_primitives=4096,bool ai_edit=false,bool verify_sources=false){RuntimeConfig config;config.measurement_port=&port;config.viewport.width=width;config.viewport.height=height;config.theme=require(decode_theme(encode(file_text(root+"/themes/light.yaml")),config.limits));config.capabilities={{"motion",motion},{"screen_ai_edit",ai_edit},{"verify_screen_sources",verify_sources}};if(wheel_without_back){config.controls=ControlScheme::encoder;config.capabilities["input_back"]=false;}config.registry=&generated_component_registry();config.limits.request_timeout_ms=timeout;config.limits.max_draw_primitives=max_draw_primitives;runtime=require(create_runtime(config));}
 template<class E>std::vector<CoreEffect> send(E event,std::uint64_t elapsed=1){now+=elapsed;return require(runtime->dispatch(CoreEvent{now,std::move(event)}));}
 std::vector<CoreEffect> load(const std::string& json,const std::string& path="fixture.yaml"){
  auto effects=runtime->get_snapshot().stack_depth?send(CoreNavigate{path}):send(CoreStart{"fixture-revision",path});auto read=find_effect<ReadContent>(effects);check(read,"Missing content read");return send(ContentLoaded{read->key,read->path,encode(json)});
 }
 std::vector<CoreEffect> input(InputEvent::Kind kind){InputEvent event;event.kind=kind;event.timestamp=now+1;return send(CoreInput{event});}
};
const std::string counter=R"({"schema_version":"0.1","id":"counter","state_defaults":{"count":1},"initial_focus":"increment","root":{"id":"root","kind":"container","children":[{"id":"readout","kind":"value","bindings":{"value":"screen.count"}},{"id":"increment","kind":"button","text":"Increment","events":{"activate":[{"kind":"set_state","scope":"screen","key":"count","value":3}]}}]}})";
const std::string other=R"({"schema_version":"0.1","id":"other","root":{"id":"root","kind":"container"}})";
}
int run_runtime_cases(const std::string& root){std::size_t passed=0,failed=0;
 auto test=[&](const std::string& name,const std::function<void()>& body){try{body();++passed;}catch(const std::exception& error){++failed;std::cerr<<"FAIL native runtime "<<name<<": "<<error.what()<<"\n";}};
 test("active screen source digest follows the loaded instance",[&]{
  Driver driver(root,30000,320,240,true,false,4096,false,true);
  driver.load(counter,"counter.yaml");
  check(driver.runtime->get_snapshot().screen_source_sha256==screen_source_sha256(encode(counter)),
        "Digest does not match the loaded source");
  driver.load(other,"other.yaml");
  check(driver.runtime->get_snapshot().screen_source_sha256==screen_source_sha256(encode(other)),
        "Navigation retained the previous digest");
  driver.input(InputEvent::Kind::back);
  check(driver.runtime->get_snapshot().screen_source_sha256==screen_source_sha256(encode(counter)),
        "Back did not restore the previous screen digest");
 });
 test("direct activation distinguishes a machine effect from lifecycle effects",[&]{
  const std::string screen=R"({"schema_version":"0.1","id":"fixture","initial_focus":"refresh","on_enter":[{"kind":"machine_request","intent":{"kind":"refresh_status"}}],"root":{"id":"root","kind":"container","children":[{"id":"refresh","kind":"button","text":"Refresh","events":{"activate":[{"kind":"machine_request","intent":{"kind":"refresh_status"}}]}}]}})";
  Driver driver(root);
  const auto entered=driver.load(screen);
  check(!require_effect<MachineRequestEffect>(entered).direct_activation,"Screen entry appeared to be direct activation");
  const auto activated=driver.input(InputEvent::Kind::activate);
  check(require_effect<MachineRequestEffect>(activated).direct_activation,"Button activation did not reach the machine effect");
 });
 test("screen read announces the exact cached source without skipping a changed reply",[&]{
  Driver driver(root);
  driver.load(counter);
  const auto first=driver.send(CoreNavigate{"target.yaml",Action::NavigationMode::replace});
  const auto& first_read=require_effect<ReadContent>(first);
  check(!first_read.cached_screen_source_sha256,"Cold destination reported a cache hit");
  driver.send(ContentLoaded{first_read.key,first_read.path,encode(other)});
  const auto reopen=driver.send(CoreNavigate{"target.yaml",Action::NavigationMode::replace});
  const auto& read=require_effect<ReadContent>(reopen);
  check(read.cached_screen_source_sha256==screen_source_sha256(encode(other)),"Cached source digest differs");
  driver.send(ContentLoaded{read.key,read.path,encode(counter)});
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("counter"),
        "Cached source hint hid changed effective YAML");
 });
 test("screen override key uses resolved typed arguments and separates schema identity",[]{
  ScreenDefinition screen;
  screen.parameters.emplace("axis",ScreenParameter{{"X","Z"},"Z"});
  screen.parameters.emplace("label",ScreenParameter{{"1","../X:α"},"1"});
  const auto defaults=require(identify_screen_parameters(screen,{}));
  const auto explicit_defaults=require(identify_screen_parameters(screen,{{"label","1"},{"axis","Z"}}));
  check(defaults.canonical_tuple==explicit_defaults.canonical_tuple&&defaults.tuple_sha256==explicit_defaults.tuple_sha256,
        "Explicit defaults changed the identity");
  const auto special=require(identify_screen_parameters(screen,{{"label","../X:α"}}));
  check(special.canonical_tuple=="screen-arguments-v1:4:axis6:string1:Z5:label6:string7:../X:α",
        "String tags or byte framing changed");
  check(special.tuple_sha256.size()==64&&special.tuple_sha256.find_first_not_of("0123456789abcdef")==std::string::npos,
        "The override key must be a path-safe digest");
  check(special.tuple_sha256!=defaults.tuple_sha256&&special.schema_sha256==defaults.schema_sha256,
        "A different value should only change the tuple identity");
  screen.parameters.at("axis").values.push_back("Y");
  const auto revised=require(identify_screen_parameters(screen,{}));
  check(defaults.tuple_sha256==revised.tuple_sha256&&defaults.schema_sha256!=revised.schema_sha256,
        "A changed domain should invalidate an override without changing its lookup key");
  check(!identify_screen_parameters(screen,{{"axis","../Z"}}).ok&&!identify_screen_parameters(screen,{{"unknown","Z"}}).ok,
        "Invalid arguments should not yield an override key");
 });
 test("authored navigation resolves arguments per screen instance and restores them on Back",[&]{
  const std::string axis=R"({"schema_version":"0.1","id":"axis","parameters":{"axis":{"values":["X","Y","Z"],"default":"Z"}},"initial_focus":"open_x","root":{"id":"root","kind":"container","children":[{"id":"axis","kind":"text","bindings":{"text":"parameters.axis"}},{"id":"open_x","kind":"button","text":"X axis","events":{"activate":[{"kind":"navigate","target":"axis.yaml","arguments":{"axis":"X"}}]}}]}})";
  Driver driver(root);
  const auto display_axis=[](const auto& effects){return find_node(require_effect<Render>(effects).frame,"axis").text;};
  check(display_axis(driver.load(axis,"axis.yaml"))==std::optional<std::string>("Z"),"Default axis was not rendered");
  const auto pressed=driver.input(InputEvent::Kind::activate);
  const auto& read=require_effect<ReadContent>(pressed);
  const auto activated=driver.send(ContentLoaded{read.key,read.path,encode(axis)});
  check(display_axis(activated)==std::optional<std::string>("X"),"Authored X argument was not rendered");
  check(display_axis(driver.input(InputEvent::Kind::back))==std::optional<std::string>("Z"),"Back did not restore the original Z instance");
  const auto before=driver.runtime->get_snapshot();
  const auto again=driver.input(InputEvent::Kind::activate);
  const auto& next=require_effect<ReadContent>(again);
  auto invalid=axis;
  const auto domain=invalid.find(R"(["X","Y","Z"])");
  check(domain!=std::string::npos,"Fixture has no axis domain");
  invalid.replace(domain,std::string(R"(["X","Y","Z"])").size(),R"(["Y","Z"])");
  driver.send(ContentLoaded{next.key,next.path,encode(invalid)});
  const auto after=driver.runtime->get_snapshot();
  check(after.stack_depth==before.stack_depth,"Invalid argument altered history");
  check(after.screen_id==before.screen_id,"Invalid argument replaced the active screen");
 });
 test("navigation evaluates arguments in the origin before requesting content",[&]{
  const auto source=R"({"schema_version":"0.1","id":"source","parameters":{"axis":{"values":["X","Z"],"default":"X"}},"initial_focus":"open","root":{"id":"open","kind":"button","text":"Open","events":{"activate":[{"kind":"navigate","target":"destination.yaml","arguments":{"axis":{"expr":"parameters.axis"},"mode":"fine"}}]}}})";
  Driver driver(root);
  driver.load(source,"source.yaml");
  const auto effects=driver.input(InputEvent::Kind::activate);
  const auto& read=require_effect<ReadContent>(effects);
  check(read.screen_arguments && read.screen_arguments->at("axis")=="X"&&read.screen_arguments->at("mode")=="fine",
        "Host must receive the origin's resolved axis and the literal mode");
  const auto destination=R"({"schema_version":"0.1","id":"destination","parameters":{"axis":{"values":["X","Z"],"default":"Z"},"mode":{"values":["fine","coarse"],"default":"coarse"}},"root":{"id":"root","kind":"container","children":[{"id":"axis","kind":"text","bindings":{"text":"parameters.axis"}},{"id":"mode","kind":"text","bindings":{"text":"parameters.mode"}}]}})";
  const auto activated=driver.send(ContentLoaded{read.key,read.path,encode(destination)});
  const auto& frame=require_effect<Render>(activated).frame;
  check(find_node(frame,"axis").text==std::optional<std::string>("X")&&
        find_node(frame,"mode").text==std::optional<std::string>("fine"),
        "Destination defaults replaced the originating axis or authored mode");
 });
 test("unlabeled secret input does not expose its value as an accessibility label",[&]{
  Driver driver(root);const auto effects=driver.load(R"({"schema_version":"0.1","id":"secrets","root":{"id":"root","kind":"container","children":[{"id":"secret","kind":"text_input","secret":true,"value":"sensitive-value"},{"id":"plain","kind":"text_input","value":"visible-value"}]}})");
  const auto& frame=require_effect<Render>(effects).frame;
  check(find_node(frame,"secret").a11y.label=="secret","Secret value was exposed in its label");
  check(find_node(frame,"plain").a11y.label=="visible-value","Non-secret fallback label changed");
 });
 test("authored SD selector reveals and selects the last installed interface",[&]{
  Driver driver(root,30000,172,640,true,false,256);Object entries;
  for(int index=0;index<64;++index){const auto number=std::to_string(index);entries[number]=Object{{"id","revision-"+number},{"title","Interface "+number},{"description","Description "+number}};}
  driver.send(HostRootChanged{"settings",Object{{"interfaces",Object{{"count",64},{"entries",entries}}}}, {}});
  auto effects=driver.load(file_text(root+"/examples/shared-screens/device-v1/responsive/interfaces.yaml"),"interfaces.yaml");
  const auto& initial=require_effect<Render>(effects).frame;
  check(find_node(initial,"shared_interface_installation_0").text==std::optional<std::string>("revision-0"),"Installation identity was not displayed");
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="shared_interface_0";focus.timestamp=driver.now+1;driver.send(CoreInput{focus});
  for(int index=0;index<63;++index)effects=driver.input(InputEvent::Kind::focus_next);
  const auto& frame=require_effect<Render>(effects).frame;
  check(frame.focus_id==std::optional<std::string>("shared_interface_63"),"Last installation was not reached");
  const auto& last=find_node(frame,"shared_interface_63");
  check(last.bounds.height>0&&last.clip.height>=last.bounds.height,"Focused installation was not revealed");
  effects=driver.input(InputEvent::Kind::activate);const auto& selection=require_effect<SettingWrite>(effects);
  check(selection.key=="interface.select"&&selection.value==JsonValue("revision-63"),"Selected installation identity changed");
 });
 test("button menu context reorders only siblings of the focused button",[&]{
  Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"menu","initial_focus":"second","root":{"id":"root","kind":"container","children":[{"id":"entries","kind":"container","children":[{"id":"first","kind":"button","text":"First"},{"id":"second","kind":"button","text":"Second"}]},{"id":"other","kind":"button","text":"Outside group"}]}})","menu.yaml");
  GestureAction action;action.kind=GestureAction::Kind::context_menu;
  auto effects=driver.send(CoreGesture{action,GestureConfiguration{}});auto read=require_effect<ReadContent>(effects);
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/context.yaml"))});
  const auto& entries=find_node(require_effect<Render>(effects).frame,"context_entries").list_items;
  check(std::any_of(entries.begin(),entries.end(),[](const ListItem& item){return item.key=="reorder";}),"Sibling button menu omitted contextual Reorder");
  action.kind=GestureAction::Kind::reorder;action.reorder_operation=GestureAction::ReorderOperation::open;
  effects=driver.send(CoreGesture{action,GestureConfiguration{}});read=require_effect<ReadContent>(effects);
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/reorder.yaml"))});
  const auto& rows=find_node(require_effect<Render>(effects).frame,"reorder_entries").list_items;
  check(rows.size()==2&&rows[0].key=="first"&&rows[1].key=="second","Reorder crossed a menu group boundary");
  InputEvent select;select.kind=InputEvent::Kind::select_item;select.node_id="reorder_entries";select.item_key="first";select.timestamp=driver.now+1;
  driver.send(CoreInput{select});
  effects=driver.input(InputEvent::Kind::focus_next);
  const auto& highlight=find_node(require_effect<Render>(effects).frame,"reorder_entries");
  check(highlight.selected_key==std::optional<std::string>("second")&&highlight.list_items.front().text.find("●")!=std::string::npos,
        "Moving the list focus changed the picked reorder entry");
  driver.input(InputEvent::Kind::activate);
  effects=driver.input(InputEvent::Kind::focus_next);
  check(require_effect<Render>(effects).frame.focus_id==std::optional<std::string>("reorder_move_up"),"Move up was not reachable by focus");
  effects=driver.input(InputEvent::Kind::activate);
  check(find_node(require_effect<Render>(effects).frame,"reorder_entries").list_items.front().text.find("from 2")!=std::string::npos,"Reordering lost the original item position");
  action.reorder_operation=GestureAction::ReorderOperation::save;effects=driver.send(CoreGesture{action,GestureConfiguration{}});
  const auto& edit=require_effect<ScreenEdit>(effects);
  check(edit.path=="menu.yaml"&&edit.customization.node_id=="entries"&&edit.customization.change.ids==std::vector<std::string>({"second","first"}),"Reorder saved the wrong sibling collection");
 });
 test("list change publishes the selected draft before evaluating settings actions",[&]{
  Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"picker","root":{"id":"slots","kind":"list","layout":{"width":200,"height":120},"items":[{"key":"enter-long","text":"Enter long"},{"key":"next-double","text":"Next double"}],"events":{"change":[{"kind":"set_setting","key":"gestures.slot","value_expr":"screen.draft_slots"}]}}})");
  InputEvent event;event.kind=InputEvent::Kind::select_item;event.node_id="slots";event.item_key="next-double";event.timestamp=driver.now+1;
  const auto effects=driver.send(CoreInput{event});const auto& write=require_effect<SettingWrite>(effects);
  check(write.key=="gestures.slot"&&write.value==JsonValue("next-double"),"List change did not publish the selected key");
 });
 test("wheel help uses history Back when no dedicated Back control is attached",[&]{
  Driver driver(root,30000,320,240,true,true);driver.load(other,"home.yaml");GestureAction help;help.kind=GestureAction::Kind::gesture_help;
  auto effects=driver.send(CoreGesture{help,GestureConfiguration{}});auto read=require_effect<ReadContent>(effects);
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/gesture-help.yaml"))});
  const auto& items=find_node(require_effect<Render>(effects).frame,"gesture_help_entries").list_items;
  check(items.size()==2&&items[1].text.find("History Back")!=std::string::npos,"Wheel help inferred a nonexistent Back button");
 });
 test("favorites validate and project through the authored template without early execution",[&]{
  const auto document=read_restricted_yaml(encode(R"({"version":1,"entries":[{"id":"prepare","label":"Preparation","action":{"kind":"open_screen","path":"prepare.yaml"}}]})"),Limits{});check(document.ok,"Favorite document invalid");auto favorites=decode_favorite_configuration(document.value);check(favorites.ok,"Favorite configuration invalid");
  Driver driver(root);driver.load(other,"origin.yaml");GestureAction action;action.kind=GestureAction::Kind::favorites;auto effects=driver.send(CoreGesture{action,{},favorites.value});auto read=require_effect<ReadContent>(effects);check(read.path=="shared/gestures-v1/favorites.yaml","Favorites bypassed authored template");
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/favorites.yaml"))});const auto& nodes=require_effect<Render>(effects).frame.nodes;const auto list=std::find_if(nodes.begin(),nodes.end(),[](const auto& node){return node.kind==PrimitiveKind::list;});check(list!=nodes.end()&&list->list_items.size()==1,"Saved favorites missing");check(list->list_items[0].text=="Preparation","Saved favorite label lost");check(!find_effect<ReadContent>(effects),"Opening favorites activated an entry");
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id=list->id;focus.timestamp=driver.now+1;driver.send(CoreInput{focus});effects=driver.input(InputEvent::Kind::activate);check(require_effect<ReadContent>(effects).path=="prepare.yaml","Favorite shortcut not dispatched");
  favorites.value.entries.push_back(favorites.value.entries[0]);check(!validate_favorite_configuration(favorites.value),"Duplicate favorite ids accepted");
 });
 test("authored gesture help follows active binding selection without execution",[&]{
  Driver driver(root);driver.load(other,"home.yaml");GestureConfiguration configuration;configuration.timing={900,350};GestureAction home;home.kind=GestureAction::Kind::home;configuration.bindings[PressButton::enter][PressGesture::long_press]=home;GestureAction target;target.kind=GestureAction::Kind::open_screen;target.path="prepare.yaml";configuration.bindings[PressButton::next][PressGesture::double_click]=target;
  GestureAction help;help.kind=GestureAction::Kind::gesture_help;auto effects=driver.send(CoreGesture{help,configuration});auto read=require_effect<ReadContent>(effects);effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/gesture-help.yaml"))});
  const auto& initial=require_effect<Render>(effects).frame;const auto& entries=find_node(initial,"gesture_help_entries");check(entries.list_items.size()==2,"Help list should render its authored window");check(entries.list_items.front().text.find("Home")!=std::string::npos,"Custom help binding absent");
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="gesture_help_entries";focus.timestamp=driver.now+1;driver.send(CoreInput{focus});
  const RenderFrame* selected_frame=nullptr;for(int index=0;index<4;index++){InputEvent next;next.kind=InputEvent::Kind::focus_next;next.source=InputEvent::Source::encoder;next.timestamp=driver.now+1;effects=driver.send(CoreInput{next});selected_frame=&require_effect<Render>(effects).frame;}
  const auto& selected_entries=find_node(*selected_frame,"gesture_help_entries");check(selected_entries.selected_key==std::optional<std::string>("next-double"),"Encoder did not browse to the offscreen help entry");const auto shortcut=std::find_if(selected_entries.list_items.begin(),selected_entries.list_items.end(),[](const auto& entry){return entry.key=="next-double";});check(shortcut!=selected_entries.list_items.end()&&shortcut->value.has_value(),"Shortcut illustration metadata absent");const auto metadata=object(*shortcut->value);check(metadata&&string(field(*metadata,"action_kind"))=="open_screen","Shortcut illustration lost action type");
  const auto caption=find_node(*selected_frame,"gesture_help_caption").text;check(caption&&caption->find("prepare.yaml")!=std::string::npos,"Help selection did not update preview");check(!find_effect<ReadContent>(effects),"Help selection executed navigation");check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("gesture_help"),"Help selection left screen");
 });
 test("authored gesture help honors reduced motion and stops its animation clock on close",[&]{
  const auto help_yaml=encode(file_text(root+"/examples/shared-screens/gestures-v1/gesture-help.yaml"));
  GestureConfiguration configuration;configuration.timing={900,350};GestureAction home;home.kind=GestureAction::Kind::home;configuration.bindings[PressButton::enter][PressGesture::long_press]=home;GestureAction target;target.kind=GestureAction::Kind::open_screen;target.path="prepare.yaml";configuration.bindings[PressButton::next][PressGesture::double_click]=target;
  for(bool motion:{true,false}){
   Driver driver(root,30000,320,240,motion);driver.load(other,"home.yaml");GestureAction action;action.kind=GestureAction::Kind::gesture_help;auto effects=driver.send(CoreGesture{action,configuration});auto read=require_effect<ReadContent>(effects);effects=driver.send(ContentLoaded{read.key,read.path,help_yaml});const auto initial=find_node(require_effect<Render>(effects).frame,"gesture_help_demo").draw;
   effects=driver.send(Tick{},450);const auto animated=find_node(require_effect<Render>(effects).frame,"gesture_help_demo").draw;const auto hold_bar=[](const auto& primitives){return std::find_if(primitives.begin(),primitives.end(),[](const DrawPrimitive& primitive){return primitive.kind==DrawPrimitive::Kind::rect;});};const auto before_bar=hold_bar(initial),after_bar=hold_bar(animated);check(before_bar!=initial.end()&&after_bar!=animated.end(),"Gesture help omitted its press-duration illustration");const bool changed=after_bar->width!=before_bar->width;check(motion?changed:!changed,motion?"Motion-enabled hold illustration did not animate (width "+std::to_string(before_bar->width)+" to "+std::to_string(after_bar->width)+")":"Reduced-motion hold illustration changed over time");check(driver.runtime->get_snapshot().next_deadline_ms.has_value(),"Open help did not schedule its animation frame");
   InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="gesture_help_close";focus.timestamp=driver.now+1;driver.send(CoreInput{focus});effects=driver.input(InputEvent::Kind::activate);check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("other"),"Closing help did not restore the origin screen");check(!driver.runtime->get_snapshot().next_deadline_ms,"Closed help left an animation deadline armed");
  }
 });
 test("authored contextual YAML projects the origin and restores reset focus",[&]{
  Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"edit","initial_focus":"amount","root":{"id":"amount","kind":"number_input","value":5,"min":0,"max":20,"step":1,"a11y":{"label":"Travel","description":"Travel distance in mm"}}})","edit.yaml");
  GestureAction action;action.kind=GestureAction::Kind::context_menu;auto effects=driver.send(CoreGesture{action});const auto read=require_effect<ReadContent>(effects);check(read.path=="shared/gestures-v1/context.yaml","Context did not use authored shared template");
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/context.yaml"))});
  check(find_node(require_effect<Render>(effects).frame,"context_title").text==std::optional<std::string>("Travel"),"Origin label lost");
  bool reset=false;for(const auto& node:require_effect<Render>(effects).frame.nodes)for(const auto& item:node.list_items)if(item.key=="reset_default")reset=true;check(reset,"Input reset entry absent");
  action.kind=GestureAction::Kind::reset_default;effects=driver.send(CoreGesture{action});check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("edit"),"Reset did not restore origin");check(driver.runtime->get_snapshot().focus_id==std::optional<std::string>("amount"),"Origin focus lost");check(find_node(require_effect<Render>(effects).frame,"amount").value==std::optional<JsonValue>(JsonValue(5.0)),"Origin default not restored");
 });
 test("screen context menu is shared and starts with Home and Machine status",[&]{
  Driver driver(root);driver.load(other,"interface/start.yaml");
  GestureAction action;auto descriptor=decode_gesture_action(Object{{"kind","screen_context_menu"}});
  check(descriptor.ok,"Screen context gesture is missing from the catalogue");action=descriptor.value;
  auto effects=driver.send(CoreGesture{action});const auto read=require_effect<ReadContent>(effects);
  check(read.path=="shared/gestures-v1/screen-context.yaml","Wrong screen context destination");
  check(!find_effect<ReadContent>(driver.send(CoreGesture{action})),"Duplicate request started another content load");
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/screen-context.yaml"))});
  const auto& rows=find_node(require_effect<Render>(effects).frame,"screen_context_entries").list_items;
  check(rows.size()==2&&rows[0].key=="home"&&rows[1].key=="machine_status","Unexpected screen context row order");
  driver.input(InputEvent::Kind::back);
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("other"),"Back did not restore screen context origin");
 });
 test("the AI edit row emits the originating source identity and resolved arguments",[&]{
  Driver driver(root,30000,320,240,true,false,4096,true);
  const auto source=R"({"schema_version":"0.1","id":"axis","parameters":{"axis":{"values":["X","Z"],"default":"Z"}},"root":{"id":"label","kind":"text","text":"Axis"}})";
  driver.load(source,"axis.yaml");
  const auto origin=driver.runtime->get_snapshot();
  GestureAction action;action.kind=GestureAction::Kind::screen_context_menu;
  const auto opening=driver.send(CoreGesture{action});
  const auto& read=require_effect<ReadContent>(opening);
  const auto menu=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/screen-context.yaml"))});
  const auto& entries=find_node(require_effect<Render>(menu).frame,"screen_context_entries").list_items;
  check(entries.size()==3&&entries[2].key=="ai_edit","AI edit row missing or out of order");
  InputEvent select;select.kind=InputEvent::Kind::select_item;select.node_id="screen_context_entries";select.item_key="ai_edit";select.timestamp=driver.now+1;
  const auto selected=driver.send(CoreInput{select});
  const auto& target=require_effect<OpenScreenAiEditor>(selected);
  check(target.screen_instance_id==origin.screen_instance_id&&target.session_id==origin.session_id,"Edit lost its originating instance");
  check(target.path=="axis.yaml"&&target.content_sha256==sha256(encode(source)),"Edit lost the source identity");
  check(target.parameters.at("axis")==JsonValue("Z"),"Edit lost the resolved argument");
  check(driver.runtime->get_snapshot().screen_instance_id==origin.screen_instance_id,"Edit did not restore the origin");
 });
 test("pre-decoded screen replies open screens without decoding and keep the source identity",[&]{
  Driver driver(root);driver.load(counter);
  const auto read=require_effect<ReadContent>(driver.send(CoreNavigate{"target.yaml"}));
  check(!read.theme,"A screen read was marked as a theme read");
  auto definition=std::make_shared<const ScreenDefinition>(require(decode_screen(encode(other),Limits{})));
  driver.send(ScreenReady{read.key,read.path,definition,std::string("source-digest")});
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("other"),"ScreenReady did not open the screen");
  check(driver.runtime->get_snapshot().stack_depth==2,"ScreenReady did not push");
 });
 test("theme replies continue the extends chain and reject the wrong kind",[&]{
  Driver driver(root);driver.load(counter);
  const std::string themed=R"({"schema_version":"0.1","id":"themed","theme":"t.yaml","root":{"id":"root","kind":"container"}})";
  const auto themed_definition=std::make_shared<const ScreenDefinition>(require(decode_screen(encode(themed),Limits{})));
  auto light=require(decode_theme(encode(file_text(root+"/themes/light.yaml")),Limits{}));
  // A screen reply to a theme read fails the candidate; the displayed screen stays.
  auto read=require_effect<ReadContent>(driver.send(CoreNavigate{"themed.yaml"}));
  auto theme_read=require_effect<ReadContent>(driver.send(ScreenReady{read.key,read.path,themed_definition,std::nullopt}));
  check(theme_read.theme&&theme_read.path=="t.yaml","Screen theme read not marked as a theme read");
  auto effects=driver.send(ScreenReady{theme_read.key,theme_read.path,themed_definition,std::nullopt});
  check(find_effect<Diagnostic>(effects)&&driver.runtime->get_snapshot().screen_id==std::optional<std::string>("counter"),"A screen reply satisfied a theme read");
  // A compiled theme naming a parent: the parent is read next (as a theme), and the screen opens after it.
  read=require_effect<ReadContent>(driver.send(CoreNavigate{"themed.yaml"}));
  theme_read=require_effect<ReadContent>(driver.send(ScreenReady{read.key,read.path,themed_definition,std::nullopt}));
  auto child=light;child.extends=std::string("base.yaml");
  const auto parent_read=require_effect<ReadContent>(driver.send(ThemeReady{theme_read.key,theme_read.path,child}));
  check(parent_read.theme&&parent_read.path=="base.yaml","Theme parent not read as a theme");
  driver.send(ContentLoaded{parent_read.key,parent_read.path,encode(file_text(root+"/themes/light.yaml"))});
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("themed"),"Themed screen did not open");
  // A theme reply to a screen read fails too.
  read=require_effect<ReadContent>(driver.send(CoreNavigate{"other.yaml"}));
  effects=driver.send(ThemeReady{read.key,read.path,light});
  check(find_effect<Diagnostic>(effects)&&driver.runtime->get_snapshot().screen_id==std::optional<std::string>("themed"),"A theme reply satisfied a screen read");
 });
 test("live reload keeps a compatible edit in place and replaces an incompatible one",[&]{
  Driver driver(root);driver.load(counter,"counter.yaml");
  auto origin=driver.runtime->get_snapshot();
  check(!driver.runtime->dispatch(CoreEvent{driver.now+1,CoreReloadScreen{origin.session_id,*origin.screen_instance_id+7}}).ok,"Reload of a screen that is not displayed was accepted");
  // A title is presentation only (screen_edit_preserves_behavior ignores it); a button label is behaviour.
  auto relabelled=counter;relabelled.replace(relabelled.find("\"id\":\"counter\","),15,"\"id\":\"counter\",\"title\":\"Counter\",");
  auto read=require_effect<ReadContent>(driver.send(CoreReloadScreen{origin.session_id,*origin.screen_instance_id}));
  check(read.path=="counter.yaml"&&!read.theme,"Reload read the wrong document");
  driver.send(ScreenReady{read.key,read.path,std::make_shared<const ScreenDefinition>(require(decode_screen(encode(relabelled),Limits{}))),std::nullopt});
  auto now=driver.runtime->get_snapshot();
  check(now.screen_instance_id==origin.screen_instance_id&&now.stack_depth==origin.stack_depth,"Compatible edit did not reload in place");
  read=require_effect<ReadContent>(driver.send(CoreReloadScreen{now.session_id,*now.screen_instance_id}));
  driver.send(ScreenReady{read.key,read.path,std::make_shared<const ScreenDefinition>(require(decode_screen(encode(other),Limits{}))),std::nullopt});
  now=driver.runtime->get_snapshot();
  check(now.screen_id==std::optional<std::string>("other")&&now.screen_instance_id!=origin.screen_instance_id&&now.stack_depth==origin.stack_depth,"Incompatible edit did not replace the screen");
 });
 test("edited screen reload reports success and failure without retiring the origin",[&]{
  Driver driver(root);
  driver.load(other);
  const auto origin=driver.runtime->get_snapshot();
  const RequestKey request{99,1};
  for(bool loaded:{false,true}){
   const auto dispatched=driver.send(CoreReloadEditedScreen{origin.session_id,*origin.screen_instance_id,request});
   const auto& read=require_effect<ReadContent>(dispatched);
   const auto effects=loaded?driver.send(ContentLoaded{read.key,read.path,encode(other)}):
      driver.send(ContentFailed{read.key,sc_error("content_missing","Readback failed")});
   const auto& completed=require_effect<RequestCompleted>(effects);
   check(completed.key==request&&completed.result.ok==loaded,"Reload result did not match its request");
   check(driver.runtime->get_snapshot().screen_instance_id==origin.screen_instance_id,"Reload retired its origin");
  }
 });
 test("touch opens screen context only after a stationary single-contact hold",[&]{
  using K=InputEvent::Kind;
  for(const auto interruption:{K::pointer_move,K::pointer_cancel,K::pointer_down,K::scroll,K::pointer_up}){
   Driver driver(root);driver.load(other);
   auto touch=[&](K kind,int id,double x){
    InputEvent event;event.kind=kind;event.source=InputEvent::Source::touch;event.id=id;event.x=x;event.y=25;event.timestamp=driver.now+1;
    if(kind==K::scroll){event.node_id="root";event.dy=9;}
    return driver.send(CoreInput{event});
   };
   touch(K::pointer_down,1,25);const auto start=driver.now;
   auto effects=driver.send(Tick{},1999);
   check(!find_effect<ReadContent>(effects),"Context opened before 2000 ms");
   if(interruption==K::pointer_up){
    effects=driver.send(Tick{},1);
    check(driver.now==start+2000&&require_effect<ReadContent>(effects).path=="shared/gestures-v1/screen-context.yaml","Stationary hold did not open at 2000 ms");
    check(!find_effect<MachineRequestEffect>(touch(K::pointer_up,1,25)),"Consumed release issued a machine request");
   }else{
    touch(interruption,interruption==K::pointer_down?2:1,34);
    check(!find_effect<ReadContent>(driver.send(Tick{})),"Interrupted touch opened context");
   }
  }
 });
 test("screen context status and rejected shortcut preserve the origin",[&]{
  Driver driver(root);
  const std::string origin=R"({"schema_version":"0.1","id":"origin","extensions":{"smoothie:gestures":{"screen_shortcut":{"label":"Details","path":"details.yaml"}}},"initial_focus":"amount","root":{"id":"amount","kind":"number_input","value":5,"min":0,"max":20,"step":1}})";
  driver.load(origin,"origin.yaml");
  GestureAction action;action.kind=GestureAction::Kind::screen_context_menu;
  auto read=require_effect<ReadContent>(driver.send(CoreGesture{action}));
  auto effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/screen-context.yaml"))});
  const auto& rows=find_node(require_effect<Render>(effects).frame,"screen_context_entries").list_items;
  check(rows.size()==3&&rows[2].key=="shortcut"&&rows[2].text=="Details","Screen shortcut missing");
  auto select=[&](const std::string& key){
   InputEvent event;event.kind=InputEvent::Kind::select_item;event.node_id="screen_context_entries";event.item_key=key;event.timestamp=driver.now+1;
   auto selected=driver.send(CoreInput{event});
   if(auto pending=find_effect<ReadContent>(selected))return *pending;
   return require_effect<ReadContent>(driver.input(InputEvent::Kind::activate));
  };
  read=select("shortcut");
  check(read.path=="details.yaml"&&read.interface_id=="fixture-revision","Shortcut resolved outside the interface");
  const auto unsafe=R"({"schema_version":"0.1","id":"unsafe","frame":"none","on_enter":[{"kind":"machine_request","intent":{"kind":"job_start"}}],"root":{"id":"root","kind":"container"}})";
  effects=driver.send(ContentLoaded{read.key,read.path,encode(unsafe)});
  check(find_effect<Diagnostic>(effects)&&!find_effect<MachineRequestEffect>(effects),"Unsafe shortcut issued a machine request");
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("screen_context"),"Failed shortcut dismissed menu");
  read=select("machine_status");
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/machine-status.yaml"))});
  check(find_node(require_effect<Render>(effects).frame,"machine_status_alarm").text==std::optional<std::string>("Alarm status unavailable"),"Missing machine snapshot misrepresented alarms");
  check(!find_effect<MachineRequestEffect>(effects),"Status issued a machine request");
  driver.input(InputEvent::Kind::back);
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("origin")&&driver.runtime->get_snapshot().focus_id==std::optional<std::string>("amount"),"Status Back did not restore origin and focus");
 });
 test("configured entry activation uses the validated gesture dispatcher",[&]{
  Driver driver(root);driver.load(other,"interface/start.yaml");driver.load(R"({"schema_version":"0.1","id":"favorites","initial_focus":"entries","session_defaults":{"entries":[{"key":"home","text":"Home","value":{"kind":"home"}}]},"root":{"id":"entries","kind":"list","layout":{"width":200,"height":100},"bindings":{"items":"session.entries"},"events":{"activate":[{"kind":"invoke_entry"}],"change":[{"kind":"invoke_entry"}]}}})","favorites.yaml");
  const auto effects=driver.input(InputEvent::Kind::activate);check(require_effect<ReadContent>(effects).path=="interface/start.yaml","Configured entry bypassed gesture dispatcher");
 });
 test("configurable entry change action runs when a row is selected",[&]{
  Driver driver(root);driver.load(other,"interface/start.yaml");driver.load(R"({"schema_version":"0.1","id":"favorites","initial_focus":"entries","session_defaults":{"entries":[{"key":"home","text":"Home","value":{"kind":"home"}},{"key":"help","text":"Special presses","value":{"kind":"gesture_help"}}]},"root":{"id":"entries","kind":"list","layout":{"width":200,"height":100},"bindings":{"items":"session.entries"},"events":{"activate":[{"kind":"invoke_entry"}],"change":[{"kind":"invoke_entry"}]}}})","favorites.yaml");
  InputEvent select;select.kind=InputEvent::Kind::select_item;select.node_id="entries";select.item_key="help";select.timestamp=driver.now+1;const auto effects=driver.send(CoreInput{select});check(require_effect<ReadContent>(effects).path=="shared/gestures-v1/gesture-help.yaml","Selecting a configured entry did not run its change action");
 });
 test("configured list entries share rendering and key selection",[&]{
  Driver driver(root);auto effects=driver.load(R"({"schema_version":"0.1","id":"favorites","initial_focus":"entries","session_defaults":{"entries":[{"key":"home","text":"Home","value":{"kind":"home"}},{"key":"help","text":"Special presses","value":{"kind":"gesture_help"}}]},"root":{"id":"entries","kind":"list","layout":{"width":200,"height":100},"bindings":{"items":"session.entries"}}})");
  check(find_node(require_effect<Render>(effects).frame,"entries").list_items.size()==2,"Configured entries did not render");
  GestureAction action;action.kind=GestureAction::Kind::last;effects=driver.send(CoreGesture{action});check(find_node(require_effect<Render>(effects).frame,"entries").selected_key==std::optional<std::string>("help"),"Key selection used stale authored entries");
 });
 test("invalid configured entries clear and disable the list",[&]{
  Driver driver(root);auto effects=driver.load(R"({"schema_version":"0.1","id":"bad","session_defaults":{"entries":[{"key":"duplicate","text":"A"},{"key":"duplicate","text":"B"}]},"root":{"id":"entries","kind":"list","layout":{"width":200,"height":100},"items":[{"key":"stale","text":"Stale"}],"bindings":{"items":"session.entries"}}})");
  const auto& list=find_node(require_effect<Render>(effects).frame,"entries");check(list.list_items.empty()&&!list.interaction.enabled&&list.interaction.unknown,"Invalid configured entries retained actionable data");
 });
 test("authored gesture actions use the same dispatcher and reject malformed parameters",[&]{
  Driver driver(root);driver.load(other,"interface/start.yaml");driver.load(R"({"schema_version":"0.1","id":"context","initial_focus":"home","root":{"id":"home","kind":"button","text":"Home","events":{"activate":[{"kind":"gesture","action":{"kind":"home"}}]}}})","custom-context.yaml");
  auto effects=driver.input(InputEvent::Kind::activate);check(require_effect<ReadContent>(effects).path=="interface/start.yaml","Authored Home did not resolve interface entry");
  check(!decode_screen(encode(R"({"schema_version":"0.1","id":"bad","root":{"id":"b","kind":"button","events":{"activate":[{"kind":"gesture","action":{"kind":"parent","levels":0}}]}}})"),Limits{}).ok,"Invalid authored gesture decoded");
 });
 test("gesture macros use ordinary effects and brightness advances configured presets",[&]{
  Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"macro","extensions":{"smoothie:gestures":{"macros":{"quiet":[{"kind":"set_setting","key":"sound.enabled","value":false}]}}},"root":{"id":"root","kind":"container"}})");
  GestureAction macro;macro.kind=GestureAction::Kind::run_macro;macro.macro_id="quiet";
  auto effects=driver.send(CoreGesture{macro});const auto& setting=require_effect<SettingWrite>(effects);check(setting.key=="sound.enabled"&&setting.value==JsonValue(false),"Macro bypassed ordinary setting effect");
  macro.macro_id="absent";check(require_effect<Diagnostic>(driver.send(CoreGesture{macro})).error.code=="action_unavailable","Missing macro was executable");
  driver.send(HostRootChanged{"settings",Object{{"display",Object{{"brightness",40}}}}, {}});GestureAction brightness;brightness.kind=GestureAction::Kind::brightness_presets;brightness.values={20,40,80};
  effects=driver.send(CoreGesture{brightness});const auto& next=require_effect<SettingWrite>(effects);check(next.key=="display.brightness"&&next.value==JsonValue(80),"Brightness did not advance");
 });
 test("gesture first and last select inside focused list and root Back is unavailable",[&]{
  Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"list","initial_focus":"choices","root":{"id":"choices","kind":"list","layout":{"width":200,"height":100},"items":[{"key":"a","text":"A"},{"key":"b","text":"B"}]}})");
  GestureAction action;action.kind=GestureAction::Kind::last;auto effects=driver.send(CoreGesture{action});check(find_node(require_effect<Render>(effects).frame,"choices").selected_key==std::optional<std::string>("b"),"Last moved outside list");
  action.kind=GestureAction::Kind::first;effects=driver.send(CoreGesture{action});check(find_node(require_effect<Render>(effects).frame,"choices").selected_key==std::optional<std::string>("a"),"First moved outside list");
  action.kind=GestureAction::Kind::history_back;check(require_effect<Diagnostic>(driver.send(CoreGesture{action})).error.code=="action_unavailable","Root Back was not unavailable");
 });
 test("gesture home and previous-screen alternate ordinary screens",[&]{
  Driver driver(root);driver.load(other,"interface/start.yaml");driver.load(other,"a.yaml");driver.load(other,"b.yaml");
  auto gesture=[&](GestureAction::Kind kind,const std::string& expected){GestureAction action;action.kind=kind;auto effects=driver.send(CoreGesture{action});auto read=require_effect<ReadContent>(effects);check(read.path==expected,"Wrong gesture navigation target");driver.send(ContentLoaded{read.key,read.path,encode(other)});};
  gesture(GestureAction::Kind::previous_screen,"a.yaml");
  gesture(GestureAction::Kind::previous_screen,"b.yaml");
  gesture(GestureAction::Kind::home,"interface/start.yaml");
 });
 test("gesture utility context preserves owner and chronological history",[&]{
  Driver driver(root);driver.load(other,"home.yaml");driver.load(counter,"input.yaml");auto owner=driver.runtime->get_snapshot().screen_instance_id;
  GestureAction action;action.kind=GestureAction::Kind::context_menu;auto effects=driver.send(CoreGesture{action});auto read=require_effect<ReadContent>(effects);driver.send(ContentLoaded{read.key,read.path,encode(other)});
  action.kind=GestureAction::Kind::history_back;driver.send(CoreGesture{action});check(driver.runtime->get_snapshot().screen_instance_id==owner,"Context close replaced origin");
  action.kind=GestureAction::Kind::previous_screen;effects=driver.send(CoreGesture{action});check(require_effect<ReadContent>(effects).path=="home.yaml","Context polluted previous-screen toggle");
 });
 test("gesture parent never guesses from directories or visits",[&]{
  Driver driver(root);driver.load(other,"home.yaml");driver.load(other,"deep/input.yaml");GestureAction action;action.kind=GestureAction::Kind::parent;
  auto effects=driver.send(CoreGesture{action});check(require_effect<Diagnostic>(effects).error.code=="action_unavailable","Unspecified parent was guessed");check(!find_effect<ReadContent>(effects),"Unavailable parent changed screen");
 });
 test("remembered input increment requests an authored edit and reloads the interface holding it",[&]{
  Driver driver(root);const std::string authored=R"({"schema_version":"0.1","id":"tuning","initial_focus":"feed_rate","root":{"id":"root","kind":"container","children":[{"id":"feed_rate","kind":"number_input","value":120,"step":1}]}})";driver.load(authored,"screens/tuning.yaml");
  GestureAction action;action.kind=GestureAction::Kind::increment;action.value=5;auto effects=driver.send(CoreGesture{action});const auto edit=require_effect<ScreenEdit>(effects);
  check(edit.base_interface_id=="fixture-revision"&&edit.path=="screens/tuning.yaml"&&edit.customization.screen_id=="tuning"&&edit.customization.node_id=="feed_rate"&&edit.customization.change.step==5,"Runtime emitted the wrong authored edit request");
  ScreenEditCommit commit{"fixture-revision-edited","screens/tuning.yaml",encode("step: 5"),true};effects=driver.send(CoreScreenEditCompleted{edit.key,Result<ScreenEditCommit>::success(commit)});const auto& read=require_effect<ReadContent>(effects);check(read.interface_id=="fixture-revision-edited"&&read.path=="screens/tuning.yaml","Edit holding a new working revision was not reloaded");
  auto stale=driver.send(CoreScreenEditCompleted{edit.key,Result<ScreenEditCommit>::success(commit)});check(!find_effect<ReadContent>(stale)&&driver.runtime->get_snapshot().interface_id==std::optional<std::string>("fixture-revision-edited"),"Duplicate completion changed the active revision");
  Driver in_place(root);in_place.load(authored,"screens/tuning.yaml");auto in_place_effects=in_place.send(CoreGesture{action});const auto in_place_request=require_effect<ScreenEdit>(in_place_effects);in_place_effects=in_place.send(CoreScreenEditCompleted{in_place_request.key,Result<ScreenEditCommit>::success(ScreenEditCommit{"fixture-revision","screens/tuning.yaml",encode("step: 5"),true})});const auto& reread=require_effect<ReadContent>(in_place_effects);check(reread.interface_id=="fixture-revision"&&reread.path=="screens/tuning.yaml","In-place folder edit did not reload the edited screen");
  Driver concurrent(root);concurrent.load(authored,"screens/tuning.yaml");auto pending=concurrent.send(CoreGesture{action});const auto& no_op_edit=require_effect<ScreenEdit>(pending);ScreenEditCommit no_op{"fixture-revision","screens/tuning.yaml",{},false};pending=concurrent.send(CoreScreenEditCompleted{no_op_edit.key,Result<ScreenEditCommit>::success(no_op)});check(!find_effect<ReadContent>(pending)&&concurrent.runtime->get_snapshot().interface_id==std::optional<std::string>("fixture-revision"),"No-op edit reloaded or changed the interface");
  Driver merged(root);merged.load(authored,"screens/tuning.yaml");auto merge_effects=merged.send(CoreGesture{action});const auto merge_request=require_effect<ScreenEdit>(merge_effects);ScreenEditCommit merged_commit{"other-interface","screens/tuning.yaml",{},false};auto merge_rejected=merged.runtime->dispatch(CoreEvent{merged.now+1,CoreScreenEditCompleted{merge_request.key,Result<ScreenEditCommit>::success(merged_commit)}});check(!merge_rejected.ok&&merge_rejected.error.code=="stale_completion"&&merged.runtime->get_snapshot().interface_id==std::optional<std::string>("fixture-revision"),"Unchanged edit naming another interface was accepted");
  Driver moved(root);moved.load(authored,"screens/tuning.yaml");auto moved_effects=moved.send(CoreGesture{action});const auto moved_request=require_effect<ScreenEdit>(moved_effects);ScreenEditCommit moved_commit{"fixture-revision","screens/other.yaml",encode("step: 5"),true};auto rejected=moved.runtime->dispatch(CoreEvent{moved.now+1,CoreScreenEditCompleted{moved_request.key,Result<ScreenEditCommit>::success(moved_commit)}});check(!rejected.ok&&rejected.error.code=="stale_completion"&&moved.runtime->get_snapshot().interface_id==std::optional<std::string>("fixture-revision"),"Edit commit for another path was accepted");
 });
 test("theme change refreshes current and suspended screen themes",[&]{Driver driver(root);driver.load(counter);driver.load(other,"other.yaml");auto theme=require(decode_theme(encode(file_text(root+"/themes/light.yaml")),Limits{}));theme.colors["accent"]="#123456";auto changed=driver.send(ThemeChanged{theme});check(require_effect<Render>(changed).frame.theme_tokens->colors.at("accent")=="#123456","Current theme stale");auto restored=driver.input(InputEvent::Kind::back);check(require_effect<Render>(restored).frame.theme_tokens->colors.at("accent")=="#123456","Suspended theme stale");auto focused=driver.input(InputEvent::Kind::focus_next);check(require_effect<Render>(focused).frame.theme_tokens->colors.at("accent")=="#123456","Input lost updated theme");});
 test("push/back preserves instance and state",[&]{Driver driver(root);auto first=driver.load(counter);auto instance=require_effect<Render>(first).frame.screen_instance_id;auto changed=driver.input(InputEvent::Kind::activate);check(find_node(require_effect<Render>(changed).frame,"readout").value==std::optional<JsonValue>(3),"State action not rendered");driver.load(other,"other.yaml");auto effects=driver.input(InputEvent::Kind::back);const auto& restored=require_effect<Render>(effects).frame;check(restored.screen_instance_id==instance,"Back replaced owner");check(find_node(restored,"readout").value==std::optional<JsonValue>(3),"Back lost state");});
 test("failed load preserves owner and completes host key",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();auto reads=driver.send(CoreNavigate{"bad.yaml",Action::NavigationMode::replace,RequestKey{99,8}});auto read=require_effect<ReadContent>(reads);auto effects=driver.send(ContentLoaded{read.key,read.path,encode("schema_version: wrong")});auto after=driver.runtime->get_snapshot();check(before.screen_instance_id==after.screen_instance_id&&before.revision==after.revision&&after.pending_count==0,"Failed candidate changed committed model");auto completion=find_effect<RequestCompleted>(effects);check(completion&&completion->key==RequestKey{99,8}&&!completion->result.ok,"Missing host failure completion");});
 test("timeout cancels candidate and retains owner",[&]{Driver driver(root,5);driver.load(counter);auto owner=driver.runtime->get_snapshot().screen_instance_id;driver.send(CoreNavigate{"later.yaml",Action::NavigationMode::replace,RequestKey{77,1}});auto effects=driver.send(Tick{},5);check(find_effect<Cancel>(effects),"No cancellation");auto completion=find_effect<RequestCompleted>(effects);check(completion&&!completion->result.ok&&completion->result.error.code=="timeout","No timed-out host completion");check(driver.runtime->get_snapshot().screen_instance_id==owner,"Timeout lost owner");});
 test("recursive enter navigation cannot commit",[&]{Driver driver(root);driver.load(counter);auto owner=driver.runtime->get_snapshot().screen_instance_id;auto reads=driver.send(CoreNavigate{"recursive.yaml",Action::NavigationMode::replace});auto read=require_effect<ReadContent>(reads);const std::string recursive=R"({"schema_version":"0.1","id":"recursive","root":{"id":"root","kind":"container"},"on_enter":[{"kind":"set_state","scope":"session","key":"leak","value":9},{"kind":"navigate","target":"unexpected.yaml","mode":"push"}]})";auto effects=driver.send(ContentLoaded{read.key,read.path,encode(recursive)});check(driver.runtime->get_snapshot().screen_instance_id==owner,"Recursive candidate committed");check(!find_effect<ReadContent>(effects)&&find_effect<Diagnostic>(effects),"Unexpected lifecycle effects");});
 test("clock regression leaves snapshot unchanged",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();auto result=driver.runtime->dispatch(CoreEvent{0,Tick{}});auto after=driver.runtime->get_snapshot();check(!result.ok&&result.error.code=="invalid_time"&&before.revision==after.revision&&before.screen_instance_id==after.screen_instance_id,"Regressing clock committed");});
 test("replacement terminates owned dialog",[&]{Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"modal","initial_focus":"open","root":{"id":"root","kind":"container","children":[{"id":"open","kind":"button","text":"Open","events":{"activate":[{"kind":"show_dialog","dialog":{"id":"question","text":"Fixture","cancelable":true,"choices":[{"id":"ok","label":"Accept"}]}}]}}]}})");auto opened=driver.input(InputEvent::Kind::activate);check(find_effect<PlatformDialog>(opened),"Dialog not opened");auto reads=driver.send(CoreNavigate{"other.yaml",Action::NavigationMode::replace});auto read=require_effect<ReadContent>(reads);auto effects=driver.send(ContentLoaded{read.key,read.path,encode(other)});auto completed=find_effect<RequestCompleted>(effects);check(completed&&!completed->result.ok&&completed->result.error.code=="canceled"&&driver.runtime->get_snapshot().pending_count==0,"Dialog owner not retired");});
 test("plugin ownership cannot authorize machine action",[&]{Driver driver(root);driver.load(counter);auto owner=driver.runtime->get_snapshot().screen_instance_id;auto guest=require(decode_screen(encode(R"({"schema_version":"0.1","id":"guest","initial_focus":"danger","root":{"id":"root","kind":"container","children":[{"id":"danger","kind":"button","text":"Request","events":{"activate":[{"kind":"machine_request","intent":{"kind":"stop"}}]}}]}})"),Limits{}));driver.send(PluginScene{5,guest,{},1});InputEvent event;event.kind=InputEvent::Kind::activate;event.timestamp=driver.now+1;auto result=driver.runtime->dispatch(CoreEvent{driver.now+1,CoreInput{event}});check(!result.ok&&result.error.code=="permission_denied","Guest action gained host authority");driver.send(PluginScopeRetired{5,"Fixture ended"});check(driver.runtime->get_snapshot().screen_instance_id==owner,"Plugin retirement lost parent");});
 test("plugin scenes accept newer action kinds and deny set_setting on activation",[&]{Driver driver(root);driver.load(counter);auto guest=require(decode_screen(encode(R"({"schema_version":"0.1","id":"guest","initial_focus":"b","root":{"id":"root","kind":"container","children":[{"id":"b","kind":"button","text":"Go","events":{"activate":[{"kind":"set_setting","key":"a","value":1}]}}]}})"),Limits{}));auto presented=driver.runtime->dispatch(CoreEvent{driver.now+1,PluginScene{5,guest,{},1}});check(presented.ok&&!driver.runtime->get_snapshot().last_error,"Plugin scene with set_setting was rejected by the typed preflight");driver.now+=1;InputEvent event;event.kind=InputEvent::Kind::activate;event.timestamp=driver.now+1;auto result=driver.runtime->dispatch(CoreEvent{driver.now+1,CoreInput{event}});check(!result.ok&&result.error.code=="permission_denied","Guest set_setting was not denied");});
 test("shutdown cancellation and disposal",[&]{Driver driver(root);driver.load(counter);driver.send(CoreNavigate{"pending.yaml"});auto effects=driver.send(Shutdown{});check(find_effect<Cancel>(effects),"Shutdown failed to cancel");check(driver.send(Shutdown{}).empty(),"Repeated shutdown emitted work");driver.runtime->dispose();check(!driver.runtime->dispatch(CoreEvent{driver.now+1,Tick{}}).ok,"Disposed core accepted work");});
 test("flex rounding source order",[&]{Driver driver(root,30000,100,40);auto effects=driver.load(R"({"schema_version":"0.1","id":"flex","root":{"id":"root","kind":"container","layout":{"direction":"row"},"children":[{"id":"a","kind":"button","layout":{"basis":0,"grow":1,"height":20}},{"id":"b","kind":"button","layout":{"basis":0,"grow":1,"height":20}},{"id":"c","kind":"button","layout":{"basis":0,"grow":1,"height":20}}]}})");const auto& frame=require_effect<Render>(effects).frame;check(find_node(frame,"a").bounds.width==33.34375&&find_node(frame,"b").bounds.width==33.328125&&find_node(frame,"c").bounds.width==33.328125,"Flex rounding differs from contract");});
 test("progress missing data stays unknown",[&]{Driver driver(root);auto effects=driver.load(R"({"schema_version":"0.1","id":"unknown","root":{"id":"root","kind":"container","children":[{"id":"progress","kind":"progress","bindings":{"value":"machine.missing"}}]}})");const auto& node=find_node(require_effect<Render>(effects).frame,"progress");check(node.value&&std::holds_alternative<std::nullptr_t>(node.value->data)&&node.interaction.unknown,"Unknown progress fabricated value");});
 test("round safe geometry and half-open hit bounds",[&]{Viewport viewport;viewport.width=100;viewport.height=100;viewport.shape=Viewport::Shape::round;auto safe=safe_rect(viewport);check(safe.x==14.640625&&safe.y==14.640625&&safe.width==70.703125&&safe.height==70.703125,"Wrong round safe rectangle");check(!contains(Rect{0,0,10,10},10,5)&&contains(Rect{0,0,10,10},9.99,5),"Hit edge not half-open");});
 test("invalid theme diagnoses and preserves committed frame",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();auto invalid=require(decode_theme(encode(file_text(root+"/themes/light.yaml")),Limits{}));invalid.colors.clear();auto effects=driver.send(ThemeChanged{invalid});const auto* diagnostic=find_effect<Diagnostic>(effects);auto after=driver.runtime->get_snapshot();check(diagnostic&&diagnostic->error.code=="invalid_theme"&&!find_effect<Render>(effects)&&before.revision==after.revision&&before.screen_instance_id==after.screen_instance_id,"Theme fallback changed committed frame");});
 test("controls: unknown scheme and direction are rejected without changing the runtime",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();
  auto scheme=driver.runtime->dispatch(CoreEvent{driver.now+1,ControlsChanged{ControlScheme(9)}});check(!scheme.ok&&scheme.error.code=="invalid_config","Unknown control scheme must fail with invalid_config");
  InputEvent event;event.kind=InputEvent::Kind::focus_move;event.direction=InputEvent::Direction(9);event.timestamp=driver.now+1;
  auto direction=driver.runtime->dispatch(CoreEvent{driver.now+1,CoreInput{event}});check(!direction.ok&&direction.error.code=="invalid_content","Unknown focus direction must fail with invalid_content");
  check(driver.runtime->get_snapshot().revision==before.revision,"Rejected controls events must not render");});
 test("controls: scroll-more indicators schedule the animation clock",[&]{Driver driver(root);driver.load(counter);check(!driver.runtime->get_snapshot().next_deadline_ms,"A static screen must not schedule animation ticks");
  auto effects=driver.load(R"({"schema_version":"0.1","id":"scroller","root":{"id":"root","kind":"container","layout":{"direction":"column","height":60,"overflow":"scroll"},"children":[{"id":"a","kind":"container","layout":{"height":50}},{"id":"b","kind":"container","layout":{"height":50}}]}})");
  const auto& frame=require_effect<Render>(effects).frame;bool more=false;for(const auto& node:frame.nodes)if(node.decoration&&node.id=="~more.root.bottom")more=true;check(more,"A hidden bottom must show the scroll-more indicator");
  auto deadline=driver.runtime->get_snapshot().next_deadline_ms;check(deadline&&*deadline==driver.now+100,"Animation deadline is one 10 fps frame interval after the last frame");
  check(!find_effect<Render>(driver.send(Tick{},50)),"A tick inside the frame interval must not render");check(find_effect<Render>(driver.send(Tick{},50)),"A tick at the frame interval must render");});
 test("viewport configuration commits across ordinary input and idle ticks",[&]{Driver driver(root);driver.load(counter);Viewport viewport;viewport.width=400;viewport.height=300;auto effects=driver.send(ViewportChanged{viewport});check(require_effect<Render>(effects).frame.viewport.width==400,"Viewport change not rendered");driver.send(Tick{});effects=driver.input(InputEvent::Kind::activate);check(require_effect<Render>(effects).frame.viewport.width==400,"Ordinary input lost committed viewport");auto before=driver.runtime->get_snapshot();viewport.width=-1;auto rejected=driver.runtime->dispatch(CoreEvent{driver.now+1,ViewportChanged{viewport}});check(!rejected.ok&&driver.runtime->get_snapshot().revision==before.revision,"Invalid viewport committed");effects=driver.input(InputEvent::Kind::activate);check(require_effect<Render>(effects).frame.viewport.width==400,"Rejected viewport changed later rendering");});
 std::cout<<"Native runtime transactions: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}
