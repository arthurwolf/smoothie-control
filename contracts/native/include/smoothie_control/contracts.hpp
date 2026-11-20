#pragma once
#include <cstdint>
#include <smoothie_control/gestures.hpp>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <optional>
#include <memory>
#include <functional>
#include <array>
#include <string_view>

namespace smoothie_control {
using U32 = std::uint32_t;
using I32 = std::int32_t;
using Bytes = std::vector<std::uint8_t>;
struct JsonValue {
 using Array = std::vector<JsonValue>;
 using Object = std::map<std::string, JsonValue>;
 using Storage = std::variant<std::nullptr_t,bool,double,std::string,Array,Object>;
 Storage data = nullptr;
 JsonValue() = default;
 JsonValue(std::nullptr_t):data(nullptr){}
 JsonValue(bool v):data(v){}
 JsonValue(double v):data(v){}
 JsonValue(int v):data(double(v)){}
 JsonValue(const char* v):data(std::string(v)){}
 JsonValue(std::string v):data(std::move(v)){}
 JsonValue(Array v):data(std::move(v)){}
 JsonValue(Object v):data(std::move(v)){}
 bool operator==(const JsonValue& other) const {return data==other.data;}
 bool operator!=(const JsonValue& other) const {return !(*this==other);}
};
struct ScError {std::string code,message;bool retryable=false;std::optional<std::string> path;std::optional<U32> source_line,source_column;JsonValue::Object details;};
template<class T> struct Result {
 bool ok=false; T value{}; ScError error{};
 static Result success(T v) {Result r;r.ok=true;r.value=std::move(v);return r;}
 static Result failure(ScError e) {Result r;r.error=std::move(e);return r;}
};
template<> struct Result<void> {bool ok=false;ScError error{};static Result success(){Result r;r.ok=true;return r;}static Result failure(ScError e){Result r;r.error=std::move(e);return r;}};
inline ScError sc_error(std::string code,std::string message){ScError e;e.code=std::move(code);e.message=std::move(message);return e;}
struct RequestKey {U32 session_id=0,request_id=0;bool operator==(const RequestKey& o) const{return session_id==o.session_id&&request_id==o.request_id;}bool operator<(const RequestKey& o) const{return session_id<o.session_id||(session_id==o.session_id&&request_id<o.request_id);}};
enum class DeliveryState {not_sent,partially_sent,sent_unacknowledged,acknowledged,outcome_unknown};
struct Origin {enum class Service {core,plugin,platform};Service service=Service::core;U32 session_id=0;std::optional<U32> screen_instance_id;std::optional<std::string> node_id,plugin_id;};
struct HostGrantRef {U32 session_id=0;std::string token;};
struct Limits {
 std::size_t max_document_bytes=262144,max_depth=32,max_nodes=1024,max_mapping_properties=256,max_sequence_items=4096,max_string_bytes=16384,max_binding_depth=32,max_binding_operations=2048,max_navigation_depth=32,max_theme_depth=32,max_pending_effects=256,max_package_files=4096,max_package_bytes=67108864,max_asset_bytes=8388608,max_actions_per_dispatch=64,max_dialogs=8,max_draw_primitives=4096,max_dirty_regions=64,
  max_path_segments=512,max_repeat_count=512,max_group_depth=8,max_expanded_nodes=512,max_expansion_depth=4,max_svg_bytes=16384,max_draw_operations=262144,max_flattened_points=2048,
  /** Upper bound of the animation clock in frames per second (components-v0.1 section 10.1); scroll-more indicators request min(20, this). */max_animation_fps=10,
  /** Timers per screen instance (components-v0.1 section 10.1). */max_timers=8,
  /** Upper bound of `max_lines` on a text node (section 10.2). */max_text_lines=16;
 std::uint64_t request_timeout_ms=30000;
};
using ContentPath=std::string;
struct AssetReference {std::string interface_id;ContentPath path;};
/** Legacy declared-file record; kept only for the firmware prefetcher/screen-cache headers until compiled-screens plan Task 4.7 deletes them. */
struct FileRecord {ContentPath path;std::uint64_t byte_length=0;std::string sha256,media_type;};
/** Stable authored-content edit request. UI indices are never persisted as component identity. */
struct ScreenCustomization {enum class Kind{increment,reorder};struct Change{Kind kind=Kind::increment;double step=0;std::vector<std::string> ids;};std::string screen_id,node_id;std::optional<std::size_t> variant;Change change;};
struct ScreenCustomizationResult {Bytes bytes;bool changed=false;std::string target_pointer;};
/** interface_id: the interface now holding the edited screen (the same folder on a device; a new working revision in the browser until it stores folders). */
struct ScreenEditCommit {std::string interface_id;ContentPath path;Bytes bytes;bool changed=false;};
struct PluginDeclaration {std::string id;ContentPath wasm_path;std::vector<std::string> permissions;std::map<std::string,double> limits;};
/** Legacy manifest shape; the engine no longer decodes it. Kept only for firmware/main/accounting.hpp `accounting::manifest` (no callers); delete both together. */
struct PackageManifest {std::string schema_version="0.1",package_id,package_version;ContentPath entry_screen;std::vector<FileRecord> files;std::optional<ContentPath> theme;std::vector<std::string> required_capabilities;std::vector<PluginDeclaration> plugins;};
// package.yaml read as plain metadata (compiled-screens plan Task 1.4): no file inventory or hashes.
// A legacy `files:` list is accepted and ignored with one warning.
struct PackageMetadata {std::string schema_version="0.1",package_id,package_version;ContentPath entry_screen;std::optional<ContentPath> theme;/** Default frame (screen-frames plan section 3.1): a screen-shaped document with one outlet container. */std::optional<ContentPath> frame;std::vector<std::string> required_capabilities;std::vector<PluginDeclaration> plugins;std::vector<std::string> warnings;};
struct Insets {double top=0,right=0,bottom=0,left=0;};
struct Rect {double x=0,y=0,width=0,height=0;};
struct Viewport {enum class Shape{rect,round};double width=0,height=0,scale=1;Shape shape=Shape::rect;Insets safe_insets;double density=1;enum class Orientation{portrait,landscape};Orientation orientation=Orientation::portrait;
 /** Round displays flow content along exact circle chords by default; safe_square keeps the inscribed square; fractal flows rows around
  *  float-style squares packed into the circle's corners, `round_depth` (1-4) levels deep. */
 enum class RoundLayout{chord,safe_square,fractal};RoundLayout round_layout=RoundLayout::chord;std::uint8_t round_depth=1;};
struct Length {enum class Kind{automatic,fixed,percent};Kind kind=Kind::automatic;double value=0;static Length fixed(double v){return {Kind::fixed,v};}static Length percent(double v){return {Kind::percent,v};}};
/** Absolute-position inset: pixels or percent of the parent (components-v0.1 section 7). */
struct Inset {bool is_percent=false;double value=0;};
struct LayoutDefinition {enum class Direction{row,column};enum class Align{start,center,end,stretch};enum class Justify{start,center,end,space_between};Direction direction=Direction::column;Length width,height,basis;double grow=0,shrink=1,min_width=0,min_height=0;bool shrink_explicit=false;std::optional<double> max_width,max_height;/** Percent-of-parent bounds (components-v0.1 section 10.3); the plain min/max fields stay 0/absent when a percent is authored. */std::optional<double> min_width_percent,max_width_percent,min_height_percent,max_height_percent;Insets padding,margin;std::optional<double> aspect_ratio;double gap=0;Align align=Align::stretch;Justify justify=Justify::start;bool wrap=false;enum class Overflow{clip,scroll};Overflow overflow=Overflow::clip;bool outer_circle=false;std::optional<double> focus_order;enum class Position{relative,absolute};Position position=Position::relative;std::optional<Inset> top,right,bottom,left;double z=0;bool overlay=false;};
/** Pixel count or theme token name (components-v0.1 section 5). */
struct PartLength {bool is_token=false;double value=0;std::string token;bool operator==(const PartLength& o)const{return is_token==o.is_token&&value==o.value&&token==o.token;}};
struct PartStyle {std::optional<std::string> background,foreground,border_color,text_role;std::optional<PartLength> border_width,radius;std::optional<double> opacity;};
struct ThemePartStyle : PartStyle {std::map<std::string,PartStyle> variants;};
struct NodeStyle {std::optional<std::string> foreground,background,border_color,text_role;std::optional<double> border_width,radius,opacity;};
struct A11y {std::optional<std::string> label,description,disabled_reason,role;};
/** ternary: left=condition, right=then, third=otherwise. call: operation=function name, args. ident: operation=name. */
struct BindingExpression {enum class Kind{literal,lookup,unary,binary,format,ternary,call,ident,member};Kind kind=Kind::literal;JsonValue value;std::vector<std::string> path;std::string operation;std::shared_ptr<const BindingExpression> left,right,third;std::vector<std::shared_ptr<const BindingExpression>> args;std::optional<unsigned> precision;std::string unit,locale;};
struct DialogChoice {std::string id,label;};
struct DialogInput {enum class Kind{text,number};Kind kind=Kind::text;std::optional<std::size_t> max_length;std::optional<double> min,max;};
struct DialogDefinition {std::string id,text;std::vector<DialogChoice> choices;bool cancelable=false;std::optional<DialogInput> input;};
struct Tone {double frequency_hz=0,duration_ms=0;};
struct TransportConfig {enum class Kind{serial,http,websocket};Kind kind=Kind::serial;unsigned baud_rate=115200;std::optional<std::string> port_id;std::string base_url,url;};
struct TransportLimits {std::size_t max_receive_bytes=65536,max_write_bytes=65536,max_queue_depth=64,max_receive_work_per_turn=4096;std::uint64_t connect_timeout_ms=10000,read_timeout_ms=10000,write_timeout_ms=10000;std::optional<std::size_t> max_commands_per_request,max_response_bytes,max_listing_entries,max_telemetry_fields,max_effects,max_line_bytes,max_axes,max_outputs,max_errors;};
struct TransportResponse {unsigned status=0;std::map<std::string,std::string> headers;Bytes body;DeliveryState delivery_state=DeliveryState::outcome_unknown;};
struct MachineIntent {
 enum class Kind{connect,disconnect,refresh_status,query,home,jog,set_output,job_list,job_select,job_start,job_pause,job_resume,job_cancel,stop,console_command,set_override,set_babystep,set_z_offset,set_tool,set_work_offset};
 Kind kind=Kind::refresh_status;std::string query_kind,axis,output_id,unit,path,text;std::vector<std::string> axes,zero_axes;double delta=0,feed_rate=0,value=0,percent=0,tool=0,index=1;std::string target;bool zero_axes_present=false;
};
struct MachineRequest {RequestKey key;MachineIntent intent;Origin origin;HostGrantRef grant_ref;};
struct Measurement {std::optional<double> value;std::string unit;std::uint64_t observed_at=0;enum class Validity{known,unknown,stale};Validity validity=Validity::unknown;};
struct MachineJob {std::string state="unknown";std::optional<std::string> path;std::optional<Measurement> progress,total,percent,elapsed_s,remaining_s,layer,layer_count;};
struct MachineAlarm {std::string code,message;};
// Presentation discovery is independent from configured command authority.
struct MachineInterfaceProfile {
 std::string status="unknown",source;
 bool printer=false,cnc=false,laser=false,plotter=false,lathe=false,extruder=false,heated_bed=false,spindle=false,probe=false,fan=false;
 std::string hotend_output,bed_output,fan_output,spindle_output;
 std::string hotend_unit,bed_unit,fan_unit,spindle_unit;
};
inline JsonValue interface_profile_json(const MachineInterfaceProfile& p){return JsonValue::Object{{"status",p.status},{"source",p.source},{"printer",p.printer},{"cnc",p.cnc},{"laser",p.laser},{"plotter",p.plotter},{"lathe",p.lathe},{"extruder",p.extruder},{"heated_bed",p.heated_bed},{"spindle",p.spindle},{"probe",p.probe},{"fan",p.fan},{"hotend_output",p.hotend_output},{"bed_output",p.bed_output},{"fan_output",p.fan_output},{"spindle_output",p.spindle_output},{"hotend_unit",p.hotend_unit},{"bed_unit",p.bed_unit},{"fan_unit",p.fan_unit},{"spindle_unit",p.spindle_unit}};}
struct MachineOverrides {std::optional<Measurement> feed,speed,flow;};
struct MachineSpindle {std::optional<Measurement> speed;};
struct MachineLaser {std::optional<Measurement> power;};
struct MachinePower {std::string state="unknown";std::optional<Measurement> voltage,current;};
struct MachineNetwork {std::optional<bool> connected;std::optional<std::string> ssid,ip;std::optional<Measurement> rssi;};
struct MachineFan {std::string id;Measurement percent;std::optional<Measurement> rpm;};
struct MachineJobFile {std::string path,kind="unknown";bool selectable=false;};
struct MachineJobListing {std::vector<MachineJobFile> entries;bool complete=false;};
inline JsonValue job_listing_json(const MachineJobListing& listing){JsonValue::Array entries;for(const auto& entry:listing.entries)entries.emplace_back(JsonValue::Object{{"path",entry.path},{"kind",entry.kind},{"selectable",entry.selectable}});return JsonValue::Object{{"entries",std::move(entries)},{"complete",listing.complete}};}
struct MachineSnapshot {U32 session_id=0;enum class ConnectionState{disconnected,connecting,connected,closing,error};ConnectionState connection_state=ConnectionState::disconnected;std::string machine_state="unknown";std::uint64_t timestamp=0;std::map<std::string,bool> capabilities;std::map<std::string,Measurement> axes,outputs,temperatures,machine_axes,work_axes;std::map<std::string,std::string> homed,endstops;MachineJob job;std::vector<MachineAlarm> alarms;MachineInterfaceProfile interface_profile;std::optional<MachineJobListing> job_listing=MachineJobListing{};
 std::map<std::string,Measurement> targets;
 std::optional<MachineOverrides> overrides;std::optional<MachineSpindle> spindle;std::optional<MachineLaser> laser;
 std::optional<Measurement> tool,work_offset;std::optional<std::string> probe,door,coolant,light;
 std::optional<std::optional<bool>> sd_present;std::optional<MachinePower> power;std::optional<MachineNetwork> network;std::optional<std::vector<MachineFan>> fans;
};
struct AxisLimits {std::optional<double> min,max,max_feed_rate;};
struct OutputWrite {std::string on_code;std::optional<std::string> off_code;std::string parameter="S";};
struct OutputMapping {std::string id;enum class Kind{spindle,heater,fan};Kind kind=Kind::spindle;std::string unit;double min=0,max=0;OutputWrite write;bool readable=false;};
struct OverrideLimits {std::optional<double> min,max;};
struct MachineProfile {std::string id,family="smoothieware";enum class Generation{v1,v2,unknown};Generation firmware_generation=Generation::unknown;std::optional<std::string> firmware_version;TransportConfig transport;std::map<std::string,bool> capabilities;std::map<std::string,std::string> axis_map,units;std::map<std::string,AxisLimits> axis_limits;std::vector<OutputMapping> output_map;std::map<std::string,OverrideLimits> override_limits;};
struct AuthorizationDecision {bool allowed=false;std::optional<std::string> reason;std::optional<std::uint64_t> expires_at;};
class AuthorizationPort {public:virtual ~AuthorizationPort()=default;virtual Result<AuthorizationDecision> authorize(const HostGrantRef&,const Origin&,const MachineIntent&,std::uint64_t)=0;};
struct TelemetryPolicy {std::uint64_t stale_after_ms=3000,poll_interval_ms=1000;std::optional<std::uint64_t> idle_poll_interval_ms,running_poll_interval_ms;};
struct MachineConfig {MachineProfile profile;TransportLimits limits;TelemetryPolicy telemetry_policy;AuthorizationPort* authorization_port=nullptr;};
struct Action {
 enum class Kind{navigate,back,set_state,run_plugin,machine_request,play_sound,show_dialog,close_dialog,start_timer,cancel_timer,set_setting,gesture,invoke_entry};Kind kind=Kind::back;
 GestureAction gesture;
 ContentPath target;enum class NavigationMode{push,replace};NavigationMode mode=NavigationMode::push;enum class Scope{screen,session};Scope scope=Scope::screen;
 std::string key,plugin_id,entry,dialog_id;JsonValue value;std::optional<JsonValue> payload,result;std::optional<ContentPath> asset;std::optional<Tone> tone;MachineIntent intent;DialogDefinition dialog;
 std::optional<std::string> value_expr;std::map<std::string,std::string> expressions; // set_state value_expr / machine_request intent expressions (event scope)
 /** Event-time guard (`if`, components-v0.1 section 10.5): the action runs only when it evaluates to boolean true. */
 std::optional<std::string> condition;
 /** start_timer (key, delay_ms, repeat, then); cancel_timer uses key only (section 10.1). */
 double delay_ms=0;bool repeat=false;std::vector<Action> then;
};
struct ChangeTrigger {std::string id,watch;bool initial=false;std::vector<Action> then;};
enum class PrimitiveKind {container,text,image,icon,button,value,progress,toggle,number_input,text_input,list,canvas,svg};
struct Point {double x=0,y=0;};
/** Evaluated output primitive (components-v0.1 section 3). Angles are degrees, 0 = +x, clockwise. Kinds after `image` were appended to keep older ordinals stable.
 *  rect/rounded_rect: x y width height color [radius]. line/polyline: points color width [closed]. circle: x y radius color. arc: x y radius color start_angle end_angle.
 *  ring: x y radius thickness color [start_angle end_angle when has_angles]. ellipse: x y rx ry color. triangle: points[3] color. gradient_rect: x y width height from to direction.
 *  text: x y text color [text_role anchor baseline]. image: x y width height asset. Unused fields keep their defaults. */
struct DrawPrimitive {enum class Kind{rect,rounded_rect,line,polyline,circle,arc,text,image,ring,ellipse,triangle,gradient_rect};Kind kind=Kind::rect;double x=0,y=0,width=0,height=0,radius=0,start_angle=0,end_angle=0,thickness=0,rx=0,ry=0;std::string color,text,text_role;ContentPath asset;std::vector<Point> points;bool closed=false,has_angles=false;std::string anchor,baseline,from,to,direction;};
struct ListItem {std::string key,text;std::optional<JsonValue> value;};
/** Host-derived origin of a node generated from a library component; authored content cannot set it. */
struct ComponentOrigin {std::string kind,part;std::optional<std::string> variant;std::shared_ptr<const std::map<std::string,PartStyle>> parts;};
/** Copyable owning box for rarely set fields. Empty costs one pointer; reading an empty box sees a default `T`; `edit()` allocates on first write. */
template<class T> class OutOfLine {std::unique_ptr<T> p_;static const T& empty(){static const T value{};return value;}
 public:OutOfLine()=default;OutOfLine(const OutOfLine& o):p_(o.p_?std::make_unique<T>(*o.p_):nullptr){}OutOfLine(OutOfLine&&) noexcept=default;
 OutOfLine& operator=(const OutOfLine& o){if(this!=&o)p_=o.p_?std::make_unique<T>(*o.p_):nullptr;return *this;}OutOfLine& operator=(OutOfLine&&) noexcept=default;
 const T& operator*() const {return p_?*p_:empty();}const T* operator->() const {return &**this;}T& edit(){if(!p_)p_=std::make_unique<T>();return *p_;}bool allocated() const {return p_!=nullptr;}};
/** The out-of-line part of NodeDefinition. */
struct NodeWidget {/** Container only, frame documents only: the one place the composed screen appears. */bool outlet=false;std::optional<std::string> placeholder;std::optional<JsonValue> value;std::optional<double> min,max,step;std::optional<std::size_t> max_length;/** text_input only: masked draft and entry-screen key page (`text|ssid|password|hostname|number`). */std::optional<bool> secret;std::optional<std::string> charset;/** `animate: {fps}` (section 10.1). */std::optional<double> animate_fps;std::vector<ListItem> items;std::size_t window_start=0,window_size=32;std::optional<std::string> selected_key;std::shared_ptr<const JsonValue> draw;std::optional<std::array<double,4>> view_box;std::optional<std::string> fit;JsonValue::Object extensions;};
struct NodeDefinition {std::string id;PrimitiveKind kind=PrimitiveKind::container;LayoutDefinition layout;NodeStyle style;std::optional<std::string> visible_when,enabled_when;A11y a11y;std::map<std::string,std::string> bindings;std::map<std::string,std::vector<Action>> events;std::vector<ChangeTrigger> on_change;std::vector<NodeDefinition> children;std::optional<std::string> text;std::optional<ContentPath> asset;/** Text layout (section 10.2): wrap is normalized to none/word/char; absent keeps the legacy single measurement. */std::optional<std::string> text_wrap,overflow,text_align;std::optional<std::size_t> max_lines;std::shared_ptr<const ComponentOrigin> component;
 /** Fields only some kinds use (inputs, lists, canvases, animation, extensions), held out of line: a node that sets none costs one pointer. Read through `widget->`, write through `widget.edit()`. */
 OutOfLine<NodeWidget> widget;};
struct ScreenVariant {int priority=0;std::optional<double> min_width,max_width,min_height,max_height,density;std::optional<Viewport::Shape> shape;NodeDefinition root;std::optional<std::string> when;};
struct SourceLocation {std::string path;std::size_t byte_offset=0;U32 source_line=1,source_column=1;std::optional<std::size_t> end_byte_offset;std::optional<U32> end_line,end_column;};
struct ScreenDefinition {std::string schema_version="0.1",id;NodeDefinition root;std::optional<std::string> title;std::optional<ContentPath> theme;/** Frame path, or the literal "none" to opt out; absent selects the package frame. */std::optional<std::string> frame;std::vector<ScreenVariant> variants;std::optional<std::string> initial_focus;JsonValue::Object state_defaults,session_defaults;std::optional<double> animate_fps;std::vector<Action> on_enter,on_leave;std::vector<ChangeTrigger> on_change;JsonValue::Object extensions;std::map<std::string,SourceLocation> source_locations;};
struct TextToken {double size=16,weight=400,line_height=1.25;};
struct ThemeTokens {std::string schema_version="0.1",id;std::optional<ContentPath> extends;std::map<std::string,std::string> colors;std::map<std::string,TextToken> text;std::map<std::string,double> spacing,radii,borders,sizing;struct Focus{std::string color;double width=2;}focus;struct States{double disabled_opacity=0.5;std::string busy_label="Busy",error_label="Error";}states;struct Sound{bool enabled=false;double volume=0.5;}sound;std::map<std::string,std::map<std::string,ThemePartStyle>> components;std::map<std::string,std::vector<std::string>> ramps;};
struct InputEvent {enum class Kind{pointer_down,pointer_move,pointer_up,pointer_cancel,focus_next,focus_previous,activate,back,adjust,key,text,composition_start,composition_update,composition_end,joystick,focus,select_item,scroll,
 /** Spatial focus move of the cross control scheme (controls-and-indicators-v0.1 section 3); appended last so existing numeric kinds stay stable. */focus_move};Kind kind=Kind::activate;enum class Source{touch,pointer,encoder,button,keyboard,joystick,platform};Source source=Source::platform;std::uint64_t timestamp=0;bool repeat=false;I32 id=0;double x=0,y=0,delta=0;std::string key,text;bool pressed=false;std::vector<std::string> modifiers;enum class EditMode{append,replace};EditMode edit_mode=EditMode::append;std::string node_id,item_key;double dx=0,dy=0;enum class Direction{up,down,left,right};/** Used by focus_move only. */Direction direction=Direction::up;};
struct InteractionState {bool enabled=true,focused=false,pressed=false,busy=false,unknown=false;std::optional<std::string> disabled_reason,error_reason;};
struct RenderNode {std::string id;PrimitiveKind kind=PrimitiveKind::container;Rect bounds,clip;NodeStyle style;std::optional<std::string> text;std::optional<JsonValue> value;std::optional<AssetReference> asset;std::vector<DrawPrimitive> draw;InteractionState interaction;A11y a11y;std::vector<std::string> list_keys;std::vector<ListItem> list_items;std::optional<std::string> selected_key,placeholder;std::optional<double> min,max,step;std::optional<std::size_t> max_length;/** text_input only: render the draft masked; charset selects the host entry-screen key page when authored. */bool secret=false;std::optional<std::string> charset;/** Text layout the platform measured (section 10.2); present only when authored. A renderer breaks, clamps, ellipsizes and aligns exactly like its measurement port. */std::optional<std::string> text_wrap,text_overflow,text_align;std::optional<std::size_t> text_max_lines;bool interactive=false;/** Engine-generated key hint or scroll indicator canvas (controls-and-indicators-v0.1 section 1). */bool decoration=false;/** Right gutter kept free of text/icon while a control scheme is active (controls-and-indicators-v0.1 section 2.1); 0 = none. */double content_inset_right=0;};
struct RenderFrame {std::uint64_t revision=0;Viewport viewport;std::vector<RenderNode> nodes;std::vector<Rect> dirty_regions;std::optional<std::string> focus_id;std::optional<U32> screen_instance_id,plugin_session_id;std::optional<std::uint64_t> scene_revision;/** Shared, not copied: every frame of a screen points at the one resolved theme (a copy per frame exhausts small heaps). */std::shared_ptr<const ThemeTokens> theme_tokens;};
struct TextMeasureRequest {std::string text,text_role;double max_width=0;std::string theme_id;std::uint64_t generation=0;/** none/word/char; absent for legacy (non-wrapping) text. */std::optional<std::string> wrap;std::optional<std::size_t> max_lines;};
struct TextMetrics {double width=0,height=0,baseline=0;/** Optional: all lines the text needs at that width (before max_lines) and the line height. */std::optional<double> lines,line_height;};
struct AssetMetrics {double width=0,height=0;};
class MeasurementPort {public:virtual ~MeasurementPort()=default;virtual Result<TextMetrics> measure_text(const TextMeasureRequest&)=0;virtual Result<AssetMetrics> measure_asset(const AssetReference&)=0;};
class ClockPort {public:virtual ~ClockPort()=default;virtual std::uint64_t now_ms() const=0;};
struct PluginLimits {std::size_t max_module_bytes=524288,max_memory_pages=32,max_stack_bytes=32768,max_guest_calls=8,max_event_bytes=65536,max_queue_depth=32,max_handles=128,max_asset_bytes=1024,max_scene_nodes=256;std::uint64_t execution_timeout_ms=1000;};
struct PluginConfig {PluginLimits limits;std::map<std::string,bool> capability_policy;struct EngineOptions{bool allow_untrusted=false,hard_interrupt_available=false;}engine_options;};
struct PluginLoad {std::string plugin_id;AssetReference asset;std::vector<std::string> permissions;std::optional<std::string> manifest_digest,package_id;std::optional<std::uint64_t> byte_length;std::optional<bool> trusted;std::optional<std::string> delivery_mode;std::map<std::string,double> declared_limits;};
struct PluginStart {std::string plugin_id,entry;std::optional<JsonValue> payload;};
struct PluginInput {U32 session_id=0;std::variant<JsonValue,InputEvent> event;std::optional<std::uint64_t> scene_revision;};
struct PluginStop {std::string plugin_id;};struct PluginUnload {std::string plugin_id;};
struct PluginHostResponse {RequestKey key;Result<JsonValue> result;std::optional<Bytes> bytes;std::optional<bool> integrity_verified,trusted;std::optional<std::string> package_id,delivery_mode;std::optional<DeliveryState> delivery_state;};
using PluginRequest=std::variant<PluginLoad,PluginStart,PluginInput,PluginStop,PluginUnload,PluginHostResponse>;
// Semantic payload records; the guest adapter owns closed JSON decoding.
struct GuestScenePayload {ScreenDefinition screen;};
struct GuestNavigationPayload {Action action;}; // Only navigate/back are admitted.
struct GuestDialogOpenPayload {DialogDefinition dialog;};
struct GuestDialogClosePayload {std::string dialog_id;std::optional<JsonValue> result;};
struct GuestStateGetPayload {std::string key;};
struct GuestStateSetPayload {std::string key;JsonValue value;};
struct GuestMachinePayload {MachineIntent intent;};
struct GuestSoundPayload {std::variant<ContentPath,Tone> sound;};
struct GuestAssetPayload {ContentPath path;std::uint64_t offset=0;std::size_t length=0;enum class Encoding{bytes,utf8};Encoding encoding=Encoding::bytes;};
struct GuestFinishPayload {std::optional<JsonValue> result;};
using GuestPayload=std::variant<GuestScenePayload,GuestNavigationPayload,GuestDialogOpenPayload,GuestDialogClosePayload,GuestStateGetPayload,GuestStateSetPayload,GuestMachinePayload,GuestSoundPayload,GuestAssetPayload,GuestFinishPayload>;
struct GuestRequest {std::string operation;U32 request_id=0;JsonValue payload;};
struct PluginRequestEvent {RequestKey key;PluginRequest request;};
struct PluginGuestRequest {U32 session_id=0;GuestRequest request;};
struct PluginExecutionFinished {RequestKey key;Result<JsonValue> result;};
struct PluginExecutionTrapped {RequestKey key;ScError error;};
struct DeadlineExpired {RequestKey key;};struct Tick {};struct Shutdown {};
struct PluginEvent {std::uint64_t now_ms=0;std::variant<PluginRequestEvent,PluginGuestRequest,PluginExecutionFinished,PluginExecutionTrapped,DeadlineExpired,Tick,Shutdown> data;};
struct ReadPluginAsset {RequestKey key;AssetReference asset;std::size_t max_bytes=0;std::optional<std::size_t> offset;std::optional<std::string> encoding;};
struct ExecuteGuest {RequestKey key;U32 session_id=0;std::string entry;JsonValue payload;std::optional<Bytes> module_bytes;};
struct TerminateGuest {U32 session_id=0;std::string reason;};
struct SceneChanged {U32 session_id=0;ScreenDefinition screen;std::optional<RequestKey> key;std::optional<std::uint64_t> scene_revision;};
struct PluginCoreAction {RequestKey key;U32 session_id=0;Action action;};
struct PluginStateRequest {RequestKey key;U32 session_id=0;enum class Operation{get,set};Operation operation=Operation::get;std::string state_key;std::optional<JsonValue> value;};
struct MachineRequestEffect {RequestKey key;MachineIntent intent;Origin origin;};
struct PluginSoundRequest {RequestKey key;std::optional<AssetReference> asset;std::optional<Tone> tone;};
struct DialogRequest {RequestKey key;DialogDefinition dialog;};
struct RetireScope {U32 session_id=0;std::vector<RequestKey> pending_keys;std::vector<std::string> dialog_ids;};
struct RequestCompleted {RequestKey key;Result<JsonValue> result;};struct Diagnostic {ScError error;};
using PluginEffect=std::variant<ReadPluginAsset,ExecuteGuest,TerminateGuest,SceneChanged,PluginCoreAction,PluginStateRequest,MachineRequestEffect,PluginSoundRequest,DialogRequest,RetireScope,RequestCompleted,Diagnostic>;
struct MachineRequestEvent {MachineRequest request;};struct CancelRequest {RequestKey key;};struct TransportOpened {RequestKey key;};struct TransportData {RequestKey key;Bytes bytes;};
struct TransportWriteCompleted {RequestKey key;std::size_t accepted_bytes=0;DeliveryState delivery_state=DeliveryState::outcome_unknown;};
struct TransportResponseEvent {RequestKey key;TransportResponse response;};struct TransportClosed {RequestKey key;};struct TransportError {RequestKey key;ScError error;DeliveryState delivery_state=DeliveryState::outcome_unknown;};
// Host facts are validated atomically by the machine service; no transport ownership implied.
struct HostObservation {JsonValue observation;};
struct MachineEvent {std::uint64_t now_ms=0;std::variant<MachineRequestEvent,CancelRequest,HostObservation,TransportOpened,TransportData,TransportWriteCompleted,TransportResponseEvent,TransportClosed,TransportError,Tick,Shutdown> data;};
struct OpenTransport {RequestKey key;TransportConfig config;};struct WriteBytes {RequestKey key;Bytes bytes;};struct WebsocketSend {RequestKey key;Bytes bytes;};
struct HttpRequest {RequestKey key;std::string method,path;std::map<std::string,std::string> headers;Bytes body;};struct CloseTransport {RequestKey key;};
struct MachineRequestCompleted {RequestKey key;Result<JsonValue> result;DeliveryState delivery_state=DeliveryState::outcome_unknown;std::optional<std::string> acknowledged_meaning;};struct SnapshotChanged {MachineSnapshot snapshot;};
using MachineEffect=std::variant<OpenTransport,WriteBytes,HttpRequest,WebsocketSend,CloseTransport,MachineRequestCompleted,SnapshotChanged,Diagnostic>;
/** Validated runtime projection of one library kind (components-v0.1 section 5): a JSON object whose `kind` names the kind. Immutable once a registry hands it out. */
using ComponentDefinition=JsonValue;
/** Registry lookup: `definition` for a usable kind; `problem` (without the "Registry: " prefix) for a registered but unusable kind; both empty when the kind is not registered. */
struct ComponentLookup {std::shared_ptr<const ComponentDefinition> definition;std::string problem;};
/**
 * Library component registry (components-v0.1). Implementations decode and validate a kind on demand and may share the
 * result between decodes (the firmware's binary registry keeps a bounded cache). Lookups may run on several tasks at once.
 * A null registry means primitive kinds only.
 */
class ComponentRegistry {public:virtual ~ComponentRegistry()=default;
 /** True when the kind is registered; never decodes it. */
 virtual bool contains(std::string_view kind) const=0;
 virtual ComponentLookup lookup(std::string_view kind) const=0;
 /** The definition, or null when the kind is unknown or unusable. */
 std::shared_ptr<const ComponentDefinition> find(std::string_view kind) const{return lookup(kind).definition;}
 virtual std::size_t count() const=0;};
/** Physical control scheme the hosts map to events (controls-and-indicators-v0.1 section 2); none = pointer only, no key hints. */
enum class ControlScheme{none,encoder,cross,two_button};
/**
 * Memory budget of the native decoded-screen cache (native-only, behaviour preserving: it never changes what
 * a dispatch returns, only how long a screen load takes; the TypeScript core has no equivalent).
 * `max_source_bytes` charges each entry its document size, an estimate of the decoded size; either bound at 0 disables the cache.
 */
/** `max_compiled_bytes` bounds the compact binary form of parsed documents kept for screens the decoded-screen cache evicted (0 disables it). */
struct DefinitionCacheLimits {std::size_t max_entries=6,max_source_bytes=1048576,max_compiled_bytes=524288;};
/** Counters of the decoded-screen cache; `entries`, `source_bytes`, `compiled_entries` and `compiled_bytes` are current occupancy, the rest are monotonic. */
struct DefinitionCacheStats {std::uint64_t hits=0,misses=0,inserts=0,evictions=0,compiled_hits=0;std::size_t entries=0,source_bytes=0,compiled_entries=0,compiled_bytes=0;};
struct RuntimeConfig {Limits limits;Viewport viewport;ThemeTokens theme;MeasurementPort* measurement_port=nullptr;std::map<std::string,bool> capabilities;U32 initial_session_id=1;const ComponentRegistry* registry=nullptr;ControlScheme controls=ControlScheme::none;DefinitionCacheLimits definition_cache;
 /** For hosts whose viewport never changes (the ESP32 panels): screen variants whose size, shape or density conditions exclude
  * `viewport` are validated, then kept with an empty root, saving their memory. A ViewportChanged that alters width, height, shape
  * or density is then refused, because the loaded definitions no longer hold those variants. Off by default. */
 bool prune_unreachable_variants=false;};
struct CoreStart {std::string interface_id;ContentPath entry_screen;};struct ContentLoaded {RequestKey key;ContentPath path;Bytes bytes;};struct ContentFailed {RequestKey key;ScError error;};
struct CoreNavigate {ContentPath target;Action::NavigationMode mode=Action::NavigationMode::push;std::optional<RequestKey> key;};
struct CoreGesture {GestureAction action;std::optional<GestureConfiguration> configuration={};std::optional<FavoriteConfiguration> favorites={};};
struct CoreScreenEditCompleted {RequestKey key;Result<ScreenEditCommit> result;};
struct CoreInput {InputEvent event;};struct ViewportChanged {Viewport viewport;};struct ThemeChanged {ThemeTokens tokens;};struct ControlsChanged {ControlScheme scheme=ControlScheme::none;};struct CoreMachineSnapshot {MachineSnapshot snapshot;};
struct CoreMachineCompleted {RequestKey key;Result<JsonValue> result;DeliveryState delivery_state=DeliveryState::outcome_unknown;};
struct PluginScene {U32 session_id=0;ScreenDefinition screen;std::optional<RequestKey> key;std::optional<std::uint64_t> scene_revision;};struct PluginFinished {RequestKey key;Result<JsonValue> result;};
struct CorePluginAction {RequestKey key;U32 plugin_session_id=0;Action action;};
struct CorePluginStateRequest {RequestKey key;U32 plugin_session_id=0;PluginStateRequest::Operation operation=PluginStateRequest::Operation::get;std::string state_key;std::optional<JsonValue> value;};
struct PluginScopeRetired {U32 plugin_session_id=0;std::string reason;};struct SoundCompleted {RequestKey key;Result<JsonValue> result;};struct MeasurementsChanged {std::uint64_t generation=0;};
struct DialogFailed {RequestKey key;std::string dialog_id;ScError error;};
struct DialogResult {RequestKey key;std::string dialog_id;JsonValue result;};
/** Host-owned binding root replaced wholesale (`root` is `settings`, `network` or `live`); `rejected` lists writes the host refused, each reported as a `setting_rejected` diagnostic. */
struct SettingRejection {std::string key,message;};struct HostRootChanged {std::string root;JsonValue value;std::vector<SettingRejection> rejected;};
struct CoreEvent {std::uint64_t now_ms=0;std::variant<CoreStart,CoreNavigate,ContentLoaded,ContentFailed,CoreInput,ViewportChanged,ThemeChanged,ControlsChanged,CoreMachineSnapshot,CoreMachineCompleted,CoreScreenEditCompleted,PluginScene,PluginFinished,CorePluginAction,CorePluginStateRequest,PluginScopeRetired,SoundCompleted,MeasurementsChanged,DialogResult,DialogFailed,Tick,Shutdown,HostRootChanged,CoreGesture> data;};
struct ReadContent {RequestKey key;ContentPath path;std::size_t max_bytes=0;std::string interface_id;};struct Render {RenderFrame frame;};struct CorePluginRequest {RequestKey key;PluginRequest request;};
struct SoundRequest {RequestKey key;std::optional<ContentPath> asset;std::optional<Tone> tone;std::string interface_id;};struct PlatformDialog {RequestKey key;DialogDefinition dialog;};
struct Cancel {RequestKey key;};struct CorePluginInput {U32 plugin_session_id=0;std::uint64_t scene_revision=0;InputEvent event;};
/** Host effect of a `set_setting` action: persist `key` (dotted path) = `value`; the host replies with an authoritative `HostRootChanged`. */
struct SettingWrite {std::string key;JsonValue value;};
struct ScreenEdit {RequestKey key;std::string base_interface_id;ContentPath path;ScreenCustomization customization;};
using CoreEffect=std::variant<ReadContent,ScreenEdit,Render,MachineRequestEffect,CorePluginRequest,SoundRequest,PlatformDialog,Cancel,RequestCompleted,CorePluginInput,Diagnostic,SettingWrite>;
enum class ScreenLifecycle{created,loading,ready,visible,suspended,closing,disposed,failed};
struct RuntimeSnapshot {U32 session_id=0;std::uint64_t revision=0;std::optional<std::string> interface_id,screen_id;std::optional<ContentPath> screen_path;std::optional<U32> screen_instance_id;std::size_t stack_depth=0;std::optional<std::string> focus_id;ScreenLifecycle lifecycle=ScreenLifecycle::created;bool shutdown=false;std::size_t pending_count=0;std::optional<ScError> last_error;/** Earliest runtime-clock millisecond at which a tick would change anything (next animation frame); absent when nothing is scheduled. */std::optional<std::uint64_t> next_deadline_ms;};
/**
 * Native-only screen preparation (idle-time prefetch). None of these calls changes observable behaviour or the
 * transactional model; they only warm or inspect the decoded-screen cache. Call them from the thread that
 * dispatches, never while a dispatch runs. Defaults make a runtime without a cache behave as "nothing known".
 */
class ScreenPreparation {public:virtual ~ScreenPreparation()=default;
 /** Literal navigate targets of the visible screen (static superset; see navigation_graph.hpp). Empty when no screen is visible. */
 virtual std::vector<ContentPath> reachable_screens() const {return {};}
 /** Same for a screen of the current package revision that is in the cache; empty when it is not cached. */
 virtual std::vector<ContentPath> reachable_screens_of_cached(const ContentPath&) const {return {};}
 /** True when `path` of the current package revision was decoded and is cached (any digest). */
 virtual bool is_screen_cached(const ContentPath&) const {return false;}
 /** Decodes `bytes` for `path` of the current package revision into the cache. Fails on invalid content; a disabled cache is a successful no-op. */
 virtual Result<void> prepare_screen(const ContentPath&,const Bytes&) {return Result<void>::success();}
 /** Import/export an optional persistent parsed document for an explicitly verified revision, path and source bytes.
  * Call only on the dispatch thread; caller must verify the source bytes against the file it read for this revision and path.
  * Caller must also authenticate persisted bytes before import; the envelope checksum is not authentication.
  * Import is a cache hint, not screen validation. Invalid envelopes are misses and normal loading validates or reparses. */
 virtual bool import_persistent_screen(const std::string&,const ContentPath&,const Bytes&,const std::string&,const Bytes&) {return false;}
 virtual std::optional<Bytes> export_persistent_screen(const std::string&,const ContentPath&,const Bytes&,const std::string&) {return {};}
 /** Lays out a decoded, cached screen as a fresh instance would be, so opening it later skips the layout pass. A screen that cannot be prepared ahead is a successful no-op; a screen that is not cached fails. */
 virtual Result<void> prepare_scene(const ContentPath&) {return Result<void>::success();}
 virtual DefinitionCacheStats definition_cache_stats() const {return {};}};
class Runtime : public ScreenPreparation {public:virtual ~Runtime()=default;virtual Result<std::vector<CoreEffect>> dispatch(const CoreEvent&)=0;virtual RuntimeSnapshot get_snapshot() const=0;virtual void dispose()=0;};
class MachineService {public:virtual ~MachineService()=default;virtual Result<std::vector<MachineEffect>> dispatch(const MachineEvent&)=0;virtual void dispose()=0;};
class PluginService {public:virtual ~PluginService()=default;virtual Result<std::vector<PluginEffect>> dispatch(const PluginEvent&)=0;virtual void dispose()=0;};
struct Correlation {std::string source_service;RequestKey source_key;std::string child_service;RequestKey child_key;bool terminal=false;};
} // namespace smoothie_control
