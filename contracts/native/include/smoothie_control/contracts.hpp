#pragma once
#include <cstdint>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <optional>
#include <memory>
#include <functional>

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
 std::size_t max_document_bytes=262144,max_depth=32,max_nodes=1024,max_mapping_properties=256,max_sequence_items=4096,max_string_bytes=16384,max_binding_depth=32,max_binding_operations=2048,max_navigation_depth=32,max_theme_depth=32,max_pending_effects=256,max_package_files=4096,max_package_bytes=67108864,max_asset_bytes=8388608,max_actions_per_dispatch=64,max_dialogs=8,max_draw_primitives=4096,max_dirty_regions=64;
 std::uint64_t request_timeout_ms=30000;
};
using ContentPath=std::string;
struct AssetReference {std::string package_revision;ContentPath path;};
struct FileRecord {ContentPath path;std::uint64_t byte_length=0;std::string sha256,media_type;};
struct PluginDeclaration {std::string id;ContentPath wasm_path;std::vector<std::string> permissions;std::map<std::string,double> limits;};
struct PackageManifest {std::string schema_version="0.1",package_id,package_version;ContentPath entry_screen;std::vector<FileRecord> files;std::optional<ContentPath> theme;std::vector<std::string> required_capabilities;std::vector<PluginDeclaration> plugins;};
struct Insets {double top=0,right=0,bottom=0,left=0;};
struct Rect {double x=0,y=0,width=0,height=0;};
struct Viewport {enum class Shape{rect,round};double width=0,height=0,scale=1;Shape shape=Shape::rect;Insets safe_insets;double density=1;enum class Orientation{portrait,landscape};Orientation orientation=Orientation::portrait;};
struct Length {enum class Kind{automatic,fixed,percent};Kind kind=Kind::automatic;double value=0;static Length fixed(double v){return {Kind::fixed,v};}static Length percent(double v){return {Kind::percent,v};}};
struct LayoutDefinition {enum class Direction{row,column};enum class Align{start,center,end,stretch};enum class Justify{start,center,end,space_between};Direction direction=Direction::column;Length width,height,basis;double grow=0,shrink=1,min_width=0,min_height=0;std::optional<double> max_width,max_height;Insets padding;double gap=0;Align align=Align::stretch;Justify justify=Justify::start;bool wrap=false;enum class Overflow{clip,scroll};Overflow overflow=Overflow::clip;bool outer_circle=false;std::optional<double> focus_order;};
struct NodeStyle {std::optional<std::string> foreground,background,border_color,text_role;std::optional<double> border_width,radius,opacity;};
struct A11y {std::optional<std::string> label,description,disabled_reason;};
struct BindingExpression {enum class Kind{literal,lookup,unary,binary,format};Kind kind=Kind::literal;JsonValue value;std::vector<std::string> path;std::string operation;std::shared_ptr<const BindingExpression> left,right;std::optional<unsigned> precision;std::string unit,locale;};
struct DialogChoice {std::string id,label;};
struct DialogInput {enum class Kind{text,number};Kind kind=Kind::text;std::optional<std::size_t> max_length;std::optional<double> min,max;};
struct DialogDefinition {std::string id,text;std::vector<DialogChoice> choices;bool cancelable=false;std::optional<DialogInput> input;};
struct Tone {double frequency_hz=0,duration_ms=0;};
struct TransportConfig {enum class Kind{serial,http,websocket};Kind kind=Kind::serial;unsigned baud_rate=115200;std::optional<std::string> port_id;std::string base_url,url;};
struct TransportLimits {std::size_t max_receive_bytes=65536,max_write_bytes=65536,max_queue_depth=64,max_receive_work_per_turn=4096;std::uint64_t connect_timeout_ms=10000,read_timeout_ms=10000,write_timeout_ms=10000;std::optional<std::size_t> max_commands_per_request,max_response_bytes,max_listing_entries,max_telemetry_fields,max_effects,max_line_bytes,max_axes,max_outputs,max_errors;};
struct TransportResponse {unsigned status=0;std::map<std::string,std::string> headers;Bytes body;DeliveryState delivery_state=DeliveryState::outcome_unknown;};
struct MachineIntent {
 enum class Kind{connect,disconnect,refresh_status,query,home,jog,set_output,job_list,job_select,job_start,job_pause,job_resume,job_cancel,stop,console_command};
 Kind kind=Kind::refresh_status;std::string query_kind,axis,output_id,unit,path,text;std::vector<std::string> axes;double delta=0,feed_rate=0,value=0;
};
struct MachineRequest {RequestKey key;MachineIntent intent;Origin origin;HostGrantRef grant_ref;};
struct Measurement {std::optional<double> value;std::string unit;std::uint64_t observed_at=0;enum class Validity{known,unknown,stale};Validity validity=Validity::unknown;};
struct MachineJob {std::string state="unknown";std::optional<std::string> path;std::optional<Measurement> progress;};
struct MachineAlarm {std::string code,message;};
struct MachineSnapshot {U32 session_id=0;enum class ConnectionState{disconnected,connecting,connected,closing,error};ConnectionState connection_state=ConnectionState::disconnected;std::string machine_state="unknown";std::uint64_t timestamp=0;std::map<std::string,bool> capabilities;std::map<std::string,Measurement> axes,outputs,temperatures,machine_axes,work_axes;std::map<std::string,std::string> homed,endstops;MachineJob job;std::vector<MachineAlarm> alarms;};
struct AxisLimits {std::optional<double> min,max,max_feed_rate;};
struct OutputWrite {std::string on_code;std::optional<std::string> off_code;std::string parameter="S";};
struct OutputMapping {std::string id;enum class Kind{spindle,heater,fan};Kind kind=Kind::spindle;std::string unit;double min=0,max=0;OutputWrite write;bool readable=false;};
struct MachineProfile {std::string id,family="smoothieware";enum class Generation{v1,v2,unknown};Generation firmware_generation=Generation::unknown;std::optional<std::string> firmware_version;TransportConfig transport;std::map<std::string,bool> capabilities;std::map<std::string,std::string> axis_map,units;std::map<std::string,AxisLimits> axis_limits;std::vector<OutputMapping> output_map;};
struct AuthorizationDecision {bool allowed=false;std::optional<std::string> reason;std::optional<std::uint64_t> expires_at;};
class AuthorizationPort {public:virtual ~AuthorizationPort()=default;virtual Result<AuthorizationDecision> authorize(const HostGrantRef&,const Origin&,const MachineIntent&,std::uint64_t)=0;};
struct TelemetryPolicy {std::uint64_t stale_after_ms=3000,poll_interval_ms=1000;std::optional<std::uint64_t> idle_poll_interval_ms,running_poll_interval_ms;};
struct MachineConfig {MachineProfile profile;TransportLimits limits;TelemetryPolicy telemetry_policy;AuthorizationPort* authorization_port=nullptr;};
struct Action {
 enum class Kind{navigate,back,set_state,run_plugin,machine_request,play_sound,show_dialog,close_dialog};Kind kind=Kind::back;
 ContentPath target;enum class NavigationMode{push,replace};NavigationMode mode=NavigationMode::push;enum class Scope{screen,session};Scope scope=Scope::screen;
 std::string key,plugin_id,entry,dialog_id;JsonValue value;std::optional<JsonValue> payload,result;std::optional<ContentPath> asset;std::optional<Tone> tone;MachineIntent intent;DialogDefinition dialog;
};
enum class PrimitiveKind {container,text,image,icon,button,value,progress,toggle,number_input,text_input,list,canvas};
struct Point {double x=0,y=0;};
struct DrawPrimitive {enum class Kind{rect,rounded_rect,line,polyline,circle,arc,text,image};Kind kind=Kind::rect;double x=0,y=0,width=0,height=0,radius=0,start_angle=0,end_angle=0;std::string color,text,text_role;ContentPath asset;std::vector<Point> points;};
struct ListItem {std::string key,text;std::optional<JsonValue> value;};
struct NodeDefinition {std::string id;PrimitiveKind kind=PrimitiveKind::container;LayoutDefinition layout;NodeStyle style;std::optional<std::string> visible_when,enabled_when;A11y a11y;std::map<std::string,std::string> bindings;std::map<std::string,std::vector<Action>> events;std::vector<NodeDefinition> children;std::optional<std::string> text,placeholder;std::optional<ContentPath> asset;std::optional<JsonValue> value;std::optional<double> min,max,step;std::optional<std::size_t> max_length;std::vector<ListItem> items;std::size_t window_start=0,window_size=32;std::optional<std::string> selected_key;std::vector<DrawPrimitive> draw;JsonValue::Object extensions;};
struct ScreenVariant {int priority=0;std::optional<double> min_width,max_width,min_height,max_height,density;std::optional<Viewport::Shape> shape;NodeDefinition root;};
struct SourceLocation {std::string path;std::size_t byte_offset=0;U32 source_line=1,source_column=1;std::optional<std::size_t> end_byte_offset;std::optional<U32> end_line,end_column;};
struct ScreenDefinition {std::string schema_version="0.1",id;NodeDefinition root;std::optional<std::string> title;std::optional<ContentPath> theme;std::vector<ScreenVariant> variants;std::optional<std::string> initial_focus;JsonValue::Object state_defaults;std::vector<Action> on_enter,on_leave;JsonValue::Object extensions;std::map<std::string,SourceLocation> source_locations;};
struct TextToken {double size=16,weight=400,line_height=1.25;};
struct ThemeTokens {std::string schema_version="0.1",id;std::optional<ContentPath> extends;std::map<std::string,std::string> colors;std::map<std::string,TextToken> text;std::map<std::string,double> spacing,radii,borders,sizing;struct Focus{std::string color;double width=2;}focus;struct States{double disabled_opacity=0.5;std::string busy_label="Busy",error_label="Error";}states;struct Sound{bool enabled=false;double volume=0.5;}sound;};
struct InputEvent {enum class Kind{pointer_down,pointer_move,pointer_up,pointer_cancel,focus_next,focus_previous,activate,back,adjust,key,text,composition_start,composition_update,composition_end,joystick,focus,select_item,scroll};Kind kind=Kind::activate;enum class Source{touch,pointer,encoder,button,keyboard,joystick,platform};Source source=Source::platform;std::uint64_t timestamp=0;bool repeat=false;I32 id=0;double x=0,y=0,delta=0;std::string key,text;bool pressed=false;std::vector<std::string> modifiers;enum class EditMode{append,replace};EditMode edit_mode=EditMode::append;std::string node_id,item_key;double dx=0,dy=0;};
struct InteractionState {bool enabled=true,focused=false,pressed=false,busy=false,unknown=false;std::optional<std::string> disabled_reason,error_reason;};
struct RenderNode {std::string id;PrimitiveKind kind=PrimitiveKind::container;Rect bounds,clip;NodeStyle style;std::optional<std::string> text;std::optional<JsonValue> value;std::optional<AssetReference> asset;std::vector<DrawPrimitive> draw;InteractionState interaction;A11y a11y;std::vector<std::string> list_keys;std::vector<ListItem> list_items;std::optional<std::string> selected_key,placeholder;std::optional<double> min,max,step;std::optional<std::size_t> max_length;};
struct RenderFrame {std::uint64_t revision=0;Viewport viewport;std::vector<RenderNode> nodes;std::vector<Rect> dirty_regions;std::optional<std::string> focus_id;std::optional<U32> screen_instance_id,plugin_session_id;std::optional<std::uint64_t> scene_revision;std::optional<ThemeTokens> theme_tokens;};
struct TextMeasureRequest {std::string text,text_role;double max_width=0;std::string theme_id;std::uint64_t generation=0;};
struct TextMetrics {double width=0,height=0,baseline=0;};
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
struct MachineEvent {std::uint64_t now_ms=0;std::variant<MachineRequestEvent,CancelRequest,TransportOpened,TransportData,TransportWriteCompleted,TransportResponseEvent,TransportClosed,TransportError,Tick,Shutdown> data;};
struct OpenTransport {RequestKey key;TransportConfig config;};struct WriteBytes {RequestKey key;Bytes bytes;};struct WebsocketSend {RequestKey key;Bytes bytes;};
struct HttpRequest {RequestKey key;std::string method,path;std::map<std::string,std::string> headers;Bytes body;};struct CloseTransport {RequestKey key;};
struct MachineRequestCompleted {RequestKey key;Result<JsonValue> result;DeliveryState delivery_state=DeliveryState::outcome_unknown;std::optional<std::string> acknowledged_meaning;};struct SnapshotChanged {MachineSnapshot snapshot;};
using MachineEffect=std::variant<OpenTransport,WriteBytes,HttpRequest,WebsocketSend,CloseTransport,MachineRequestCompleted,SnapshotChanged,Diagnostic>;
struct RuntimeConfig {Limits limits;Viewport viewport;ThemeTokens theme;MeasurementPort* measurement_port=nullptr;std::map<std::string,bool> capabilities;U32 initial_session_id=1;};
struct CoreStart {std::string package_revision;ContentPath entry_screen;};struct ContentLoaded {RequestKey key;ContentPath path;Bytes bytes;};struct ContentFailed {RequestKey key;ScError error;};
struct CoreNavigate {ContentPath target;Action::NavigationMode mode=Action::NavigationMode::push;std::optional<RequestKey> key;};
struct CoreInput {InputEvent event;};struct ViewportChanged {Viewport viewport;};struct ThemeChanged {ThemeTokens tokens;};struct CoreMachineSnapshot {MachineSnapshot snapshot;};
struct CoreMachineCompleted {RequestKey key;Result<JsonValue> result;DeliveryState delivery_state=DeliveryState::outcome_unknown;};
struct PluginScene {U32 session_id=0;ScreenDefinition screen;std::optional<RequestKey> key;std::optional<std::uint64_t> scene_revision;};struct PluginFinished {RequestKey key;Result<JsonValue> result;};
struct CorePluginAction {RequestKey key;U32 plugin_session_id=0;Action action;};
struct CorePluginStateRequest {RequestKey key;U32 plugin_session_id=0;PluginStateRequest::Operation operation=PluginStateRequest::Operation::get;std::string state_key;std::optional<JsonValue> value;};
struct PluginScopeRetired {U32 plugin_session_id=0;std::string reason;};struct SoundCompleted {RequestKey key;Result<JsonValue> result;};struct MeasurementsChanged {std::uint64_t generation=0;};
struct DialogFailed {RequestKey key;std::string dialog_id;ScError error;};
struct DialogResult {RequestKey key;std::string dialog_id;JsonValue result;};
struct CoreEvent {std::uint64_t now_ms=0;std::variant<CoreStart,CoreNavigate,ContentLoaded,ContentFailed,CoreInput,ViewportChanged,ThemeChanged,CoreMachineSnapshot,CoreMachineCompleted,PluginScene,PluginFinished,CorePluginAction,CorePluginStateRequest,PluginScopeRetired,SoundCompleted,MeasurementsChanged,DialogResult,DialogFailed,Tick,Shutdown> data;};
struct ReadContent {RequestKey key;ContentPath path;std::size_t max_bytes=0;std::string package_revision;};struct Render {RenderFrame frame;};struct CorePluginRequest {RequestKey key;PluginRequest request;};
struct SoundRequest {RequestKey key;std::optional<ContentPath> asset;std::optional<Tone> tone;std::string package_revision;};struct PlatformDialog {RequestKey key;DialogDefinition dialog;};
struct Cancel {RequestKey key;};struct CorePluginInput {U32 plugin_session_id=0;std::uint64_t scene_revision=0;InputEvent event;};
using CoreEffect=std::variant<ReadContent,Render,MachineRequestEffect,CorePluginRequest,SoundRequest,PlatformDialog,Cancel,RequestCompleted,CorePluginInput,Diagnostic>;
enum class ScreenLifecycle{created,loading,ready,visible,suspended,closing,disposed,failed};
struct RuntimeSnapshot {U32 session_id=0;std::uint64_t revision=0;std::optional<std::string> package_revision,screen_id;std::optional<U32> screen_instance_id;std::size_t stack_depth=0;std::optional<std::string> focus_id;ScreenLifecycle lifecycle=ScreenLifecycle::created;bool shutdown=false;std::size_t pending_count=0;std::optional<ScError> last_error;};
struct PackageConfig {Limits limits;std::vector<std::string> available_capabilities;};
struct ActivationPlan {std::string revision;std::optional<std::string> previous_revision;std::string package_id,package_version,manifest_digest;std::vector<FileRecord> files;};
struct PackageBegin {RequestKey key;std::string revision;std::optional<std::string> previous_revision;Bytes manifest_bytes;};struct FileInspected {RequestKey key;ContentPath path;std::uint64_t byte_length=0;std::string sha256;std::optional<Bytes> document_bytes;};
struct InspectionFailed {RequestKey key;ContentPath path;ScError error;};struct PublicationResult {RequestKey key;Result<void> result;};struct PackageAbort {RequestKey key;};struct PackageRecover {RequestKey key;std::string revision;Bytes manifest_bytes;bool publication_verified=false;};
struct PackageEvent {std::uint64_t now_ms=0;std::variant<PackageBegin,FileInspected,InspectionFailed,PublicationResult,PackageAbort,PackageRecover,Tick,Shutdown> data;};
struct InspectFile {RequestKey key;ContentPath path;std::size_t max_bytes=0;bool include_document_bytes=false;};struct Publish {RequestKey key;ActivationPlan plan;};struct ActivationCompleted {RequestKey key;Result<ActivationPlan> result;};
using PackageEffect=std::variant<InspectFile,Publish,ActivationCompleted,Diagnostic>;
class Runtime {public:virtual ~Runtime()=default;virtual Result<std::vector<CoreEffect>> dispatch(const CoreEvent&)=0;virtual RuntimeSnapshot get_snapshot() const=0;virtual void dispose()=0;};
class PackageCoordinator {public:virtual ~PackageCoordinator()=default;virtual Result<std::vector<PackageEffect>> dispatch(const PackageEvent&)=0;virtual void dispose()=0;};
class MachineService {public:virtual ~MachineService()=default;virtual Result<std::vector<MachineEffect>> dispatch(const MachineEvent&)=0;virtual void dispose()=0;};
class PluginService {public:virtual ~PluginService()=default;virtual Result<std::vector<PluginEffect>> dispatch(const PluginEvent&)=0;virtual void dispose()=0;};
struct Correlation {std::string source_service;RequestKey source_key;std::string child_service;RequestKey child_key;bool terminal=false;};
} // namespace smoothie_control
