#include "internal.hpp"
namespace smoothie_control::detail {
namespace {
// Native hosts can construct typed values directly. Bound them before serialization
// allocates a second representation; semantic decoders remain the final authority.
class ScreenBudget {
 const Limits& limits_;std::size_t remaining_,nodes_=0;std::optional<ScError> error_;
 bool charge(std::size_t n){if(n>remaining_){error_=sc_error("limit_exceeded","Typed screen aggregate budget exceeded");return false;}remaining_-=n;return true;}
 bool text(const std::string& s){if(s.size()>limits_.max_string_bytes||!valid_utf8(s)){error_=sc_error("limit_exceeded","Typed screen scalar exceeds limits");return false;}return charge(s.size()+2);}
 bool text(const std::optional<std::string>& s){return !s||text(*s);}
 bool json(const JsonValue& value,std::size_t depth=0){if(depth>limits_.max_depth||!charge(2))return false;if(auto s=std::get_if<std::string>(&value.data))return text(*s);if(auto a=array(value)){if(a->size()>limits_.max_sequence_items)return false;for(const auto& item:*a)if(!json(item,depth+1))return false;}else if(auto o=object(value)){if(o->size()>limits_.max_mapping_properties)return false;for(const auto& kv:*o)if(!text(kv.first)||!json(kv.second,depth+1))return false;}else if(!charge(14))return false;return true;}
 template<class E> bool enumeration(E value,std::size_t count){return std::size_t(value)<count;}
 bool mapping(const Object& value){if(value.size()>limits_.max_mapping_properties||!charge(2))return false;for(const auto& kv:value)if(!text(kv.first)||!json(kv.second,1))return false;return true;}
 bool action(const Action& a){if(!enumeration(a.kind,8)||!enumeration(a.mode,2)||!enumeration(a.scope,2)||!enumeration(a.intent.kind,15))return false;if(!charge(64)||!text(a.target)||!text(a.key)||!text(a.plugin_id)||!text(a.entry)||!text(a.dialog_id)||!text(a.asset)||!json(a.value)||a.payload&&!json(*a.payload)||a.result&&!json(*a.result))return false;
  const auto& i=a.intent;if(!text(i.query_kind)||!text(i.axis)||!text(i.output_id)||!text(i.unit)||!text(i.path)||!text(i.text)||i.axes.size()>limits_.max_sequence_items)return false;for(const auto& axis:i.axes)if(!text(axis))return false;
  const auto& d=a.dialog;if(!text(d.id)||!text(d.text)||d.choices.size()>limits_.max_sequence_items||d.input&&!enumeration(d.input->kind,2))return false;for(const auto& c:d.choices)if(!text(c.id)||!text(c.label))return false;return true;
 }
 bool actions(const std::vector<Action>& list){if(list.size()>limits_.max_actions_per_dispatch)return false;for(const auto& a:list)if(!action(a))return false;return true;}
 bool node(const NodeDefinition& n,std::size_t depth){if(depth>limits_.max_depth||++nodes_>limits_.max_nodes||!enumeration(n.kind,12)||!charge(192))return false;
  const auto& l=n.layout;if(!enumeration(l.direction,2)||!enumeration(l.width.kind,3)||!enumeration(l.height.kind,3)||!enumeration(l.basis.kind,3)||!enumeration(l.align,4)||!enumeration(l.justify,4)||!enumeration(l.overflow,2))return false;
  if(!text(n.id)||!text(n.text)||!text(n.asset)||!text(n.placeholder)||!text(n.selected_key)||!text(n.visible_when)||!text(n.enabled_when)||!text(n.a11y.label)||!text(n.a11y.description)||!text(n.a11y.disabled_reason)||!text(n.style.foreground)||!text(n.style.background)||!text(n.style.border_color)||!text(n.style.text_role)||n.value&&!json(*n.value))return false;
  if(n.bindings.size()>limits_.max_mapping_properties||n.events.size()>limits_.max_mapping_properties||n.children.size()>limits_.max_sequence_items||n.items.size()>limits_.max_sequence_items||n.draw.size()>limits_.max_draw_primitives)return false;
  for(const auto& kv:n.bindings)if(!text(kv.first)||!text(kv.second))return false;for(const auto& kv:n.events)if(!text(kv.first)||!actions(kv.second))return false;
  for(const auto& i:n.items)if(!text(i.key)||!text(i.text)||i.value&&!json(*i.value))return false;
  for(const auto& d:n.draw){if(!enumeration(d.kind,8)||d.points.size()>limits_.max_sequence_items||!charge(d.points.size()*32+64)||!text(d.color)||!text(d.text)||!text(d.text_role)||!text(d.asset))return false;}
  if(!mapping(n.extensions))return false;for(const auto& child:n.children)if(!node(child,depth+1))return false;return true;
 }
public:
 explicit ScreenBudget(const Limits& limits):limits_(limits),remaining_(limits.max_document_bytes){}
 Result<void> screen(const ScreenDefinition& s){bool valid=text(s.schema_version)&&text(s.id)&&text(s.title)&&text(s.theme)&&text(s.initial_focus)&&mapping(s.state_defaults)&&mapping(s.extensions)&&actions(s.on_enter)&&actions(s.on_leave)&&s.variants.size()<=limits_.max_sequence_items&&node(s.root,0);
  if(valid)for(const auto& variant:s.variants)if(variant.shape&&!enumeration(*variant.shape,2)||!node(variant.root,0)){valid=false;break;}
  return valid?Result<void>::success():Result<void>::failure(error_.value_or(sc_error("limit_exceeded","Typed screen invalid enum, depth, count or byte limit")));
 }
 Result<void> one_action(const Action& value){return action(value)?Result<void>::success():Result<void>::failure(error_.value_or(sc_error("limit_exceeded","Typed action exceeds resource or enum limits")));}
};
}
Result<void> preflight_screen(const ScreenDefinition& screen,const Limits& limits){return ScreenBudget(limits).screen(screen);}
Result<void> preflight_action(const Action& action,const Limits& limits){return ScreenBudget(limits).one_action(action);}
namespace {
class EnvelopeBudget {
 const Limits& limits_;std::size_t remaining_;
public:
 explicit EnvelopeBudget(const Limits& limits):limits_(limits),remaining_(limits.max_document_bytes){}
 bool charge(std::size_t bytes){if(bytes>remaining_)return false;remaining_-=bytes;return true;}
 bool text(const std::string& value){return value.size()<=limits_.max_string_bytes&&valid_utf8(value)&&charge(value.size()+2);}
 template<class T,class F>bool map(const std::map<std::string,T>& values,F check){if(values.size()>limits_.max_mapping_properties||!charge(2))return false;for(const auto& item:values)if(!text(item.first)||!check(item.second))return false;return true;}
 bool measurement(const Measurement& value){return std::size_t(value.validity)<3&&valid_time(value.observed_at)&&text(value.unit)&&charge(96)&&(!value.value||(std::isfinite(*value.value)&&(std::floor(*value.value)!=*value.value||safe_integer(*value.value))));}
};
Result<void> envelope_result(bool valid){return valid?Result<void>::success():Result<void>::failure(sc_error("limit_exceeded","Typed host envelope exceeds resource or scalar limits"));}
}
Result<void> preflight_theme(const ThemeTokens& t,const Limits& limits){
 EnvelopeBudget budget(limits);bool valid=budget.charge(256)&&budget.text(t.schema_version)&&budget.text(t.id)&&(!t.extends||budget.text(*t.extends))&&budget.text(t.focus.color)&&budget.text(t.states.busy_label)&&budget.text(t.states.error_label);
 valid=valid&&budget.map(t.colors,[&](const std::string& value){return budget.text(value);})&&budget.map(t.text,[&](const TextToken&){return budget.charge(96);});
 for(const auto* values:{&t.spacing,&t.radii,&t.borders,&t.sizing})valid=valid&&budget.map(*values,[&](double){return budget.charge(16);});
 return envelope_result(valid);
}
Result<void> preflight_machine(const MachineSnapshot& s,const Limits& limits){
 EnvelopeBudget budget(limits);bool valid=budget.charge(512)&&std::size_t(s.connection_state)<5&&valid_time(s.timestamp)&&budget.text(s.machine_state)&&budget.text(s.job.state)&&(!s.job.path||budget.text(*s.job.path))&&(!s.job.progress||budget.measurement(*s.job.progress));
 valid=valid&&budget.map(s.capabilities,[&](bool){return budget.charge(8);});
 for(const auto* values:{&s.axes,&s.outputs,&s.temperatures,&s.machine_axes,&s.work_axes})valid=valid&&budget.map(*values,[&](const Measurement& value){return budget.measurement(value);});
 for(const auto* values:{&s.homed,&s.endstops})valid=valid&&budget.map(*values,[&](const std::string& value){return budget.text(value);});
 if(s.alarms.size()>limits.max_sequence_items)return envelope_result(false);for(const auto& alarm:s.alarms)valid=valid&&budget.text(alarm.code)&&budget.text(alarm.message)&&budget.charge(32);
 return envelope_result(valid);
}

}
