#include <iomanip>
#include <sstream>
#include "internal.hpp"
#include "components.hpp"
#include "registry_json.hpp"
#include <cstdio>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
// Parity of the component-library features against the TypeScript reference: every contracts/fixtures/components/*.json
// is replayed through the native runtime and each RenderFrame, effect list and resolved theme must equal the stored result exactly
// (numbers bit-for-bit, key sets identical). Regenerate fixtures with `bun native/core/qualification/generate_component_fixtures.ts`.
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const std::string& message){if(!condition)throw std::runtime_error(message);}
Bytes bytes_of(const std::string& text){return {text.begin(),text.end()};}
std::string file_text(const std::string& path){std::ifstream input(path,std::ios::binary);check(bool(input),"Missing fixture "+path);return {std::istreambuf_iterator<char>(input),{}};}
template<class T>T require(Result<T> value,const std::string& where){if(!value.ok)throw std::runtime_error(where+": "+value.error.code+": "+value.error.message);return std::move(value.value);}
// The reference stub measures 8 px per UTF-16 code unit; count the same units in UTF-8 text.
std::size_t utf16_units(const std::string& text){std::size_t units=0;for(unsigned char c:text){if((c&0xC0)==0x80)continue;units+=c>=0xF0?2:1;}return units;}
struct Port:MeasurementPort {bool wrapping_cells=false;Result<TextMetrics> measure_text(const TextMeasureRequest& request)override{const double natural=double(utf16_units(request.text)*8);const bool wraps=wrapping_cells&&request.wrap&&(*request.wrap=="char"||*request.wrap=="word");return Result<TextMetrics>::success({wraps?std::min(natural,request.max_width):natural,wraps?std::max(1.0,std::ceil(natural/std::max(1.0,request.max_width)))*16:16,12});}Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}};

const Object& as_object(const JsonValue& value,const char* where){auto o=std::get_if<Object>(&value.data);check(o,std::string("Expected object at ")+where);return *o;}
const Array& as_array(const JsonValue& value,const char* where){auto a=std::get_if<Array>(&value.data);check(a,std::string("Expected array at ")+where);return *a;}
const JsonValue* find(const Object& o,const char* key){auto it=o.find(key);return it==o.end()?nullptr:&it->second;}
const JsonValue& need(const Object& o,const char* key){auto v=find(o,key);check(v,std::string("Missing fixture field ")+key);return *v;}
double number_of(const JsonValue& v){auto n=std::get_if<double>(&v.data);check(n,"Expected number");return *n;}
double number_or(const Object& o,const char* key,double fallback){auto v=find(o,key);return v?number_of(*v):fallback;}
std::string text_of(const JsonValue& v){auto s=std::get_if<std::string>(&v.data);check(s,"Expected string");return *s;}
bool bool_or(const Object& o,const char* key,bool fallback){auto v=find(o,key);if(!v)return fallback;auto b=std::get_if<bool>(&v->data);check(b,"Expected boolean");return *b;}

// JSON text of a value, used to feed the screen document to the decoder.
void write_json(std::ostream& out,const JsonValue& value){std::visit([&](const auto& item){using T=std::decay_t<decltype(item)>;
 if constexpr(std::is_same_v<T,std::nullptr_t>)out<<"null";else if constexpr(std::is_same_v<T,bool>)out<<(item?"true":"false");else if constexpr(std::is_same_v<T,double>)out<<std::setprecision(17)<<item;
 else if constexpr(std::is_same_v<T,std::string>){out<<'"';for(unsigned char c:item){switch(c){case '"':out<<"\\\"";break;case '\\':out<<"\\\\";break;case '\n':out<<"\\n";break;case '\r':out<<"\\r";break;case '\t':out<<"\\t";break;default:if(c<32){char buffer[8];std::snprintf(buffer,sizeof buffer,"\\u%04x",c);out<<buffer;}else out<<char(c);}}out<<'"';}
 else if constexpr(std::is_same_v<T,Array>){out<<'[';bool first=true;for(const auto& child:item){if(!first)out<<',';first=false;write_json(out,child);}out<<']';}
 else{out<<'{';bool first=true;for(const auto& child:item){if(!first)out<<',';first=false;write_json(out,JsonValue(child.first));out<<':';write_json(out,child.second);}out<<'}';}},value.data);}
std::string json_text(const JsonValue& value){std::ostringstream out;write_json(out,value);return out.str();}

// First difference between expected and actual, as a JSON path; numbers compare exactly.
bool same(const JsonValue& expected,const JsonValue& actual,const std::string& path,std::string& where){
 auto differ=[&](const std::string& why){where=path+": "+why;return false;};
 if(expected.data.index()!=actual.data.index())return differ("type differs, expected "+json_text(expected).substr(0,80)+" actual "+json_text(actual).substr(0,80));
 if(auto n=std::get_if<double>(&expected.data)){if(*n!=std::get<double>(actual.data))return differ("expected "+json_text(expected)+" actual "+json_text(actual));return true;}
 if(auto s=std::get_if<std::string>(&expected.data)){if(*s!=std::get<std::string>(actual.data))return differ("expected \""+*s+"\" actual \""+std::get<std::string>(actual.data)+"\"");return true;}
 if(auto b=std::get_if<bool>(&expected.data)){if(*b!=std::get<bool>(actual.data))return differ("boolean differs");return true;}
 if(auto a=std::get_if<Array>(&expected.data)){const auto& other=std::get<Array>(actual.data);if(a->size()!=other.size())return differ("array length expected "+std::to_string(a->size())+" actual "+std::to_string(other.size()));
  for(std::size_t i=0;i<a->size();i++)if(!same((*a)[i],other[i],path+"["+std::to_string(i)+"]",where))return false;return true;}
 if(auto o=std::get_if<Object>(&expected.data)){const auto& other=std::get<Object>(actual.data);
  for(const auto& entry:*o){auto it=other.find(entry.first);if(it==other.end())return differ("missing key "+entry.first);if(!same(entry.second,it->second,path+"."+entry.first,where))return false;}
  for(const auto& entry:other)if(!o->count(entry.first))return differ("unexpected key "+entry.first+" = "+json_text(entry.second).substr(0,80));return true;}
 return true;}

