#pragma once
#include <string_view>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <smoothie_control/core.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <functional>
#ifdef SC_ENGINE_DISPATCH_PROFILE
#include <chrono>
extern "C" void sc_runtime_profile_stage(const char*,std::uint64_t) __attribute__((weak));
#endif
namespace smoothie_control::detail {
// Debug targets expose the cost inside a non-preemptible core dispatch.
// Production builds compile these marks away; no runtime contract is changed.
struct DispatchProfile {
#ifdef SC_ENGINE_DISPATCH_PROFILE
 bool enabled;std::int64_t last=0;
 static std::int64_t clock(){return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
 explicit DispatchProfile(bool input):enabled(input&&sc_runtime_profile_stage){if(enabled)last=clock();}
 void mark(const char* name){if(enabled){auto now=clock();sc_runtime_profile_stage(name,std::uint64_t(now-last));last=clock();}}
 void mark(unsigned stage){static const char* names[]={"core_model","core_config","core_handle","core_triggers","core_render","core_commit"};mark(names[stage]);}
#else
 explicit DispatchProfile(bool){} void mark(unsigned){} void mark(const char*){}
#endif
};

using Object=JsonValue::Object;using Array=JsonValue::Array;
inline const Object* object(const JsonValue& v){return std::get_if<Object>(&v.data);}
inline const Array* array(const JsonValue& v){return std::get_if<Array>(&v.data);}
inline const JsonValue* field(const Object& o,const std::string& k){auto i=o.find(k);return i==o.end()?nullptr:&i->second;}
inline std::string string(const JsonValue* v,std::string fallback=""){if(v)if(auto s=std::get_if<std::string>(&v->data))return *s;return fallback;}
inline double number(const JsonValue* v,double fallback=0){if(v)if(auto n=std::get_if<double>(&v->data))return *n;return fallback;}
inline bool boolean(const JsonValue* v,bool fallback=false){if(v)if(auto b=std::get_if<bool>(&v->data))return *b;return fallback;}
inline bool safe_integer(double n){return std::isfinite(n)&&std::floor(n)==n&&std::abs(n)<=9007199254740991.0;}
inline bool valid_key(const RequestKey& k){return k.session_id&&k.request_id;}
inline bool valid_time(std::uint64_t t){return t<=9007199254740991ULL;}
inline double snap(double n){return std::max(-16777216.0,std::min(16777216.0,std::floor(n*64+0.5)/64));}
inline double clamp(double v,double lo,double hi){return std::max(lo,std::min(hi,v));}
std::optional<std::string> format_number(double,unsigned,bool trim=false);
/** JavaScript Number-to-string formatting used by JSON/YAML serializers. */
std::string js_number_text(double value);
std::string scalar_text(const JsonValue&);
bool valid_utf8(const std::string& text);
bool valid_utf8(std::string_view text);
Result<void> validate_limits(const Limits& limits);
Result<void> validate_json(const JsonValue& value,const Limits& limits,std::size_t depth=0);
/** validate_json of one part of a document at JSON depth `depth`, drawing on a budget shared by all parts. */
Result<void> charge_json(const JsonValue& value,const Limits& limits,std::size_t depth,std::size_t& remaining);
struct YamlDocument {JsonValue value;std::map<std::string,SourceLocation> locations;};
/** Expand a repeated child using the same indices and visibility rules for runtime and inspection. */
Result<std::vector<JsonValue>> repeat_copies(const JsonValue& child);
Result<YamlDocument> read_yaml_document(const Bytes&,const Limits&,const std::string& path,bool collect_locations=true);
/** `prune`: the only viewport the screen will be shown on; variants that cannot match it are validated, then left with an empty root. */
Result<ScreenDefinition> validate_screen(const JsonValue&,const Limits&,const ComponentRegistry* registry=nullptr,const Viewport* prune=nullptr);
/** Validates a parsed screen document; a failure carries the line and column of the offending value. The definition keeps no source locations. */
Result<ScreenDefinition> screen_from_document(const JsonValue& value,const std::map<std::string,SourceLocation>& locations,const Limits&,const ContentPath& path,const ComponentRegistry* registry,const Viewport* prune=nullptr);
class DocumentStream;
/** Decodes a screen read piece by piece from `source` (document_stream.hpp). Any failure only means "decode the whole tree instead". */
Result<ScreenDefinition> stream_screen(DocumentStream& source,const Limits&,const ComponentRegistry* registry,const Viewport* prune=nullptr);
/** Screen bytes to a definition: streamed, and on failure decoded as a whole tree with source locations for the error. */
Result<ScreenDefinition> decode_screen_bytes(const Bytes&,const Limits&,const ContentPath& path,const ComponentRegistry* registry,const Viewport* prune=nullptr);
/** True unless the variant's size, shape or density conditions exclude `viewport` (its `when` is not considered). */
inline bool variant_fits(const ScreenVariant& v,const Viewport& vp){return !((v.min_width&&vp.width<*v.min_width)||(v.max_width&&vp.width>*v.max_width)||(v.min_height&&vp.height<*v.min_height)||(v.max_height&&vp.height>*v.max_height)||(v.shape&&vp.shape!=*v.shape)||(v.density&&vp.density!=*v.density));}
/** Change triggers declared in a node tree. */
std::size_t count_tree_triggers(const NodeDefinition&);
/** `depth` is the start_timer.then nesting level (components-v0.1 section 10.1 allows two). */
Result<std::vector<Action>> decode_actions(const JsonValue*,const Limits&,std::size_t depth=0);
inline constexpr char kScreenRouteAlias[]="smoothie-control:route-alias";
Result<std::optional<Action>> screen_route_alias(const ScreenDefinition&,const Limits&);
Result<MachineIntent> decode_intent(const JsonValue&,const Limits&);
Result<DialogDefinition> decode_dialog(const JsonValue&,const Limits&);
std::string sha256(const Bytes&);
/** Hex digest of [data, data+size) (no copy; used by the screen pack digest). */
std::string sha256(const std::uint8_t* data,std::size_t size);
Result<void> preflight_screen(const ScreenDefinition&,const Limits&);
Result<void> preflight_action(const Action&,const Limits&);
Result<void> preflight_theme(const ThemeTokens&,const Limits&);
Result<void> preflight_machine(const MachineSnapshot&,const Limits&);
JsonValue action_json(const Action&);
JsonValue machine_intent_json(const MachineIntent&);
void set_intent_field(Object&, const std::string&, JsonValue);
JsonValue screen_json(const ScreenDefinition&);
JsonValue theme_json(const ThemeTokens&);
JsonValue machine_json(const MachineSnapshot&);
Result<ThemeTokens> validate_theme(const JsonValue&,const Limits&);
Result<void> validate_viewport(const Viewport&);
struct BoundValue {bool known=false;JsonValue value;ScError reason;};
struct BindingClock {double ms=0,s=0,frame=0;};
/** `time` is absent when the host provides no clock: time.* is then unknown (components-v0.1 section 10). */
struct BindingSnapshot {Object screen,session;JsonValue machine;std::map<std::string,bool> capabilities;std::optional<BindingClock> time;/** Host-owned roots replaced by HostRootChanged; null = every path Unknown. */JsonValue settings=JsonValue(),network=JsonValue(),live=JsonValue();Object parameters={};/** `page.*` (frames): facts about the screen instance, fixed while it lives. */Object page={};};
/** Extra evaluation inputs for drawing and event-time expressions (components-v0.1 section 2). Pointers are borrowed; theme_cache is filled lazily. */
struct EvalContext {const ThemeTokens* theme=nullptr;const std::map<std::string,double>* locals=nullptr;const JsonValue* pointer=nullptr;const JsonValue* component=nullptr;mutable std::shared_ptr<JsonValue> theme_cache;};
BoundValue evaluate_binding(const BindingExpression&,const BindingSnapshot&,const Limits&,const EvalContext& context=EvalContext());
/** Returns zero for fallback root, otherwise one-based matching variant index. */
std::size_t select_screen_variant(const ScreenDefinition&,const Viewport&,const BindingSnapshot&,const Limits&);
struct FunctionSpec {int min=0,max=0;bool color=false;};
/** Allocation-free constant string table. Function-local std::set/map statics would keep heap alive past a package's lifetime. */
struct NameSet {const char* const* names=nullptr;std::size_t size=0;
 std::size_t count(std::string_view s)const{for(std::size_t i=0;i<size;i++)if(s==names[i])return 1;return 0;}
 const char* const* begin()const{return names;}const char* const* end()const{return names+size;}};
template<std::size_t N>constexpr NameSet name_set(const char* const (&a)[N]){return {a,N};}
const FunctionSpec* find_function(const std::string& name);
struct FunctionOutcome {bool ok=false;JsonValue value;std::string code,message;};
struct FunctionContext {const ThemeTokens* theme=nullptr;const Limits* limits=nullptr;};
FunctionOutcome binding_at(const JsonValue& collection,const JsonValue& index,const FunctionContext& context);
FunctionOutcome call_function(const std::string& name,const std::vector<JsonValue>& args,const FunctionContext& context);
double sin_degrees(double);double cos_degrees(double);double atan2_degrees(double y,double x);std::optional<double> pow_integer(double base,double exponent);double floored_mod(double a,double b);
struct Rgba {int r=0,g=0,b=0,a=255;};
std::optional<Rgba> parse_hex(const std::string&);std::string format_hex(const Rgba&);
std::optional<std::string> resolve_color_text(const std::string& text,const ThemeTokens* theme,int depth=0);
Rgba mix_rgba(const Rgba& a,const Rgba& b,double t);
std::optional<std::string> ramp_color(const std::vector<std::string>& stops,double t,const ThemeTokens* theme);
std::optional<std::string> scalar_text_opt(const JsonValue&);
std::set<std::string> dependencies(const BindingExpression&);
struct BindingCache {
 using DrawParse=Result<std::shared_ptr<const BindingExpression>>;
 /** Draw-scope parse memo (bounded, pure, shared by clones). */
 std::shared_ptr<std::map<std::string,DrawParse>> draw_parses=std::make_shared<std::map<std::string,DrawParse>>();
 DrawParse parse_draw(const std::string& text,const Limits& limits);
 struct Entry {BindingExpression expression;BoundValue value;bool dirty=true;std::set<std::string> dependency_paths;std::string text;};
 using Entries=std::map<std::string,Entry>;
 std::shared_ptr<Entries> entries=std::make_shared<Entries>();
 Entries& writable(){if(!entries.unique())entries=std::make_shared<Entries>(*entries);return *entries;}
 void invalidate(const std::vector<std::string>& paths);
 BoundValue evaluate(const std::string& id,const std::string& expression,const BindingSnapshot&,const Limits&);
};
struct ScrollOffset {double x=0,y=0;};
struct TextDraft {std::string committed,draft,composition;bool is_composing=false;std::optional<std::string> rejected;};
struct InputState {std::optional<std::string> focus_id,pressed_id;struct Surface{double start_x=0,start_y=0,last_x=0,last_y=0;bool moved=false;};struct Capture{I32 id;std::string node_id;U32 instance_id;std::uint64_t started_at=0;std::optional<Surface> surface;double down_x=0,down_y=0;};std::optional<Capture> capture;int joystick_direction=0;bool joystick_pressed=false;struct RepeatGate{std::string signature;std::uint64_t started_at=0,last_at=0;};std::optional<RepeatGate> repeat_gate;};
/** One armed timer of a screen instance (components-v0.1 section 10.1); `serial` identifies the arming so a re-armed key is not fired from a stale snapshot. */
struct TimerEntry {std::string key;std::uint64_t due_ms=0,delay_ms=0,serial=0;bool repeat=false;std::vector<Action> then;};
struct TriggerBaseline {std::vector<BoundValue> dependencies;BoundValue value;};
struct ChangeTriggerState {std::map<std::string,TriggerBaseline> entries;bool quarantined=false;std::optional<std::size_t> selected_variant;};
// Entries alias immutable authored nodes and retain their owning screen tree.
using NodeDefinitions=std::map<std::string,std::shared_ptr<const NodeDefinition>>;
struct SceneArtifacts;struct SceneRecord;
namespace probe_preview {struct View;}
struct ScreenSession {
 std::optional<std::uint64_t> probe_draft_revision,probe_live_revision;
 std::shared_ptr<const probe_preview::View> probe_view;
 std::uint64_t probe_view_state=0;
 // Immutable sources identify these summaries across transactional copies.
 mutable std::weak_ptr<const ScreenDefinition> checked_triggers;
 mutable bool has_triggers=false;
 mutable std::weak_ptr<const NodeDefinitions> checked_animations;
 mutable double widget_fps=0;
 bool has_more=false;
 bool passive_context=false;
 std::optional<RequestKey> latest_stop_request;
 std::optional<RequestKey> latest_playback_request;
 Object parameters;
 /** `page.*` facts (frames); set once at activation. */Object page;
 std::string content_sha256;
 /** Set while the capability placeholder replaces `definition`: the authored screen whose `requires` is not met. */std::shared_ptr<const ScreenDefinition> authored;
 // The last completed scene is immutable. Transactions retain it without
 // copying nodes; a replacement is frozen only after local focus correction.
 ChangeTriggerState triggers;
 std::map<std::string,TimerEntry> timers;
 U32 id=0;ContentPath path;std::string interface_id;std::shared_ptr<const ScreenDefinition> definition=std::make_shared<const ScreenDefinition>();ScreenLifecycle lifecycle=ScreenLifecycle::ready;Object state;std::uint64_t state_revision=0;
 BindingCache cache;InputState input;std::map<std::string,ScrollOffset> scroll;/** One-shot requests for the next scene build (controls-and-indicators-v0.1 section 7): reveal this node after a focus move; move focus off a scrolled-out node after a scroll. */std::optional<std::string> reveal_id;bool follow_scroll=false;std::map<std::string,JsonValue> drafts;std::map<std::string,TextDraft> text_edits;std::shared_ptr<const NodeDefinitions> definitions=std::make_shared<const NodeDefinitions>();std::shared_ptr<const RenderFrame> frame;std::optional<std::uint64_t> animate_at;std::optional<U32> plugin_session_id;std::optional<std::uint64_t> scene_revision;/** Package themes the screen may extend; shared and immutable so a transactional model copy does not duplicate them. */std::shared_ptr<const std::map<ContentPath,ThemeTokens>> theme_chain;std::shared_ptr<const ThemeTokens> resolved_theme;
 /** Layout retained beside `frame` so a frame that changes only interaction state skips the layout pass (scene_cache.hpp). */
 std::shared_ptr<const SceneArtifacts> scene;
};
Result<std::vector<ChangeTrigger>> decode_change_triggers(const JsonValue*,const Limits&);
/** A trigger `watch` (require_dependency) or guard expression: parsed, with no `time` dependency (change_trigger_decode.cpp). */
Result<BindingExpression> trigger_expression(const std::string& text,const Limits& limits,bool require_dependency);
Result<void> validate_trigger_counts(const ScreenDefinition&);
JsonValue change_triggers_json(const std::vector<ChangeTrigger>&);
std::optional<ScError> settle_change_triggers(ScreenSession&,const RuntimeConfig&,const std::function<BindingSnapshot()>&,const std::function<Result<void>(Action::Scope,const std::string&,const JsonValue&)>&,const std::function<bool()>&);
struct SceneResult {RenderFrame frame;NodeDefinitions definitions;std::vector<ScError> diagnostics;};
bool same_theme_tokens(const ThemeTokens&,const ThemeTokens&);
bool same_viewport(const Viewport&,const Viewport&);
std::vector<Rect> dirty_regions(const RenderFrame*,const RenderFrame&,const Limits&);
NodeDefinition copy_node_without_children(const NodeDefinition&);
class TextMeasureMemo;
Result<SceneResult> build_scene(ScreenSession&,const RuntimeConfig&,const BindingSnapshot&,std::uint64_t revision,std::uint64_t generation,const std::set<std::string>& busy,const ThemeTokens* theme_override=nullptr,SceneRecord* record=nullptr,TextMeasureMemo* text_memo=nullptr);
Rect intersect(const Rect&,const Rect&);Rect safe_rect(const Viewport&,bool outer=false);bool contains(const Rect&,double,double);
/** Circle of a round viewport and, for the fractal round layout, the corner floats rows flow around (mirrors layout/round.ts round_geometry). */
struct RoundGeometry {double cx=0,cy=0,radius=0;std::vector<Rect> floats;};
RoundGeometry round_geometry(const Viewport&,bool include_floats=true);
/** Horizontal span [first, second) a row covering [top, bottom) may use (mirrors layout/round.ts row_span). */
std::pair<double,double> round_row_span(const RoundGeometry&,const Viewport&,double top,double bottom);
std::vector<std::string> focus_order(const RenderFrame&,const NodeDefinitions&);
std::vector<std::string> focus_order(const std::vector<RenderNode>&,const NodeDefinitions&);
/** Wrapping focus traversal over the focus order (input/focus.ts move_focus). */
std::optional<std::string> move_focus(const std::vector<std::string>& order,const std::optional<std::string>& current,int delta);
/** Closest focus-order node in a direction (controls-and-indicators-v0.1 section 3); `focus` may be absent or unknown to the nodes. */
std::optional<std::string> spatial_target(const std::vector<RenderNode>& nodes,const std::vector<std::string>& order,const std::optional<std::string>& focus,InputEvent::Direction direction,const NodeDefinitions& defs);
/** Window and content extent of one scroll container, recorded by the layout pass (focus reveal, controls-and-indicators-v0.1 section 7). */
struct ScrollMetrics {Rect window;double extent_x=0,extent_y=0;};
using ScrollMetricsMap=std::map<std::string,ScrollMetrics>;
/** Scrolls every scroll ancestor of `target_id`, innermost first, just enough to show it; true when an offset changed. */
bool reveal_node(const std::vector<RenderNode>& nodes,const NodeDefinitions& definitions,const ScrollMetricsMap& metrics,std::map<std::string,ScrollOffset>& scroll,const std::string& target_id,std::optional<Rect> target_bounds={});
/** The focus-order node that takes focus when the focused node scrolled out of its window; absent when focus stays. */
std::optional<std::string> follow_scroll_target(const std::vector<RenderNode>& nodes,const NodeDefinitions& definitions,const std::string& focus);
/** Hidden-content sides of one laid out box (scroll container offsets and extents, or the window of a windowed list). */
inline constexpr double scroll_marker_depth=6;
struct HiddenSides {
 bool top=false,bottom=false,left=false,right=false;
 Rect marker_region{};
 Rect marker_clip{};
};
/** Key hints and scroll-more indicators appended after all content nodes; `hidden[i]` belongs to `nodes[i]` (controls-and-indicators-v0.1). */
/** Theme `insets` as the default padding of buttons, inputs, toggles and lists; authored padding (even 0) wins. */
void apply_default_padding(NodeDefinition& node,const ThemeTokens& theme);
std::optional<double> spacing_token(const ThemeTokens& theme,const std::string& name);
/** Icon side and icon-to-caption gap of a button in the given text role, in px. */
std::pair<double,double> button_icon_size(const ThemeTokens& theme,const std::string& role);
/** Sets label_box and icon_box of a control from its bounds, inset, key-hint gutter, icon and alignment. */
void apply_content_boxes(RenderNode& node,const ThemeTokens& theme,const std::function<Result<TextMetrics>(const std::string&,const std::string&)>& measure,double explicit_icon);
void apply_hint_gutter(std::vector<RenderNode>& nodes,ControlScheme controls,
                       const std::function<bool(const RenderNode&,double)>& caption_fits);
std::vector<RenderNode> build_decorations(const std::vector<RenderNode>& nodes,const std::vector<HiddenSides>& hidden,const NodeDefinitions& definitions,ControlScheme controls,double now_ms,const std::optional<std::string>& focus_id,const std::vector<std::string>* precomputed_order=nullptr);
/** Animation rate a frame holding scroll-more indicators requests: min(20, limit); 0 without indicators. */
inline constexpr double more_fps=20;
/** Node-local pointer report for canvas and svg nodes (input/input_router.ts PointerRoute). */
struct PointerRoute {enum class Phase{press,drag,release};std::string node_id;Phase phase=Phase::press;double x=0,y=0,u=0,v=0,dx=0,dy=0;bool pressed=false;double width=0,height=0;};
struct RoutedInput {InputState state;std::optional<PointerRoute> pointer;std::optional<std::pair<std::string,double>> surface_adjust;std::optional<std::string> activate_id;bool back=false,submit=false,explicit_focus=false;std::optional<std::pair<std::string,double>> adjust;std::optional<std::pair<std::string,InputEvent>> text;std::optional<std::pair<std::string,std::string>> select;struct Scroll{std::string node_id;double dx=0,dy=0;};std::optional<Scroll> scroll;};
bool allows_context_hold(const InputEvent&,const RenderFrame&,const NodeDefinitions&);
// Positions in the immutable content prefix, never pointers into a replaceable frame.
struct ScrollIndex {
 struct Entry {std::size_t node,parent;};
 std::vector<Entry> entries;
 void build(const std::vector<RenderNode>&,std::size_t,const NodeDefinitions&);
 const Entry* find(const std::vector<RenderNode>&,const std::string&)const;
};
bool press_target_changed(const InputState&,const RenderFrame&,const RenderFrame&);
RoutedInput route_input(const InputEvent&,const InputState&,const RenderFrame&,const NodeDefinitions&,U32,
                        const ScrollMetricsMap*,const std::map<std::string,ScrollOffset>&,const std::vector<std::string>* retained_order=nullptr,const ScrollIndex* scroll_index=nullptr);
Result<JsonValue> adjust_value(const NodeDefinition&,const JsonValue&,double);
Result<double> commit_number(const std::string&,const NodeDefinition&);
Result<TextDraft> edit_text(const TextDraft&,const std::string& kind,const std::string& text,std::size_t max_length,std::size_t max_bytes);
Result<void> set_state(Object&,std::uint64_t& revision,const std::string&,const JsonValue&,const Limits&);
class Fields {
 const Object* data_;std::optional<ScError> error_;std::string path_;
public:
 Fields(const JsonValue&,std::initializer_list<const char*> allowed,std::string path="");
 explicit Fields(const Object&,std::initializer_list<const char*> allowed,std::string path="");
 void reject(std::string code,std::string message);
 const JsonValue* get(const std::string&) const;
 std::string text(const std::string&,bool required=false);
 double numeric(const std::string&,double fallback=0,double min=-16777216,double max=16777216,bool required=false);
 bool flag(const std::string&,bool fallback=false);
 const Array& items(const std::string&,bool required=false);
 const Object& map(const std::string&,bool required=false);
 std::optional<ScError> error() const{return error_;}
 template<class T> Result<T> result(T value) const{return error_?Result<T>::failure(*error_):Result<T>::success(std::move(value));}
};
}
