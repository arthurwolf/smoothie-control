#include <iomanip>
#include <sstream>
#include "internal.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
Bytes bytes(const std::string& text){return {text.begin(),text.end()};}
std::string read(const std::string& path){std::ifstream stream(path);if(!stream)throw std::runtime_error("Missing theme");return {std::istreambuf_iterator<char>(stream),{}};}
template<class T>T require(Result<T> value){if(!value.ok)throw std::runtime_error(value.error.code);return std::move(value.value);}
struct Port:MeasurementPort {Result<TextMetrics> measure_text(const TextMeasureRequest& request)override{return Result<TextMetrics>::success({double(request.text.size()*8),16,12});}Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}};
JsonValue rect(const Rect& r){return Object{{"x",r.x},{"y",r.y},{"width",r.width},{"height",r.height}};}
JsonValue key(const RequestKey& k){return Array{double(k.session_id),double(k.request_id)};}
JsonValue project(const CoreEffect& effect){return std::visit([](const auto& e)->JsonValue{using E=std::decay_t<decltype(e)>;
 if constexpr(std::is_same_v<E,ReadContent>)return Object{{"kind","read_content"},{"path",e.path},{"revision",e.interface_id},{"key",key(e.key)}};
 else if constexpr(std::is_same_v<E,Render>){Array nodes;for(const auto& n:e.frame().nodes)nodes.emplace_back(Object{{"id",n.id},{"bounds",rect(n.bounds)},{"clip",rect(n.clip)},{"text",n.text?JsonValue(*n.text):JsonValue()},{"value",n.value.value_or(JsonValue())},{"enabled",n.interaction.enabled},{"focused",n.interaction.focused},{"unknown",n.interaction.unknown}});return Object{{"kind","render"},{"revision",double(e.frame().revision)},{"nodes",std::move(nodes)}};}
 else if constexpr(std::is_same_v<E,Cancel>)return Object{{"kind","cancel"},{"key",key(e.key)}};
 else if constexpr(std::is_same_v<E,RequestCompleted>)return Object{{"kind","request_completed"},{"key",key(e.key)},{"ok",e.result.ok},{"code",e.result.ok?JsonValue():JsonValue(e.result.error.code)}};
 else if constexpr(std::is_same_v<E,Diagnostic>)return Object{{"kind","diagnostic"},{"code",e.error.code}};
 else throw std::runtime_error("Unexpected trace effect");
 },effect);}