// ---- projections of native values to the fixture JSON shape ----
JsonValue rect_json(const Rect& r){return Object{{"x",r.x},{"y",r.y},{"width",r.width},{"height",r.height}};}
const char* kind_name(PrimitiveKind kind){switch(kind){case PrimitiveKind::container:return "container";case PrimitiveKind::text:return "text";case PrimitiveKind::image:return "image";case PrimitiveKind::icon:return "icon";case PrimitiveKind::button:return "button";case PrimitiveKind::value:return "value";case PrimitiveKind::progress:return "progress";case PrimitiveKind::toggle:return "toggle";case PrimitiveKind::number_input:return "number_input";case PrimitiveKind::text_input:return "text_input";case PrimitiveKind::list:return "list";case PrimitiveKind::canvas:return "canvas";case PrimitiveKind::svg:return "svg";}return "container";}
JsonValue points_json(const std::vector<Point>& points){Array out;for(const auto& p:points)out.emplace_back(Object{{"x",p.x},{"y",p.y}});return out;}
JsonValue draw_json(const DrawPrimitive& p){
 using K=DrawPrimitive::Kind;Object o;
 auto set_text=[&](const char* key,const std::string& value){if(!value.empty())o[key]=value;};
 switch(p.kind){
  case K::rect:o["kind"]="rect";o["x"]=p.x;o["y"]=p.y;o["width"]=p.width;o["height"]=p.height;o["color"]=p.color;break;
  case K::rounded_rect:o["kind"]="rounded_rect";o["x"]=p.x;o["y"]=p.y;o["width"]=p.width;o["height"]=p.height;o["radius"]=p.radius;o["color"]=p.color;break;
  case K::line:o["kind"]="line";o["points"]=points_json(p.points);o["color"]=p.color;o["width"]=p.width;break;
  case K::polyline:o["kind"]="polyline";o["points"]=points_json(p.points);o["color"]=p.color;o["width"]=p.width;if(p.closed)o["closed"]=true;break;
  case K::circle:o["kind"]="circle";o["x"]=p.x;o["y"]=p.y;o["radius"]=p.radius;o["color"]=p.color;break;
  case K::arc:o["kind"]="arc";o["x"]=p.x;o["y"]=p.y;o["radius"]=p.radius;o["color"]=p.color;o["start_angle"]=p.start_angle;o["end_angle"]=p.end_angle;break;
  case K::text:o["kind"]="text";o["x"]=p.x;o["y"]=p.y;o["text"]=p.text;o["color"]=p.color;set_text("text_role",p.text_role);set_text("anchor",p.anchor);set_text("baseline",p.baseline);break;
  case K::image:o["kind"]="image";o["x"]=p.x;o["y"]=p.y;o["width"]=p.width;o["height"]=p.height;o["asset"]=p.asset;break;
  case K::ring:o["kind"]="ring";o["x"]=p.x;o["y"]=p.y;o["radius"]=p.radius;o["thickness"]=p.thickness;o["color"]=p.color;if(p.has_angles){o["start_angle"]=p.start_angle;o["end_angle"]=p.end_angle;}break;
  case K::ellipse:o["kind"]="ellipse";o["x"]=p.x;o["y"]=p.y;o["rx"]=p.rx;o["ry"]=p.ry;o["color"]=p.color;break;
  case K::triangle:o["kind"]="triangle";o["points"]=points_json(p.points);o["color"]=p.color;break;
  case K::gradient_rect:o["kind"]="gradient_rect";o["x"]=p.x;o["y"]=p.y;o["width"]=p.width;o["height"]=p.height;o["from"]=p.from;o["to"]=p.to;o["direction"]=p.direction;break;}
 return o;}
