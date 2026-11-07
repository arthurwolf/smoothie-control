#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cmath>
namespace smoothie_control {
/** Names are semantic roles, never physical GPIO numbers. Enum order is lexical for stable traces. */
enum class PressButton : std::uint8_t {back,down,enter,left,next,previous,right,up,count};
enum class PressGesture : std::uint8_t {single,long_press,double_click,triple};
struct ButtonTransition {PressButton button=PressButton::enter;bool pressed=false;double timestamp=0;bool repeat=false;};
struct RecognizedPress {PressButton button=PressButton::enter;PressGesture gesture=PressGesture::single;double timestamp=0;};
struct PressTiming {double long_ms=650,gap_ms=300;};
/** Parameters are interpreted only by the selected kind and validated before dispatch. */
struct GestureAction {
 enum class Kind {none,home,history_back,previous_screen,favorites,context_menu,item_help,gesture_help,fine_coarse,reset_default,revert_edit,first,last,machine_controls,brightness,parent,open_screen,run_macro,increment,brightness_presets,reorder};
 enum class ReorderOperation {open,select,move_up,move_down,save,cancel};
 Kind kind=Kind::none;unsigned levels=1;std::string path,macro_id,reorder_id;ReorderOperation reorder_operation=ReorderOperation::open;double value=1;std::vector<double> values;
};
using GestureBindings=std::map<PressButton,std::map<PressGesture,GestureAction>>;
struct GestureConfiguration {unsigned version=1;PressTiming timing;GestureBindings bindings;};
struct FavoriteEntry {std::string id,label;GestureAction action;};
struct FavoriteConfiguration {unsigned version=1;std::vector<FavoriteEntry> entries;};
inline bool validate_gesture_action(const GestureAction& action){
 using K=GestureAction::Kind;
 if(std::size_t(action.kind)>std::size_t(K::reorder))return false;
 if(action.kind==K::parent)return action.levels>=1&&action.levels<=32;
 if(action.kind==K::increment)return std::isfinite(action.value)&&action.value>0&&action.value<=1e9;
 if(action.kind==K::brightness_presets)return !action.values.empty()&&action.values.size()<=16&&std::all_of(action.values.begin(),action.values.end(),[](double value){return std::isfinite(value)&&value>=0&&value<=100;});
 if(action.kind==K::run_macro)return !action.macro_id.empty()&&action.macro_id.size()<=96&&std::all_of(action.macro_id.begin(),action.macro_id.end(),[](unsigned char c){return(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-';});
 if(action.kind==K::reorder){using O=GestureAction::ReorderOperation;if(action.reorder_operation==O::select)return !action.reorder_id.empty()&&action.reorder_id.size()<=128&&std::all_of(action.reorder_id.begin(),action.reorder_id.end(),[](unsigned char c){return c>=32&&c!=127;});return action.reorder_id.empty()&&std::size_t(action.reorder_operation)<=std::size_t(O::cancel);}
 if(action.kind!=K::open_screen)return true;
 if(action.path.empty()||action.path.size()>256)return false;
 for(unsigned char c:action.path)if(c<=32||c==127||c=='\\'||c==':'||c=='?'||c=='#'||c=='%')return false;
 std::size_t start=0;
 while(start<=action.path.size()){const auto end=action.path.find('/',start);const auto part=action.path.substr(start,end==std::string::npos?end:end-start);if(part.empty()||part=="."||part=="..")return false;if(end==std::string::npos)break;start=end+1;}
 return true;
}
inline bool validate_favorite_configuration(const FavoriteConfiguration& value){
 if(value.version!=1||value.entries.size()>32)return false;
 std::vector<std::string> ids;
 for(const auto& entry:value.entries){
  if(entry.id.empty()||entry.id.size()>64||!std::all_of(entry.id.begin(),entry.id.end(),[](unsigned char c){return(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-';})||std::find(ids.begin(),ids.end(),entry.id)!=ids.end())return false;
  if(entry.label.empty()||entry.label.size()>128||!std::any_of(entry.label.begin(),entry.label.end(),[](unsigned char c){return c!=32;})||std::any_of(entry.label.begin(),entry.label.end(),[](unsigned char c){return c<32||c==127;}))return false;
  if((entry.action.kind!=GestureAction::Kind::open_screen&&entry.action.kind!=GestureAction::Kind::run_macro)||!validate_gesture_action(entry.action))return false;
  ids.push_back(entry.id);
 }
 return true;
}
inline GestureBindings default_gesture_bindings(bool has_back){
 using K=GestureAction::Kind;auto descriptor=[](K kind){GestureAction result;result.kind=kind;return result;};
 return {{PressButton::enter,{{PressGesture::long_press,descriptor(K::context_menu)},{PressGesture::double_click,descriptor(has_back?K::previous_screen:K::history_back)},{PressGesture::triple,descriptor(K::gesture_help)}}},{has_back?PressButton::back:PressButton::next,{{PressGesture::long_press,descriptor(K::home)},{PressGesture::double_click,descriptor(K::parent)},{PressGesture::triple,descriptor(K::gesture_help)}}}};
}
}
