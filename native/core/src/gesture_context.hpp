#pragma once
#include "internal.hpp"
#include <cstdio>
namespace smoothie_control::detail {
inline bool is_gesture_utility(const std::string& path){return path.rfind("shared/gestures-v1/",0)==0;}
inline constexpr const char* screen_context_path="shared/gestures-v1/screen-context.yaml";
inline constexpr const char* machine_status_path="shared/gestures-v1/machine-status.yaml";

struct ScreenShortcut {std::string label;ContentPath path;};
inline std::optional<ScreenShortcut> screen_shortcut(const ScreenDefinition& definition,const Limits& limits){
 const auto extension=field(definition.extensions,"smoothie:gestures");
 const auto settings=extension?object(*extension):nullptr;
 const auto value=settings?field(*settings,"screen_shortcut"):nullptr;
 const auto shortcut=value?object(*value):nullptr;
 if(!shortcut||shortcut->size()!=2)return {};
 const auto label=string(field(*shortcut,"label"));
 const auto path=string(field(*shortcut,"path"));
 auto normalized=normalize_content_path(path);
 if(label.empty()||label.size()>limits.max_string_bytes||!normalized.ok||normalized.value!=path||is_gesture_utility(path))return {};
 return ScreenShortcut{label,path};
}

inline bool passive_context_node(const NodeDefinition& node,bool menu){
 if(!node.on_change.empty()||!node.widget->extensions.empty()||node.widget->outlet)return false;
 for(const auto& event:node.events)for(const auto& action:event.second){
  if(action.kind==Action::Kind::back)continue;
  if(menu&&node.id=="screen_context_entries"&&action.kind==Action::Kind::invoke_entry)continue;
  return false;
 }
 return std::all_of(node.children.begin(),node.children.end(),[menu](const auto& child){return passive_context_node(child,menu);});
}

inline bool passive_context_screen(const ScreenDefinition& screen,bool menu){
 if(screen.frame!=std::optional<std::string>("none")||!screen.on_enter.empty()||
    !screen.on_leave.empty()||!screen.on_change.empty()||!screen.session_defaults.empty())return false;
 return passive_context_node(screen.root,menu)&&
   std::all_of(screen.variants.begin(),screen.variants.end(),[menu](const auto& variant){return passive_context_node(variant.root,menu);});
}

struct ReorderCollection {const NodeDefinition* node;std::vector<ListItem> items;};
/** Resolve only a stable authored list or the focused button's immediate sibling group. */
inline std::optional<ReorderCollection> reorder_collection(const NodeDefinition* focused,const NodeDefinitions& definitions){
 if(!focused)return std::nullopt;
 const auto* node=focused;
 if(node->kind==PrimitiveKind::button){
  const NodeDefinition* parent=nullptr;
  for(const auto& pair:definitions)if(std::any_of(pair.second->children.begin(),pair.second->children.end(),[&](const NodeDefinition& child){return child.id==node->id;})){
   if(parent)return std::nullopt;
   parent=pair.second.get();
  }
  if(!parent)return std::nullopt;
  node=parent;
 }
 std::vector<ListItem> items;
 if(node->kind==PrimitiveKind::list)items=node->widget->items;
 else if(node->kind==PrimitiveKind::container&&std::all_of(node->children.begin(),node->children.end(),[](const NodeDefinition& child){return child.kind==PrimitiveKind::button;}))
  for(const auto& child:node->children)items.push_back(ListItem{child.id,child.text.value_or(child.a11y.label.value_or(child.id)),std::nullopt});
 std::set<std::string> unique;
 if(items.size()<2||!std::all_of(items.begin(),items.end(),[&](const ListItem& item){return !item.key.empty()&&unique.insert(item.key).second;}))return std::nullopt;
 return ReorderCollection{node,std::move(items)};
}
/** Inert projection for an ordinary authored list; execution still uses the normal action dispatcher. */
inline Array context_entries(const ScreenDefinition& definition,const NodeDefinition* node,const Limits& limits,const NodeDefinitions& definitions){
 Array entries;std::set<std::string> keys;
 auto add=[&](GestureAction::Kind kind,const std::string& text){GestureAction action;action.kind=kind;if(node)action.value=node->widget->step.value_or(1);auto value=encode_gesture_action(action);const auto key=string(field(*object(value),"kind"));entries.emplace_back(Object{{"key",key},{"text",text},{"value",std::move(value)}});keys.insert(key);};
 using K=GestureAction::Kind;
 add(K::item_help,"Help for this item");
 if(node&&(node->kind==PrimitiveKind::number_input||node->kind==PrimitiveKind::text_input||node->kind==PrimitiveKind::toggle||node->kind==PrimitiveKind::list)){
  if(node->widget->value&&(std::holds_alternative<std::string>(node->widget->value->data)||std::holds_alternative<double>(node->widget->value->data)||std::holds_alternative<bool>(node->widget->value->data)))add(K::reset_default,"Reset to authored default");
  add(K::revert_edit,"Revert current edit");
 }
 if(node&&node->kind==PrimitiveKind::number_input){add(K::fine_coarse,"Toggle fine/coarse adjustment");char value[32];std::snprintf(value,sizeof value,"%g",node->widget->step.value_or(1));add(K::increment,"Choose adjustment increment: "+std::string(value));}
 if(reorder_collection(node,definitions)){GestureAction action;action.kind=K::reorder;action.reorder_operation=GestureAction::ReorderOperation::open;entries.emplace_back(Object{{"key","reorder"},{"text","Reorder entries"},{"value",encode_gesture_action(action)}});keys.insert("reorder");}
 if(node&&(node->kind==PrimitiveKind::list||!node->children.empty())){add(K::first,"Jump to first");add(K::last,"Jump to last");}
 keys.insert("machine_controls");keys.insert("gesture_help");
 const auto extension=field(definition.extensions,"smoothie:gestures");const auto fields=extension?object(*extension):nullptr;
 const auto configured=fields?field(*fields,"context_entries"):nullptr;const auto extras=configured?array(*configured):nullptr;
 if(extras&&extras->size()<=limits.max_sequence_items){
  // Reject the entire authored extension if its entry structure is malformed or ambiguous.
  bool valid=true;std::set<std::string> extra_keys;
  for(const auto& entry:*extras){const auto fields_=object(entry);if(!fields_){valid=false;break;}const auto key=string(field(*fields_,"key")),text=string(field(*fields_,"text"));
   if(key.empty()||text.empty()||key.size()>limits.max_string_bytes||text.size()>limits.max_string_bytes||!extra_keys.insert(key).second){valid=false;break;}
   for(const auto& pair:*fields_)if(pair.first!="key"&&pair.first!="text"&&pair.first!="value")valid=false;
  }
  if(valid)for(const auto& entry:*extras){if(entries.size()>=60)break;const auto& fields_=*object(entry);const auto key=string(field(fields_,"key"));const auto value=field(fields_,"value");if(!keys.count(key)&&value&&decode_gesture_action(*value).ok){entries.push_back(entry);keys.insert(key);}}
 }
 add(K::machine_controls,"Machine controls");add(K::gesture_help,"Special-press help");return entries;
}
}