JsonValue node_json(const RenderNode& n){
 Object o;o["id"]=n.id;o["kind"]=std::string(kind_name(n.kind));o["bounds"]=rect_json(n.bounds);o["clip"]=rect_json(n.clip);
 Object style;auto s=[&](const char* key,const std::optional<std::string>& v){if(v)style[key]=*v;};auto d=[&](const char* key,const std::optional<double>& v){if(v)style[key]=*v;};
 s("foreground",n.style.foreground);s("background",n.style.background);s("border_color",n.style.border_color);s("text_role",n.style.text_role);d("border_width",n.style.border_width);d("radius",n.style.radius);d("opacity",n.style.opacity);o["style"]=style;
 if(n.text)o["text"]=*n.text;if(n.value)o["value"]=*n.value;if(n.asset)o["asset"]=Object{{"interface_id",n.asset->interface_id},{"path",n.asset->path}};
 if(n.text_wrap)o["text_wrap"]=*n.text_wrap;if(n.text_max_lines)o["text_max_lines"]=double(*n.text_max_lines);if(n.text_overflow)o["text_overflow"]=*n.text_overflow;if(n.text_align)o["text_align"]=*n.text_align;
 if(!n.draw.empty()||n.kind==PrimitiveKind::canvas||n.kind==PrimitiveKind::svg){Array draw;for(const auto& p:n.draw)draw.push_back(draw_json(p));o["draw"]=draw;}
 Object interaction{{"enabled",n.interaction.enabled},{"unknown",n.interaction.unknown},{"focused",n.interaction.focused},{"pressed",n.interaction.pressed},{"busy",n.interaction.busy}};
 if(n.interaction.disabled_reason)interaction["disabled_reason"]=*n.interaction.disabled_reason;if(n.interaction.error_reason)interaction["error_reason"]=*n.interaction.error_reason;o["interaction"]=interaction;
 Object a11y;if(n.a11y.label)a11y["label"]=*n.a11y.label;if(n.a11y.description)a11y["description"]=*n.a11y.description;if(n.a11y.role)a11y["role"]=*n.a11y.role;o["a11y"]=a11y;
 if(n.kind==PrimitiveKind::list||!n.list_keys.empty()){Array keys;for(const auto& k:n.list_keys)keys.emplace_back(k);o["list_keys"]=keys;}
 if(n.kind==PrimitiveKind::list||!n.list_items.empty()){Array items;for(const auto& item:n.list_items){Object entry{{"key",item.key},{"text",item.text}};if(item.value)entry["value"]=*item.value;items.emplace_back(entry);}o["list_items"]=items;}
 if(n.selected_key)o["selected_key"]=*n.selected_key;if(n.placeholder)o["placeholder"]=*n.placeholder;
 if(n.min)o["min"]=*n.min;if(n.max)o["max"]=*n.max;if(n.step)o["step"]=*n.step;if(n.max_length)o["max_length"]=double(*n.max_length);
 if(n.interactive)o["interactive"]=true;
 if(n.decoration)o["decoration"]=true;
 if(n.content_inset_right>0)o["content_inset_right"]=n.content_inset_right;
 if(n.font_size>0)o["font_size"]=n.font_size;
 if(n.icon_stack)o["icon_stack"]=true;
 if(n.text_rotation)o["text_rotation"]=double(n.text_rotation);
 if(n.label_box)o["label_box"]=Object{{"x",n.label_box->x},{"y",n.label_box->y},{"width",n.label_box->width},{"height",n.label_box->height}};
 if(n.icon_box)o["icon_box"]=Object{{"x",n.icon_box->x},{"y",n.icon_box->y},{"width",n.icon_box->width},{"height",n.icon_box->height}};
 return o;}
JsonValue viewport_json(const Viewport& v){Object output{{"width",v.width},{"height",v.height},{"scale",v.scale},{"shape",std::string(v.shape==Viewport::Shape::round?"round":"rect")},{"density",v.density},{"orientation",std::string(v.orientation==Viewport::Orientation::landscape?"landscape":"portrait")},{"safe_insets",Object{{"top",v.safe_insets.top},{"right",v.safe_insets.right},{"bottom",v.safe_insets.bottom},{"left",v.safe_insets.left}}}};if(v.round_layout==Viewport::RoundLayout::safe_square)output["round_layout"]=Object{{"kind",std::string("safe_square")}};if(v.round_layout==Viewport::RoundLayout::fractal)output["round_layout"]=Object{{"kind",std::string("fractal")},{"depth",double(v.round_depth)}};return output;}
JsonValue frame_json(const RenderFrame& f){
 Array nodes;for(const auto& n:f.nodes)nodes.push_back(node_json(n));Array dirty;for(const auto& r:f.dirty_regions)dirty.push_back(rect_json(r));
 Object o{{"revision",double(f.revision)},{"viewport",viewport_json(f.viewport)},{"nodes",nodes},{"dirty_regions",dirty}};
 if(f.focus_id)o["focus_id"]=*f.focus_id;if(f.screen_instance_id)o["screen_instance_id"]=double(*f.screen_instance_id);if(f.plugin_session_id)o["plugin_session_id"]=double(*f.plugin_session_id);
 return o;}
JsonValue project_effect(const CoreEffect& effect){
 if(auto d=std::get_if<Diagnostic>(&effect))return Object{{"kind","diagnostic"},{"code",d->error.code},{"message",d->error.message}};
 if(auto m=std::get_if<MachineRequestEffect>(&effect))return Object{{"kind","machine_request"},{"intent",machine_intent_json(m->intent)}};
 return JsonValue();}
bool is_projected(const CoreEffect& effect){return std::holds_alternative<Diagnostic>(effect)||std::holds_alternative<MachineRequestEffect>(effect);}

// ---- fixture inputs ----
Viewport viewport_of(const Object& o){
 Viewport v;v.width=number_of(need(o,"width"));v.height=number_of(need(o,"height"));v.scale=number_or(o,"scale",1);v.density=number_or(o,"density",1);
 v.shape=text_of(need(o,"shape"))=="round"?Viewport::Shape::round:Viewport::Shape::rect;v.orientation=text_of(need(o,"orientation"))=="portrait"?Viewport::Orientation::portrait:Viewport::Orientation::landscape;
 if(auto round=find(o,"round_layout")){const auto& mode=as_object(*round,"round_layout");const auto kind=text_of(need(mode,"kind"));if(kind=="safe_square")v.round_layout=Viewport::RoundLayout::safe_square;if(kind=="fractal"){v.round_layout=Viewport::RoundLayout::fractal;v.round_depth=std::uint8_t(number_of(need(mode,"depth")));}}
 const auto& insets=as_object(need(o,"safe_insets"),"safe_insets");v.safe_insets={number_or(insets,"top",0),number_or(insets,"right",0),number_or(insets,"bottom",0),number_or(insets,"left",0)};return v;}
