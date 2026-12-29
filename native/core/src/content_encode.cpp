#include "internal.hpp"
#include "file_size.hpp"
#include <smoothie_control/probe.hpp>
#include <set>
namespace smoothie_control::detail {
namespace {
template<std::size_t N,class E>const char* enum_name(const char* const (&names)[N],E value){return std::size_t(value)<N?names[std::size_t(value)]:"__invalid_enum";}
JsonValue length_json(const Length& l){if(l.kind==Length::Kind::fixed)return JsonValue(l.value);if(l.kind==Length::Kind::percent)return JsonValue(Object{{"percent",l.value}});return JsonValue("auto");}
JsonValue layout_json(const LayoutDefinition& l){Object o{{"direction",l.direction==LayoutDefinition::Direction::row?"row":"column"},{"width",length_json(l.width)},{"height",length_json(l.height)},{"basis",length_json(l.basis)},{"grow",l.grow},{"shrink",l.shrink},{"min_width",l.min_width_percent?JsonValue(Object{{"percent",*l.min_width_percent}}):JsonValue(l.min_width)},{"min_height",l.min_height_percent?JsonValue(Object{{"percent",*l.min_height_percent}}):JsonValue(l.min_height)},{"gap",l.gap_token.empty()?JsonValue(l.gap):JsonValue(l.gap_token)},{"align",l.align==LayoutDefinition::Align::start?"start":l.align==LayoutDefinition::Align::center?"center":l.align==LayoutDefinition::Align::end?"end":"stretch"},{"justify",l.justify==LayoutDefinition::Justify::center?"center":l.justify==LayoutDefinition::Justify::end?"end":l.justify==LayoutDefinition::Justify::space_between?"space_between":"start"},{"wrap",l.wrap},{"overflow",l.overflow==LayoutDefinition::Overflow::scroll?"scroll":"clip"},{"outer_circle",l.outer_circle}};if(!l.padding_token.empty())o["padding"]=l.padding_token;else if(l.padding_set||l.padding.top!=0||l.padding.right!=0||l.padding.bottom!=0||l.padding.left!=0)o["padding"]=Object{{"top",l.padding.top},{"right",l.padding.right},{"bottom",l.padding.bottom},{"left",l.padding.left}};if(l.max_width_percent)o["max_width"]=Object{{"percent",*l.max_width_percent}};else if(l.max_width)o["max_width"]=*l.max_width;if(l.max_height_percent)o["max_height"]=Object{{"percent",*l.max_height_percent}};else if(l.max_height)o["max_height"]=*l.max_height;if(l.aspect_ratio)o["aspect_ratio"]=*l.aspect_ratio;if(!l.margin_token.empty())o["margin"]=l.margin_token;else if(l.margin.top!=0||l.margin.right!=0||l.margin.bottom!=0||l.margin.left!=0)o["margin"]=Object{{"top",l.margin.top},{"right",l.margin.right},{"bottom",l.margin.bottom},{"left",l.margin.left}};if(l.focus_order)o["focus_order"]=*l.focus_order;if(l.position==LayoutDefinition::Position::absolute)o["position"]="absolute";if(l.z!=0)o["z"]=l.z;if(l.overlay)o["overlay"]=true;for(auto pair:{std::pair<const char*,const std::optional<Inset>*>{"top",&l.top},{"right",&l.right},{"bottom",&l.bottom},{"left",&l.left}})if(*pair.second)o[pair.first]=(*pair.second)->is_percent?JsonValue(Object{{"percent",(*pair.second)->value}}):JsonValue((*pair.second)->value);return JsonValue(std::move(o));}
JsonValue dialog_json(const DialogDefinition& d){Array choices;for(const auto& c:d.choices)choices.emplace_back(Object{{"id",c.id},{"label",c.label}});Object o{{"id",d.id},{"text",d.text},{"cancelable",d.cancelable},{"choices",std::move(choices)}};if(d.input){Object i{{"kind",d.input->kind==DialogInput::Kind::text?"text":"number"}};if(d.input->max_length)i["max_length"]=double(*d.input->max_length);if(d.input->min)i["min"]=*d.input->min;if(d.input->max)i["max"]=*d.input->max;o["input"]=std::move(i);}return JsonValue(std::move(o));}
JsonValue intent_json(const MachineIntent& i){using K=MachineIntent::Kind;const auto& names=MachineIntent::names;Object o{{"kind",enum_name(names,i.kind)}};if(i.kind==K::query)o["query_kind"]=i.query_kind;else if(i.kind==K::home){Array axes;for(const auto& a:i.axes)axes.emplace_back(a);o["axes"]=std::move(axes);}else if(i.kind==K::jog||i.kind==K::probe_search){
 o["axis"]=i.axis;o["delta"]=i.delta;o["feed_rate"]=i.feed_rate;
 if(i.kind==K::probe_search&&i.probe_sample)o["probe_sample"]=true;
}else if(i.kind==K::probe_cycle){
 o["target"]=i.target;
 if(i.selection){
  const auto& selection=*i.selection;
  Object values,options;
  for(const auto& item:selection.values)values[item.first]=item.second;
  for(const auto& item:selection.options)options[item.first]=item.second;
  o["selection"]=Object{{"routine",selection.routine},{"session",double(selection.session)},{"run",double(selection.run)},
                        {"values",std::move(values)},{"options",std::move(options)}};
 }
}else if(i.kind==K::set_output){o["output_id"]=i.output_id;o["value"]=i.value;o["unit"]=i.unit;}else if(i.kind==K::job_delete||i.kind==K::job_move||i.kind==K::job_select||((i.kind==K::job_list||i.kind==K::job_start||i.kind==K::job_cancel)&&!i.path.empty()))o["path"]=i.path;if(i.kind==K::job_move)o["target"]=i.target;if(i.kind==K::job_list&&!i.prefix.empty())o["prefix"]=i.prefix;else if(i.kind==K::console_command)o["text"]=i.text;else if(i.kind==K::set_override){o["target"]=i.target;o["percent"]=i.percent;}else if(i.kind==K::set_babystep){o["axis"]=i.axis;o["delta"]=i.delta;}else if(i.kind==K::set_z_offset)o["value"]=i.value;else if(i.kind==K::set_tool)o["tool"]=i.tool;else if(i.kind==K::set_work_offset){o["index"]=i.index;if(i.zero_axes_present||!i.zero_axes.empty()){Array axes;for(const auto& a:i.zero_axes)axes.emplace_back(a);o["zero_axes"]=std::move(axes);}}if(i.kind==K::move_absolute_xy){
 o["feed_rate"]=i.feed_rate;
 if(const auto& t=i.absolute_target)
  o["absolute_target"]=Object{{"x",t->x},{"y",t->y},{"origin_x",t->origin_x},{"origin_y",t->origin_y},
                                {"session_id",double(t->session_id)},{"work_offset",double(t->work_offset)}};
}return JsonValue(std::move(o));}
}
void set_intent_field(Object& fields, const std::string& path, JsonValue value){
 const std::string prefix="absolute_target.";
 if(path.compare(0,prefix.size(),prefix)==0){
  auto it=fields.find("absolute_target");
  if(it!=fields.end())if(auto* target=std::get_if<Object>(&it->second.data))
   (*target)[path.substr(prefix.size())]=std::move(value);
  return;
 }
 fields[path]=std::move(value);
}
JsonValue machine_intent_json(const MachineIntent& i){return intent_json(i);}
JsonValue action_json(const Action& a){using K=Action::Kind;const char* names[]={"navigate","back","set_state","run_plugin","machine_request","play_sound","show_dialog","close_dialog","start_timer","cancel_timer","set_setting","gesture","invoke_entry"};Object o{{"kind",enum_name(names,a.kind)}};if(a.condition)o["if"]=*a.condition;switch(a.kind){case K::navigate:
 if(!a.arguments.empty()||!a.expressions.empty()){
  Object arguments;
  for(const auto& [name,value]:a.arguments)arguments.emplace(name,value);
  for(const auto& [name,expression]:a.expressions)arguments.emplace(name,Object{{"expr",expression}});
  o["arguments"]=std::move(arguments);
 }
 o["target"]=a.target;o["mode"]=a.mode==Action::NavigationMode::push?"push":"replace";break;case K::back:break;case K::set_state:o["scope"]=a.scope==Action::Scope::screen?"screen":"session";o["key"]=a.key;o["value"]=a.value_expr?JsonValue(Object{{"expr",*a.value_expr}}):a.value;break;case K::set_setting:o["key"]=a.key;o["value"]=a.value_expr?JsonValue(Object{{"expr",*a.value_expr}}):a.value;break;case K::run_plugin:o["plugin_id"]=a.plugin_id;o["entry"]=a.entry;if(a.payload)o["payload"]=*a.payload;break;case K::machine_request:{auto intent=intent_json(a.intent);auto& fields=std::get<Object>(intent.data);for(const auto& kv:a.expressions)set_intent_field(fields,kv.first,JsonValue(Object{{"expr",kv.second}}));o["intent"]=std::move(intent);break;}case K::play_sound:if(a.asset)o["asset"]=*a.asset;if(a.tone)o["tone"]=Object{{"frequency_hz",a.tone->frequency_hz},{"duration_ms",a.tone->duration_ms}};break;case K::show_dialog:o["dialog"]=dialog_json(a.dialog);if(a.value_expr)o["text_expr"]=*a.value_expr;break;case K::close_dialog:o["dialog_id"]=a.dialog_id;if(a.result)o["result"]=*a.result;break;case K::start_timer:{o["key"]=a.key;o["delay_ms"]=a.delay_ms;if(a.repeat)o["repeat"]=true;if(!a.then.empty()){Array then;for(const auto& t:a.then)then.push_back(action_json(t));o["then"]=std::move(then);}break;}case K::cancel_timer:o["key"]=a.key;break;case K::gesture:o["action"]=encode_gesture_action(a.gesture);break;case K::invoke_entry:break;}return JsonValue(std::move(o));}
namespace {
JsonValue actions_json(const std::vector<Action>& actions){Array out;for(const auto& a:actions)out.push_back(action_json(a));return JsonValue(std::move(out));}
JsonValue node_json(const NodeDefinition& n){const char* names[]={"container","text","image","icon","button","value","progress","toggle","number_input","text_input","list","canvas","svg"};Object o{{"id",n.id},{"kind",enum_name(names,n.kind)},{"layout",layout_json(n.layout)}};Object style;for(auto pair:{std::pair<const char*,const std::optional<std::string>*>{"foreground",&n.style.foreground},{"background",&n.style.background},{"border_color",&n.style.border_color},{"text_role",&n.style.text_role}})if(*pair.second)style[pair.first]=**pair.second;for(auto pair:{std::pair<const char*,const std::optional<double>*>{"border_width",&n.style.border_width},{"radius",&n.style.radius},{"opacity",&n.style.opacity}})if(*pair.second)style[pair.first]=**pair.second;if(!style.empty())o["style"]=std::move(style);Object a11y;if(n.a11y.label)a11y["label"]=*n.a11y.label;if(n.a11y.description)a11y["description"]=*n.a11y.description;if(n.a11y.disabled_reason)a11y["disabled_reason"]=*n.a11y.disabled_reason;if(n.a11y.role)a11y["role"]=*n.a11y.role;if(!a11y.empty())o["a11y"]=std::move(a11y);if(n.visible_when)o["visible_when"]=*n.visible_when;if(n.enabled_when)o["enabled_when"]=*n.enabled_when;Object bindings;for(const auto& kv:n.bindings)bindings[kv.first]=kv.second;if(!bindings.empty())o["bindings"]=std::move(bindings);Object events;for(const auto& kv:n.events)events[kv.first]=actions_json(kv.second);if(!events.empty())o["events"]=std::move(events);if(!n.on_change.empty())o["on_change"]=change_triggers_json(n.on_change);if(!n.children.empty()){Array children;for(const auto& c:n.children)children.push_back(node_json(c));o["children"]=std::move(children);}if(n.widget->outlet)o["outlet"]=true;if(n.text)o["text"]=*n.text;if(n.short_text)o["short_text"]=*n.short_text;if(n.asset)o["asset"]=*n.asset;if(n.widget->value)o["value"]=*n.widget->value;if(n.widget->min)o["min"]=*n.widget->min;if(n.widget->max)o["max"]=*n.widget->max;if(n.widget->step)o["step"]=*n.widget->step;if(n.widget->max_length)o["max_length"]=double(*n.widget->max_length);if(n.widget->placeholder)o["placeholder"]=*n.widget->placeholder;if(n.widget->secret)o["secret"]=*n.widget->secret;if(n.widget->charset)o["charset"]=*n.widget->charset;if(n.text_wrap)o["wrap"]=*n.text_wrap;if(n.max_lines)o["max_lines"]=double(*n.max_lines);if(n.overflow)o["overflow"]=*n.overflow;if(n.text_align)o["text_align"]=*n.text_align;if(n.text_rotation)o["text_rotation"]=double(n.text_rotation);if(n.icon_stack)o["icon_stack"]=true;if(n.widget->animate_fps)o["animate"]=Object{{"fps",*n.widget->animate_fps}};if(n.kind==PrimitiveKind::list){Array items;for(const auto& item:n.widget->items){Object i{{"key",item.key},{"text",item.text}};if(item.value)i["value"]=*item.value;items.emplace_back(std::move(i));}o["items"]=std::move(items);o["window_start"]=double(n.widget->window_start);o["window_size"]=double(n.widget->window_size);if(n.widget->selected_key)o["selected_key"]=*n.widget->selected_key;}if(n.widget->draw)o["draw"]=*n.widget->draw;if(n.widget->view_box)o["view_box"]=Array{(*n.widget->view_box)[0],(*n.widget->view_box)[1],(*n.widget->view_box)[2],(*n.widget->view_box)[3]};if(n.widget->fit)o["fit"]=*n.widget->fit;if(!n.widget->extensions.empty())o["extensions"]=n.widget->extensions;return JsonValue(std::move(o));}
}
JsonValue screen_json(const ScreenDefinition& s){Object o{{"schema_version",s.schema_version},{"id",s.id},{"root",node_json(s.root)},{"state_defaults",s.state_defaults},{"on_enter",actions_json(s.on_enter)},{"on_leave",actions_json(s.on_leave)}};
 if(!s.parameters.empty()){
  Object parameters;
  for(const auto& [name,parameter]:s.parameters){
   Array values;
   for(const auto& value:parameter.values)values.emplace_back(value);
   parameters.emplace(name,Object{{"values",std::move(values)},{"default",parameter.default_value}});
  }
  o["parameters"]=std::move(parameters);
 }
 if(!s.on_change.empty()){o["on_change"]=change_triggers_json(s.on_change);}
 if(s.title)o["title"]=*s.title;
 if(s.icon)o["icon"]=*s.icon;
 if(s.title_bind)o["title_bind"]=*s.title_bind;
 if(s.icon_bind)o["icon_bind"]=*s.icon_bind;
 if(s.requires_)o["requires"]=*s.requires_;
 if(s.theme)o["theme"]=*s.theme;
 if(s.frame)o["frame"]=*s.frame;
 if(s.initial_focus)o["initial_focus"]=*s.initial_focus;
 if(!s.session_defaults.empty())o["session_defaults"]=s.session_defaults;
 if(s.animate_fps)o["animate"]=Object{{"fps",*s.animate_fps}};
 if(!s.extensions.empty())o["extensions"]=s.extensions;
 Array variants;
 for(const auto& v:s.variants){
  Object a{{"priority",v.priority},{"root",node_json(v.root)}};
  for(auto pair:{std::pair<const char*,const std::optional<double>*>{"min_width",&v.min_width},{"max_width",&v.max_width},{"min_height",&v.min_height},{"max_height",&v.max_height},{"density",&v.density}}){
   if(*pair.second)a[pair.first]=**pair.second;
  }
  if(v.when)a["when"]=*v.when;
  if(v.shape)a["shape"]=*v.shape==Viewport::Shape::round?"round":"rect";
  variants.emplace_back(std::move(a));
 }
 o["variants"]=std::move(variants);
 return JsonValue(std::move(o));
}
JsonValue theme_json(const ThemeTokens& t){Object colors,text,spacing,radii,borders,sizing,insets;for(const auto& kv:t.insets)insets[kv.first]=kv.second;for(const auto& kv:t.colors)colors[kv.first]=kv.second;for(const auto& kv:t.text){Object token{{"size",kv.second.size},{"weight",kv.second.weight},{"line_height",kv.second.line_height}};if(kv.second.letter_spacing!=0)token["letter_spacing"]=kv.second.letter_spacing;if(kv.second.uppercase)token["uppercase"]=true;if(kv.second.mono)token["mono"]=true;text[kv.first]=std::move(token);}
 for(auto pair:{std::pair<const std::map<std::string,double>*,Object*>{&t.spacing,&spacing},{&t.radii,&radii},{&t.borders,&borders},{&t.sizing,&sizing}})for(const auto& kv:*pair.first)(*pair.second)[kv.first]=kv.second;
 Object o{{"schema_version",t.schema_version},{"id",t.id},{"colors",std::move(colors)},{"text",std::move(text)},{"spacing",std::move(spacing)},{"radii",std::move(radii)},{"borders",std::move(borders)},{"sizing",std::move(sizing)},{"focus",Object{{"color",t.focus.color},{"width",t.focus.width}}},{"states",Object{{"disabled_opacity",t.states.disabled_opacity},{"busy_label",t.states.busy_label},{"error_label",t.states.error_label}}},{"sound",Object{{"enabled",t.sound.enabled},{"volume",t.sound.volume}}}};if(!insets.empty())o["insets"]=std::move(insets);if(t.extends)o["extends"]=*t.extends;
 auto shadows_json=[](const std::vector<BoxShadow>& list){Array shadows;for(const auto& d:list)shadows.emplace_back(Object{{"x",d.x},{"y",d.y},{"blur",d.blur},{"spread",d.spread},{"color",d.color}});return shadows;};
 auto part_json=[&](const PartStyle& s){Object p;if(s.backdrop_blur)p["backdrop_blur"]=*s.backdrop_blur;if(s.text_shadows)p["text_shadows"]=shadows_json(*s.text_shadows);if(s.brackets)p["brackets"]=Object{{"size",s.brackets->size},{"width",s.brackets->width},{"inset",s.brackets->inset},{"color",s.brackets->color}};for(auto pair:{std::pair<const char*,const std::optional<std::string>*>{"background",&s.background},{"foreground",&s.foreground},{"border_color",&s.border_color},{"text_role",&s.text_role}})if(*pair.second)p[pair.first]=**pair.second;for(auto pair:{std::pair<const char*,const std::optional<PartLength>*>{"border_width",&s.border_width},{"radius",&s.radius}})if(*pair.second)p[pair.first]=(*pair.second)->is_token?JsonValue((*pair.second)->token):JsonValue((*pair.second)->value);if(s.opacity)p["opacity"]=*s.opacity;if(s.edges){Array rings;for(const auto& r:*s.edges)rings.emplace_back(Object{{"top_left",r.top_left},{"bottom_right",r.bottom_right},{"width",r.width}});p["edges"]=std::move(rings);}if(s.shadows)p["shadows"]=shadows_json(*s.shadows);return p;};
 // Theme parts and primitives share one encoding; `variants` and `states` are written only when present, so older themes encode unchanged.
 auto themed_part_json=[&](const ThemePartStyle& style){Object p=part_json(style);if(!style.variants.empty()){Object variants;for(const auto& v:style.variants)variants[v.first]=part_json(v.second);p["variants"]=std::move(variants);}if(!style.states.empty()){Object states;for(const auto& v:style.states)states[v.first]=part_json(v.second);p["states"]=std::move(states);}return p;};
 if(!t.components.empty()){Object components;for(const auto& kind:t.components){Object parts;for(const auto& part:kind.second)parts[part.first]=themed_part_json(part.second);components[kind.first]=std::move(parts);}o["components"]=std::move(components);}
 if(!t.primitives.empty()){Object primitives;for(const auto& kind:t.primitives)primitives[kind.first]=themed_part_json(kind.second);o["primitives"]=std::move(primitives);}
 if(t.corners.mode!=ThemeCorners::Mode::authored||t.corners.radius!=0||t.corners.controls!=0||t.corners.pill_controls||t.corners.fields!=0){Object c{{"mode",t.corners.mode==ThemeCorners::Mode::square?"square":t.corners.mode==ThemeCorners::Mode::rounded?"rounded":"authored"},{"radius",t.corners.radius}};if(t.corners.pill_controls)c["controls"]="pill";else c["controls"]=t.corners.controls;if(t.corners.fields!=0)c["fields"]=t.corners.fields;o["corners"]=std::move(c);}
 if(t.backdrop){const auto& b=*t.backdrop;Object backdrop{{"angle",b.angle}};if(!b.stops.empty()){Array stops;for(const auto& stop:b.stops)stops.emplace_back(stop);backdrop["stops"]=std::move(stops);}
  if(!b.shapes.empty()){Array shapes;for(const auto& d:b.shapes)shapes.emplace_back(Object{{"x",d.x},{"y",d.y},{"radius",d.radius},{"color",d.color},{"softness",d.softness}});backdrop["shapes"]=std::move(shapes);}
  if(b.grid)backdrop["grid"]=Object{{"size",b.grid->size},{"color",b.grid->color},{"width",b.grid->width}};
  o["backdrop"]=std::move(backdrop);}
 if(!t.size_classes.empty()){Array list;for(const auto& c:t.size_classes){Object e;for(auto pair:{std::pair<const char*,const std::optional<double>*>{"min_width",&c.min_width},{"max_width",&c.max_width},{"min_height",&c.min_height},{"max_height",&c.max_height},{"density",&c.density}})if(*pair.second)e[pair.first]=**pair.second;if(c.shape)e["shape"]=*c.shape==Viewport::Shape::round?"round":"rect";for(auto pair:{std::pair<const char*,const std::map<std::string,double>*>{"spacing",&c.spacing},{"radii",&c.radii}})if(!pair.second->empty()){Object m;for(const auto& kv:*pair.second)m[kv.first]=kv.second;e[pair.first]=std::move(m);}if(c.short_labels)e["short_labels"]=true;if(!c.text_roles.empty()){Object m;for(const auto& kv:c.text_roles)m[kv.first]=kv.second;e["text_roles"]=std::move(m);}list.emplace_back(std::move(e));}o["size_classes"]=std::move(list);}
 if(!t.ramps.empty()){Object ramps;for(const auto& ramp:t.ramps){Array stops;for(const auto& stop:ramp.second)stops.emplace_back(stop);ramps[ramp.first]=std::move(stops);}o["ramps"]=std::move(ramps);}
 return JsonValue(std::move(o));}
JsonValue machine_json(const MachineSnapshot& s){const char* connections[]={"disconnected","connecting","connected","closing","error"};Object caps,axes,outputs,temperatures,machine_axes,work_axes,status_work_axes,status_machine_axes,homed,endstops;for(const auto& kv:s.capabilities)if(kv.first.compare(0,8,"probing.")!=0)caps[kv.first]=kv.second;
 // Single-axis search support alone says nothing about the host's
 // ability to qualify a complete cycle, tool or clearance envelope.
 if(s.connection_state==MachineSnapshot::ConnectionState::connected&&s.interface_profile.status=="ready"&&
    s.interface_profile.probe&&boolean(field(caps,"probe_search"))&&boolean(field(caps,"probe_cycle"))&&
    boolean(field(caps,"probe_qualified_only"))){
  const bool x=boolean(field(caps,"probe_search.X")),y=boolean(field(caps,"probe_search.Y")),z=boolean(field(caps,"probe_search.Z"));
  for(const auto& item:probe::catalogue){
   using R=probe::Routine;
   if(!boolean(field(caps,"probe_supported."+std::string(item.key))))continue;
   bool available=x&&y&&z;
   switch(item.routine){
    case R::tool_length:case R::length_compensation:case R::tool_wear:case R::breakage_check:available=z;break;
    case R::tool_diameter:available=x&&z;break;
    // A transfer across XY does not require the ability to search in XY.
    // The host still qualifies all travel and the selected techniques.
    case R::z_surface:case R::z_plate:case R::probe_length:case R::repeatability:
    case R::surface_inclination:case R::surface_map:case R::step_height:case R::measure_tool_rack:
     available=z;break;
    case R::part_presence:available=z&&boolean(field(caps,"probe_sample.Z"));break;
    case R::x_edge:available=x;break;
    case R::y_edge:available=y;break;
    case R::outside_corner:case R::inside_corner:available=x&&y;break;
    case R::box_centre:case R::outside_width:case R::stock_envelope:available=available&&boolean(field(caps,"probe_sample.Z"));break;
    default:break;
   }
   if(!available)continue;
   caps["probing.available"]=true;
   caps["probing."+std::string(item.group)]=true;
   caps["probing."+std::string(item.key)]=true;
  }
 }
 auto measurement=[](const Measurement& m){return JsonValue(Object{{"value",m.value?JsonValue(*m.value):JsonValue()},{"unit",m.unit},{"observed_at",double(m.observed_at)},{"validity",m.validity==Measurement::Validity::known?"known":m.validity==Measurement::Validity::stale?"stale":"unknown"}});};for(auto pair:{std::pair<const std::map<std::string,Measurement>*,Object*>{&s.axes,&axes},{&s.outputs,&outputs},{&s.temperatures,&temperatures},{&s.machine_axes,&machine_axes},{&s.work_axes,&work_axes},{&s.status_work_axes,&status_work_axes},{&s.status_machine_axes,&status_machine_axes}})for(const auto& kv:*pair.first)(*pair.second)[kv.first]=measurement(kv.second);for(const auto& kv:s.homed)homed[kv.first]=kv.second;for(const auto& kv:s.endstops)endstops[kv.first]=kv.second;Object job{{"state",s.job.state}};if(s.job.path)job["path"]=*s.job.path;if(s.job.reported_name)job["reported_name"]=*s.job.reported_name;if(s.job.progress)job["progress"]=measurement(*s.job.progress);
 auto put_measurement=[&](Object& object,const std::string& key,const std::optional<Measurement>& field){if(field)object[key]=measurement(*field);};
 put_measurement(job,"total",s.job.total);put_measurement(job,"percent",s.job.percent);put_measurement(job,"elapsed_s",s.job.elapsed_s);put_measurement(job,"remaining_s",s.job.remaining_s);put_measurement(job,"layer",s.job.layer);put_measurement(job,"layer_count",s.job.layer_count);Array alarms;for(const auto& a:s.alarms)alarms.emplace_back(Object{{"code",a.code},{"message",a.message}});Object result{{"session_id",double(s.session_id)},{"connection_state",enum_name(connections,s.connection_state)},{"machine_state",s.machine_state},{"interface_profile",interface_profile_json(s.interface_profile)},{"timestamp",double(s.timestamp)},{"capabilities",std::move(caps)},{"axes",std::move(axes)},{"outputs",std::move(outputs)},{"temperatures",std::move(temperatures)},{"machine_axes",std::move(machine_axes)},{"work_axes",std::move(work_axes)},{"status_work_axes",std::move(status_work_axes)},{"status_machine_axes",std::move(status_machine_axes)},{"homed",std::move(homed)},{"endstops",std::move(endstops)},{"job",std::move(job)},{"alarms",std::move(alarms)}};
 if(s.status_observed_at)result["status_observed_at"]=double(*s.status_observed_at);
 Array fan_choices;
 Object fan_by_slot;
 if(s.interface_profile.fan_outputs){
  const auto& fans=*s.interface_profile.fan_outputs;
  for(std::size_t index=0;index<fans.size();++index){
   const auto& fan=fans[index];
   const auto slot=std::to_string(index);
   fan_choices.emplace_back(Object{{"key",slot},{"text",fan.id}});
   fan_by_slot.emplace(slot,Object{{"id",fan.id},{"unit",fan.unit}});
  }
 }
 result["fan_choices"]=std::move(fan_choices);
 result["fan_by_slot"]=std::move(fan_by_slot);
 // Every host-mapped device grouped by kind, joined with the last known value of its identity.
 Object devices,by_id;
 for(const char* kind:{"fan","switch","hotend","heater","spindle","laser"}){
  Array list;
  if(s.interface_profile.devices)for(const auto& d:*s.interface_profile.devices){
   if(d.kind!=kind||list.size()>=32)continue;
   Object item{{"id",d.id},{"label",d.label},{"unit",d.unit},{"role",d.role},{"controllable",d.controllable},{"value",nullptr},{"validity","unknown"}};
   if(d.tool)item["tool"]=double(*d.tool);
   if(auto found=s.outputs.find(d.id);found!=s.outputs.end()){
    if(found->second.value)item["value"]=*found->second.value;
    item["validity"]=found->second.validity==Measurement::Validity::known?"known":found->second.validity==Measurement::Validity::stale?"stale":"unknown";
   }
   // A tool-bound heater accepts commands only while its tool is selected.
   item["active"]=!d.tool||(s.tool&&s.tool->validity==Measurement::Validity::known&&s.tool->value==double(*d.tool));
   by_id.emplace(d.id,item);
   list.emplace_back(std::move(item));
  }
  // Screen parameters are text: the same entries again, keyed by row number.
  Object slots;
  for(std::size_t i=0;i<list.size();++i)slots.emplace(std::to_string(i),list[i]);
  devices.emplace(std::string(kind)+"_slot",std::move(slots));
  devices.emplace(kind,std::move(list));
 }
 devices.emplace("tools",double(s.interface_profile.tool_count));
 Array tool_list;
 // Extruders are counted from the configuration, so a printer without any has no tools. Other machines (tool changers) do not state
 // their count, and neither does an unread configuration: both keep T0 to T3.
 const auto& profile=s.interface_profile;
 const bool counted=profile.status=="ready"&&(profile.extruder||(profile.printer&&!profile.cnc));
 const std::uint32_t selectable=counted?profile.tool_count:4;
 for(std::uint32_t index=0;index<selectable&&index<32;++index)tool_list.emplace_back(Object{{"id",std::to_string(index)},{"label","T"+std::to_string(index)},{"value",double(index)}});
 devices.emplace("tool",std::move(tool_list));
 devices.emplace("unmapped_count",double(s.interface_profile.unmapped_count));
 result["devices"]=std::move(devices);
 result["device"]=std::move(by_id);
 Array alarm_messages;
 for(const auto& alarm:s.alarms){
  if(!alarm.message.empty())alarm_messages.emplace_back(alarm.message);
  else if(!alarm.code.empty())alarm_messages.emplace_back(alarm.code);
  else alarm_messages.emplace_back("Alarm details unavailable");
 }
 result["alarm_messages"]=std::move(alarm_messages);
 if(s.configured_axes){
  Object configured_axes;
  for(const auto& [letter,id]:*s.configured_axes)configured_axes.emplace(letter,id);
  result["configured_axes"]=std::move(configured_axes);
 }
 if(!s.configured_axis_limits.empty()){
  Object axes_limits;
  for(const auto& [axis,limit]:s.configured_axis_limits){
   Object bounds;
   if(limit.min)bounds["min"]=*limit.min;
   if(limit.max)bounds["max"]=*limit.max;
   if(limit.max_feed_rate)bounds["max_feed_rate"]=*limit.max_feed_rate;
   axes_limits[axis]=std::move(bounds);
  }
  result["configured_axis_limits"]=std::move(axes_limits);
 }
 // Keep stable-ID observations intact and expose coherent controller-axis views
 // for screens that present a fixed coordinate frame.
 Object axis_slots;
 for(char letter:std::string("XYZABC")){
  std::string id(1,char(letter-'A'+'a'));
  if(s.configured_axes){
   auto mapped=s.configured_axes->find(std::string(1,letter));
   if(mapped==s.configured_axes->end())continue;
   id=mapped->second;
  }
  Object slot;
  for(const auto& [key,field]:{std::pair{"configured_axis_limits","limits"},
                               std::pair{"status_work_axes","work"},
                               std::pair{"status_machine_axes","machine"}}){
   auto source=result.find(key);
   if(source==result.end())continue;
   const auto& values=std::get<Object>(source->second.data);
   auto value=values.find(id);
   if(value!=values.end())slot.emplace(field,value->second);
  }
  // The axis observation itself, so screens need not look it up in machine.axes by configured ID.
  if(auto all=result.find("axes");all!=result.end())
   if(auto values=std::get_if<Object>(&all->second.data))
    if(auto value=values->find(id);value!=values->end())slot.emplace("axis",value->second);
  if(slot.empty())continue;
  slot.emplace("id",id);
  axis_slots.emplace(std::string(1,letter),std::move(slot));
 }
 if(!axis_slots.empty())result["axis_slots"]=std::move(axis_slots);
 if(s.job_listing){
  auto listing=std::get<Object>(job_listing_json(*s.job_listing).data);
  // Keep the command key intact. Suppress the folder only when it is
  // identical for the entire listing, including non-selectable entries.
  Array items,sizes,more,select_actions,play_actions;
  Object selectable,folders,details;
  std::string folder;
  for(const auto& entry:s.job_listing->entries){
   const auto parent=entry.path.substr(0,entry.path.rfind('/')+1);
   if(entry.kind=="directory"&&!entry.path.empty()&&entry.path.back()=='/')continue;
   if(selectable.empty())folder=parent;
   else if(folder!=parent)folder.clear();
   auto [flag,inserted]=selectable.emplace(entry.path,entry.selectable&&entry.kind!="directory");
   if(!inserted)flag->second=false;
  }
  std::set<std::string> seen;
  for(const auto& entry:s.job_listing->entries){
   if(!seen.insert(entry.path).second)continue;
   const bool directory=entry.kind=="directory";
   sizes.emplace_back(Object{{"key",entry.path},{"text",directory?"—":file_size_label(entry.bytes)}});
   more.emplace_back(Object{{"key",entry.path},{"text",directory?"—":"…"}});
   if(entry.kind=="directory"&&!entry.path.empty()&&entry.path.back()=='/'){
    folders[entry.path]=true;
    items.emplace_back(Object{{"key",entry.path},{"text","‹  Back"}});
    select_actions.emplace_back(Object{{"key",entry.path},{"text","—"}});
    play_actions.emplace_back(Object{{"key",entry.path},{"text","—"}});
    continue;
   }
   const bool allowed=std::get<bool>(selectable.at(entry.path).data);
   const auto name=entry.path.substr(folder.size());
   if(directory)folders[entry.path]=true;
   const auto size=entry.bytes.empty()?std::string{}:"   "+file_size_label(entry.bytes);
   details[entry.path]=entry.path+(directory?"":size);
   items.emplace_back(Object{{"key",entry.path},{"text",directory?"›  "+name+"/":(name.empty()?entry.path:name)}});
   select_actions.emplace_back(Object{{"key",entry.path},{"text",!allowed?"—":
       s.job.path&&*s.job.path==entry.path&&s.job.state=="selected"?"●":"✓"}});
   play_actions.emplace_back(Object{{"key",entry.path},{"text",allowed?"›":"—"}});
  }
  listing["sizes"]=std::move(sizes);
  listing["more"]=std::move(more);
  listing["count"]=double(selectable.size());
  listing["folders"]=std::move(folders);
  listing["details"]=std::move(details);
  listing["folder"]=folder;
  listing["items"]=std::move(items);
  listing["select_actions"]=std::move(select_actions);
  listing["play_actions"]=std::move(play_actions);
  listing["selectable"]=std::move(selectable);
  result["job_listing"]=std::move(listing);
 }
 if(!s.targets.empty()){Object targets;for(const auto& field:s.targets)targets[field.first]=measurement(field.second);result["targets"]=std::move(targets);}
 if(s.overrides){Object group;put_measurement(group,"feed",s.overrides->feed);put_measurement(group,"speed",s.overrides->speed);put_measurement(group,"flow",s.overrides->flow);result["overrides"]=std::move(group);}
 if(s.spindle){Object group;put_measurement(group,"speed",s.spindle->speed);result["spindle"]=std::move(group);}
 if(s.laser){Object group;put_measurement(group,"power",s.laser->power);result["laser"]=std::move(group);}
 put_measurement(result,"tool",s.tool);put_measurement(result,"work_offset",s.work_offset);
 if(s.probing&&s.probing->session==s.session_id&&s.connection_state==MachineSnapshot::ConnectionState::connected){
  const auto& update=*s.probing;
  result["probing"]=Object{{"routine",update.routine},{"stage",update.stage},{"review",update.review},
                           {"run",double(update.run)},{"verified",update.verified},{"count",double(update.contacts.size()/6)}};
 }
 if(s.probe)result["probe"]=*s.probe;
 if(s.door)result["door"]=*s.door;
 if(s.coolant)result["coolant"]=*s.coolant;
 if(s.light)result["light"]=*s.light;
 if(s.sd_present)result["sd_present"]=*s.sd_present?JsonValue(**s.sd_present):JsonValue(nullptr);
 if(s.power){Object group{{"state",s.power->state}};put_measurement(group,"voltage",s.power->voltage);put_measurement(group,"current",s.power->current);result["power"]=std::move(group);}
 if(s.network){Object group{{"connected",s.network->connected?JsonValue(*s.network->connected):JsonValue(nullptr)}};if(s.network->ssid)group["ssid"]=*s.network->ssid;if(s.network->ip)group["ip"]=*s.network->ip;put_measurement(group,"rssi",s.network->rssi);result["network"]=std::move(group);}
 if(s.fans){Array fans;for(const auto& fan:*s.fans){Object group{{"id",fan.id},{"percent",measurement(fan.percent)}};put_measurement(group,"rpm",fan.rpm);fans.emplace_back(std::move(group));}result["fans"]=std::move(fans);}
 return JsonValue(std::move(result));}
}
