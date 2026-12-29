#include "internal.hpp"
#include <smoothie_control/probe.hpp>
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
 bool action(const Action& a,std::size_t depth=0){if(!enumeration(a.kind,std::size_t(Action::Kind::invoke_entry)+1)||!enumeration(a.mode,2)||!enumeration(a.scope,2)||!enumeration(a.intent.kind,20)||depth>3||!text(a.condition)||!text(a.value_expr)||!std::isfinite(a.delay_ms)||a.then.size()>limits_.max_actions_per_dispatch)return false;for(const auto& t:a.then)if(!action(t,depth+1))return false;if(!charge(64)||!text(a.target)||!text(a.key)||!text(a.plugin_id)||!text(a.entry)||!text(a.dialog_id)||!text(a.asset)||!json(a.value)||(a.payload&&!json(*a.payload))||(a.result&&!json(*a.result)))return false;
  if(a.arguments.size()>16)return false;
  for(const auto& [name,value]:a.arguments)if(!text(name)||!text(value))return false;
  if(a.kind==Action::Kind::navigate){
   if(a.expressions.size()>16-a.arguments.size())return false;
   for(const auto& [name,expression]:a.expressions)
    if(a.arguments.count(name)||!text(name)||!text(expression))return false;
  }
  const auto& i=a.intent;if(!text(i.query_kind)||!text(i.axis)||!text(i.output_id)||!text(i.unit)||!text(i.path)||!text(i.prefix)||!text(i.text)||i.axes.size()>limits_.max_sequence_items||!text(i.target)||i.zero_axes.size()>limits_.max_sequence_items)return false;for(const auto& axis:i.axes)if(!text(axis))return false;for(const auto& axis:i.zero_axes)if(!text(axis))return false;
  const auto& d=a.dialog;if(!text(d.id)||!text(d.text)||d.choices.size()>limits_.max_sequence_items||(d.input&&!enumeration(d.input->kind,2)))return false;for(const auto& c:d.choices)if(!text(c.id)||!text(c.label))return false;return true;
 }
 bool actions(const std::vector<Action>& list){if(list.size()>limits_.max_actions_per_dispatch)return false;for(const auto& a:list)if(!action(a))return false;return true;}
 bool triggers(const std::vector<ChangeTrigger>& list){if(list.size()>32)return false;for(const auto& t:list)if(!text(t.id)||!text(t.watch)||t.then.size()>16||!actions(t.then))return false;return true;}
 bool node(const NodeDefinition& n,std::size_t depth){if(depth>limits_.max_depth||++nodes_>limits_.max_nodes||!enumeration(n.kind,13)||!charge(192))return false;
  const auto& l=n.layout;if(!enumeration(l.direction,2)||!enumeration(l.width.kind,3)||!enumeration(l.height.kind,3)||!enumeration(l.basis.kind,3)||!enumeration(l.align,4)||!enumeration(l.justify,4)||!enumeration(l.overflow,2))return false;
  if(!text(n.id)||!text(n.text)||!text(n.asset)||!text(n.widget->placeholder)||!text(n.widget->selected_key)||!text(n.visible_when)||!text(n.enabled_when)||!text(n.a11y.label)||!text(n.a11y.description)||!text(n.a11y.disabled_reason)||!text(n.a11y.role)||!text(n.widget->fit)||!text(n.text_wrap)||!text(n.overflow)||!text(n.text_align)||!text(n.style.foreground)||!text(n.style.background)||!text(n.style.border_color)||!text(n.style.text_role)||(n.widget->value&&!json(*n.widget->value)))return false;
  if(n.bindings.size()>limits_.max_mapping_properties||n.events.size()>limits_.max_mapping_properties||n.children.size()>limits_.max_sequence_items||n.widget->items.size()>limits_.max_sequence_items||(n.widget->draw&&(!json(*n.widget->draw)||(array(*n.widget->draw)&&array(*n.widget->draw)->size()>limits_.max_draw_primitives))))return false;
  for(const auto& kv:n.bindings)if(!text(kv.first)||!text(kv.second))return false;
  for(const auto& kv:n.events)if(!text(kv.first)||!actions(kv.second))return false;
  for(const auto& i:n.widget->items)if(!text(i.key)||!text(i.text)||(i.value&&!json(*i.value)))return false;
  if(!triggers(n.on_change)||!mapping(n.widget->extensions))return false;
  for(const auto& child:n.children)if(!node(child,depth+1))return false;
  return true;
 }