InputEvent event_of(const JsonValue& value){
 const auto& o=as_object(value,"event");InputEvent e;const std::string kind=text_of(need(o,"kind"));
 static const std::pair<const char*,InputEvent::Kind> kinds[]={{"pointer_down",InputEvent::Kind::pointer_down},{"pointer_move",InputEvent::Kind::pointer_move},{"pointer_up",InputEvent::Kind::pointer_up},{"pointer_cancel",InputEvent::Kind::pointer_cancel},{"focus_next",InputEvent::Kind::focus_next},{"focus_previous",InputEvent::Kind::focus_previous},{"activate",InputEvent::Kind::activate},{"back",InputEvent::Kind::back},{"adjust",InputEvent::Kind::adjust},{"key",InputEvent::Kind::key},{"text",InputEvent::Kind::text},{"composition_start",InputEvent::Kind::composition_start},{"composition_update",InputEvent::Kind::composition_update},{"composition_end",InputEvent::Kind::composition_end},{"joystick",InputEvent::Kind::joystick},{"focus",InputEvent::Kind::focus},{"select_item",InputEvent::Kind::select_item},{"scroll",InputEvent::Kind::scroll},{"focus_move",InputEvent::Kind::focus_move}};
 bool known=false;for(const auto& entry:kinds)if(kind==entry.first){e.kind=entry.second;known=true;}check(known,"Unknown input kind "+kind);
 static const std::pair<const char*,InputEvent::Source> sources[]={{"touch",InputEvent::Source::touch},{"pointer",InputEvent::Source::pointer},{"encoder",InputEvent::Source::encoder},{"button",InputEvent::Source::button},{"keyboard",InputEvent::Source::keyboard},{"joystick",InputEvent::Source::joystick},{"platform",InputEvent::Source::platform}};
 const std::string source=text_of(need(o,"source"));known=false;for(const auto& entry:sources)if(source==entry.first){e.source=entry.second;known=true;}check(known,"Unknown input source "+source);
 e.timestamp=std::uint64_t(number_of(need(o,"timestamp")));e.repeat=bool_or(o,"repeat",false);e.id=I32(number_or(o,"id",0));e.x=number_or(o,"x",0);e.y=number_or(o,"y",0);e.delta=number_or(o,"delta",0);
 if(auto v=find(o,"key"))e.key=text_of(*v);if(auto v=find(o,"text"))e.text=text_of(*v);e.pressed=bool_or(o,"pressed",false);
 if(auto v=find(o,"modifiers"))for(const auto& m:as_array(*v,"modifiers"))e.modifiers.push_back(text_of(m));
 if(auto v=find(o,"edit_mode"))e.edit_mode=text_of(*v)=="replace"?InputEvent::EditMode::replace:InputEvent::EditMode::append;
 if(auto v=find(o,"node_id"))e.node_id=text_of(*v);if(auto v=find(o,"item_key"))e.item_key=text_of(*v);e.dx=number_or(o,"dx",0);e.dy=number_or(o,"dy",0);
 if(e.kind==InputEvent::Kind::focus_move){static const std::pair<const char*,InputEvent::Direction> directions[]={{"up",InputEvent::Direction::up},{"down",InputEvent::Direction::down},{"left",InputEvent::Direction::left},{"right",InputEvent::Direction::right}};
  const std::string direction=text_of(need(o,"direction"));known=false;for(const auto& entry:directions)if(direction==entry.first){e.direction=entry.second;known=true;}check(known,"Unknown focus direction "+direction);}
 return e;}
/** Control scheme named in a fixture (controls-and-indicators-v0.1 section 2). */
ControlScheme scheme_of(const std::string& name){
 static const std::pair<const char*,ControlScheme> schemes[]={{"none",ControlScheme::none},{"encoder",ControlScheme::encoder},{"cross",ControlScheme::cross},{"two_button",ControlScheme::two_button}};
 for(const auto& entry:schemes){
  if(name==entry.first)return entry.second;
 }
 check(false,"Unknown control scheme "+name);
 return ControlScheme::none;}

// ---- machine_snapshot steps: the fixture JSON mirrors the TypeScript MachineSnapshot field for field ----
Measurement measurement_from(const JsonValue& raw){
 const auto& o=as_object(raw,"measurement");Measurement m;if(auto v=find(o,"value"))if(auto n=std::get_if<double>(&v->data))m.value=*n;
 m.unit=text_of(need(o,"unit"));m.observed_at=std::uint64_t(number_of(need(o,"observed_at")));const std::string validity=text_of(need(o,"validity"));
 m.validity=validity=="known"?Measurement::Validity::known:validity=="stale"?Measurement::Validity::stale:Measurement::Validity::unknown;return m;}