namespace smoothie_control::detail {
inline constexpr std::array<const char*,22> GESTURE_ACTION_LABELS={"No action","Home","History Back","Switch to previous screen","Favorites","Contextual actions","Help for this item","Special-press help","Toggle fine/coarse adjustment","Reset to authored default","Revert current edit","Jump to first","Jump to last","Machine controls","Brightness adjustment","Parent towards root","Open chosen screen","Run chosen macro","Choose adjustment increment","Cycle brightness presets","Reorder entries","Screen context menu"};
inline std::string gesture_action_label(const GestureAction& action){
 std::string label=GESTURE_ACTION_LABELS[std::size_t(action.kind)];using K=GestureAction::Kind;
 if(action.kind==K::parent)return label+" ("+std::to_string(action.levels)+")";
 if(action.kind==K::open_screen)return label+": "+action.path;
 if(action.kind==K::run_macro)return label+": "+action.macro_id;
 if(action.kind==K::increment){char value[32];std::snprintf(value,sizeof value,"%g",action.value);return label+": "+value;}
 if(action.kind==K::reorder&&action.reorder_operation!=GestureAction::ReorderOperation::open){using O=GestureAction::ReorderOperation;if(action.reorder_operation==O::select)return "Select "+action.reorder_id;if(action.reorder_operation==O::move_up)return "Move selected entry up";if(action.reorder_operation==O::move_down)return "Move selected entry down";if(action.reorder_operation==O::save)return "Save entry order";if(action.reorder_operation==O::cancel)return "Cancel reordering";}
 return label;
}
/** Describe active bindings as inert rows; these values are never executable gesture descriptors. */
inline Array gesture_help_rows(const GestureConfiguration& configuration,bool has_back){
 auto bindings=default_gesture_bindings(has_back);for(const auto& button:configuration.bindings)for(const auto& binding:button.second)bindings[button.first][binding.first]=binding.second;
 const std::array<PressButton,8> order={PressButton::enter,PressButton::next,PressButton::back,PressButton::previous,PressButton::up,PressButton::down,PressButton::left,PressButton::right};
 const std::array<const char*,8> names={"back","down","enter","left","next","previous","right","up"};
 const std::array<const char*,8> labels={"Back","Down","Enter / Select","Left","Next","Previous","Right","Up"};
 const std::array<const char*,4> gestures={"single","long","double","triple"};
 const std::array<const char*,4> press_labels={"single press","long press","double click","triple click"};
 Array rows;for(const auto button:order){const auto found=bindings.find(button);if(found==bindings.end())continue;
  for(const auto gesture:{PressGesture::long_press,PressGesture::double_click,PressGesture::triple}){const auto binding=found->second.find(gesture);if(binding==found->second.end())continue;const auto b=std::size_t(button),g=std::size_t(gesture);const auto label=std::string(labels[b])+" "+press_labels[g],action_label=gesture_action_label(binding->second);
   rows.emplace_back(Object{{"key",std::string(names[b])+"-"+gestures[g]},{"text",label+" — "+action_label},{"value",Object{{"button",names[b]},{"gesture",gestures[g]},{"action_kind",*field(*object(encode_gesture_action(binding->second)),"kind")},{"action_label",action_label},{"caption",label+": "+action_label},{"long_ms",configuration.timing.long_ms},{"gap_ms",configuration.timing.gap_ms}}}});
  }
 }
 return rows;
}
}
