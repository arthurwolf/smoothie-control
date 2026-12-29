#include "internal.hpp"
#include <smoothie_control/screen_pack.hpp>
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
template<class E,class V>const E& require_effect(const V& effects){const auto* found=find_effect<E>(effects);if(!found){if(auto d=find_effect<Diagnostic>(effects))throw std::runtime_error(d->error.code+": "+d->error.message);throw std::runtime_error("Missing expected effect");}return *found;}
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
 test("global alarm latches and controls machine actions",[&]{
  Driver driver(root);driver.load(counter);
  MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";machine.alarms.push_back({"limit","Limit switch"});
  auto effects=driver.send(CoreMachineSnapshot{machine});
  check(find_node(require_effect<Render>(effects).frame(),"~alarm.reason").text->find("Limit switch")!=std::string::npos,"Alarm reason missing");
  effects=driver.input(InputEvent::Kind::activate);
  check(!find_effect<MachineRequestEffect>(effects),"First unlock activation skipped confirmation");
  check(find_node(require_effect<Render>(effects).frame(),"~alarm.unlock").text=="Confirm unlock","Unlock confirmation missing");
  effects=driver.input(InputEvent::Kind::activate);
  const auto& unlock=require_effect<MachineRequestEffect>(effects);
  check(unlock.intent.kind==MachineIntent::Kind::unlock&&unlock.direct_activation,"Unlock did not request confirmed M999");
  machine.machine_state="unknown";effects=driver.send(CoreMachineSnapshot{machine});
  find_node(require_effect<Render>(effects).frame(),"~alarm.panel");
  driver.input(InputEvent::Kind::focus_next);effects=driver.input(InputEvent::Kind::activate);
  check(!find_effect<MachineRequestEffect>(effects),"Home skipped confirmation");
  machine.connection_state=MachineSnapshot::ConnectionState::disconnected;effects=driver.send(CoreMachineSnapshot{machine});
  find_node(require_effect<Render>(effects).frame(),"~alarm.panel");
  check(require_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)).intent.kind==MachineIntent::Kind::connect,"Disconnected alarm did not offer reconnection");
  machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Idle";effects=driver.send(CoreMachineSnapshot{machine});
  const auto& frame=require_effect<Render>(effects).frame();
  for(const auto& node:frame.nodes)check(node.id!="~alarm.panel","Idle did not clear alarm");
  effects=driver.input(InputEvent::Kind::activate);
  check(find_node(require_effect<Render>(effects).frame(),"readout").value==JsonValue(3),"Underlying input did not resume after clearance");
 });
 test("global alarm blocks underlying input and survives navigation",[&]{
  Driver driver(root);driver.load(counter);
  MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";
  driver.send(CoreMachineSnapshot{machine});
  driver.input(InputEvent::Kind::back);
  auto effects=driver.load(other,"other.yaml");
  find_node(require_effect<Render>(effects).frame(),"~alarm.panel");
  machine.machine_state="Idle";driver.send(CoreMachineSnapshot{machine});
  driver.input(InputEvent::Kind::back);
  const auto& frame=require_effect<Render>(driver.input(InputEvent::Kind::focus_next)).frame();
  check(find_node(frame,"readout").value==JsonValue(1),"Underlying counter changed while alarm was active");
 });
 test("global alarm renders before a screen is loaded",[&]{
  Driver driver(root);MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";
  auto effects=driver.send(CoreMachineSnapshot{machine});find_node(require_effect<Render>(effects).frame(),"~alarm.panel");
  check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"No-screen alarm skipped confirmation");
  effects=driver.input(InputEvent::Kind::activate);const auto& request=require_effect<MachineRequestEffect>(effects);
  check(request.intent.kind==MachineIntent::Kind::unlock&&request.direct_activation,"No-screen confirmed unlock did not issue M999");
 });
 test("alarm substate focus and confirmation timeout",[&]{
  Driver driver(root);driver.load(counter);
  MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm:1";
  auto effects=driver.send(CoreMachineSnapshot{machine});
  const auto& initial=require_effect<Render>(effects).frame();
  check(find_node(initial,"~alarm.unlock").interaction.focused&&!find_node(initial,"~alarm.home").interaction.focused,"Unlock was not initially focused");
  effects=driver.input(InputEvent::Kind::focus_next);const auto& moved=require_effect<Render>(effects).frame();
  check(!find_node(moved,"~alarm.unlock").interaction.focused&&find_node(moved,"~alarm.home").interaction.focused,"Home focus was not rendered");
  driver.input(InputEvent::Kind::focus_previous);
  check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"Unlock skipped confirmation");
  driver.send(Tick{},8001);
  effects=driver.input(InputEvent::Kind::activate);
  check(!find_effect<MachineRequestEffect>(effects),"Expired confirmation issued unlock");
  check(find_node(require_effect<Render>(effects).frame(),"~alarm.unlock").text=="Confirm unlock","Expired confirmation did not restart");
  effects=driver.input(InputEvent::Kind::activate);
  check(require_effect<MachineRequestEffect>(effects).intent.kind==MachineIntent::Kind::unlock,"Renewed confirmation did not issue unlock");
 });
 test("changed alarm reason requires fresh unlock confirmation",[&]{
  Driver driver(root);driver.load(counter);
  MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";machine.alarms.push_back({"limit","Limit switch"});
  driver.send(CoreMachineSnapshot{machine});
  check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"First unlock activation skipped confirmation");
  machine.alarms.back()={"door","Door open"};auto effects=driver.send(CoreMachineSnapshot{machine});
  const auto& changed=require_effect<Render>(effects).frame();
  check(find_node(changed,"~alarm.reason").text->find("Door open")!=std::string::npos,"Changed alarm reason missing");
  check(find_node(changed,"~alarm.unlock").text=="Unlock","Changed reason retained confirmation");
  effects=driver.input(InputEvent::Kind::activate);
  check(!find_effect<MachineRequestEffect>(effects),"Changed reason accepted stale confirmation");
  effects=driver.input(InputEvent::Kind::activate);
  const auto& request=require_effect<MachineRequestEffect>(effects);
  check(request.intent.kind==MachineIntent::Kind::unlock,"Fresh confirmation did not unlock");
 });
 test("new alarm without details does not reuse cleared reason",[&]{
  Driver driver(root);driver.load(counter);
  MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";machine.alarms.push_back({"limit","Limit switch"});
  auto effects=driver.send(CoreMachineSnapshot{machine});
  check(find_node(require_effect<Render>(effects).frame(),"~alarm.reason").text->find("Limit switch")!=std::string::npos,"Initial alarm reason missing");
  machine.machine_state="Idle";driver.send(CoreMachineSnapshot{machine});
  machine.machine_state="Alarm";machine.alarms.clear();effects=driver.send(CoreMachineSnapshot{machine});
  auto verify=[&](const std::vector<CoreEffect>& rendered){const auto& text=find_node(require_effect<Render>(rendered).frame(),"~alarm.reason").text;check(text&&text->find("Alarm · cause unknown")!=std::string::npos&&text->find("Limit switch")==std::string::npos,"New alarm reused a cleared reason");};
  verify(effects);
  machine.machine_state="unknown";verify(driver.send(CoreMachineSnapshot{machine}));
  machine.connection_state=MachineSnapshot::ConnectionState::disconnected;verify(driver.send(CoreMachineSnapshot{machine}));
 });
 test("alarm identity pointer custody and pending commands",[&]{
  Driver driver(root);driver.load(counter);MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm:1";machine.alarms={{"a","first"},{"b","last"}};
  auto effects=driver.send(CoreMachineSnapshot{machine});const auto& alarm_frame=require_effect<Render>(effects).frame();
  for(const auto& node:alarm_frame.nodes)check(node.id.rfind("~alarm.",0)==0,"Alarm frame leaked underlying nodes");
  auto viewport=alarm_frame.viewport;
  auto button=find_node(alarm_frame,"~alarm.unlock").bounds;
  auto pointer=[&](InputEvent::Kind kind,int id){InputEvent event;event.kind=kind;event.id=id;event.x=button.x+button.width/2;event.y=button.y+button.height/2;event.timestamp=driver.now+1;return driver.send(CoreInput{event});};
  pointer(InputEvent::Kind::pointer_down,1);effects=pointer(InputEvent::Kind::pointer_up,2);check(!find_effect<Render>(effects),"Different pointer released alarm press");
  machine.alarms.front().code="changed";driver.send(CoreMachineSnapshot{machine});effects=pointer(InputEvent::Kind::pointer_up,1);check(!find_effect<MachineRequestEffect>(effects),"Alarm change retained pointer press");
  pointer(InputEvent::Kind::pointer_down,3);
  viewport.width+=2;
  driver.send(ViewportChanged{viewport});
  effects=pointer(InputEvent::Kind::pointer_up,3);
  check(!find_effect<Render>(effects)&&!find_effect<MachineRequestEffect>(effects),"Viewport change retained alarm press");
  driver.input(InputEvent::Kind::activate);machine.alarms.front().message="changed";driver.send(CoreMachineSnapshot{machine});effects=driver.input(InputEvent::Kind::activate);check(!find_effect<MachineRequestEffect>(effects),"Alarm list change retained confirmation");
  effects=driver.input(InputEvent::Kind::activate);check(find_effect<MachineRequestEffect>(effects),"Fresh confirmation did not submit unlock");
  const auto& pending_frame=require_effect<Render>(effects).frame();
  check(!find_node(pending_frame,"~alarm.unlock").interaction.enabled&&!find_node(pending_frame,"~alarm.home").interaction.enabled,"Pending unlock still offered motion recovery");
  check(find_node(pending_frame,"~alarm.reason").text->find("waiting for controller")!=std::string::npos,"Unlock missing pending feedback");
  driver.input(InputEvent::Kind::activate);effects=driver.input(InputEvent::Kind::activate);check(!find_effect<MachineRequestEffect>(effects),"Duplicate unlock submitted while pending");
  machine.machine_state="Idle";effects=driver.send(CoreMachineSnapshot{machine});find_node(require_effect<Render>(effects).frame(),"readout");
 });
 test("alarm confirmation cannot cross a repeat, session replacement or pending unlock",[&]{
  Driver driver(root);driver.load(counter);
  MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;
  machine.session_id=1;machine.machine_state="Alarm";driver.send(CoreMachineSnapshot{machine});
  driver.input(InputEvent::Kind::activate);
  InputEvent repeat;repeat.kind=InputEvent::Kind::activate;repeat.repeat=true;repeat.timestamp=driver.now+1;
  check(!find_effect<MachineRequestEffect>(driver.send(CoreInput{repeat})),"Held activation confirmed unlock");
  machine.session_id=2;driver.send(CoreMachineSnapshot{machine});
  check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"New controller inherited confirmation");
  check(find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"Fresh unlock missing");
  driver.input(InputEvent::Kind::focus_next);
  for(int press=0;press<2;++press)check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"Home duplicated pending unlock");
  machine.connection_state=MachineSnapshot::ConnectionState::disconnected;
  auto lost=driver.send(CoreMachineSnapshot{machine});
  check(find_node(require_effect<Render>(lost).frame(),"~alarm.reason").text->find("motion unknown")!=std::string::npos,"Lost connection implied a confirmed halt");
 });
 test("a delayed unlock reply cannot refresh a replacement controller",[&]{
  Driver driver(root);driver.load(counter);
  MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;
  machine.machine_state="Alarm";machine.session_id=1;
  driver.send(CoreMachineSnapshot{machine});
  driver.input(InputEvent::Kind::activate);
  const auto key=require_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)).key;
  machine.session_id=2;
  driver.send(CoreMachineSnapshot{machine});
  const auto late=driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged});
  check(!find_effect<MachineRequestEffect>(late),"old unlock refreshed a new controller");
  check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"new unlock skipped confirmation");
  const auto fresh=driver.input(InputEvent::Kind::activate);
  check(require_effect<MachineRequestEffect>(fresh).intent.kind==MachineIntent::Kind::unlock,"new unlock remained blocked");
 });
 test("confirmed alarm home offers system axis selection after acknowledged unlock and Idle",[&]{
  Driver driver(root);driver.load(counter);MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";machine.alarms={{"limit","Limit"}};
  driver.send(CoreMachineSnapshot{machine});driver.input(InputEvent::Kind::focus_next);
  auto effects=driver.input(InputEvent::Kind::activate);check(!find_effect<MachineRequestEffect>(effects),"Home confirmation issued command");
  effects=driver.input(InputEvent::Kind::activate);const auto key=require_effect<MachineRequestEffect>(effects).key;check(require_effect<MachineRequestEffect>(effects).intent.kind==MachineIntent::Kind::unlock,"Home did not unlock");
  machine.machine_state="unknown";driver.send(CoreMachineSnapshot{machine});
  effects=driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged});
  check(require_effect<MachineRequestEffect>(effects).intent.kind==MachineIntent::Kind::refresh_status,"Acknowledged unlock did not request fresh status");
  machine.machine_state="Idle";machine.timestamp=1;machine.configured_axes=std::map<std::string,std::string>{{"X","x"}};effects=driver.send(CoreMachineSnapshot{machine});
  check(!find_effect<MachineRequestEffect>(effects),"Home sequence automatically moved machine");find_node(require_effect<Render>(effects).frame(),"~home.axis.X");
  effects=driver.input(InputEvent::Kind::activate);const auto& home=require_effect<MachineRequestEffect>(effects);check(home.intent.kind==MachineIntent::Kind::home&&home.intent.axes==std::vector<std::string>{"x"},"Selected axis did not issue Home");
 });
 test("alarm Home accepts fresh Idle before unlock acknowledgement",[&]{
  Driver driver(root);driver.load(counter);MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";machine.timestamp=100;driver.send(CoreMachineSnapshot{machine});driver.input(InputEvent::Kind::focus_next);driver.input(InputEvent::Kind::activate);const auto key=require_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)).key;
  machine.machine_state="Idle";machine.configured_axes=std::map<std::string,std::string>{{"X","x"}};auto effects=driver.send(CoreMachineSnapshot{machine});for(const auto& node:require_effect<Render>(effects).frame().nodes)check(node.id!="~home.axis.X","Stale Idle opened selector");
  machine.timestamp=101;effects=driver.send(CoreMachineSnapshot{machine});for(const auto& node:require_effect<Render>(effects).frame().nodes)check(node.id!="~home.axis.X","Idle without acknowledgement opened selector");
  effects=driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged});find_node(require_effect<Render>(effects).frame(),"~home.axis.X");
 });
 test("alarm Home cancels if fresh Idle changes before acknowledgement",[&]{
  Driver driver(root);driver.load(counter);MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";machine.timestamp=100;driver.send(CoreMachineSnapshot{machine});driver.input(InputEvent::Kind::focus_next);driver.input(InputEvent::Kind::activate);const auto key=require_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)).key;
  machine.machine_state="Idle";machine.timestamp=101;driver.send(CoreMachineSnapshot{machine});machine.machine_state="Run";machine.timestamp=102;driver.send(CoreMachineSnapshot{machine});auto effects=driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged});if(const auto* render=find_effect<Render>(effects))for(const auto& node:render->frame().nodes)check(node.id.rfind("~home.",0)!=0,"Changed state opened selector");
 });
 test("system axis selection cancel restores original screen",[&]{
  Driver driver(root);driver.load(counter);MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";driver.send(CoreMachineSnapshot{machine});driver.input(InputEvent::Kind::focus_next);driver.input(InputEvent::Kind::activate);const auto key=require_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)).key;driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged});machine.machine_state="Idle";machine.timestamp=1;machine.configured_axes=std::map<std::string,std::string>{{"X","x"}};driver.send(CoreMachineSnapshot{machine});auto effects=driver.input(InputEvent::Kind::back);check(!find_effect<MachineRequestEffect>(effects),"Cancel requested movement");find_node(require_effect<Render>(effects).frame(),"readout");check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("counter"),"Cancel did not restore original screen");
 });
 test("alarm home cancels on disconnect, changed alarm, or timeout",[&]{
  for(int mode=0;mode<3;++mode){Driver driver(root);driver.load(counter);MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;machine.machine_state="Alarm";machine.alarms={{"limit","Limit"}};driver.send(CoreMachineSnapshot{machine});driver.input(InputEvent::Kind::focus_next);driver.input(InputEvent::Kind::activate);auto effects=driver.input(InputEvent::Kind::activate);const auto key=require_effect<MachineRequestEffect>(effects).key;
   if(mode==0){machine.connection_state=MachineSnapshot::ConnectionState::disconnected;driver.send(CoreMachineSnapshot{machine});machine.connection_state=MachineSnapshot::ConnectionState::connected;}
   if(mode==1){machine.alarms[0].code="different";driver.send(CoreMachineSnapshot{machine});}
   driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged},mode==2?30001:1);
   machine.machine_state="Idle";effects=driver.send(CoreMachineSnapshot{machine});check(!find_effect<ReadContent>(effects)&&!find_effect<MachineRequestEffect>(effects),"Canceled home sequence continued");
  }
 });
 test("argument-free shared relocation preserves interface and Back",[&]{
  const auto alias=R"({"schema_version":"0.1","id":"legacy","root":{"kind":"text","id":"fallback","text":"Update Smoothie Control to open this screen."},"extensions":{"smoothie-control:route-alias":{"kind":"navigate","target":"shared/machine-v1/preferences.yaml","arguments":{}}}})";
  const auto target=R"({"schema_version":"0.1","id":"shared-preferences","initial_focus":"local","root":{"kind":"button","id":"local","text":"Local callback","events":{"activate":[{"kind":"navigate","target":"stop.yaml"}]}}})";
  Driver driver(root);
  driver.load(counter,"home.yaml");
  auto effects=driver.load(alias,"preferences.yaml");
  auto read=require_effect<ReadContent>(effects);
  check(read.path=="shared/machine-v1/preferences.yaml"&&read.interface_id=="fixture-revision",
        "Relocation changed the interface or did not read the shared source");
  check(read.screen_arguments&&read.screen_arguments->empty(),"Relocation supplied unexpected arguments");
  driver.send(ContentLoaded{read.key,read.path,encode(target)});
  check(driver.runtime->get_snapshot().stack_depth==2,"Relocation added a history entry");
  effects=driver.input(InputEvent::Kind::activate);
  read=require_effect<ReadContent>(effects);
  check(read.path=="stop.yaml"&&read.interface_id=="fixture-revision","Callback lost its local context");
  driver.send(ContentLoaded{read.key,read.path,encode(other)});
  driver.input(InputEvent::Kind::back);
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("shared-preferences"),
        "Back did not restore the relocated screen");
  driver.input(InputEvent::Kind::back);
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("counter"),
        "Back did not restore the originating screen");
 });
 test("shared relocation forwards the caller's arguments",[&]{
  const auto caller=R"({"schema_version":"0.1","id":"caller","initial_focus":"open","root":{"kind":"button","id":"open","text":"Jog Y","events":{"activate":[{"kind":"navigate","target":"jog-axis.yaml","arguments":{"axis":"y"}}]}}})";
  const auto alias=R"({"schema_version":"0.1","id":"legacy","root":{"kind":"text","id":"fallback","text":"Update Smoothie Control to open this screen."},"extensions":{"smoothie-control:route-alias":{"kind":"navigate","target":"shared/machine-v1/motion/jog-axis.yaml","arguments":{}}}})";
  const auto target=R"({"schema_version":"0.1","id":"shared-jog","parameters":{"axis":{"values":["x","y"],"default":"x"}},"root":{"kind":"text","id":"root","text":"Axis"}})";
  Driver driver(root);
  driver.load(caller,"home.yaml");
  auto read=require_effect<ReadContent>(driver.input(InputEvent::Kind::activate));
  read=require_effect<ReadContent>(driver.send(ContentLoaded{read.key,read.path,encode(alias)}));
  check(read.path=="shared/machine-v1/motion/jog-axis.yaml"&&read.screen_arguments&&
        read.screen_arguments->size()==1&&read.screen_arguments->at("axis")=="y","Relocation dropped the caller's arguments");
  driver.send(ContentLoaded{read.key,read.path,encode(target)});
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("shared-jog")&&
        driver.runtime->get_snapshot().stack_depth==2,"Parameterized relocation did not open");
 });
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
 test("a committed numeric field follows subsequent changes to its bound session value",[&]{
  Driver driver(root);
  driver.load(R"({
   "schema_version":"0.1","id":"numeric-editor","initial_focus":"amount",
   "session_defaults":{"amount":100},
   "root":{"kind":"container","id":"body","children":[
    {"kind":"number_input","id":"amount","min":0,"max":200,"step":1,
     "bindings":{"value":"session.amount ?? 100"},
     "events":{"change":[{"kind":"set_state","scope":"session","key":"amount","value":{"expr":"screen.draft_amount"}}]}},
    {"kind":"button","id":"preset","text":"Preset",
     "events":{"activate":[{"kind":"set_state","scope":"session","key":"amount","value":75}]}}
   ]}
  })");
  InputEvent edit;
  edit.kind=InputEvent::Kind::text;
  edit.edit_mode=InputEvent::EditMode::replace;
  edit.text="125";
  edit.timestamp=driver.now+1;
  driver.send(CoreInput{edit});
  InputEvent enter;
  enter.kind=InputEvent::Kind::key;
  enter.key="Enter";
  enter.pressed=true;
  enter.timestamp=driver.now+1;
  const auto committed=driver.send(CoreInput{enter});
  check(find_node(require_effect<Render>(committed).frame(),"amount").value==std::optional<JsonValue>(125.0),"Numeric commit was lost");
  driver.input(InputEvent::Kind::focus_next);
  const auto preset=driver.input(InputEvent::Kind::activate);
  check(find_node(require_effect<Render>(preset).frame(),"amount").value==std::optional<JsonValue>(75.0),"Old edit masks new preset");
  check(!find_effect<MachineRequestEffect>(preset)&&!find_effect<SettingWrite>(preset),"Preset escaped the session");
 });
 test("setting writes preserve direct control provenance",[&]{
  const std::string screen=R"({"schema_version":"0.1","id":"setting-origin","initial_focus":"approve","on_enter":[{"kind":"set_setting","key":"fixture.enter","value":true}],"root":{"id":"root","kind":"container","children":[{"id":"approve","kind":"button","text":"Approve","events":{"activate":[{"kind":"set_setting","key":"fixture.activate","value":true}]}}]}})";
  Driver driver(root);
  const auto entered=driver.load(screen);
  const auto& automatic=require_effect<SettingWrite>(entered);
  check(automatic.origin && !automatic.origin->node_id && !automatic.direct_activation,"Screen entry acquired control authority");
  const auto active=driver.runtime->get_snapshot();
  const auto activated=driver.input(InputEvent::Kind::activate);
  const auto& direct=require_effect<SettingWrite>(activated);
  check(direct.origin && direct.origin->service==Origin::Service::core && direct.origin->session_id==active.session_id &&
        direct.origin->screen_instance_id==active.screen_instance_id && direct.origin->node_id=="approve" && direct.direct_activation,
        "Button setting write lost its screen or control provenance");
 });
 test("toggle setting changes preserve their control origin",[&]{
  const std::string screen=R"({"schema_version":"0.1","id":"toggle-origin","initial_focus":"wifi_enabled","root":{"id":"root","kind":"container","children":[{"id":"wifi_enabled","kind":"toggle","value":true,"events":{"change":[{"kind":"set_setting","key":"wifi.enabled","value":false}]}}]}})";
  Driver driver(root);
  driver.load(screen);
  const auto active=driver.runtime->get_snapshot();
  const auto effects=driver.input(InputEvent::Kind::activate);
  const auto& changed=require_effect<SettingWrite>(effects);
  check(changed.origin && changed.origin->service==Origin::Service::core && changed.origin->session_id==active.session_id &&
        changed.origin->screen_instance_id==active.screen_instance_id && changed.origin->node_id=="wifi_enabled" && !changed.direct_activation,
        "Toggle setting change lost its origin or gained button-activation authority");
 });
 test("switch component setting changes preserve button activation",[&]{
  const std::string screen=R"({"schema_version":"0.1","id":"switch-origin","root":{"id":"root","kind":"container","children":[{"id":"wifi_enabled","kind":"switch","label":"Wi-Fi","bindings":{"value":"settings.wifi.enabled ?? true"},"events":{"change":[{"kind":"set_setting","key":"wifi.enabled","value":false}]}}]}})";
  Driver driver(root);
  const auto opened=driver.load(screen);
  const auto box=find_node(require_effect<Render>(opened).frame(),"wifi_enabled.hit").bounds;
  const auto active=driver.runtime->get_snapshot();
  InputEvent touch;touch.id=1;touch.source=InputEvent::Source::touch;
  touch.x=box.x+box.width/2;touch.y=box.y+box.height/2;
  touch.kind=InputEvent::Kind::pointer_down;touch.timestamp=driver.now+1;driver.send(CoreInput{touch});
  touch.kind=InputEvent::Kind::pointer_up;touch.timestamp=driver.now+1;
  const auto effects=driver.send(CoreInput{touch});
  const auto& changed=require_effect<SettingWrite>(effects);
  check(changed.key=="wifi.enabled" && changed.origin && changed.origin->service==Origin::Service::core &&
        changed.origin->session_id==active.session_id && changed.origin->screen_instance_id==active.screen_instance_id &&
        changed.origin->node_id=="wifi_enabled.hit" && changed.direct_activation,
        "Switch change lost its expanded button activation origin");
 });
 test("probe request delivery stays separate from observed motion",[&]{
  for(const std::string page:{"fit_probe","review"}){
   for(const auto& size:{std::pair<int,int>{240,240},{360,360},{640,172},{172,640},{256,144},{320,240},
                         {480,320},{600,450},{800,480},{480,800},{1024,600},{1280,720}}){
    Driver driver(root,30000,size.first,size.second);
    driver.load(R"({"schema_version":"0.1","id":"entry","session_defaults":{"probe_routine":"z_plate"},"root":{"kind":"container","id":"root"}})");
    MachineSnapshot machine;
    machine.session_id=1;
    machine.connection_state=MachineSnapshot::ConnectionState::connected;
    machine.machine_state="Idle";
    machine.job.state="idle";
    machine.interface_profile.status="ready";
    machine.interface_profile.probe=true;
    for(const auto* capability:{"probe_cycle","probe_fit","probe_search","probe_search.Z","probe_qualified_only","probe_supported.z_plate"})
     machine.capabilities[capability]=true;
    driver.send(CoreMachineSnapshot{machine});
    const auto path="machine-v1/probing/"+page+".yaml";
    driver.load(file_text(root+"/examples/shared-screens/"+path),"shared/"+path);
    const auto message=[](const auto& events){
     return find_node(require_effect<Render>(events).frame(),"probe_request_result").text;
    };
    for(auto delivery:{DeliveryState::not_sent,DeliveryState::sent_unacknowledged,DeliveryState::acknowledged}){
     InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="probe_review";focus.timestamp=driver.now+1;
     driver.send(CoreInput{focus});
     const auto activated=driver.input(InputEvent::Kind::activate);
     const auto& request=require_effect<MachineRequestEffect>(activated);
     check(request.intent.kind==MachineIntent::Kind::probe_cycle&&request.intent.target=="review","Unexpected probe command");
     check(message(activated)=="Sending request…","Missing pending probe request");
     check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),"Duplicate probe command");
     const bool accepted=delivery==DeliveryState::acknowledged;
     auto outcome=accepted?Result<JsonValue>::success({}):Result<JsonValue>::failure(sc_error("fixture","Simulated refusal"));
     const auto effects=driver.send(CoreMachineCompleted{request.key,std::move(outcome),delivery});
     check(message(effects)==(accepted?"Request accepted":delivery==DeliveryState::not_sent?"Request not sent":"Unconfirmed · check probe"),
           "Probe result did not match delivery");
    }
    machine.probing.emplace();
    machine.probing->routine=page=="fit_probe"?"fit_probe":"z_plate";
    machine.probing->run=7;
    machine.probing->session=1;
    machine.probing->stage="Search";
    machine.capabilities={{"stop",true},{"probe_stop",true}};
    driver.send(CoreMachineSnapshot{machine});
    InputEvent stop;stop.kind=InputEvent::Kind::focus;stop.node_id="probe_stop";stop.timestamp=driver.now+1;
    driver.send(CoreInput{stop});
    const auto stopped=driver.input(InputEvent::Kind::activate);
    const auto& stop_request=require_effect<MachineRequestEffect>(stopped);
    check(stop_request.intent.kind==MachineIntent::Kind::stop,"Probe feedback blocked Stop");
    const auto lost=driver.send(CoreMachineCompleted{stop_request.key,Result<JsonValue>::failure(sc_error("timeout","Lost reply")),DeliveryState::sent_unacknowledged});
    const auto& frame=require_effect<Render>(lost).frame();
    const auto& button=find_node(frame,"probe_stop");
    check(button.clip.height>0&&button.clip.width>0&&button.interaction.enabled,"Stop hidden after lost reply at "+std::to_string(size.first));
    check(find_node(frame,"probe_stop_result").text=="Stop unconfirmed · check motion","Stop warning lost");
    check(message(lost)=="Request accepted","Stop replaced the probe outcome");
   }
  }
 });
 test("authored Wi-Fi switch keeps the direct control origin",[&]{
  Driver driver(root,30000,800,600);
  driver.send(HostRootChanged{"settings",Object{{"wifi",Object{{"enabled",true}}}}, {}});
  driver.load(file_text(root+"/examples/shared-screens/device-v1/responsive/wifi.yaml"),"wifi.yaml");
  const auto active=driver.runtime->get_snapshot();
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="wifi_enabled.hit";focus.timestamp=driver.now+1;
  driver.send(CoreInput{focus});
  const auto effects=driver.input(InputEvent::Kind::activate);
  const auto& changed=require_effect<SettingWrite>(effects);
  check(changed.key=="wifi.enabled" && changed.value==JsonValue(false) && changed.origin &&
        changed.origin->service==Origin::Service::core && changed.origin->session_id==active.session_id &&
        changed.origin->screen_instance_id==active.screen_instance_id && changed.origin->node_id=="wifi_enabled.hit" &&
        changed.direct_activation,"Authored Wi-Fi switch lost its setting or direct control origin");
 });
 test("touch press callbacks do not inherit direct activation",[&]{
  const std::string screen=R"({"schema_version":"0.1","id":"touch-origin","root":{"id":"root","kind":"container","layout":{"direction":"column"},"children":[{"id":"surface","kind":"canvas","view_box":[0,0,100,100],"layout":{"width":100,"height":64},"events":{"press":[{"kind":"machine_request","intent":{"kind":"refresh_status"}},{"kind":"set_setting","key":"fixture.press","value":true}]},"draw":[{"kind":"rect","x":0,"y":0,"width":100,"height":100,"fill":"raised"}]},{"id":"check","kind":"button","text":"Check","layout":{"height":64},"events":{"activate":[{"kind":"machine_request","intent":{"kind":"refresh_status"}},{"kind":"set_setting","key":"fixture.touch","value":true}]}}]}})";
  Driver driver(root);
  const auto opened=driver.load(screen);
  const auto& frame=require_effect<Render>(opened).frame();
  const auto box=find_node(frame,"surface").bounds;
  const auto button=find_node(frame,"check").bounds;
  InputEvent touch;touch.kind=InputEvent::Kind::pointer_down;touch.id=1;touch.source=InputEvent::Source::touch;
  touch.x=box.x+box.width/2;touch.y=box.y+box.height/2;touch.timestamp=driver.now+1;
  const auto press=driver.send(CoreInput{touch});
  check(!require_effect<MachineRequestEffect>(press).direct_activation,"Press callback gained activation authority");
  const auto& press_setting=require_effect<SettingWrite>(press);
  check(press_setting.origin && press_setting.origin->node_id=="surface" && !press_setting.direct_activation,
        "Press callback gained setting activation authority");
  touch.kind=InputEvent::Kind::pointer_up;touch.timestamp=driver.now+1;driver.send(CoreInput{touch});
  touch.x=button.x+button.width/2;touch.y=button.y+button.height/2;
  touch.kind=InputEvent::Kind::pointer_down;touch.timestamp=driver.now+1;driver.send(CoreInput{touch});
  touch.kind=InputEvent::Kind::pointer_up;touch.timestamp=driver.now+1;
  const auto release=driver.send(CoreInput{touch});
  check(require_effect<MachineRequestEffect>(release).direct_activation,"Touch activation lost its origin");
  const auto& touch_setting=require_effect<SettingWrite>(release);
  check(touch_setting.origin && touch_setting.origin->node_id=="check" && touch_setting.direct_activation,
        "Touch setting activation lost its origin");
 });
 test("a held control must survive every frame unchanged",[&]{
  const auto screen=R"({"schema_version":"0.1","id":"press","root":{"kind":"container","id":"root","layout":{"direction":"column"},"children":[{"kind":"text","id":"note","text":"Checking","visible_when":"machine.machine_state == 'Run'","layout":{"height":12}},{"kind":"button","id":"check","text":"Refresh","layout":{"height":64},"enabled_when":"machine.machine_state != 'Sleep'","events":{"activate":[{"kind":"machine_request","intent":{"kind":"refresh_status"}}]}}]}})";
  using K=InputEvent::Kind;
  for(const std::string mode:{"stationary","drag","scroll","move","disable","replace"}){
   Driver driver(root);
   MachineSnapshot machine;machine.connection_state=MachineSnapshot::ConnectionState::connected;
   machine.machine_state="Idle";machine.session_id=1;machine.timestamp=1;
   driver.send(CoreMachineSnapshot{machine});
   const auto opened=driver.load(screen);
   const auto box=find_node(require_effect<Render>(opened).frame(),"check").bounds;
   const auto touch=[&](K kind,double dx=0){
    InputEvent event;event.kind=kind;event.id=3;event.source=InputEvent::Source::touch;
    event.timestamp=driver.now+1;event.x=box.x+box.width/2+dx;event.y=box.y+box.height/2;
    event.node_id="check";return driver.send(CoreInput{event});
   };
   touch(K::pointer_down);
   if(mode=="drag")touch(K::pointer_move,12);
   if(mode=="scroll")touch(K::scroll);
   if(mode=="move")machine.machine_state="Run";
   if(mode=="disable")machine.machine_state="Sleep";
   if(mode=="replace")machine.session_id=2;
   machine.timestamp=2;driver.send(CoreMachineSnapshot{machine});
   machine.timestamp=3;machine.machine_state="Idle";driver.send(CoreMachineSnapshot{machine});
   const auto up=touch(K::pointer_up);
   check(bool(find_effect<MachineRequestEffect>(up))==(mode=="stationary"),"Wrong activation after "+mode);
  }
 });
 test("file list reply belongs to the covered browser",[&]{
  const auto screen=R"({"schema_version":"0.1","id":"browser","initial_focus":"list","root":{"id":"root","kind":"container","children":[{"id":"label","kind":"text","bindings":{"text":"screen.job_list_delivery ?? 'ready'"}},{"id":"list","kind":"button","text":"Refresh","events":{"activate":[{"kind":"machine_request","intent":{"kind":"job_list","path":"/sd"}}]}}]}})";
  Driver driver(root);driver.load(screen);
  const auto asked=driver.input(InputEvent::Kind::activate);
  const auto key=require_effect<MachineRequestEffect>(asked).key;
  const auto covered=driver.load(other,"other.yaml");
  check(!find_effect<Cancel>(covered),"Covering the browser canceled its list request");
  driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged});
  const auto back=driver.input(InputEvent::Kind::back);
  check(!find_effect<MachineRequestEffect>(back),"Back replayed the file request");
  check(find_node(require_effect<Render>(back).frame(),"label").text=="acknowledged","Covered file browser stayed pending");
 });
 test("an axis reference query reports its progress like a status refresh",[&]{
  const std::string screen=R"({"schema_version":"0.1","id":"reference","state_defaults":{"status_refresh_delivery":""},"initial_focus":"refresh","root":{"id":"root","kind":"container","children":[{"id":"label","kind":"text","bindings":{"text":"screen.status_refresh_delivery ?? \"\""}},{"id":"refresh","kind":"button","text":"Refresh","events":{"activate":[{"kind":"machine_request","intent":{"kind":"query","query_kind":"homing"}}]}}]}})";
  Driver driver(root);
  driver.load(screen);
  const auto label=[](const std::vector<CoreEffect>& effects){return find_node(require_effect<Render>(effects).frame(),"label").text.value_or("");};
  const auto asked=driver.input(InputEvent::Kind::activate);
  const auto key=require_effect<MachineRequestEffect>(asked).key;
  check(label(asked)=="pending","The reference query did not show that it is running");
  const auto answered=driver.send(CoreMachineCompleted{key,Result<JsonValue>::success({}),DeliveryState::acknowledged});
  check(label(answered)=="acknowledged","The reference query kept showing that it is running");
 });
 test("fan and switch delivery follows each mapped device while Off remains available",[&]{
  for(const std::string family:{"cnc","printer","laser"})for(const std::string kind:{"fan","switch"}){
   const auto path=kind=="fan"?"fans.yaml":"switches.yaml";
   const auto source=file_text(root+"/examples/interface-sets/"+family+"/"+path);
   for(const auto& size:{std::pair<int,int>{320,240},{800,480},{480,480}}){
    Driver driver(root,30000,size.first,size.second);
    if(size.first==size.second){
     Viewport vp;vp.shape=Viewport::Shape::round;vp.width=size.first;vp.height=size.second;
     driver.send(ViewportChanged{vp});
    }
    MachineSnapshot machine;
    machine.session_id=1;machine.timestamp=1000;
    machine.connection_state=MachineSnapshot::ConnectionState::connected;
    machine.machine_state="Idle";
    machine.job.state="idle";
    machine.interface_profile.status="ready";
    machine.interface_profile.fan=true;
    machine.interface_profile.devices.emplace();
    machine.capabilities["set_output"]=true;
    const auto unit=kind=="fan"?"pwm":"switch";
    for(const std::string id:{"a","b"}){
     machine.interface_profile.devices->push_back({kind,id,id,unit,"",{},true});
     machine.outputs[id]={1,unit,1000,Measurement::Validity::stale};
    }
    driver.send(CoreMachineSnapshot{machine});
    driver.load(source,path);
    const auto label=[](const auto& events,int index){
     return find_node(require_effect<Render>(events).frame(),"output_result_"+std::to_string(index)).text;
    };
    auto off=[&](int index){
     InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.timestamp=driver.now+1;
     focus.node_id=kind+"_off_"+std::to_string(index);
     driver.send(CoreInput{focus});
     auto sent=driver.input(InputEvent::Kind::activate);
     const auto& request=require_effect<MachineRequestEffect>(sent);
     check(request.intent.kind==MachineIntent::Kind::set_output&&request.intent.output_id==(index?"b":"a")&&
           request.intent.value==0,"Off targeted the wrong output");
     check(label(sent,index)=="Sending…","Pending row missing");
     const auto& view=require_effect<Render>(sent).frame();
     const auto& receipt=find_node(view,"output_result_"+std::to_string(index));
     const auto& button=find_node(view,focus.node_id);
     check(receipt.clip.width>=80&&receipt.clip.height>=16&&button.clip.height>0,
           "Clipped result "+family+" "+kind+" "+std::to_string(size.first)+" row "+std::to_string(index)+
           " ("+std::to_string(receipt.clip.width)+" x "+std::to_string(receipt.clip.height)+")");
     return request.key;
    };
    const auto first=off(0),second=off(1);
    const auto repeated=off(1);
    const auto denied=driver.send(CoreMachineCompleted{repeated,Result<JsonValue>::failure(sc_error("permission_denied","Fixture")),DeliveryState::not_sent});
    check(label(denied,1)=="Not sent"&&label(denied,0)=="Sending…","Refusal applied to the wrong row");
    auto& devices=*machine.interface_profile.devices;
    std::swap(devices[0],devices[1]);
    ++machine.timestamp;
    driver.send(CoreMachineSnapshot{machine});
    const auto accepted=driver.send(CoreMachineCompleted{second,Result<JsonValue>::success({}),DeliveryState::acknowledged});
    check(label(accepted,0)=="Not sent"&&label(accepted,1)=="Sending…","Feedback followed row index or masked a refused step");
    const auto lost=driver.send(CoreMachineCompleted{first,Result<JsonValue>::failure(sc_error("timeout","Lost")),DeliveryState::sent_unacknowledged});
    check(label(lost,1)=="Unconfirmed"&&label(lost,0)=="Not sent","Reply changed another device");
    std::swap(devices[0],devices[1]);
    ++machine.timestamp;
    driver.send(CoreMachineSnapshot{machine});
    const auto fresh=off(0);
    const auto acknowledged=driver.send(CoreMachineCompleted{fresh,Result<JsonValue>::success({}),DeliveryState::acknowledged});
    check(label(acknowledged,0)=="Accepted","New request did not receive its own result");
    ++machine.session_id;
    check(label(driver.send(CoreMachineSnapshot{machine}),0)=="Unconfirmed","Previous session receipt survived replacement");
   }
  }
 });
 test("authored jog results stay visible without displacing step controls",[&]{
  for(const std::string page:{"motion/move-axis","motion/jog-axis","common/filament"}){
   const auto path="machine-v1/"+page+".yaml";
   const auto source=file_text(root+"/examples/shared-screens/"+path);
   for(const auto& size:{std::pair<int,int>{256,144},{240,240},{320,240},{640,172},{800,480},{1024,600}}){
    Driver driver(root,30000,size.first,size.second);
    MachineSnapshot machine;
    machine.session_id=1;machine.timestamp=1000;
    machine.connection_state=MachineSnapshot::ConnectionState::connected;
    machine.machine_state="Idle";
    machine.job.state="idle";
    machine.interface_profile.status="ready";
    machine.interface_profile.extruder=true;
    if(page=="common/filament"){
     machine.interface_profile.tool_count=1;
     machine.interface_profile.hotend_output="hotend";
     machine.interface_profile.hotend_unit="celsius";
     machine.temperatures["hotend"]={205,"celsius",1000,Measurement::Validity::known};
     machine.targets["hotend"]={205,"celsius",1000,Measurement::Validity::known};
    }
    machine.axes["x"]={10,"mm",1000,Measurement::Validity::known};
    for(const auto* capability:{"jog","jog.extruder","jog.extruder.verified","jog.extruder.ready"})
     machine.capabilities[capability]=true;
    driver.send(CoreMachineSnapshot{machine});
    const auto loaded=driver.load(source,"shared/"+path);
    const auto& frame=require_effect<Render>(loaded).frame();
    const auto& initial=find_node(frame,"jog_result");
    const auto context=page+" "+std::to_string(size.first);
    check(initial.text=="No step sent"&&initial.clip.height>0&&initial.clip.width>0,"No jog status on "+context);
    InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.source=InputEvent::Source::keyboard;
    if(page=="motion/jog-axis"){
     focus.timestamp=driver.now+1;focus.node_id="jog_distance_mode";
     driver.send(CoreInput{focus});
     driver.input(InputEvent::Kind::activate);
     focus.timestamp=driver.now+1;focus.node_id="precise_delta_x";
     driver.send(CoreInput{focus});
     InputEvent edit;edit.source=focus.source;edit.timestamp=driver.now+1;
     edit.kind=InputEvent::Kind::text;edit.text="-1.25";edit.edit_mode=InputEvent::EditMode::replace;
     driver.send(CoreInput{edit});
     InputEvent enter;enter.source=focus.source;enter.timestamp=driver.now+1;
     enter.kind=InputEvent::Kind::key;enter.key="Enter";enter.pressed=true;
     check(!find_effect<MachineRequestEffect>(driver.send(CoreInput{enter})),"Draft entry moved an axis");
     focus.node_id=size.second<160?"n22":"n23";
    }else focus.node_id=page=="common/filament"?"filament_load_1":size.second<160?"n8":"n9";
    focus.timestamp=driver.now+1;
    const auto focused=driver.send(CoreInput{focus});
    const auto& before=find_node(require_effect<Render>(focused).frame(),focus.node_id);
    const auto activated=driver.input(InputEvent::Kind::activate);
    const auto* request=find_effect<MachineRequestEffect>(activated);
    check(request&&request->intent.kind==MachineIntent::Kind::jog,"No jog from "+focus.node_id+" on "+context);
    if(page=="motion/jog-axis")check(request->intent.delta==-1.25,"Lost signed jog draft");
    const auto denied=driver.send(CoreMachineCompleted{request->key,Result<JsonValue>::failure(sc_error("permission_denied","Fixture")),DeliveryState::not_sent});
    const auto& result=require_effect<Render>(denied).frame();
    const auto& after=find_node(result,focus.node_id);
    check(after.bounds.x==before.bounds.x&&after.bounds.y==before.bounds.y,"Step moved on "+context);
    check(find_node(result,"jog_result").text=="Step not sent","No refusal on "+context);
   }
  }
 });
 test("overlapping jog feedback preserves a missed step and allows repeat input",[&]{
  Driver driver(root);
  driver.load(R"({"schema_version":"0.1","id":"repeat","state_defaults":{"jog_delivery":""},"initial_focus":"step","root":{"kind":"container","id":"root","children":[{"kind":"text","id":"outcome","bindings":{"text":"screen.jog_delivery"}},{"id":"step","kind":"button","text":"Step","events":{"activate":[{"kind":"machine_request","intent":{"kind":"jog","axis":"x","delta":0.1,"feed_rate":300}}]}}]}})");
  const auto status=[](const auto& events){return find_node(require_effect<Render>(events).frame(),"outcome").text;};
  for(auto reply:{DeliveryState::sent_unacknowledged,DeliveryState::not_sent,DeliveryState::acknowledged}){
   const auto first=driver.input(InputEvent::Kind::activate);
   const auto earlier=require_effect<MachineRequestEffect>(first).key;
   check(status(first)=="pending","New steps retained an old result");
   const auto later=require_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)).key;
   check(!(earlier==later),"Repeated jog reused the request key");
   auto outcome=reply==DeliveryState::acknowledged?Result<JsonValue>::success({}):Result<JsonValue>::failure(sc_error("fixture","Simulated loss"));
   const auto second_reply=driver.send(CoreMachineCompleted{later,std::move(outcome),reply});
   const auto expected=reply==DeliveryState::sent_unacknowledged?"uncertain":reply==DeliveryState::not_sent?"not_sent":"pending";
   check(status(second_reply)==expected,"Incorrect result while a jog remains pending");
   const auto last=driver.send(CoreMachineCompleted{earlier,Result<JsonValue>::success({}),DeliveryState::acknowledged});
   check(status(last)==(reply==DeliveryState::acknowledged?"acknowledged":expected),"Earlier reply masked a failed jog");
  }
 });
 test("jog resolves its configured axis identifier on activation",[&]{
  const auto screen=R"({"schema_version":"0.1","id":"mapped_jog","initial_focus":"jog","root":{"id":"root","kind":"container","children":[{"id":"jog","kind":"button","text":"Jog X","events":{"activate":[{"kind":"machine_request","intent":{"kind":"jog","axis":{"expr":"machine.configured_axes.X"},"delta":0.1,"feed_rate":300}}]}}]}})";
  Driver driver(root);
  check(!find_effect<MachineRequestEffect>(driver.load(screen)),"Loading the screen issued a jog");
  MachineSnapshot machine;
  machine.configured_axes.emplace();
  driver.send(CoreMachineSnapshot{machine});
  check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),
        "An absent configured axis issued a jog");
  machine.configured_axes->emplace("X","linear");
  check(!find_effect<MachineRequestEffect>(driver.send(CoreMachineSnapshot{machine})),
        "Updating the profile mapping issued a jog");
  const auto effects=driver.input(InputEvent::Kind::activate);
  const auto& request=require_effect<MachineRequestEffect>(effects);
  check(request.direct_activation&&request.intent.kind==MachineIntent::Kind::jog&&
        request.intent.axis=="linear"&&request.intent.delta==0.1&&request.intent.feed_rate==300,
        "Jog did not preserve the configured axis identifier and signed step");
 });
 test("absolute move preserves the selected target through packing and activation",[&]{
  const auto screen=R"({"schema_version":"0.1","id":"absolute","state_defaults":{"x":12.5,"y":-4.25,"session":305,"offset":3},"initial_focus":"move","root":{"id":"root","kind":"container","children":[{"id":"delivery","kind":"text","bindings":{"text":"screen.absolute_delivery ?? \"\""}},{"id":"move","kind":"button","text":"Move to target","events":{"activate":[{"kind":"machine_request","intent":{"kind":"move_absolute_xy","feed_rate":120,"absolute_target":{"x":{"expr":"screen.x"},"y":{"expr":"screen.y"},"origin_x":-10,"origin_y":45.5,"session_id":{"expr":"screen.session"},"work_offset":{"expr":"screen.offset"}}}}]}}]}})";
  const auto source=encode(screen);
  const auto decoded=require(decode_screen(source,Limits{},"absolute.yaml"));
  PackHeader header;
  header.target="rect-320x240";
  header.source_path="absolute.yaml";
  header.source.size=source.size();
  const auto pack=encode_pack(header,decoded);
  const auto restored=require(decode_screen_pack(pack.data(),pack.size(),Limits{}));
  check(*restored==decoded&&screen_json(*restored)==screen_json(decoded),
        "Packed absolute intent or its target expressions changed");
  Driver driver(root);
  check(!find_effect<MachineRequestEffect>(driver.load(screen)),"Loading the screen issued a move");
  const auto activated=driver.input(InputEvent::Kind::activate);
  const auto& request=require_effect<MachineRequestEffect>(activated);
  const auto& intent=request.intent;
  check(request.direct_activation&&intent.kind==MachineIntent::Kind::move_absolute_xy&&intent.feed_rate==120,
        "Expected an explicit typed absolute move");
  const auto& target=intent.absolute_target;
  check(target&&target->x==12.5&&target->y==-4.25&&target->origin_x==-10&&target->origin_y==45.5&&
        target->session_id==305&&target->work_offset==3,"Activated request changed the target or its frame");

  const auto delivery=[](const auto& effects){return find_node(require_effect<Render>(effects).frame(),"delivery").text;};
  check(delivery(activated)==std::optional<std::string>("pending"),"Dispatch did not show pending delivery");
  check(!find_effect<MachineRequestEffect>(driver.input(InputEvent::Kind::activate)),
        "An outstanding absolute move allowed duplicate submission");
  const auto delivered=driver.send(CoreMachineCompleted{request.key,Result<JsonValue>::success({}),DeliveryState::acknowledged});
  check(delivery(delivered)==std::optional<std::string>("acknowledged"),"Acknowledgment was not shown");
  const auto retried=driver.input(InputEvent::Kind::activate);
  const auto retry_key=require_effect<MachineRequestEffect>(retried).key;
  const auto lost=driver.send(CoreMachineCompleted{retry_key,Result<JsonValue>::failure(sc_error("disconnected","Link lost")),DeliveryState::outcome_unknown});
  check(delivery(lost)==std::optional<std::string>("uncertain"),"Unknown delivery was not distinguished");

  const auto lifecycle=R"({"schema_version":"0.1","id":"absolute_lifecycle","on_enter":[{"kind":"machine_request","intent":{"kind":"move_absolute_xy","feed_rate":120,"absolute_target":{"x":12.5,"y":-4.25,"origin_x":-10,"origin_y":45.5,"session_id":305,"work_offset":3}}}],"root":{"id":"root","kind":"container"}})";
  const auto entered=driver.load(lifecycle,"absolute-lifecycle.yaml");
  check(find_effect<Diagnostic>(entered)&&!find_effect<MachineRequestEffect>(entered),
        "A lifecycle action issued an absolute move without operator activation");

  std::string bad=screen;
  bad.replace(bad.find("\"offset\":3"),std::string("\"offset\":3").size(),"\"offset\":10");
  driver.load(bad,"invalid-absolute.yaml");
  const auto rejected=driver.input(InputEvent::Kind::activate);
  check(find_effect<Diagnostic>(rejected)&&!find_effect<MachineRequestEffect>(rejected),
        "Invalid evaluated coordinate context reached the machine service");
 });
 test("absolute move canvas activates only on a captured tap",[&]{
  const auto screen=R"({"schema_version":"0.1","id":"map_tap","initial_focus":"map","root":{"id":"root","kind":"container","children":[{"id":"map","kind":"canvas","view_box":[0,0,100,100],"layout":{"width":100,"height":100},"events":{"activate":[{"kind":"machine_request","if":"(pointer.x ?? -1) >= 0","intent":{"kind":"move_absolute_xy","feed_rate":120,"absolute_target":{"x":{"expr":"pointer.x"},"y":{"expr":"pointer.y"},"origin_x":0,"origin_y":0,"session_id":1,"work_offset":1}}}]},"draw":[{"kind":"rect","x":0,"y":0,"width":100,"height":100,"fill":"raised"}]}]}})";
  Driver driver(root);
  const auto loaded=driver.load(screen);
  const auto bounds=find_node(require_effect<Render>(loaded).frame(),"map").bounds;
  using K=InputEvent::Kind;
  const auto touch=[&](K kind,double x,double y){
   InputEvent event;
   event.kind=kind;
   event.source=InputEvent::Source::touch;
   event.id=1;
   event.timestamp=driver.now+1;
   event.x=bounds.x+x;
   event.y=bounds.y+y;
   return driver.send(CoreInput{event});
  };
  check(!find_effect<MachineRequestEffect>(driver.input(K::activate)),"Focus activation had tap coordinates");
  check(!find_effect<MachineRequestEffect>(touch(K::pointer_down,20,30)),"Press issued a move");
  const auto tapped=touch(K::pointer_up,21,31);
  const auto& request=require_effect<MachineRequestEffect>(tapped);
  check(request.direct_activation&&request.intent.absolute_target&&request.intent.absolute_target->x==21&&
        request.intent.absolute_target->y==31,"Tap release did not supply the selected target");
  driver.send(CoreMachineCompleted{request.key,Result<JsonValue>::success({}),DeliveryState::acknowledged});
  touch(K::pointer_down,20,30);
  check(!find_effect<MachineRequestEffect>(touch(K::pointer_up,40,50)),"Dragged release issued a move");
  touch(K::pointer_down,20,30);
  check(!find_effect<MachineRequestEffect>(touch(K::pointer_cancel,20,30)),"Cancelled pointer issued a move");
 });
 test("a screen requirement swaps in the capability placeholder and back",[&]{
  Driver driver(root,30000,320,240);
  const auto label=[](const auto& effects,const std::string& text){
   const auto& nodes=require_effect<Render>(effects).frame().nodes;
   return std::find_if(nodes.begin(),nodes.end(),[&](const RenderNode& node){return node.text==text;})!=nodes.end();
  };
  driver.load(R"({"schema_version":"0.1","id":"needs_fan","requires":"machine.capabilities.fan == true","root":{"id":"root","kind":"container","children":[{"id":"real","kind":"text","text":"Fan control"}]}})","fan.yaml");
  MachineSnapshot machine;
  machine.session_id=5;
  machine.connection_state=MachineSnapshot::ConnectionState::connected;
  machine.machine_state="Idle";
  machine.timestamp=1;
  const auto without=driver.send(CoreMachineSnapshot{machine});
  check(label(without,"This screen is outside the current interface.")&&!label(without,"Fan control"),"Missing requirement did not show the placeholder");
  machine.capabilities["fan"]=true;
  machine.timestamp=2;
  const auto with=driver.send(CoreMachineSnapshot{machine});
  check(label(with,"Fan control")&&!label(with,"This screen is outside the current interface."),"Met requirement did not restore the screen");
  machine.capabilities["fan"]=false;
  machine.timestamp=3;
  check(label(driver.send(CoreMachineSnapshot{machine}),"This screen is outside the current interface."),"Lost requirement did not return to the placeholder");
 });
 test("authored Absolute move shows observed progress, arrival and uncertainty on return",[&]{
  Driver driver(root,30000,800,480);
  const auto screen=file_text(root+"/examples/shared-screens/machine-v1/common/absolute-move.yaml");  // the set file is a route alias to this shared screen
  MachineSnapshot machine;
  machine.session_id=11;
  machine.connection_state=MachineSnapshot::ConnectionState::connected;
  machine.machine_state="Idle";
  machine.job.state="idle";
  machine.capabilities["move_absolute_xy"]=false;
  std::string x_id="linear";
  machine.configured_axes=std::map<std::string,std::string>{{"X",x_id},{"Y","cross"}};
  machine.configured_axis_limits={{"linear",{0,100,150}},{"cross",{0,100,90}}};
  const auto observe=[&](double x,double y,std::uint64_t sample){
   machine.timestamp=sample+1;
   machine.status_observed_at=sample;
   machine.work_offset=Measurement{1,"index",sample,Measurement::Validity::known};
   machine.status_work_axes={{x_id,{x,"mm",sample,Measurement::Validity::known}},
                             {"cross",{y,"mm",sample,Measurement::Validity::known}}};
   machine.status_machine_axes={{x_id,{x+10,"mm",sample,Measurement::Validity::known}},
                                {"cross",{y+20,"mm",sample,Measurement::Validity::known}}};
   return driver.send(CoreMachineSnapshot{machine});
  };
  const auto label=[](const auto& effects,const std::string& text){
   const auto& nodes=require_effect<Render>(effects).frame().nodes;
   return std::find_if(nodes.begin(),nodes.end(),[&](const RenderNode& node){return node.text==text;})!=nodes.end();
  };
  const auto remaining_path=[](const auto& effects)->const DrawPrimitive*{
   const auto& map=find_node(require_effect<Render>(effects).frame(),"absolute_work_area");
   const auto path=std::find_if(map.draw.begin(),map.draw.end(),[](const auto& item){
    return item.kind==DrawPrimitive::Kind::line&&item.points.size()==2&&
           item.points[0].x!=item.points[1].x&&item.points[0].y!=item.points[1].y;
   });
   return path==map.draw.end()?nullptr:&*path;
  };
  const auto tap=[&](double x,double y){
   const auto input=[&](InputEvent::Kind kind){
    InputEvent event;
    event.kind=kind;event.source=InputEvent::Source::touch;event.id=1;
    event.x=x;event.y=y;event.timestamp=driver.now+1;
    return driver.send(CoreInput{event});
   };
   check(!find_effect<MachineRequestEffect>(input(InputEvent::Kind::pointer_down)),"Press dispatched absolute movement");
   return input(InputEvent::Kind::pointer_up);
  };
  driver.load(screen,"absolute-move.yaml");
  const auto preview=observe(10,20,1);
  check(label(preview,"Position preview only")&&!label(preview,"Arm tap move")&&!label(preview,"Go"),
        "Unsupported controller did not remain in preview");
  const auto preview_map=find_node(require_effect<Render>(preview).frame(),"absolute_work_area").bounds;
  const auto selected=tap(preview_map.x+preview_map.width/2,preview_map.y+preview_map.height/2);
  check(!find_effect<MachineRequestEffect>(selected),"Selecting a preview target submitted motion");

  machine.capabilities["move_absolute_xy"]=true;
  const auto ready=observe(10,20,2);
  const auto& frame=require_effect<Render>(ready).frame();
  const auto arm=std::find_if(frame.nodes.begin(),frame.nodes.end(),[](const auto& node){return node.text=="Arm tap move";});
  check(arm!=frame.nodes.end(),"Verified capability did not show an arm control");
  const auto armed=tap(arm->bounds.x+arm->bounds.width/2,arm->bounds.y+arm->bounds.height/2);
  check(!find_effect<MachineRequestEffect>(armed)&&label(armed,"Disarm tap move"),"Arm activation was not a safe one-shot setup");
  x_id="replacement";
  machine.configured_axes->at("X")=x_id;
  machine.configured_axis_limits.emplace(x_id,AxisLimits{0,100,150});
  const auto remapped=observe(10,20,3);
  check(!find_effect<MachineRequestEffect>(remapped)&&label(remapped,"Arm tap move"),
        "A changed profile axis kept the map armed");
  const auto& remapped_frame=require_effect<Render>(remapped).frame();
  const auto remapped_map=find_node(remapped_frame,"absolute_work_area").bounds;
  const auto unarmed=tap(remapped_map.x+remapped_map.width/2,remapped_map.y+remapped_map.height/2);
  check(!find_effect<MachineRequestEffect>(unarmed),"The first tap after remapping issued a move");
  const auto& remapped_controls=require_effect<Render>(unarmed).frame().nodes;
  const auto rearm=std::find_if(remapped_controls.begin(),remapped_controls.end(),[](const auto& node){return node.text=="Arm tap move";});
  check(rearm!=remapped_controls.end(),"Remapped axes did not expose a new arm action");
  const auto rearmed=tap(rearm->bounds.x+rearm->bounds.width/2,rearm->bounds.y+rearm->bounds.height/2);
  check(!find_effect<MachineRequestEffect>(rearmed)&&label(rearmed,"Disarm tap move"),"Rearming sent a move");
  const auto map=find_node(require_effect<Render>(rearmed).frame(),"absolute_work_area").bounds;
  const auto margin=tap(map.x+map.width*0.01,map.y+map.height/2);
  check(!find_effect<MachineRequestEffect>(margin)&&label(margin,"Disarm tap move"),
        "Tap outside the drawn work area issued a move or consumed the arm");
  const auto submitted=tap(map.x+map.width*0.27,map.y+map.height*0.27);
  const auto& move=require_effect<MachineRequestEffect>(submitted);
  const auto target=move.intent.absolute_target;
  check(target&&move.direct_activation&&move.intent.feed_rate==90,"Armed map failed to send one bounded target");
  check(target->x==25&&target->y==75,"Map tap did not match the drawn work area");
  check(label(submitted,"Waiting for controller"),"Dispatch did not show waiting");
  const auto ack=driver.send(CoreMachineCompleted{move.key,Result<JsonValue>::success({}),DeliveryState::acknowledged});
  check(label(ack,"Command acknowledged")&&!label(ack,"At requested position"),"Acknowledgment implied arrival");
  check(!remaining_path(ack),"Acknowledgment drew a path before the controller reported motion");
  machine.machine_state="Run";
  const auto moving=observe(12,30,4);
  check(label(moving,"Controller reports motion"),"A fresh Run observation did not show motion");
  const auto* initial_path=remaining_path(moving);
  check(initial_path,"Reported motion did not draw the remaining path");
  const auto progressing=observe(20,60,5);
  const auto* shorter_path=remaining_path(progressing);
  check(shorter_path&&shorter_path->points[1].x==initial_path->points[1].x&&
        shorter_path->points[1].y==initial_path->points[1].y&&
        shorter_path->points[0].x>initial_path->points[0].x&&
        shorter_path->points[0].y<initial_path->points[0].y,
        "New XY observations did not move the remaining path toward the same target");
  machine.machine_state="Idle";
  const auto arrived=observe(target->x,target->y,6);
  check(label(arrived,"At requested position"),"New idle observation at the target did not establish arrival");
  check(!remaining_path(arrived),"The active path remained visible after arrival");

  const auto& updated=require_effect<Render>(arrived).frame();
  const auto next_arm=std::find_if(updated.nodes.begin(),updated.nodes.end(),[](const auto& node){return node.text=="Arm tap move";});
  check(next_arm!=updated.nodes.end(),"Map did not disarm after one submission");
  const auto next_map=find_node(updated,"absolute_work_area").bounds;
  const auto second_target=tap(next_map.x+0.55*next_map.width,next_map.y+0.45*next_map.height);
  check(!find_effect<MachineRequestEffect>(second_target),"The first move left the map armed");
  const auto& controls=require_effect<Render>(second_target).frame().nodes;
  const auto go=std::find_if(controls.begin(),controls.end(),[](const auto& node){return node.a11y.label=="Move to selected XY target";});
  check(go!=controls.end()&&go->interaction.enabled,"A selected target did not enable Move");
  const auto encoder=[&](InputEvent::Kind kind){
   InputEvent event;
   event.kind=kind;event.source=InputEvent::Source::encoder;event.timestamp=driver.now+1;
   return driver.send(CoreInput{event});
  };
  bool focused=false;
  for(std::size_t step=0;step<controls.size()&&!focused;++step){
   const auto advanced=encoder(InputEvent::Kind::focus_next);
   const auto& current=require_effect<Render>(advanced).frame();
   focused=current.focus_id==go->id;
  }
  check(focused,"Encoder focus did not reach Move");
  const auto pending=encoder(InputEvent::Kind::activate);
  const auto& focused_move=require_effect<MachineRequestEffect>(pending);
  check(focused_move.direct_activation&&focused_move.intent.absolute_target&&
        focused_move.intent.absolute_target->x!=target->x,"Focused Move did not send the newly selected target");
  driver.load(other,"another.yaml");
  const auto returned=driver.input(InputEvent::Kind::back);
  check(label(returned,"Move outcome uncertain"),"Returning to the map showed an abandoned pending request");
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
  const auto display_axis=[](const auto& effects){return find_node(require_effect<Render>(effects).frame(),"axis").text;};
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
  const auto& frame=require_effect<Render>(activated).frame();
  check(find_node(frame,"axis").text==std::optional<std::string>("X")&&
        find_node(frame,"mode").text==std::optional<std::string>("fine"),
        "Destination defaults replaced the originating axis or authored mode");
 });
 test("unlabeled secret input does not expose its value as an accessibility label",[&]{
  Driver driver(root);const auto effects=driver.load(R"({"schema_version":"0.1","id":"secrets","root":{"id":"root","kind":"container","children":[{"id":"secret","kind":"text_input","secret":true,"value":"sensitive-value"},{"id":"plain","kind":"text_input","value":"visible-value"}]}})");
  const auto& frame=require_effect<Render>(effects).frame();
  check(find_node(frame,"secret").a11y.label=="secret","Secret value was exposed in its label");
  check(find_node(frame,"plain").a11y.label=="visible-value","Non-secret fallback label changed");
 });
 test("authored SD selector reveals and selects the last installed interface",[&]{
  Driver driver(root,30000,172,640,true,false,256);Object entries;
  for(int index=0;index<64;++index){const auto number=std::to_string(index);entries[number]=Object{{"id","revision-"+number},{"title",index<2?std::string("Interface copy"):"Interface "+number},{"description","Description "+number}};}
  driver.send(HostRootChanged{"settings",Object{{"interfaces",Object{{"count",64},{"entries",entries}}}}, {}});
  auto effects=driver.load(file_text(root+"/examples/shared-screens/device-v1/responsive/interfaces.yaml"),"interfaces.yaml");
  const auto& initial=require_effect<Render>(effects).frame();
  check(find_node(initial,"shared_interface_installation_0").text==std::optional<std::string>("revision-0"),"Installation identity was not displayed");
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="shared_interface_0";focus.timestamp=driver.now+1;driver.send(CoreInput{focus});
  for(int index=0;index<63;++index)effects=driver.input(InputEvent::Kind::focus_next);
  const auto& frame=require_effect<Render>(effects).frame();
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
  const auto& entries=find_node(require_effect<Render>(effects).frame(),"context_entries").list_items;
  check(std::any_of(entries.begin(),entries.end(),[](const ListItem& item){return item.key=="reorder";}),"Sibling button menu omitted contextual Reorder");
  action.kind=GestureAction::Kind::reorder;action.reorder_operation=GestureAction::ReorderOperation::open;
  effects=driver.send(CoreGesture{action,GestureConfiguration{}});read=require_effect<ReadContent>(effects);
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/reorder.yaml"))});
  const auto& rows=find_node(require_effect<Render>(effects).frame(),"reorder_entries").list_items;
  check(rows.size()==2&&rows[0].key=="first"&&rows[1].key=="second","Reorder crossed a menu group boundary");
  InputEvent select;select.kind=InputEvent::Kind::select_item;select.node_id="reorder_entries";select.item_key="first";select.timestamp=driver.now+1;
  driver.send(CoreInput{select});
  effects=driver.input(InputEvent::Kind::focus_next);
  const auto& highlight=find_node(require_effect<Render>(effects).frame(),"reorder_entries");
  check(highlight.selected_key==std::optional<std::string>("second")&&highlight.list_items.front().text.find("●")!=std::string::npos,
        "Moving the list focus changed the picked reorder entry");
  driver.input(InputEvent::Kind::activate);
  effects=driver.input(InputEvent::Kind::focus_next);
  check(require_effect<Render>(effects).frame().focus_id==std::optional<std::string>("reorder_move_up"),"Move up was not reachable by focus");
  effects=driver.input(InputEvent::Kind::activate);
  check(find_node(require_effect<Render>(effects).frame(),"reorder_entries").list_items.front().text.find("from 2")!=std::string::npos,"Reordering lost the original item position");
  const auto draft=driver.runtime->get_snapshot();
  MachineSnapshot alarm;
  alarm.connection_state=MachineSnapshot::ConnectionState::connected;
  alarm.machine_state="Alarm";
  driver.send(CoreMachineSnapshot{alarm});
  driver.input(InputEvent::Kind::activate);
  const auto dismissed=driver.input(InputEvent::Kind::back);
  check(!find_effect<MachineRequestEffect>(dismissed)&&!find_effect<ScreenEdit>(dismissed),"Alarm Back sent an operation");
  check(driver.runtime->get_snapshot().screen_instance_id==draft.screen_instance_id,"Alarm Back closed the reorder draft");
  alarm.machine_state="Idle";
  effects=driver.send(CoreMachineSnapshot{alarm});
  check(require_effect<Render>(effects).frame().focus_id==std::optional<std::string>("reorder_move_up"),"Alarm lost reorder focus");
  action.reorder_operation=GestureAction::ReorderOperation::save;effects=driver.send(CoreGesture{action,GestureConfiguration{}});
  const auto& edit=require_effect<ScreenEdit>(effects);
  check(edit.path=="menu.yaml"&&edit.customization.node_id=="entries"&&edit.customization.change.ids==std::vector<std::string>({"second","first"}),"Reorder saved the wrong sibling collection");
 });
 test("list submit keeps cursor movement separate from confirmation",[&]{
  Driver driver(root);
  const auto loaded=driver.load(
   R"({)"
   R"("schema_version":"0.1","id":"file-picker","initial_focus":"programs",)"
   R"("root":{"id":"root","kind":"container","children":[)"
   R"({"id":"picker","kind":"container","layout":{"direction":"column","height":120},"children":[)"
   R"({"id":"programs","kind":"list","layout":{"height":72,"shrink":0},"items":[)"
   R"({"key":"first","text":"First"},{"key":"second","text":"Second"},{"key":"third","text":"Third"})"
   R"(],"events":{)"
   R"("change":[{"kind":"set_state","scope":"screen","key":"confirmed","value":{"expr":"screen.draft_programs"}}],)"
   R"("submit":[{"kind":"set_state","scope":"screen","key":"confirmed","value":{"expr":"screen.draft_programs"}}])"
   R"(}},)"
   R"({"id":"confirmed","kind":"text","bindings":{"text":"screen.confirmed ?? 'None'"}})"
   R"(]})"
   R"(]})"
   R"(})","file-picker.yaml");
  const auto verify=[](const auto& effects,const std::string& cursor,const std::string& confirmed){
   if(const auto* diagnostic=find_effect<Diagnostic>(effects))throw std::runtime_error(diagnostic->error.message);
   const auto* render=find_effect<Render>(effects);
   check(render,"Missing list render for "+cursor+" / "+confirmed);
   const auto& frame=render->frame();
   check(find_node(frame,"programs").selected_key==cursor,"List cursor mismatch");
   check(find_node(frame,"confirmed").text==confirmed,"Confirmed file mismatch");
   check(!find_effect<MachineRequestEffect>(effects),"Browsing issued a machine request");
  };
  verify(loaded,"first","None");
  const auto encoder=[&](InputEvent::Kind kind){
   InputEvent event;
   event.kind=kind;event.source=InputEvent::Source::encoder;event.timestamp=driver.now+1;
   return driver.send(CoreInput{event});
  };
  verify(encoder(InputEvent::Kind::focus_next),"second","None");
  verify(encoder(InputEvent::Kind::activate),"second","second");
  verify(encoder(InputEvent::Kind::focus_next),"third","second");
  InputEvent touch;touch.kind=InputEvent::Kind::select_item;touch.source=InputEvent::Source::touch;
  touch.node_id="programs";touch.item_key="first";touch.timestamp=driver.now+1;
  verify(driver.send(CoreInput{touch}),"first","first");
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
  const auto& items=find_node(require_effect<Render>(effects).frame(),"gesture_help_entries").list_items;
  check(items.size()==2&&items[1].text.find("History Back")!=std::string::npos,"Wheel help inferred a nonexistent Back button");
 });
 test("favorites validate and project through the authored template without early execution",[&]{
  const auto document=read_restricted_yaml(encode(R"({"version":1,"entries":[{"id":"prepare","label":"Preparation","action":{"kind":"open_screen","path":"prepare.yaml"}}]})"),Limits{});check(document.ok,"Favorite document invalid");auto favorites=decode_favorite_configuration(document.value);check(favorites.ok,"Favorite configuration invalid");
  Driver driver(root);driver.load(other,"origin.yaml");GestureAction action;action.kind=GestureAction::Kind::favorites;auto effects=driver.send(CoreGesture{action,{},favorites.value});auto read=require_effect<ReadContent>(effects);check(read.path=="shared/gestures-v1/favorites.yaml","Favorites bypassed authored template");
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/favorites.yaml"))});const auto& nodes=require_effect<Render>(effects).frame().nodes;const auto list=std::find_if(nodes.begin(),nodes.end(),[](const auto& node){return node.kind==PrimitiveKind::list;});check(list!=nodes.end()&&list->list_items.size()==1,"Saved favorites missing");check(list->list_items[0].text=="Preparation","Saved favorite label lost");check(!find_effect<ReadContent>(effects),"Opening favorites activated an entry");
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id=list->id;focus.timestamp=driver.now+1;driver.send(CoreInput{focus});effects=driver.input(InputEvent::Kind::activate);check(require_effect<ReadContent>(effects).path=="prepare.yaml","Favorite shortcut not dispatched");
  favorites.value.entries.push_back(favorites.value.entries[0]);check(!validate_favorite_configuration(favorites.value),"Duplicate favorite ids accepted");
 });
 test("authored gesture help follows active binding selection without execution",[&]{
  Driver driver(root);driver.load(other,"home.yaml");GestureConfiguration configuration;configuration.timing={900,350};GestureAction home;home.kind=GestureAction::Kind::home;configuration.bindings[PressButton::enter][PressGesture::long_press]=home;GestureAction target;target.kind=GestureAction::Kind::open_screen;target.path="prepare.yaml";configuration.bindings[PressButton::next][PressGesture::double_click]=target;
  GestureAction help;help.kind=GestureAction::Kind::gesture_help;auto effects=driver.send(CoreGesture{help,configuration});auto read=require_effect<ReadContent>(effects);effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/gesture-help.yaml"))});
  const auto& initial=require_effect<Render>(effects).frame();const auto& entries=find_node(initial,"gesture_help_entries");check(entries.list_items.size()==2,"Help list should render its authored window");check(entries.list_items.front().text.find("Home")!=std::string::npos,"Custom help binding absent");
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="gesture_help_entries";focus.timestamp=driver.now+1;driver.send(CoreInput{focus});
  const RenderFrame* selected_frame=nullptr;for(int index=0;index<4;index++){InputEvent next;next.kind=InputEvent::Kind::focus_next;next.source=InputEvent::Source::encoder;next.timestamp=driver.now+1;effects=driver.send(CoreInput{next});selected_frame=&require_effect<Render>(effects).frame();}
  const auto& selected_entries=find_node(*selected_frame,"gesture_help_entries");check(selected_entries.selected_key==std::optional<std::string>("next-double"),"Encoder did not browse to the offscreen help entry");const auto shortcut=std::find_if(selected_entries.list_items.begin(),selected_entries.list_items.end(),[](const auto& entry){return entry.key=="next-double";});check(shortcut!=selected_entries.list_items.end()&&shortcut->value.has_value(),"Shortcut illustration metadata absent");const auto metadata=object(*shortcut->value);check(metadata&&string(field(*metadata,"action_kind"))=="open_screen","Shortcut illustration lost action type");
  const auto caption=find_node(*selected_frame,"gesture_help_caption").text;check(caption&&caption->find("prepare.yaml")!=std::string::npos,"Help selection did not update preview");check(!find_effect<ReadContent>(effects),"Help selection executed navigation");check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("gesture_help"),"Help selection left screen");
 });
 test("authored gesture help honors reduced motion and stops its animation clock on close",[&]{
  const auto help_yaml=encode(file_text(root+"/examples/shared-screens/gestures-v1/gesture-help.yaml"));
  GestureConfiguration configuration;configuration.timing={900,350};GestureAction home;home.kind=GestureAction::Kind::home;configuration.bindings[PressButton::enter][PressGesture::long_press]=home;GestureAction target;target.kind=GestureAction::Kind::open_screen;target.path="prepare.yaml";configuration.bindings[PressButton::next][PressGesture::double_click]=target;
  for(bool motion:{true,false}){
   Driver driver(root,30000,320,240,motion);driver.load(other,"home.yaml");GestureAction action;action.kind=GestureAction::Kind::gesture_help;auto effects=driver.send(CoreGesture{action,configuration});auto read=require_effect<ReadContent>(effects);effects=driver.send(ContentLoaded{read.key,read.path,help_yaml});const auto initial=find_node(require_effect<Render>(effects).frame(),"gesture_help_demo").draw;
   effects=driver.send(Tick{},450);const auto animated=find_node(require_effect<Render>(effects).frame(),"gesture_help_demo").draw;const auto hold_bar=[](const auto& primitives){return std::find_if(primitives.begin(),primitives.end(),[](const DrawPrimitive& primitive){return primitive.kind==DrawPrimitive::Kind::rect;});};const auto before_bar=hold_bar(initial),after_bar=hold_bar(animated);check(before_bar!=initial.end()&&after_bar!=animated.end(),"Gesture help omitted its press-duration illustration");const bool changed=after_bar->width!=before_bar->width;check(motion?changed:!changed,motion?"Motion-enabled hold illustration did not animate (width "+std::to_string(before_bar->width)+" to "+std::to_string(after_bar->width)+")":"Reduced-motion hold illustration changed over time");check(driver.runtime->get_snapshot().next_deadline_ms.has_value(),"Open help did not schedule its animation frame");
   InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="gesture_help_close";focus.timestamp=driver.now+1;driver.send(CoreInput{focus});effects=driver.input(InputEvent::Kind::activate);check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("other"),"Closing help did not restore the origin screen");check(!driver.runtime->get_snapshot().next_deadline_ms,"Closed help left an animation deadline armed");
  }
 });
 test("authored contextual YAML projects the origin and restores reset focus",[&]{
  Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"edit","initial_focus":"amount","root":{"id":"amount","kind":"number_input","value":5,"min":0,"max":20,"step":1,"a11y":{"label":"Travel","description":"Travel distance in mm"}}})","edit.yaml");
  GestureAction action;action.kind=GestureAction::Kind::context_menu;auto effects=driver.send(CoreGesture{action});const auto read=require_effect<ReadContent>(effects);check(read.path=="shared/gestures-v1/context.yaml","Context did not use authored shared template");
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/context.yaml"))});
  check(find_node(require_effect<Render>(effects).frame(),"context_title").text==std::optional<std::string>("Travel"),"Origin label lost");
  bool reset=false;for(const auto& node:require_effect<Render>(effects).frame().nodes)for(const auto& item:node.list_items)if(item.key=="reset_default")reset=true;check(reset,"Input reset entry absent");
  action.kind=GestureAction::Kind::reset_default;effects=driver.send(CoreGesture{action});check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("edit"),"Reset did not restore origin");check(driver.runtime->get_snapshot().focus_id==std::optional<std::string>("amount"),"Origin focus lost");check(find_node(require_effect<Render>(effects).frame(),"amount").value==std::optional<JsonValue>(JsonValue(5.0)),"Origin default not restored");
 });
 test("screen context menu is shared and starts with Home and Machine status",[&]{
  Driver driver(root);driver.load(other,"interface/start.yaml");
  GestureAction action;auto descriptor=decode_gesture_action(Object{{"kind","screen_context_menu"}});
  check(descriptor.ok,"Screen context gesture is missing from the catalogue");action=descriptor.value;
  auto effects=driver.send(CoreGesture{action});const auto read=require_effect<ReadContent>(effects);
  check(read.path=="shared/gestures-v1/screen-context.yaml","Wrong screen context destination");
  check(!find_effect<ReadContent>(driver.send(CoreGesture{action})),"Duplicate request started another content load");
  effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/screen-context.yaml"))});
  const auto& rows=find_node(require_effect<Render>(effects).frame(),"screen_context_entries").list_items;
  check(rows.size()==2&&rows[0].key=="home"&&rows[1].key=="machine_status","Unexpected screen context row order");
  driver.input(InputEvent::Kind::back);
  check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("other"),"Back did not restore screen context origin");
 });
 test("screen context remains passive on short displays",[&]{
  Driver driver(root,30000,200,170);driver.load(other,"interface/start.yaml");
  GestureAction action;action.kind=GestureAction::Kind::screen_context_menu;
  const auto read=require_effect<ReadContent>(driver.send(CoreGesture{action}));
  const auto effects=driver.send(ContentLoaded{read.key,read.path,encode(file_text(root+"/examples/shared-screens/gestures-v1/screen-context.yaml"))});
  find_node(require_effect<Render>(effects).frame(),"screen_context_entries");
  check(!find_effect<MachineRequestEffect>(effects),"Passive context issued a machine request");
  driver.input(InputEvent::Kind::back);check(driver.runtime->get_snapshot().screen_id==std::optional<std::string>("other"),"Closing context did not restore origin");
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
  const auto& entries=find_node(require_effect<Render>(menu).frame(),"screen_context_entries").list_items;
  check(entries.size()==3&&entries[2].key=="ai_edit","AI edit row missing or out of order");
  InputEvent select;select.kind=InputEvent::Kind::select_item;select.node_id="screen_context_entries";select.item_key="ai_edit";select.timestamp=driver.now+1;
  const auto selected=driver.send(CoreInput{select});
  const auto& target=require_effect<OpenScreenAiEditor>(selected);
  check(target.screen_instance_id==origin.screen_instance_id&&target.session_id==origin.session_id,"Edit lost its originating instance");
  check(target.path=="axis.yaml"&&target.content_sha256==sha256(encode(source)),"Edit lost the source identity");
  check(target.parameters.at("axis")==JsonValue("Z"),"Edit lost the resolved argument");
  check(driver.runtime->get_snapshot().screen_instance_id==origin.screen_instance_id,"Edit did not restore the origin");
  const auto physical_open=driver.send(CoreGesture{action});
  const auto& physical_read=require_effect<ReadContent>(physical_open);
  auto small_menu_source=file_text(root+"/examples/shared-screens/gestures-v1/screen-context.yaml");
  const auto bindings=small_menu_source.find("      bindings: {items: session.screen_context_entries}");
  check(bindings!=std::string::npos,"Missing context menu list fixture");
  small_menu_source.insert(bindings,"      window_size: 2\n");
  const auto physical_menu=driver.send(ContentLoaded{physical_read.key,physical_read.path,encode(small_menu_source)});
  const auto& initial=find_node(require_effect<Render>(physical_menu).frame(),"screen_context_entries");
  check(initial.list_keys.size()==2&&initial.list_keys.back()=="machine_status","AI edit row should start outside the list window");
  InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id="screen_context_entries";focus.timestamp=driver.now+1;
  driver.send(CoreInput{focus});
  const std::vector<std::string> expected_rows=initial.selected_key
      ? std::vector<std::string>{"machine_status","ai_edit"}
      : std::vector<std::string>{"home","machine_status","ai_edit"};
  for(const auto& expected:expected_rows){
   const auto next=driver.input(InputEvent::Kind::focus_next);
   check(!find_effect<ReadContent>(next)&&!find_effect<OpenScreenAiEditor>(next),"Moving the context cursor invoked a row");
   const auto& list=find_node(require_effect<Render>(next).frame(),"screen_context_entries");
   check(list.selected_key==expected,"Next did not select the expected context row");
   check(std::find(list.list_keys.begin(),list.list_keys.end(),expected)!=list.list_keys.end(),"Next did not reveal the selected context row");
  }
  const auto activated=driver.input(InputEvent::Kind::activate);
  check(require_effect<OpenScreenAiEditor>(activated).screen_instance_id==origin.screen_instance_id,"Confirming the focused AI row lost its origin");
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
  const auto& rows=find_node(require_effect<Render>(effects).frame(),"screen_context_entries").list_items;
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
  check(find_node(require_effect<Render>(effects).frame(),"machine_status_alarm").text==std::optional<std::string>("Alarm status unavailable"),"Missing machine snapshot misrepresented alarms");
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
  check(find_node(require_effect<Render>(effects).frame(),"entries").list_items.size()==2,"Configured entries did not render");
  GestureAction action;action.kind=GestureAction::Kind::last;effects=driver.send(CoreGesture{action});check(find_node(require_effect<Render>(effects).frame(),"entries").selected_key==std::optional<std::string>("help"),"Key selection used stale authored entries");
 });
 test("invalid configured entries clear and disable the list",[&]{
  Driver driver(root);auto effects=driver.load(R"({"schema_version":"0.1","id":"bad","session_defaults":{"entries":[{"key":"duplicate","text":"A"},{"key":"duplicate","text":"B"}]},"root":{"id":"entries","kind":"list","layout":{"width":200,"height":100},"items":[{"key":"stale","text":"Stale"}],"bindings":{"items":"session.entries"}}})");
  const auto& list=find_node(require_effect<Render>(effects).frame(),"entries");check(list.list_items.empty()&&!list.interaction.enabled&&list.interaction.unknown,"Invalid configured entries retained actionable data");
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
  GestureAction action;action.kind=GestureAction::Kind::last;auto effects=driver.send(CoreGesture{action});check(find_node(require_effect<Render>(effects).frame(),"choices").selected_key==std::optional<std::string>("b"),"Last moved outside list");
  action.kind=GestureAction::Kind::first;effects=driver.send(CoreGesture{action});check(find_node(require_effect<Render>(effects).frame(),"choices").selected_key==std::optional<std::string>("a"),"First moved outside list");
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
 test("theme change refreshes current and suspended screen themes",[&]{Driver driver(root);driver.load(counter);driver.load(other,"other.yaml");auto theme=require(decode_theme(encode(file_text(root+"/themes/light.yaml")),Limits{}));theme.colors["accent"]="#123456";auto changed=driver.send(ThemeChanged{theme});check(require_effect<Render>(changed).frame().theme_tokens->colors.at("accent")=="#123456","Current theme stale");auto restored=driver.input(InputEvent::Kind::back);check(require_effect<Render>(restored).frame().theme_tokens->colors.at("accent")=="#123456","Suspended theme stale");auto focused=driver.input(InputEvent::Kind::focus_next);check(require_effect<Render>(focused).frame().theme_tokens->colors.at("accent")=="#123456","Input lost updated theme");});
 test("push/back preserves instance and state",[&]{Driver driver(root);auto first=driver.load(counter);auto instance=require_effect<Render>(first).frame().screen_instance_id;auto changed=driver.input(InputEvent::Kind::activate);check(find_node(require_effect<Render>(changed).frame(),"readout").value==std::optional<JsonValue>(3),"State action not rendered");driver.load(other,"other.yaml");auto effects=driver.input(InputEvent::Kind::back);const auto& restored=require_effect<Render>(effects).frame();check(restored.screen_instance_id==instance,"Back replaced owner");check(find_node(restored,"readout").value==std::optional<JsonValue>(3),"Back lost state");});
 test("failed load preserves owner and completes host key",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();auto reads=driver.send(CoreNavigate{"bad.yaml",Action::NavigationMode::replace,RequestKey{99,8}});auto read=require_effect<ReadContent>(reads);auto effects=driver.send(ContentLoaded{read.key,read.path,encode("schema_version: wrong")});auto after=driver.runtime->get_snapshot();check(before.screen_instance_id==after.screen_instance_id&&before.revision==after.revision&&after.pending_count==0,"Failed candidate changed committed model");auto completion=find_effect<RequestCompleted>(effects);check(completion&&completion->key==RequestKey{99,8}&&!completion->result.ok,"Missing host failure completion");});
 test("timeout cancels candidate and retains owner",[&]{Driver driver(root,5);driver.load(counter);auto owner=driver.runtime->get_snapshot().screen_instance_id;driver.send(CoreNavigate{"later.yaml",Action::NavigationMode::replace,RequestKey{77,1}});auto effects=driver.send(Tick{},5);check(find_effect<Cancel>(effects),"No cancellation");auto completion=find_effect<RequestCompleted>(effects);check(completion&&!completion->result.ok&&completion->result.error.code=="timeout","No timed-out host completion");check(driver.runtime->get_snapshot().screen_instance_id==owner,"Timeout lost owner");});
 test("recursive enter navigation cannot commit",[&]{Driver driver(root);driver.load(counter);auto owner=driver.runtime->get_snapshot().screen_instance_id;auto reads=driver.send(CoreNavigate{"recursive.yaml",Action::NavigationMode::replace});auto read=require_effect<ReadContent>(reads);const std::string recursive=R"({"schema_version":"0.1","id":"recursive","root":{"id":"root","kind":"container"},"on_enter":[{"kind":"set_state","scope":"session","key":"leak","value":9},{"kind":"navigate","target":"unexpected.yaml","mode":"push"}]})";auto effects=driver.send(ContentLoaded{read.key,read.path,encode(recursive)});check(driver.runtime->get_snapshot().screen_instance_id==owner,"Recursive candidate committed");check(!find_effect<ReadContent>(effects)&&find_effect<Diagnostic>(effects),"Unexpected lifecycle effects");});
 test("clock regression leaves snapshot unchanged",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();auto result=driver.runtime->dispatch(CoreEvent{0,Tick{}});auto after=driver.runtime->get_snapshot();check(!result.ok&&result.error.code=="invalid_time"&&before.revision==after.revision&&before.screen_instance_id==after.screen_instance_id,"Regressing clock committed");});
 test("replacement terminates owned dialog",[&]{Driver driver(root);driver.load(R"({"schema_version":"0.1","id":"modal","initial_focus":"open","root":{"id":"root","kind":"container","children":[{"id":"open","kind":"button","text":"Open","events":{"activate":[{"kind":"show_dialog","dialog":{"id":"question","text":"Fixture","cancelable":true,"choices":[{"id":"ok","label":"Accept"}]}}]}}]}})");auto opened=driver.input(InputEvent::Kind::activate);check(find_effect<PlatformDialog>(opened),"Dialog not opened");auto reads=driver.send(CoreNavigate{"other.yaml",Action::NavigationMode::replace});auto read=require_effect<ReadContent>(reads);auto effects=driver.send(ContentLoaded{read.key,read.path,encode(other)});auto completed=find_effect<RequestCompleted>(effects);check(completed&&!completed->result.ok&&completed->result.error.code=="canceled"&&driver.runtime->get_snapshot().pending_count==0,"Dialog owner not retired");});
 test("plugin ownership cannot authorize machine action",[&]{Driver driver(root);driver.load(counter);auto owner=driver.runtime->get_snapshot().screen_instance_id;auto guest=require(decode_screen(encode(R"({"schema_version":"0.1","id":"guest","initial_focus":"danger","root":{"id":"root","kind":"container","children":[{"id":"danger","kind":"button","text":"Request","events":{"activate":[{"kind":"machine_request","intent":{"kind":"stop"}}]}}]}})"),Limits{}));driver.send(PluginScene{5,guest,{},1});InputEvent event;event.kind=InputEvent::Kind::activate;event.timestamp=driver.now+1;auto result=driver.runtime->dispatch(CoreEvent{driver.now+1,CoreInput{event}});check(!result.ok&&result.error.code=="permission_denied","Guest action gained host authority");driver.send(PluginScopeRetired{5,"Fixture ended"});check(driver.runtime->get_snapshot().screen_instance_id==owner,"Plugin retirement lost parent");});
 test("plugin scenes accept newer action kinds and deny set_setting on activation",[&]{Driver driver(root);driver.load(counter);auto guest=require(decode_screen(encode(R"({"schema_version":"0.1","id":"guest","initial_focus":"b","root":{"id":"root","kind":"container","children":[{"id":"b","kind":"button","text":"Go","events":{"activate":[{"kind":"set_setting","key":"a","value":1}]}}]}})"),Limits{}));auto presented=driver.runtime->dispatch(CoreEvent{driver.now+1,PluginScene{5,guest,{},1}});check(presented.ok&&!driver.runtime->get_snapshot().last_error,"Plugin scene with set_setting was rejected by the typed preflight");driver.now+=1;InputEvent event;event.kind=InputEvent::Kind::activate;event.timestamp=driver.now+1;auto result=driver.runtime->dispatch(CoreEvent{driver.now+1,CoreInput{event}});check(!result.ok&&result.error.code=="permission_denied","Guest set_setting was not denied");});
 test("shutdown cancellation and disposal",[&]{Driver driver(root);driver.load(counter);driver.send(CoreNavigate{"pending.yaml"});auto effects=driver.send(Shutdown{});check(find_effect<Cancel>(effects),"Shutdown failed to cancel");check(driver.send(Shutdown{}).empty(),"Repeated shutdown emitted work");driver.runtime->dispose();check(!driver.runtime->dispatch(CoreEvent{driver.now+1,Tick{}}).ok,"Disposed core accepted work");});
 test("flex rounding source order",[&]{Driver driver(root,30000,100,40);auto effects=driver.load(R"({"schema_version":"0.1","id":"flex","root":{"id":"root","kind":"container","layout":{"direction":"row"},"children":[{"id":"a","kind":"button","layout":{"basis":0,"grow":1,"height":20}},{"id":"b","kind":"button","layout":{"basis":0,"grow":1,"height":20}},{"id":"c","kind":"button","layout":{"basis":0,"grow":1,"height":20}}]}})");const auto& frame=require_effect<Render>(effects).frame();check(find_node(frame,"a").bounds.width==33.34375&&find_node(frame,"b").bounds.width==33.328125&&find_node(frame,"c").bounds.width==33.328125,"Flex rounding differs from contract");});
 test("progress missing data stays unknown",[&]{Driver driver(root);auto effects=driver.load(R"({"schema_version":"0.1","id":"unknown","root":{"id":"root","kind":"container","children":[{"id":"progress","kind":"progress","bindings":{"value":"machine.missing"}}]}})");const auto& node=find_node(require_effect<Render>(effects).frame(),"progress");check(node.value&&std::holds_alternative<std::nullptr_t>(node.value->data)&&node.interaction.unknown,"Unknown progress fabricated value");});
 test("round safe geometry and half-open hit bounds",[&]{Viewport viewport;viewport.width=100;viewport.height=100;viewport.shape=Viewport::Shape::round;auto safe=safe_rect(viewport);check(safe.x==14.640625&&safe.y==14.640625&&safe.width==70.703125&&safe.height==70.703125,"Wrong round safe rectangle");check(!contains(Rect{0,0,10,10},10,5)&&contains(Rect{0,0,10,10},9.99,5),"Hit edge not half-open");});
 test("invalid theme diagnoses and preserves committed frame",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();auto invalid=require(decode_theme(encode(file_text(root+"/themes/light.yaml")),Limits{}));invalid.colors.clear();auto effects=driver.send(ThemeChanged{invalid});const auto* diagnostic=find_effect<Diagnostic>(effects);auto after=driver.runtime->get_snapshot();check(diagnostic&&diagnostic->error.code=="invalid_theme"&&!find_effect<Render>(effects)&&before.revision==after.revision&&before.screen_instance_id==after.screen_instance_id,"Theme fallback changed committed frame");});
 test("input availability requires declared capabilities",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();
  auto result=driver.runtime->dispatch(CoreEvent{driver.now+1,InputAvailabilityChanged{false,true}});
  check(!result.ok&&result.error.code=="invalid_config","Missing capabilities must reject availability change");
  check(driver.runtime->get_snapshot().revision==before.revision,"Rejected availability changed runtime");});
 test("controls: unknown scheme and direction are rejected without changing the runtime",[&]{Driver driver(root);driver.load(counter);auto before=driver.runtime->get_snapshot();
  auto scheme=driver.runtime->dispatch(CoreEvent{driver.now+1,ControlsChanged{ControlScheme(9)}});check(!scheme.ok&&scheme.error.code=="invalid_config","Unknown control scheme must fail with invalid_config");
  InputEvent event;event.kind=InputEvent::Kind::focus_move;event.direction=InputEvent::Direction(9);event.timestamp=driver.now+1;
  auto direction=driver.runtime->dispatch(CoreEvent{driver.now+1,CoreInput{event}});check(!direction.ok&&direction.error.code=="invalid_content","Unknown focus direction must fail with invalid_content");
  check(driver.runtime->get_snapshot().revision==before.revision,"Rejected controls events must not render");});
 test("controls: scroll-more indicators schedule the animation clock",[&]{Driver driver(root);driver.load(counter);check(!driver.runtime->get_snapshot().next_deadline_ms,"A static screen must not schedule animation ticks");
  auto effects=driver.load(R"({"schema_version":"0.1","id":"scroller","root":{"id":"root","kind":"container","layout":{"direction":"column","height":60,"overflow":"scroll"},"children":[{"id":"a","kind":"container","layout":{"height":50}},{"id":"b","kind":"container","layout":{"height":50}}]}})");
  const auto& frame=require_effect<Render>(effects).frame();bool more=false;for(const auto& node:frame.nodes)if(node.decoration&&node.id=="~more.root.bottom")more=true;check(more,"A hidden bottom must show the scroll-more indicator");
  auto deadline=driver.runtime->get_snapshot().next_deadline_ms;check(deadline&&*deadline==driver.now+100,"Animation deadline is one 10 fps frame interval after the last frame");
  check(!find_effect<Render>(driver.send(Tick{},50)),"A tick inside the frame interval must not render");check(find_effect<Render>(driver.send(Tick{},50)),"A tick at the frame interval must render");});
 test("viewport configuration commits across ordinary input and idle ticks",[&]{Driver driver(root);driver.load(counter);Viewport viewport;viewport.width=400;viewport.height=300;auto effects=driver.send(ViewportChanged{viewport});check(require_effect<Render>(effects).frame().viewport.width==400,"Viewport change not rendered");driver.send(Tick{});effects=driver.input(InputEvent::Kind::activate);check(require_effect<Render>(effects).frame().viewport.width==400,"Ordinary input lost committed viewport");auto before=driver.runtime->get_snapshot();viewport.width=-1;auto rejected=driver.runtime->dispatch(CoreEvent{driver.now+1,ViewportChanged{viewport}});check(!rejected.ok&&driver.runtime->get_snapshot().revision==before.revision,"Invalid viewport committed");effects=driver.input(InputEvent::Kind::activate);check(require_effect<Render>(effects).frame().viewport.width==400,"Rejected viewport changed later rendering");});
 std::cout<<"Native runtime transactions: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}