std::map<std::string,Measurement> measurements_from(const Object& o,const char* key){std::map<std::string,Measurement> out;if(auto v=find(o,key))for(const auto& [name,value]:as_object(*v,key))out[name]=measurement_from(value);return out;}
std::optional<Measurement> optional_measurement(const Object& o,const char* key){if(auto v=find(o,key))return measurement_from(*v);return std::nullopt;}
std::optional<std::string> optional_text(const Object& o,const char* key){if(auto v=find(o,key))return text_of(*v);return std::nullopt;}
std::map<std::string,std::string> texts_from(const Object& o,const char* key){std::map<std::string,std::string> out;if(auto v=find(o,key))for(const auto& [name,value]:as_object(*v,key))out[name]=text_of(value);return out;}
MachineSnapshot snapshot_from(const JsonValue& raw){
 const auto& o=as_object(raw,"snapshot");MachineSnapshot s;s.job_listing=std::nullopt;
 s.session_id=U32(number_of(need(o,"session_id")));const std::string connection=text_of(need(o,"connection_state"));
 using C=MachineSnapshot::ConnectionState;s.connection_state=connection=="connected"?C::connected:connection=="connecting"?C::connecting:connection=="closing"?C::closing:connection=="error"?C::error:C::disconnected;
 s.machine_state=text_of(need(o,"machine_state"));s.timestamp=std::uint64_t(number_of(need(o,"timestamp")));
 if(auto v=find(o,"capabilities"))for(const auto& [name,value]:as_object(*v,"capabilities")){auto b=std::get_if<bool>(&value.data);check(b,"capability boolean");s.capabilities[name]=*b;}
 s.axes=measurements_from(o,"axes");s.work_axes=measurements_from(o,"work_axes");s.machine_axes=measurements_from(o,"machine_axes");s.outputs=measurements_from(o,"outputs");s.temperatures=measurements_from(o,"temperatures");s.targets=measurements_from(o,"targets");
 s.homed=texts_from(o,"homed");s.endstops=texts_from(o,"endstops");
 const auto& job=as_object(need(o,"job"),"job");s.job.state=text_of(need(job,"state"));s.job.path=optional_text(job,"path");
 s.job.progress=optional_measurement(job,"progress");s.job.total=optional_measurement(job,"total");s.job.percent=optional_measurement(job,"percent");s.job.elapsed_s=optional_measurement(job,"elapsed_s");s.job.remaining_s=optional_measurement(job,"remaining_s");s.job.layer=optional_measurement(job,"layer");s.job.layer_count=optional_measurement(job,"layer_count");
 for(const auto& alarm:as_array(need(o,"alarms"),"alarms")){const auto& a=as_object(alarm,"alarm");s.alarms.push_back({text_of(need(a,"code")),text_of(need(a,"message"))});}
 if(auto v=find(o,"interface_profile")){const auto& p=as_object(*v,"interface_profile");auto& t=s.interface_profile;t.status=text_of(need(p,"status"));t.source=text_of(need(p,"source"));
  const std::pair<const char*,bool*> flags[]={{"printer",&t.printer},{"cnc",&t.cnc},{"laser",&t.laser},{"plotter",&t.plotter},{"lathe",&t.lathe},{"extruder",&t.extruder},{"heated_bed",&t.heated_bed},{"spindle",&t.spindle},{"probe",&t.probe},{"fan",&t.fan}};
  for(const auto& [key,target]:flags)*target=bool_or(p,key,false);
  const std::pair<const char*,std::string*> texts[]={{"hotend_output",&t.hotend_output},{"bed_output",&t.bed_output},{"fan_output",&t.fan_output},{"spindle_output",&t.spindle_output},{"hotend_unit",&t.hotend_unit},{"bed_unit",&t.bed_unit},{"fan_unit",&t.fan_unit},{"spindle_unit",&t.spindle_unit}};
  for(const auto& [key,target]:texts)if(auto text=optional_text(p,key))*target=*text;}
 if(auto v=find(o,"overrides")){const auto& g=as_object(*v,"overrides");MachineOverrides m;m.feed=optional_measurement(g,"feed");m.speed=optional_measurement(g,"speed");m.flow=optional_measurement(g,"flow");s.overrides=m;}
 if(auto v=find(o,"spindle")){MachineSpindle m;m.speed=optional_measurement(as_object(*v,"spindle"),"speed");s.spindle=m;}
 if(auto v=find(o,"laser")){MachineLaser m;m.power=optional_measurement(as_object(*v,"laser"),"power");s.laser=m;}
 s.tool=optional_measurement(o,"tool");s.work_offset=optional_measurement(o,"work_offset");s.probe=optional_text(o,"probe");s.door=optional_text(o,"door");s.coolant=optional_text(o,"coolant");s.light=optional_text(o,"light");
 if(auto v=find(o,"sd_present")){auto b=std::get_if<bool>(&v->data);s.sd_present=b?std::optional<bool>(*b):std::optional<bool>();}
 if(auto v=find(o,"power")){const auto& g=as_object(*v,"power");MachinePower m;m.state=text_of(need(g,"state"));m.voltage=optional_measurement(g,"voltage");m.current=optional_measurement(g,"current");s.power=m;}
 if(auto v=find(o,"network")){const auto& g=as_object(*v,"network");MachineNetwork m;if(auto c=find(g,"connected"))if(auto b=std::get_if<bool>(&c->data))m.connected=*b;m.ssid=optional_text(g,"ssid");m.ip=optional_text(g,"ip");m.rssi=optional_measurement(g,"rssi");s.network=m;}
 if(auto v=find(o,"fans")){std::vector<MachineFan> fans;for(const auto& raw_fan:as_array(*v,"fans")){const auto& g=as_object(raw_fan,"fan");MachineFan f;f.id=text_of(need(g,"id"));f.percent=measurement_from(need(g,"percent"));if(auto rpm=optional_measurement(g,"rpm"))f.rpm=*rpm;fans.push_back(f);}s.fans=std::move(fans);}
 return s;}