void json(std::ostream& out,const JsonValue& value){std::visit([&](const auto& item){using T=std::decay_t<decltype(item)>;if constexpr(std::is_same_v<T,std::nullptr_t>)out<<"null";else if constexpr(std::is_same_v<T,bool>)out<<(item?"true":"false");else if constexpr(std::is_same_v<T,double>)out<<std::setprecision(17)<<item;else if constexpr(std::is_same_v<T,std::string>){out<<'"';for(unsigned char c:item){switch(c){case '"':out<<"\\\"";break;case '\\':out<<"\\\\";break;case '\n':out<<"\\n";break;case '\r':out<<"\\r";break;case '\t':out<<"\\t";break;default:if(c<32)throw std::runtime_error("Unexpected control in trace");out<<char(c);}}out<<'"';}else if constexpr(std::is_same_v<T,Array>){out<<'[';bool first=true;for(const auto& child:item){if(!first)out<<',';first=false;json(out,child);}out<<']';}else{out<<'{';bool first=true;for(const auto& child:item){if(!first)out<<',';first=false;json(out,JsonValue(child.first));out<<':';json(out,child.second);}out<<'}';}},value.data);}
}
int run_trace(const std::string& root){Port port;RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;config.viewport.orientation=Viewport::Orientation::landscape;config.measurement_port=&port;config.theme=require(decode_theme(bytes(read(root+"/themes/light.yaml")),config.limits));config.limits.request_timeout_ms=5;config.capabilities={{"motion",true}};auto runtime=require(create_runtime(config));std::uint64_t time=0;Array trace;
 auto dispatch=[&](auto event,std::uint64_t elapsed=1){time+=elapsed;auto effects=require(runtime->dispatch(CoreEvent{time,event}));auto snapshot=runtime->get_snapshot();Array projected;for(const auto& effect:effects)projected.push_back(project(effect));trace.emplace_back(Object{{"session",double(snapshot.session_id)},{"revision",double(snapshot.revision)},{"screen",snapshot.screen_id?JsonValue(*snapshot.screen_id):JsonValue()},{"instance",snapshot.screen_instance_id?JsonValue(double(*snapshot.screen_instance_id)):JsonValue()},{"stack",double(snapshot.stack_depth)},{"pending",double(snapshot.pending_count)},{"shutdown",snapshot.shutdown},{"effects",std::move(projected)}});return effects;};
 auto reads=dispatch(CoreStart{"trace-revision","a.yaml"});auto first=std::get<ReadContent>(reads.front());
 const std::string a=R"({"schema_version":"0.1","id":"a","initial_focus":"button","state_defaults":{"count":1},"root":{"id":"root","kind":"container","children":[{"id":"value","kind":"value","bindings":{"value":"screen.count"}},{"id":"button","kind":"button","text":"Set","events":{"activate":[{"kind":"set_state","scope":"screen","key":"count","value":3}]}}]}})";
 dispatch(ContentLoaded{first.key,first.path,bytes(a)});InputEvent input;input.kind=InputEvent::Kind::activate;input.timestamp=time+1;dispatch(CoreInput{input});reads=dispatch(CoreNavigate{"b.yaml"});auto second=std::get<ReadContent>(reads.front());dispatch(ContentLoaded{second.key,second.path,bytes(R"({"schema_version":"0.1","id":"b","root":{"id":"root","kind":"container"}})")});input.kind=InputEvent::Kind::back;input.timestamp=time+1;dispatch(CoreInput{input});reads=dispatch(CoreNavigate{"r.yaml"});auto third=std::get<ReadContent>(reads.front());dispatch(ContentLoaded{third.key,third.path,bytes(R"JSON({"schema_version":"0.1","id":"r","initial_focus":"a","root":{"id":"root","kind":"container","layout":{"direction":"column"},"children":[{"id":"sc","kind":"container","layout":{"overflow":"scroll","height":60,"direction":"column"},"children":[{"id":"a","kind":"button","text":"a","layout":{"height":30}},{"id":"b","kind":"button","text":"b","layout":{"height":30}},{"id":"c","kind":"button","text":"c","layout":{"height":30}},{"id":"d","kind":"button","text":"d","layout":{"height":30}},{"id":"e","kind":"button","text":"e","layout":{"height":30}}]}]}})JSON")});
 for(auto kind:{InputEvent::Kind::focus_next,InputEvent::Kind::focus_next,InputEvent::Kind::focus_next,InputEvent::Kind::focus_previous}){input.kind=kind;input.timestamp=time+1;dispatch(CoreInput{input});}
 input.kind=InputEvent::Kind::scroll;input.source=InputEvent::Source::pointer;input.node_id="sc";input.dx=0;input.dy=60;input.timestamp=time+1;dispatch(CoreInput{input});
 input.kind=InputEvent::Kind::focus_next;input.timestamp=time+1;dispatch(CoreInput{input});
 input.kind=InputEvent::Kind::back;input.timestamp=time+1;dispatch(CoreInput{input});
 auto viewport=config.viewport;viewport.width=100;dispatch(ViewportChanged{viewport});dispatch(CoreNavigate{"timeout.yaml",Action::NavigationMode::replace,RequestKey{99,1}});dispatch(Tick{},5);dispatch(Shutdown{});dispatch(Shutdown{});json(std::cout,trace);std::cout<<'\n';return 0;
}