public:
 explicit ScreenBudget(const Limits& limits):limits_(limits),remaining_(limits.max_document_bytes){}
 Result<void> screen(const ScreenDefinition& s){bool valid=text(s.schema_version)&&text(s.id)&&text(s.title)&&text(s.icon)&&text(s.title_bind)&&text(s.icon_bind)&&text(s.requires_)&&text(s.theme)&&text(s.initial_focus)&&mapping(s.state_defaults)&&mapping(s.session_defaults)&&mapping(s.extensions)&&actions(s.on_enter)&&actions(s.on_leave)&&triggers(s.on_change)&&s.variants.size()<=limits_.max_sequence_items&&node(s.root,0);
  if(valid)valid=s.parameters.size()<=16;
  if(valid)for(const auto& [name,parameter]:s.parameters){
   if(!text(name)||!text(parameter.default_value)||parameter.values.size()>32){valid=false;break;}
   if(!std::all_of(parameter.values.begin(),parameter.values.end(),[&](const auto& value){return text(value);})){valid=false;break;}
  }
  if(valid)for(const auto& variant:s.variants)if(!text(variant.when)||(variant.shape&&!enumeration(*variant.shape,2))||!node(variant.root,0)){valid=false;break;}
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
 valid=valid&&budget.map(t.primitives,[&](const ThemePartStyle& style){return budget.charge(128+64*(style.states.size()+(style.edges?style.edges->size():0)+(style.shadows?style.shadows->size():0)+(style.text_shadows?style.text_shadows->size():0)+(style.brackets?1:0)));})&&budget.charge(64)&&(!t.backdrop||budget.charge(64+32*(t.backdrop->stops.size()+t.backdrop->shapes.size())));
 return envelope_result(valid);
}
Result<void> preflight_machine(const MachineSnapshot& s,const Limits& limits){
 EnvelopeBudget budget(limits);bool valid=budget.charge(512)&&std::size_t(s.connection_state)<5&&valid_time(s.timestamp)&&(!s.status_observed_at||valid_time(*s.status_observed_at))&&budget.text(s.machine_state)&&budget.text(s.job.state)&&(!s.job.path||budget.text(*s.job.path))&&(!s.job.reported_name||budget.text(*s.job.reported_name))&&(!s.job.progress||budget.measurement(*s.job.progress));
 if(s.probe_history){
  unsigned reports=0,points=0;
  std::set<U32> runs;
  if(s.probe_history->size()>80)return envelope_result(false);
  for(const auto& h:*s.probe_history){
   valid=valid&&probe::find(h.routine)&&h.session==s.session_id&&h.run&&runs.insert(h.run).second&&
    h.system>=1&&h.system<=6&&h.configuration&&h.timestamp&&valid_time(h.timestamp)&&
    !h.machine.empty()&&budget.text(h.machine)&&budget.text(h.routine)&&budget.text(h.report)&&
    h.report.size()<=1024&&budget.charge(96)&&h.x.has_value()==h.y.has_value()&&(h.x||!h.report.empty());
   if(!h.report.empty())++reports;
   if(h.x&&h.y){++points;valid=valid&&std::abs(*h.x)<=1e8&&std::abs(*h.y)<=1e8;}
  }
  valid=valid&&reports<=40&&points<=40;
 }
 if(s.probing){
  const auto& update=*s.probing;
  valid=valid&&update.run&&update.session==s.session_id&&(probe::find(update.routine)||update.routine=="fit_probe")&&
   budget.text(update.routine)&&budget.text(update.stage)&&budget.text(update.review)&&
   (update.position.empty()||update.position.size()==3)&&(update.leg_start.empty()||update.leg_start.size()==3)&&(update.destination.empty()||update.destination.size()==3)&&
   update.contacts.size()<=576&&update.contacts.size()%6==0&&update.scan_samples.size()<=32&&update.scan_samples.size()%4==0;
  if(!update.scan_samples.empty()){
   valid=valid&&(update.routine=="box_centre"||update.routine=="stock_envelope"||update.routine=="outside_width");
   unsigned sides=0;
   for(std::size_t i=3;valid&&i<update.scan_samples.size();i+=4){
    const auto flag=update.scan_samples[i];
    valid=sides<(update.routine=="outside_width"?2u:4u)&&
     (flag==0||(flag==1&&(i==3||update.scan_samples[i-4]==0)));
    if(flag==0)++sides;
   }
  }
  if(valid)for(const auto* values:{&update.position,&update.leg_start,&update.destination,&update.contacts,&update.scan_samples}){
   valid=valid&&budget.charge(values->size()*sizeof(double));
   for(double v:*values)if(!std::isfinite(v)||std::abs(v)>1e8)valid=false;
  }
 }
 valid=valid&&budget.text(s.interface_profile.status)&&budget.text(s.interface_profile.source)&&budget.text(s.interface_profile.hotend_output)&&budget.text(s.interface_profile.bed_output)&&budget.text(s.interface_profile.fan_output)&&budget.text(s.interface_profile.spindle_output)&&budget.text(s.interface_profile.hotend_unit)&&budget.text(s.interface_profile.bed_unit)&&budget.text(s.interface_profile.fan_unit)&&budget.text(s.interface_profile.spindle_unit)&&budget.charge(160);
 if(s.interface_profile.fan_outputs){
  const auto& fans=*s.interface_profile.fan_outputs;
  valid=valid&&fans.size()<=32;
  for(const auto& fan:fans) valid=valid&&budget.charge(48)&&budget.text(fan.id)&&budget.text(fan.unit);
 }
 valid=valid&&budget.map(s.capabilities,[&](bool){return budget.charge(8);});
 if(s.configured_axes)valid=valid&&s.configured_axes->size()<=6&&budget.map(*s.configured_axes,[&](const std::string& id){return !id.empty()&&budget.text(id);});
 for(const auto* values:{&s.axes,&s.outputs,&s.temperatures,&s.machine_axes,&s.work_axes,&s.status_work_axes,&s.status_machine_axes,&s.targets})valid=valid&&budget.map(*values,[&](const Measurement& value){return budget.measurement(value);});
 valid=valid&&budget.map(s.configured_axis_limits,[&](const AxisLimits& bounds){
  return budget.charge(32)&&(!bounds.min||std::isfinite(*bounds.min))&&(!bounds.max||std::isfinite(*bounds.max))&&
   (!bounds.min||!bounds.max||*bounds.min<=*bounds.max)&&
   (!bounds.max_feed_rate||(std::isfinite(*bounds.max_feed_rate)&&*bounds.max_feed_rate>0));
 });
 for(const auto* values:{&s.homed,&s.endstops})valid=valid&&budget.map(*values,[&](const std::string& value){return budget.text(value);});
 const auto measurement=[&](const std::optional<Measurement>& value){return !value||budget.measurement(*value);};
 for(const auto* value:{&s.job.total,&s.job.percent,&s.job.elapsed_s,&s.job.remaining_s,&s.job.layer,&s.job.layer_count,&s.tool,&s.work_offset})valid=valid&&measurement(*value);
 if(s.overrides)valid=valid&&budget.charge(32)&&measurement(s.overrides->feed)&&measurement(s.overrides->speed)&&measurement(s.overrides->flow);
 if(s.spindle)valid=valid&&budget.charge(16)&&measurement(s.spindle->speed);
 if(s.laser)valid=valid&&budget.charge(16)&&measurement(s.laser->power);
 const auto label=[&](const std::optional<std::string>& value,const std::set<std::string>& allowed){return !value||(allowed.count(*value)&&budget.text(*value));};
 valid=valid&&label(s.probe,{"triggered","open","unknown"})&&label(s.door,{"open","closed","unknown"})&&label(s.coolant,{"on","off","unknown"})&&label(s.light,{"on","off","unknown"});
 if(s.sd_present)valid=valid&&budget.charge(8);
 if(s.power)valid=valid&&budget.charge(32)&&label(s.power->state,{"on","off","unknown"})&&measurement(s.power->voltage)&&measurement(s.power->current);
 if(s.network)valid=valid&&budget.charge(32)&&(!s.network->ssid||budget.text(*s.network->ssid))&&(!s.network->ip||budget.text(*s.network->ip))&&measurement(s.network->rssi);
 if(s.fans){if(s.fans->size()>limits.max_sequence_items)return envelope_result(false);std::set<std::string> ids;for(const auto& fan:*s.fans)valid=valid&&ids.insert(fan.id).second&&budget.text(fan.id)&&budget.charge(32)&&budget.measurement(fan.percent)&&measurement(fan.rpm);}
 if(s.job_listing){if(s.job_listing->entries.size()>limits.max_sequence_items)return envelope_result(false);valid=valid&&budget.charge(32)&&(!s.job_listing->prefix||budget.text(*s.job_listing->prefix));for(const auto& entry:s.job_listing->entries)valid=valid&&budget.text(entry.path)&&budget.text(entry.kind)&&budget.charge(32)&&(entry.kind=="directory"||entry.kind=="unknown");}
 if(s.alarms.size()>limits.max_sequence_items)return envelope_result(false);
 for(const auto& alarm:s.alarms)valid=valid&&budget.text(alarm.code)&&budget.text(alarm.message)&&budget.charge(32);
 return envelope_result(valid);
}

}