/** Runs one rendering fixture; returns an empty string on success or the first difference. */
std::string run_fixture(const Object& fixture,const Limits& limits){
 const std::string name=text_of(need(fixture,"name"));
 const std::string pinned=text_of(need(fixture,"registry_sha256"));
 if(pinned!=generated_component_registry_sha256())return "registry sha256 differs from the compiled registry (fixture "+pinned+", native "+std::string(generated_component_registry_sha256())+"); regenerate fixtures with bun native/core/qualification/generate_component_fixtures.ts";
 // Theme: validate the base, fold every layer through resolve_theme, compare with the reference result.
 ThemeTokens theme=require(validate_theme(need(fixture,"theme"),limits),name+" theme");
 for(const auto& layer:as_array(need(fixture,"theme_layers"),"theme_layers")){
  ThemeResolutionConfig config;config.base=theme;config.package_theme=require(validate_theme(layer,limits),name+" theme layer");config.limits=limits;
  auto resolved=resolve_theme(config);if(!resolved.diagnostics.empty())return "theme layer produced diagnostic "+resolved.diagnostics.front().message;theme=resolved.tokens;}
 {std::string where;if(!same(need(fixture,"expected_theme"),theme_json(theme),"theme",where))return where;}
 Port port;if(auto measurement=find(fixture,"measurement"))port.wrapping_cells=text_of(*measurement)=="wrapped_cells";RuntimeConfig config;config.limits=limits;config.viewport=viewport_of(as_object(need(fixture,"viewport"),"viewport"));config.theme=theme;config.measurement_port=&port;config.capabilities={{"motion",true}};config.registry=&generated_component_registry();if(auto controls=find(fixture,"controls"))config.controls=scheme_of(text_of(*controls));
 auto runtime=require(create_runtime(config),name+" runtime");
 const JsonValue& screen=need(fixture,"screen");
 auto start=require(runtime->dispatch(CoreEvent{1,CoreStart{"fixture-revision",text_of(need(as_object(screen,"screen"),"id"))+".yaml"}}),name+" start");
 const ReadContent* read=nullptr;for(const auto& effect:start)if(auto r=std::get_if<ReadContent>(&effect)){read=r;break;}
 if(!read)return "start did not request the screen";
 const auto& steps=as_array(need(fixture,"steps"),"steps");
 for(std::size_t index=0;index<steps.size();index++){
  const auto& step=as_object(steps[index],"step");const std::string label=text_of(need(step,"label"));const std::string at="steps["+std::to_string(index)+"] ("+label+")";
  const auto& expected=as_object(need(step,"expected"),"expected");
  std::vector<CoreEffect> effects;
  if(index==0){effects=require(runtime->dispatch(CoreEvent{2,ContentLoaded{read->key,read->path,bytes_of(json_text(screen))}}),name+" load");}
  else for(const auto& raw:as_array(need(step,"events"),"events")){
   // Core events other than input are recorded by kind at their own clock time; everything else is a normalized input event.
   const auto& fields=as_object(raw,"event");const std::string kind=text_of(need(fields,"kind"));
   const std::uint64_t at_ms=std::uint64_t(number_of(need(fields,"timestamp")));
   Result<std::vector<CoreEffect>> dispatched=kind=="tick"?runtime->dispatch(CoreEvent{at_ms,Tick{}}):kind=="machine_snapshot"?runtime->dispatch(CoreEvent{at_ms,CoreMachineSnapshot{snapshot_from(need(fields,"snapshot"))}}):kind=="controls_changed"?runtime->dispatch(CoreEvent{at_ms,ControlsChanged{scheme_of(text_of(need(fields,"scheme")))}}):[&]{auto event=event_of(raw);return runtime->dispatch(CoreEvent{event.timestamp,CoreInput{event}});}();
   auto produced=require(std::move(dispatched),name+" "+kind);for(auto& effect:produced)effects.push_back(std::move(effect));}
  const RenderFrame* frame=nullptr;Array projected;for(const auto& effect:effects){if(auto render=std::get_if<Render>(&effect))frame=&render->frame();else if(is_projected(effect))projected.push_back(project_effect(effect));}
  std::string where;const JsonValue& frame_expected=need(expected,"frame");
  if(std::holds_alternative<std::nullptr_t>(frame_expected.data)){if(frame)return at+": unexpected render frame";}
  else{if(!frame)return at+": expected a render frame, none produced ("+json_text(JsonValue(projected)).substr(0,160)+")";if(!same(frame_expected,frame_json(*frame),at+".frame",where))return where;}
  if(!same(need(expected,"effects"),JsonValue(projected),at+".effects",where))return where;}
 return "";}

/** expander-errors.json: invalid library usages fail with the reference code, message and content pointer. */
std::string run_error_fixture(const Object& fixture,const Limits& limits){
 if(text_of(need(fixture,"registry_sha256"))!=generated_component_registry_sha256())return "registry sha256 differs from the compiled registry; regenerate fixtures with bun native/core/qualification/generate_component_fixtures.ts";
 for(const auto& raw:as_array(need(fixture,"cases"),"cases")){
  const auto& c=as_object(raw,"case");const std::string name=text_of(need(c,"name"));const auto& expected=as_object(need(c,"error"),"error");
  auto decoded=decode_screen_value(need(c,"screen"),limits,&generated_component_registry());
  if(decoded.ok)return name+": decoding unexpectedly succeeded";
  Object actual{{"code",decoded.error.code},{"message",decoded.error.message}};auto pointer=decoded.error.details.find("content_pointer");actual["content_pointer"]=pointer==decoded.error.details.end()?JsonValue():pointer->second;
  std::string where;if(!same(JsonValue(expected),JsonValue(actual),name,where))return where;}
 return "";}

// ---- Wave 6 expander additions against a synthetic registry (mirrors packages/core/src/test/076-wave6-expander.test.ts) ----
struct MapRegistry:ComponentRegistry{
 std::map<std::string,std::string> kinds;
 bool contains(std::string_view kind)const override{return kinds.count(std::string(kind))>0;}
 ComponentLookup lookup(std::string_view kind)const override{auto it=kinds.find(std::string(kind));return it==kinds.end()?ComponentLookup{}:component_from_json_text(kind,it->second);}
 std::size_t count()const override{return kinds.size();}};
