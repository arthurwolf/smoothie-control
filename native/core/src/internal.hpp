#pragma once
#include <smoothie_control/core.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <sstream>
#include <iomanip>
namespace smoothie_control::detail {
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
std::string scalar_text(const JsonValue&);
bool valid_utf8(const std::string& text);
Result<void> validate_limits(const Limits& limits);
Result<void> validate_json(const JsonValue& value,const Limits& limits,std::size_t depth=0);
struct YamlDocument {JsonValue value;std::map<std::string,SourceLocation> locations;};
Result<YamlDocument> read_yaml_document(const Bytes&,const Limits&,const std::string& path);
Result<ScreenDefinition> validate_screen(const JsonValue&,const Limits&);
Result<std::vector<Action>> decode_actions(const JsonValue*,const Limits&);
Result<MachineIntent> decode_intent(const JsonValue&,const Limits&);
Result<DialogDefinition> decode_dialog(const JsonValue&,const Limits&);
std::string sha256(const Bytes&);
Result<void> preflight_screen(const ScreenDefinition&,const Limits&);
Result<void> preflight_action(const Action&,const Limits&);
Result<void> preflight_theme(const ThemeTokens&,const Limits&);
Result<void> preflight_machine(const MachineSnapshot&,const Limits&);
JsonValue action_json(const Action&);
JsonValue screen_json(const ScreenDefinition&);
JsonValue theme_json(const ThemeTokens&);
JsonValue machine_json(const MachineSnapshot&);
Result<ThemeTokens> validate_theme(const JsonValue&,const Limits&);
Result<void> validate_viewport(const Viewport&);
struct BoundValue {bool known=false;JsonValue value;ScError reason;};
struct BindingSnapshot {Object screen,session;JsonValue machine;std::map<std::string,bool> capabilities;};
BoundValue evaluate_binding(const BindingExpression&,const BindingSnapshot&,const Limits&);
std::set<std::string> dependencies(const BindingExpression&);
struct BindingCache {
 struct Entry {BindingExpression expression;BoundValue value;bool dirty=true;std::set<std::string> dependency_paths;};
 std::map<std::string,Entry> entries;
 void invalidate(const std::vector<std::string>& paths);
 BoundValue evaluate(const std::string& id,const std::string& expression,const BindingSnapshot&,const Limits&);
};
struct ScrollOffset {double x=0,y=0;};
struct TextDraft {std::string committed,draft,composition;bool is_composing=false;std::optional<std::string> rejected;};
struct InputState {std::optional<std::string> focus_id,pressed_id;struct Capture{I32 id;std::string node_id;U32 instance_id;std::uint64_t started_at=0;};std::optional<Capture> capture;int joystick_direction=0;bool joystick_pressed=false;struct RepeatGate{std::string signature;std::uint64_t started_at=0,last_at=0;};std::optional<RepeatGate> repeat_gate;};
struct ScreenSession {
 U32 id=0;ContentPath path;std::string package_revision;ScreenDefinition definition;ScreenLifecycle lifecycle=ScreenLifecycle::ready;Object state;std::uint64_t state_revision=0;
 BindingCache cache;InputState input;std::map<std::string,ScrollOffset> scroll;std::map<std::string,JsonValue> drafts;std::map<std::string,TextDraft> text_edits;std::map<std::string,NodeDefinition> definitions;std::optional<RenderFrame> frame;std::optional<U32> plugin_session_id;std::optional<std::uint64_t> scene_revision;std::map<ContentPath,ThemeTokens> theme_chain;
};
struct SceneResult {RenderFrame frame;std::map<std::string,NodeDefinition> definitions;std::vector<ScError> diagnostics;};
std::vector<Rect> dirty_regions(const std::optional<RenderFrame>&,const RenderFrame&,const Limits&);
Result<SceneResult> build_scene(ScreenSession&,const RuntimeConfig&,const BindingSnapshot&,std::uint64_t revision,std::uint64_t generation,const std::set<std::string>& busy);
Rect intersect(const Rect&,const Rect&);Rect safe_rect(const Viewport&,bool outer=false);bool contains(const Rect&,double,double);
std::vector<std::string> focus_order(const RenderFrame&,const std::map<std::string,NodeDefinition>&);
struct RoutedInput {InputState state;std::optional<std::string> activate_id;bool back=false,submit=false;std::optional<std::pair<std::string,double>> adjust;std::optional<std::pair<std::string,InputEvent>> text;std::optional<std::pair<std::string,std::string>> select;struct Scroll{std::string node_id;double dx=0,dy=0;};std::optional<Scroll> scroll;};
RoutedInput route_input(const InputEvent&,const InputState&,const RenderFrame&,const std::map<std::string,NodeDefinition>&,U32);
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