MapRegistry wave6_registry(){
 MapRegistry r;
 r.kinds["bars"]=R"({"kind":"bars","props":{"n":{"type":"integer","default":3},"step":{"type":"integer","default":10}},"expand":{"kind":"container","part":"root","children":[{"for":{"count":"{{n}}","as":"i"},"kind":"text","part":"bar","text":"{{= i * step + 1}}"}]}})";
 r.kinds["flagged"]=R"({"kind":"flagged","props":{"items":{"type":"list<string>","max_items":8,"default":["a","b","c"]}},"expand":{"kind":"container","part":"root","children":[{"for":{"each":"items","as":"x"},"kind":"text","part":"item","text":"{{x}}:{{x.index}}:{{x.first}}:{{x.last}}:{{x.count}}"}]}})";
 r.kinds["math"]=R"({"kind":"math","props":{"w":{"type":"integer","default":7}},"expand":{"kind":"container","part":"root","layout":{"width":"{{= w * 2 + 1}}","height":"{{= min(w, 3) + max(1, 2) + abs(0 - 4) + floor(2.5) + ceil(2.5) + round(2.5) + clamp(99, 0, 5)}}"},"children":[{"kind":"text","part":"t","text":"{{= if(w > 5, 'big', 'small')}}"},{"kind":"text","part":"u","text":"{{= 'n=' + w}}"}]}})";
 r.kinds["tick"]=R"({"kind":"tick","props":{},"state":{"open":{"scope":"screen","default":false},"count":{"scope":"session","default":4},"own":{"scope":"screen","per_item":true,"default":1}},"expand":{"kind":"container","part":"root","children":[{"kind":"text","part":"a","text":"x","bindings":{"text":"{{state.open}}"}},{"for":{"count":2,"as":"j"},"kind":"text","part":"cell","text":"{{state.own.key}}","bindings":{"text":"{{state.own}}"}}]}})";
 r.kinds["gate"]=R"({"kind":"gate","props":{},"events":{"go":{}},"expand":{"kind":"container","part":"root","children":[{"kind":"button","part":"b","text":"go","events":{"activate":[{"emit":"go","if":"screen.armed == true"},{"kind":"back","if":"screen.other == 1"}]}}]}})";
 r.kinds["named"]=R"({"kind":"named","props":{"key":{"type":"state_key"}},"state":{"v":{"scope":"screen","key":"{{key|auto}}","default":9}},"expand":{"kind":"text","part":"root","text":"x","bindings":{"text":"{{state.v}}"}}})";
 r.kinds["fat"]=R"({"kind":"fat","props":{"rows":{"type":"integer","default":40}},"expand":{"kind":"container","part":"root","children":[{"for":{"count":"{{rows}}","as":"r"},"kind":"text","part":"row","text":"r"}]}})";
 return r;}
MapRegistry fold_registry(const std::string& expr){MapRegistry r;r.kinds["z"]=R"({"kind":"z","props":{},"expand":{"kind":"text","part":"root","text":"{{= )"+expr+R"(}}"}})";return r;}
Result<ScreenDefinition> decode_children(const std::string& children,const MapRegistry& registry,const Limits& limits,const std::string& extra=""){
 auto parsed=require(parse_json_text(R"({"schema_version":"0.1","id":"w",)"+extra+R"("root":{"id":"root","kind":"container","children":[)"+children+"]}}"),"wave6 screen");
 return decode_screen_value(parsed,limits,&registry);}
const NodeDefinition* find_node(const NodeDefinition& node,const std::string& id){if(node.id==id)return &node;for(const auto& child:node.children)if(auto found=find_node(child,id))return found;return nullptr;}
void collect_texts(const NodeDefinition& node,std::vector<std::string>& out){if(node.kind==PrimitiveKind::text&&node.text)out.push_back(*node.text);for(const auto& child:node.children)collect_texts(child,out);}
std::vector<std::string> texts_of(const ScreenDefinition& screen,const std::string& id){std::vector<std::string> out;auto node=find_node(screen.root,id);check(node,"Missing node "+id);collect_texts(*node,out);return out;}
std::string join_list(const std::vector<std::string>& v){std::string out;for(const auto& s:v)out+=(out.empty()?"":"|")+s;return out;}
ScreenDefinition decode_ok(const std::string& children,const MapRegistry& registry,const Limits& limits,const std::string& extra=""){auto r=decode_children(children,registry,limits,extra);if(!r.ok)throw std::runtime_error(r.error.code+": "+r.error.message);return std::move(r.value);}
std::string run_wave6_expander_checks(){
 const Limits limits;const MapRegistry registry=wave6_registry();
 {
  const auto screen=require(parse_json_text(R"({
   "schema_version":"0.1","id":"observations","state_defaults":{"stale":false},
   "root":{"id":"root","kind":"container","children":[
    {"id":"position_stale","kind":"banner","text":"Position is stale",
     "a11y":{"label":"Position is stale"},"visible_when":"screen.stale"}
   ]}})"),"axis warning fixture");
  const auto decoded=require(decode_screen_value(screen,limits,&generated_component_registry()),"axis warning");
  const auto* warning=find_node(decoded.root,"position_stale");
  check(warning && warning->visible_when=="screen.stale","short display lost its stale condition");
  const auto& visible=warning->bindings.at("visible");
  check(visible.find("screen.stale")!=std::string::npos && visible.find("dismissed")!=std::string::npos &&
        visible.find("&&")!=std::string::npos,"banner must require stale position and no dismissal");
 }
 auto expect=[](bool condition,const std::string& what)->std::string{return condition?"":"wave6 expander: "+what;};
 std::string problem;
 {auto s=decode_ok(R"({"id":"b","kind":"bars","n":4})",registry,limits);problem=expect(join_list(texts_of(s,"b"))=="1|11|21|31","count loop texts "+join_list(texts_of(s,"b")));if(!problem.empty())return problem;}
 {auto s=decode_ok(R"({"id":"m","kind":"math","w":7})",registry,limits);auto m=find_node(s.root,"m");check(m,"math node");
  problem=expect(m->layout.width.kind==Length::Kind::fixed&&m->layout.width.value==15,"folded width");if(!problem.empty())return problem;
  problem=expect(m->layout.height.kind==Length::Kind::fixed&&m->layout.height.value==22,"folded height");if(!problem.empty())return problem;
  problem=expect(join_list(texts_of(s,"m"))=="big|n=7","folded texts "+join_list(texts_of(s,"m")));if(!problem.empty())return problem;}
 {auto s=decode_ok(R"({"id":"b","kind":"bars","n":0})",registry,limits);problem=expect(texts_of(s,"b").empty(),"zero count");if(!problem.empty())return problem;}
 for(const char* bad:{"-1","1.5","100000"}){auto r=decode_children(std::string(R"({"id":"b","kind":"bars","n":)")+bad+"}",registry,limits);problem=expect(!r.ok,std::string("count ")+bad+" must be rejected");if(!problem.empty())return problem;}
 struct Fold {const char* expr;bool ok;};
 for(const Fold& f:{Fold{"1 / 0",false},Fold{"5 % 0",false},Fold{"nope(1)",false},Fold{"1 +",false},Fold{"(1 + 2",false},Fold{"'a' < 1",false},Fold{"2 + 3 * 4",true}}){
  auto r=decode_children(R"({"id":"m","kind":"z"})",fold_registry(f.expr),limits);problem=expect(r.ok==f.ok,std::string("fold ")+f.expr);if(!problem.empty())return problem;}
 {auto deep=[](int n){return std::string(std::size_t(n),'(')+"1"+std::string(std::size_t(n),')');};
  problem=expect(decode_children(R"({"id":"m","kind":"z"})",fold_registry(deep(10)),limits).ok,"10 nested parentheses");if(!problem.empty())return problem;
  problem=expect(!decode_children(R"({"id":"m","kind":"z"})",fold_registry(deep(40)),limits).ok,"40 nested parentheses");if(!problem.empty())return problem;}
 {auto s=decode_ok(R"({"id":"f","kind":"flagged"})",registry,limits);problem=expect(join_list(texts_of(s,"f"))=="a:0:true:false:3|b:1:false:false:3|c:2:false:true:3","loop flags "+join_list(texts_of(s,"f")));if(!problem.empty())return problem;}
 {auto s=decode_ok(R"({"id":"t","kind":"tick"})",registry,limits);
  auto open=s.state_defaults.find("t.open");problem=expect(open!=s.state_defaults.end()&&open->second==JsonValue(false),"screen default");if(!problem.empty())return problem;
  auto count=s.session_defaults.find("t.count");problem=expect(count!=s.session_defaults.end()&&count->second==JsonValue(4.0),"session default");if(!problem.empty())return problem;
  std::vector<std::string> own;for(const auto& kv:s.state_defaults)if(kv.first.rfind("t.own.",0)==0)own.push_back(kv.first);
  problem=expect(join_list(own)=="t.own.0|t.own.1","per_item keys "+join_list(own));if(!problem.empty())return problem;}
 {auto s=decode_ok(R"({"id":"n","kind":"named","key":"mine"})",registry,limits);auto mine=s.state_defaults.find("mine");problem=expect(mine!=s.state_defaults.end()&&mine->second==JsonValue(9.0),"named key default");if(!problem.empty())return problem;
  auto auto_key=decode_ok(R"({"id":"n","kind":"named"})",registry,limits);auto v=auto_key.state_defaults.find("n.v");problem=expect(v!=auto_key.state_defaults.end()&&v->second==JsonValue(9.0),"automatic key default");if(!problem.empty())return problem;
  auto overridden=decode_ok(R"({"id":"n","kind":"named","key":"mine"})",registry,limits,R"("state_defaults":{"mine":1},)");auto o=overridden.state_defaults.find("mine");problem=expect(o!=overridden.state_defaults.end()&&o->second==JsonValue(1.0),"screen default overrides registry default");if(!problem.empty())return problem;}
 {auto s=decode_ok(R"({"id":"g","kind":"gate","events":{"go":[{"kind":"back"},{"kind":"back","if":"screen.z == 2"}]}})",registry,limits);auto b=find_node(s.root,"g.b");check(b,"gate button");
  auto activate=b->events.find("activate");check(activate!=b->events.end(),"activate actions");const auto& actions=activate->second;
  problem=expect(actions.size()==3,"spliced action count");if(!problem.empty())return problem;
  problem=expect(actions[0].condition==std::optional<std::string>("screen.armed == true"),"first condition");if(!problem.empty())return problem;
  problem=expect(actions[1].condition==std::optional<std::string>("(screen.armed == true) && (screen.z == 2)"),"combined condition");if(!problem.empty())return problem;
  problem=expect(actions[2].condition==std::optional<std::string>("screen.other == 1"),"template condition");if(!problem.empty())return problem;}
 {Limits small;small.max_expanded_nodes=50;auto r=decode_children(R"({"id":"a","kind":"fat","rows":40},{"id":"b","kind":"fat","rows":30})",registry,small);
  problem=expect(!r.ok&&r.error.code=="limit_exceeded","budget code");if(!problem.empty())return problem;
  problem=expect(r.error.message.find("b (fat)")!=std::string::npos&&r.error.message.find("a (fat) 41")!=std::string::npos,"budget message "+r.error.message);if(!problem.empty())return problem;}
 return "";}
}
int run_component_cases(const std::string& root){
 int failed=0,passed=0;Limits limits;
 try{
  std::vector<std::filesystem::path> files;for(const auto& entry:std::filesystem::directory_iterator(root+"/contracts/fixtures/components"))if(entry.path().extension()==".json")files.push_back(entry.path());
  std::sort(files.begin(),files.end());
  check(files.size()>=30,"Expected at least 30 component parity fixtures, found "+std::to_string(files.size()));
  for(const auto& path:files){
   std::string problem;
   try{auto parsed=require(parse_json_text(file_text(path.string())),path.filename().string());const auto& fixture=as_object(parsed,"fixture");
    problem=fixture.count("cases")?run_error_fixture(fixture,limits):run_fixture(fixture,limits);}
   catch(const std::exception& error){problem=error.what();}
   if(problem.empty())++passed;else{++failed;std::cerr<<"FAIL component fixture "<<path.filename().string()<<": "<<problem.substr(0,400)<<"\n";}}
 }catch(const std::exception& error){++failed;std::cerr<<"FAIL component fixtures: "<<error.what()<<"\n";}
 try{const std::string problem=run_wave6_expander_checks();if(problem.empty())++passed;else{++failed;std::cerr<<"FAIL "<<problem<<"\n";}}
 catch(const std::exception& error){++failed;std::cerr<<"FAIL wave6 expander: "<<error.what()<<"\n";}
 std::cout<<"Native component parity fixtures: "<<passed<<" passed, "<<failed<<" failed\n";return failed;}
