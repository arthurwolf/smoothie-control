#include "probe_edit_preview.hpp"
#include "draw.hpp"
#include "button_fit.hpp"
#include "value_fit.hpp"
#include "scene_cache.hpp"
#include "text_memo.hpp"
#include <smoothie_control/screen_pack.hpp>
#include <charconv>
#include <cstdlib>
#include <deque>
namespace smoothie_control::detail {
NodeDefinition copy_node_without_children(const NodeDefinition& node){
 // Decomposition fails to compile when the aggregate gains a field: every
 // authored property must be preserved except descendants, resolved separately.
 const auto& [id, kind, layout, style, visible_when, enabled_when, a11y, bindings, events, on_change, children, text, short_text, asset, text_wrap, overflow, text_align, max_lines, component, widget, text_rotation, icon_stack]=node;
 (void)children;
 return {id, kind, layout, style, visible_when, enabled_when, a11y, bindings, events, on_change, {}, text, short_text, asset, text_wrap, overflow, text_align, max_lines, component, widget, text_rotation, icon_stack};
}
/** Bound entries never retain stale actions when their data is missing or malformed. */
std::optional<std::vector<ListItem>> configurable_items(const JsonValue& value,const Limits& limits){
 const auto items=std::get_if<Array>(&value.data);if(!items||items->size()>limits.max_sequence_items)return {};
 std::vector<ListItem> result;std::set<std::string> keys;
 for(const auto& item:*items){
  const auto fields=object(item);if(!fields)return {};
  for(const auto& kv:*fields)if(kv.first!="key"&&kv.first!="text"&&kv.first!="value")return {};
  const auto key_value=field(*fields,"key"),text_value=field(*fields,"text");
  const auto key=key_value?std::get_if<std::string>(&key_value->data):nullptr,text=text_value?std::get_if<std::string>(&text_value->data):nullptr;
  if(!key||key->empty()||!text||text->empty()||key->size()>limits.max_string_bytes||text->size()>limits.max_string_bytes||!keys.insert(*key).second)return {};
  ListItem entry;entry.key=*key;entry.text=*text;if(const auto authored=field(*fields,"value"))entry.value=*authored;result.push_back(std::move(entry));
 }
 return result;
}
Rect intersect(const Rect& a,const Rect& b){double x=std::max(a.x,b.x),y=std::max(a.y,b.y);return {snap(x),snap(y),snap(std::max(0.0,std::min(a.x+a.width,b.x+b.width)-x)),snap(std::max(0.0,std::min(a.y+a.height,b.y+b.height)-y))};}
bool contains(const Rect& r,double x,double y){return x>=r.x&&y>=r.y&&x<r.x+r.width&&y<r.y+r.height;}
namespace {
/** Largest square anchored at (u,v) from a quadrant corner whose far corner stays outside the circle of radius r centred at (r,r). */
double corner_square(double r,double u,double v,double limit_u,double limit_v){
 const double a=r-u,b=r-v;if(a<=0||b<=0||a*a+b*b<=r*r)return 0;
 const double disc=2*r*r-(a-b)*(a-b);if(disc<0)return 0;
 return std::max(0.0,std::min({(a+b-std::sqrt(disc))/2,limit_u,limit_v}));
}
/** Guillotine recursion: a square in the open corner, then recurse right of it and below it. */
void fill_quadrant(double r,double u,double v,double limit_u,double limit_v,int depth,std::vector<Rect>& out){
 if(depth<=0)return;
 const double side=corner_square(r,u,v,limit_u-u,limit_v-v);
 if(side<1)return;
 out.push_back(Rect{u,v,side,side});
 fill_quadrant(r,u+side,v,limit_u,limit_v,depth-1,out);
 fill_quadrant(r,u,v+side,u+side,limit_v,depth-1,out);
}
}
RoundGeometry round_geometry(const Viewport& v,bool include_floats){
 const auto& i=v.safe_insets;const double width=std::max(0.0,v.width-i.left-i.right),height=std::max(0.0,v.height-i.top-i.bottom);
 RoundGeometry g;g.radius=snap(std::min(width,height)/2*(1-0.02));g.cx=i.left+width/2;g.cy=i.top+height/2;
 if(include_floats&&v.round_layout==Viewport::RoundLayout::fractal){
  std::vector<Rect> quadrant;fill_quadrant(g.radius,0,0,g.radius,g.radius,int(v.round_depth),quadrant);
  constexpr int signs[4][2]={{-1,-1},{1,-1},{-1,1},{1,1}};
  for(const auto& q:quadrant){const double x0=snap(q.x),y0=snap(q.y),w=snap(q.width);
   for(const auto& s:signs)g.floats.push_back(Rect{snap(s[0]<0?g.cx-g.radius+x0:g.cx+g.radius-x0-w),snap(s[1]<0?g.cy-g.radius+y0:g.cy+g.radius-y0-w),w,w});}
 }
 return g;
}
std::pair<double,double> round_row_span(const RoundGeometry& geometry,const Viewport& viewport,double top,double bottom){
 constexpr double epsilon=1.0/64;
 const auto& [cx,cy,radius,floats]=geometry;
 if(top<cy-radius-epsilon||bottom>cy+radius+epsilon)return {cx,cx};
 const double far=std::max(std::abs(top-cy),std::abs(bottom-cy));
 const double chord_half=far>=radius?0.0:std::sqrt(radius*radius-far*far);
 if(viewport.round_layout!=Viewport::RoundLayout::fractal)return {cx-chord_half,cx+chord_half};

 // The outside corner squares leave gaps beyond the circle. Round the
 // chord inward in progressively finer steps so those gaps cannot hide controls.
 const double step=std::ldexp(radius,-(std::clamp(int(viewport.round_depth),1,4)+1));
 const double half=chord_half>=step&&step>0?std::floor(chord_half/step)*step:chord_half;
 double left=cx-half,right=cx+half;
 for(const auto& corner:floats){
  if(corner.y>=bottom||corner.y+corner.height<=top)continue;
  if(corner.x+corner.width/2<cx)left=std::max(left,corner.x+corner.width);
  else right=std::min(right,corner.x);
 }
 return {left,right};
}
Rect safe_rect(const Viewport& v,bool outer){Rect inset{v.safe_insets.left,v.safe_insets.top,std::max(0.0,v.width-v.safe_insets.left-v.safe_insets.right),std::max(0.0,v.height-v.safe_insets.top-v.safe_insets.bottom)};if(v.shape!=Viewport::Shape::round||outer)return inset;double side=std::min(v.width,v.height)/std::sqrt(2.0);return intersect(inset,{(v.width-side)/2,(v.height-side)/2,side,side});}
Result<void> validate_viewport(const Viewport& v){const double numbers[]={v.width,v.height,v.scale,v.density,v.pixels_per_mm,v.safe_insets.top,v.safe_insets.right,v.safe_insets.bottom,v.safe_insets.left};for(auto n:numbers)if(!std::isfinite(n)||n<0||n>16777216)return Result<void>::failure(sc_error("invalid_config","Invalid viewport"));if(std::size_t(v.shape)>1||std::size_t(v.orientation)>1||v.scale==0||v.density==0)return Result<void>::failure(sc_error("invalid_config","Zero viewport scale/density"));return Result<void>::success();}
namespace {
double length(const Length& l,double parent,double fallback){return l.kind==Length::Kind::fixed?l.value:l.kind==Length::Kind::percent?parent*l.value/100:fallback;}
bool is_absolute(const NodeDefinition& n){return n.layout.position==LayoutDefinition::Position::absolute||n.layout.overlay;}
std::optional<double> inset_px(const std::optional<Inset>& value,double total){if(!value)return std::nullopt;return value->is_percent?total*value->value/100:value->value;}
/** Percent-or-pixel lower/upper bound of one axis (components-v0.1 section 10.3); percentages resolve against the definite parent extent `total`. */
double min_px(const LayoutDefinition& l,bool width,double total){const auto& percent=width?l.min_width_percent:l.min_height_percent;return percent?total*(*percent)/100:width?l.min_width:l.min_height;}
double max_px(const LayoutDefinition& l,bool width,double total){const auto& percent=width?l.max_width_percent:l.max_height_percent;if(percent)return total*(*percent)/100;const auto& plain=width?l.max_width:l.max_height;return plain.value_or(16777216);}
/** Text wrap mode of a node: none, word or char; empty keeps the legacy single measurement. */
std::string wrap_mode(const NodeDefinition& n){return n.text_wrap.value_or("");}
bool is_definite(const Length& l){return l.kind!=Length::Kind::automatic;}
bool wraps_text(const NodeDefinition& n){const auto mode=wrap_mode(n);return n.text&&n.children.empty()&&(mode=="word"||mode=="char")&&!is_absolute(n);}
bool bindable_layout_key(const std::string& key){static constexpr const char* const kKeys[]={"grow","shrink","basis","width","height","min_width","max_width","min_height","max_height","gap"};const NameSet keys=name_set(kKeys);return keys.count(key)>0;}
/** Bound layout size (section 10.5): a known finite number >= 0 or percent text overrides the authored value; unknown or invalid keeps it. */
void apply_bound_layout(LayoutDefinition& l,const std::string& key,const BoundValue& r){
 if(!r.known)return;
 std::optional<double> number_value,percent_value;
 if(auto n=std::get_if<double>(&r.value.data)){if(std::isfinite(*n)&&*n>=0)number_value=*n;}
 else if(auto text=std::get_if<std::string>(&r.value.data)){
  std::size_t digits=0;while(digits<text->size()&&(*text)[digits]>='0'&&(*text)[digits]<='9')digits++;
  std::size_t end=digits;if(digits>0&&end<text->size()&&(*text)[end]=='.'){std::size_t fraction=end+1;while(fraction<text->size()&&(*text)[fraction]>='0'&&(*text)[fraction]<='9')fraction++;if(fraction>end+1)end=fraction;}
  if(digits>0&&end+1==text->size()&&(*text)[end]=='%')percent_value=std::strtod(text->substr(0,end).c_str(),nullptr);}
 if(!number_value&&!percent_value)return;
 if(key=="grow"){if(number_value)l.grow=*number_value;return;}
 if(key=="shrink"){if(number_value){l.shrink=*number_value;l.shrink_explicit=true;}return;}
 if(key=="gap"){if(number_value)l.gap=*number_value;return;}
 auto as_length=[&]{return number_value?Length::fixed(*number_value):Length::percent(*percent_value);};
 if(key=="basis"){l.basis=as_length();return;}
 if(key=="width"){l.width=as_length();return;}
 if(key=="height"){l.height=as_length();return;}
 const bool is_width=key=="min_width"||key=="max_width";
 const bool is_max=key=="max_width"||key=="max_height";
 auto& percent_slot=is_max?(is_width?l.max_width_percent:l.max_height_percent):(is_width?l.min_width_percent:l.min_height_percent);
 if(percent_value){percent_slot=*percent_value;return;}
 percent_slot.reset();
 if(is_max)(is_width?l.max_width:l.max_height)=*number_value;
 else (is_width?l.min_width:l.min_height)=*number_value;}
struct Measured {const NodeDefinition* node=nullptr;double width=0,height=0;/** Outer spacing; width/height exclude it. */Insets margin;std::vector<Measured> children;double text_measure_width=0;bool has_wrapped_descendant=false;};
/** Rectangle of an absolutely positioned node inside `container` (1/64 snapped); mirrors layout/flex.ts absolute_rect. */
Rect absolute_rect(const Measured& m,const Rect& container){
 const auto& l=m.node->layout;auto left=inset_px(l.left,container.width),right=inset_px(l.right,container.width),top=inset_px(l.top,container.height),bottom=inset_px(l.bottom,container.height);
 auto bounded=[](double v,double lo,double hi){return std::max(lo,std::min(hi,v));};
 double width=left&&right&&l.width.kind==Length::Kind::automatic?bounded(std::max(0.0,container.width-*left-*right),min_px(l,true,container.width),max_px(l,true,container.width)):m.width;
 double height=top&&bottom&&l.height.kind==Length::Kind::automatic?bounded(std::max(0.0,container.height-*top-*bottom),min_px(l,false,container.height),max_px(l,false,container.height)):m.height;
 double x=left?container.x+*left:right?container.x+container.width-*right-width:container.x;
 double y=top?container.y+*top:bottom?container.y+container.height-*bottom-height:container.y;
 return {snap(x),snap(y),snap(width),snap(height)};}
/** Lifts `layout.overlay` nodes out of the tree in pre-order (components-v0.1 section 7); nested overlays follow the overlays containing them. */
void strip_overlays(NodeDefinition& node,std::deque<NodeDefinition>& overlays){
 if(node.children.empty())return;
 std::vector<NodeDefinition> kept;
 kept.reserve(node.children.size());
 for(auto& child:node.children){if(child.layout.overlay){overlays.push_back(std::move(child));continue;}strip_overlays(child,overlays);kept.push_back(std::move(child));}
 node.children=std::move(kept);}
std::size_t count_nodes(const NodeDefinition& node){std::size_t total=1;for(const auto& child:node.children)total+=count_nodes(child);return total;}
struct Builder {
 ScreenSession& screen;const RuntimeConfig& config;const ThemeTokens& resolved_theme;const BindingSnapshot& snapshot;std::uint64_t generation;SceneResult result;std::map<std::string,InteractionState> interactions;
 /** Hidden-content sides per placed node, aligned with result.frame.nodes (decorations.cpp). */std::vector<HiddenSides> hidden;
 /** Optional capture of what the scene cache needs to re-stamp this layout later (scene_cache.hpp). */SceneRecord* record=nullptr;
 /** Optional memo of text measurements shared by the passes of one runtime (text_memo.hpp). */TextMeasureMemo* text_memo=nullptr;
 /** Window and extent of every scroll container placed, for focus reveal. */ScrollMetricsMap scroll_metrics;/** Smallest control side asked of this pass; 0 keeps authored sizes. */double target=0;
 /** Authored labels of translated controls; a translation never asks for more width than the label it replaces. */
 std::map<std::string,std::string> source_labels;
 /** Before measuring, so a longer translation wraps or ellipsizes like any other text. */
 void translate(NodeDefinition& out,InteractionState& interaction){
  if(!config.locale||config.locale->strings.empty())return;
  const auto& strings=config.locale->strings;
  auto apply=[&](std::string& text){auto found=strings.find(text);if(found!=strings.end())text=found->second;};
  auto optional=[&](std::optional<std::string>& text){if(text)apply(*text);};
  if((out.kind==PrimitiveKind::button||out.kind==PrimitiveKind::toggle)&&out.text&&strings.count(*out.text))source_labels[out.id]=*out.text;
  if(out.kind!=PrimitiveKind::text_input&&out.text)apply(*out.text);
  if(out.widget->placeholder)apply(*out.widget.edit().placeholder);
  optional(out.a11y.label);optional(interaction.disabled_reason);optional(interaction.error_reason);
  if(out.kind==PrimitiveKind::list)for(auto& item:out.widget.edit().items)apply(item.text);
 }

 std::optional<NodeDefinition> resolve(const NodeDefinition& n,bool parent_enabled=true,std::optional<std::string> parent_reason={}){
  // A bound visible property overrides visible_when. Resolve the final gate
  // before copying the node, allocating styles or binding hidden row text.
  auto evaluate=[&](const std::string& k,const std::string& expression){
   return screen.cache.evaluate(n.id+":"+k,expression,snapshot,config.limits);
  };
  if(n.visible_when&&!n.bindings.count("visible")){
   const auto gate=evaluate("visible_when",*n.visible_when);
   const auto* shown=std::get_if<bool>(&gate.value.data);
   if(!gate.known||!shown||!*shown)return {};
  }
  if(const auto visible=n.bindings.find("visible");visible!=n.bindings.end()){
   const auto gate=evaluate(visible->first,visible->second);
   const auto* shown=std::get_if<bool>(&gate.value.data);
   if(!gate.known||!shown||!*shown)return {};
  }
  NodeDefinition out=copy_node_without_children(n);
  if(resolved_theme.short_labels&&out.short_text&&!out.bindings.count("text"))out.text=out.short_text;
  for(auto pick:{std::pair<const std::string*,int>{&out.layout.gap_token,0},{&out.layout.padding_token,1},{&out.layout.margin_token,2}}){if(pick.first->empty())continue;auto size=spacing_token(resolved_theme,*pick.first);if(!size)continue;if(pick.second==0)out.layout.gap=*size;else{Insets all;all.top=all.right=all.bottom=all.left=*size;(pick.second==1?out.layout.padding:out.layout.margin)=all;}}apply_default_padding(out,resolved_theme);if(target>0&&(n.kind==PrimitiveKind::button||n.kind==PrimitiveKind::toggle||n.kind==PrimitiveKind::number_input||n.kind==PrimitiveKind::text_input)){auto& l=out.layout;if(!l.min_height_percent)l.min_height=std::max(l.min_height,l.max_height?std::min(target,*l.max_height):target);if(!l.min_width_percent)l.min_width=std::max(l.min_width,l.max_width?std::min(target,*l.max_width):target);}if(n.component){auto base=node_style_for_part(*n.component,resolved_theme);auto keep=[](auto& target,const auto& source){if(source)target=source;};NodeStyle merged=base;keep(merged.foreground,n.style.foreground);keep(merged.background,n.style.background);keep(merged.border_color,n.style.border_color);keep(merged.text_role,n.style.text_role);keep(merged.border_width,n.style.border_width);keep(merged.radius,n.style.radius);keep(merged.opacity,n.style.opacity);out.style=merged;}bool visible=true,invalid_items=false;InteractionState interaction;if(n.enabled_when){auto r=evaluate("enabled_when",*n.enabled_when);interaction.enabled=r.known&&std::holds_alternative<bool>(r.value.data)&&std::get<bool>(r.value.data);if(!interaction.enabled)interaction.disabled_reason=n.a11y.disabled_reason.value_or(r.known?"Condition is false":r.reason.message);}for(const auto& kv:n.bindings){auto r=evaluate(kv.first,kv.second);if(kv.first=="items"&&n.kind==PrimitiveKind::list){auto items=r.known?configurable_items(r.value,config.limits):std::optional<std::vector<ListItem>>{};out.widget.edit().items=items?std::move(*items):std::vector<ListItem>{};if(!items){invalid_items=true;interaction.unknown=true;interaction.enabled=false;interaction.disabled_reason=r.known?"Configured entries are invalid":r.reason.message;}continue;}if(bindable_layout_key(kv.first)){apply_bound_layout(out.layout,kv.first,r);continue;}if(kv.first=="asset"){out.asset.reset();if(r.known)if(const auto* named=std::get_if<std::string>(&r.value.data)){auto path=normalize_content_path(*named);if(path.ok&&!path.value.empty())out.asset=path.value;}continue;}if(!r.known){interaction.unknown=true;if(!interaction.disabled_reason)interaction.disabled_reason=r.reason.message;if(kv.first=="visible")visible=false;else if(kv.first=="enabled")interaction.enabled=false;else if(kv.first=="text")out.text="Unknown";else if(kv.first=="value")out.widget.edit().value=JsonValue();continue;}if(kv.first=="visible")visible=std::holds_alternative<bool>(r.value.data)&&std::get<bool>(r.value.data);else if(kv.first=="enabled")interaction.enabled=std::holds_alternative<bool>(r.value.data)&&std::get<bool>(r.value.data);else if(kv.first=="text")out.text=scalar_text(r.value);else if(kv.first=="value")out.widget.edit().value=r.value;else if(kv.first=="selected_key"&&std::holds_alternative<std::string>(r.value.data))out.widget.edit().selected_key=std::get<std::string>(r.value.data);}if(invalid_items)interaction.enabled=false;if(!visible)return {};if(n.kind==PrimitiveKind::list&&n.bindings.count("items")){auto definition=n;definition.widget.edit().items=out.widget->items;result.definitions.emplace(n.id,std::make_shared<const NodeDefinition>(std::move(definition)));}else result.definitions.emplace(n.id,std::shared_ptr<const NodeDefinition>(screen.definition,&n));auto draft=screen.drafts.find(n.id);if(draft!=screen.drafts.end()){if(n.kind==PrimitiveKind::list&&std::holds_alternative<std::string>(draft->second.data))out.widget.edit().selected_key=std::get<std::string>(draft->second.data);else out.widget.edit().value=draft->second;}if(n.kind==PrimitiveKind::progress){double lower=out.widget->min.value_or(0),upper=out.widget->max.value_or(1);out.widget.edit().min=lower;out.widget.edit().max=upper;bool valid=out.widget->value&&std::holds_alternative<double>(out.widget->value->data)&&number(&*out.widget->value)>=lower&&number(&*out.widget->value)<=upper;if(!valid){out.widget.edit().value=JsonValue();interaction.unknown=true;if(!interaction.disabled_reason)interaction.disabled_reason="Progress is unknown";}}if(!interaction.enabled&&!interaction.disabled_reason)interaction.disabled_reason=n.a11y.disabled_reason.value_or("Condition is false");if(!parent_enabled){interaction.enabled=false;if(!interaction.disabled_reason)interaction.disabled_reason=parent_reason.value_or("Parent control is disabled");}auto edit=screen.text_edits.find(n.id);if(edit!=screen.text_edits.end()){out.text=edit->second.draft+edit->second.composition;interaction.error_reason=edit->second.rejected;}if(n.kind==PrimitiveKind::list){std::size_t selected=out.widget->items.size();for(std::size_t i=0;i<out.widget->items.size();i++)if(out.widget->selected_key==out.widget->items[i].key)selected=i;if(selected==out.widget->items.size()&&!out.widget->items.empty()){selected=0;out.widget.edit().selected_key=out.widget->items[0].key;}out.widget.edit().window_start=std::min(out.widget->window_start,out.widget->items.size()>out.widget->window_size?out.widget->items.size()-out.widget->window_size:0);if(selected<out.widget->items.size()){if(selected<out.widget->window_start)out.widget.edit().window_start=selected;else if(selected>=out.widget->window_start+out.widget->window_size)out.widget.edit().window_start=selected-out.widget->window_size+1;}}out.children.clear();for(const auto& child:n.children){auto c=resolve(child,interaction.enabled,interaction.disabled_reason);if(c)out.children.push_back(std::move(*c));}translate(out,interaction);interactions.emplace(n.id,interaction);return out;}
 Measured measure(const NodeDefinition& n,double aw,double ah,std::optional<double> allocated_width={},std::optional<double> allocated_height={}){Measured m;m.node=&n;m.margin=n.layout.margin;const auto& p=n.layout.padding;double iw=std::max(0.0,length(n.layout.width,aw,aw)-p.left-p.right),ih=std::max(0.0,length(n.layout.height,ah,ah)-p.top-p.bottom);
  if(n.layout.wrap){
   iw=std::max(0.0,allocated_width.value_or(std::max(min_px(n.layout,true,aw),std::min(max_px(n.layout,true,aw),length(n.layout.width,aw,aw))))-p.left-p.right);
   ih=std::max(0.0,allocated_height.value_or(std::max(min_px(n.layout,false,ah),std::min(max_px(n.layout,false,ah),length(n.layout.height,ah,ah))))-p.top-p.bottom);}
  else {if(allocated_width)iw=std::max(0.0,*allocated_width-p.left-p.right);if(allocated_height)ih=std::max(0.0,*allocated_height-p.top-p.bottom);}
  const bool row_direction=n.layout.direction==LayoutDefinition::Direction::row;
  if(!n.layout.wrap&&row_direction&&std::any_of(n.children.begin(),n.children.end(),wraps_text)){
   // A wrapping text in a row is measured last, at the width its siblings leave over (equal shares when several wrap).
   std::vector<std::optional<Measured>> others;std::size_t wrap_count=0,flow_kids=0;double used=0;
   for(const auto& c:n.children){if(!is_absolute(c))flow_kids++;if(wraps_text(c)){wrap_count++;others.emplace_back();continue;}others.emplace_back(measure(c,iw,ih));if(!is_absolute(c))used+=others.back()->width+others.back()->margin.left+others.back()->margin.right;}
   used+=n.layout.gap*double(flow_kids>0?flow_kids-1:0);const double share=std::max(0.0,iw-used)/double(std::max<std::size_t>(1,wrap_count));
   for(std::size_t k=0;k<n.children.size();k++)m.children.push_back(others[k]?std::move(*others[k]):measure(n.children[k],share,ih));
  }else for(const auto& c:n.children)m.children.push_back(measure(c,iw,ih));
  if(n.text||n.kind==PrimitiveKind::value||n.kind==PrimitiveKind::text_input||n.kind==PrimitiveKind::number_input){
   const std::string mode=wrap_mode(n);const bool wrapped=mode=="word"||mode=="char";
   const double capped=wrapped?std::max(0.0,std::min(iw,max_px(n.layout,true,aw)-p.left-p.right)):iw;
   TextMeasureRequest request{n.text.value_or(n.widget->value&&!std::holds_alternative<std::nullptr_t>(n.widget->value->data)?scalar_text(*n.widget->value):""),n.style.text_role.value_or("body"),mode=="none"?16777216.0:capped,resolved_theme.id,generation,std::nullopt,std::nullopt};
   if(n.kind==PrimitiveKind::button)request.font_size=button_fit::pixels(n.widget->extensions,"smoothie:font-size");
   if(!mode.empty())request.wrap=mode;
   if(n.max_lines)request.max_lines=n.max_lines;
   if(const auto source=source_labels.find(n.id);source!=source_labels.end()){
    TextMeasureRequest authored=request;authored.text=source->second;authored.max_width=16777216.0;authored.wrap="none";
    const auto metric=text_memo?text_memo->measure(*config.measurement_port,authored,resolved_theme):config.measurement_port->measure_text(authored);
    if(metric.ok&&std::isfinite(metric.value.width)&&metric.value.width>0)request.max_width=std::min(request.max_width,metric.value.width);}
   auto metric=text_memo?text_memo->measure(*config.measurement_port,request,resolved_theme):config.measurement_port->measure_text(request);if(metric.ok&&std::isfinite(metric.value.width)&&std::isfinite(metric.value.height)&&std::isfinite(metric.value.baseline)&&metric.value.width>=0&&metric.value.height>=0&&metric.value.baseline>=0&&metric.value.width<=16777216&&metric.value.height<=16777216&&metric.value.baseline<=16777216){m.width=source_labels.count(n.id)?std::min(metric.value.width,request.max_width):metric.value.width;m.height=metric.value.height;
    if(n.text_rotation) std::swap(m.width,m.height);
    // A port may ignore max_lines; clamp the box to the authored line count when it reports lines and line height.
    if(n.max_lines&&metric.value.lines&&metric.value.line_height&&std::isfinite(*metric.value.lines)&&std::isfinite(*metric.value.line_height)&&*metric.value.line_height>=0&&*metric.value.lines>double(*n.max_lines))m.height=std::min(m.height,double(*n.max_lines)*(*metric.value.line_height));}else result.diagnostics.push_back(sc_error("measurement_failed","Text metric unavailable for "+n.id));}if(!n.asset&&(n.kind==PrimitiveKind::image||n.kind==PrimitiveKind::icon)){m.width=m.height=32;result.diagnostics.push_back(sc_error("measurement_failed","Asset reference unavailable for "+n.id));}if(n.asset){auto metric=config.measurement_port->measure_asset({screen.interface_id,*n.asset});if(n.kind==PrimitiveKind::button&&n.text_rotation){m.width=std::max(11.0,m.width);m.height+=15;}else if(n.icon_stack){m.width=std::max(24.0,m.width)+12;m.height+=28;}else {m.width=m.height=32;if(metric.ok&&std::isfinite(metric.value.width)&&std::isfinite(metric.value.height)&&metric.value.width>0&&metric.value.height>0&&metric.value.width<=16777216&&metric.value.height<=16777216){m.width=metric.value.width;m.height=metric.value.height;}else result.diagnostics.push_back(sc_error("measurement_failed","Asset metric unavailable for "+n.id));}}
  if(n.kind==PrimitiveKind::svg&&n.widget->view_box){m.width=(*n.widget->view_box)[2];m.height=(*n.widget->view_box)[3];}
  m.text_measure_width=iw+p.left+p.right;
  std::size_t flow_count=0;
  for(const auto& child:m.children){
   if(is_absolute(*child.node))continue;
   flow_count++;
   m.has_wrapped_descendant|=wraps_text(*child.node)||child.has_wrapped_descendant;
  }
  if(flow_count&&n.layout.wrap){
   const bool row=row_direction;const double main=row?iw:ih,cross=row?ih:iw;
   double line_main=0,line_cross=0,max_main=0,sum_cross=0;std::size_t count=0,lines=0;
   for(const auto& child:m.children){if(is_absolute(*child.node))continue;const auto& cl=child.node->layout;
    const double natural=row?child.width:child.height;
    const double base=cl.basis.kind==Length::Kind::fixed&&cl.basis.value==0&&!(cl.grow>0)?natural:length(cl.basis,main,natural);
    const double bounded=std::max(min_px(cl,row,main),std::min(max_px(cl,row,main),base));
    const double outer_main=bounded+(row?child.margin.left+child.margin.right:child.margin.top+child.margin.bottom);
    double child_cross=row?child.height:child.width;
    if(cl.aspect_ratio&&*cl.aspect_ratio>0&&!is_definite(row?cl.height:cl.width))child_cross=std::max(min_px(cl,!row,cross),std::min(max_px(cl,!row,cross),row?bounded/(*cl.aspect_ratio):bounded*(*cl.aspect_ratio)));
    const double outer_cross=child_cross+(row?child.margin.top+child.margin.bottom:child.margin.left+child.margin.right);
    if(count&&line_main+n.layout.gap+outer_main>main){max_main=std::max(max_main,line_main);sum_cross+=line_cross+(lines?n.layout.gap:0);lines++;line_main=0;line_cross=0;count=0;}
    line_main+=outer_main+(count?n.layout.gap:0);line_cross=std::max(line_cross,outer_cross);count++;}
   if(count){max_main=std::max(max_main,line_main);sum_cross+=line_cross+(lines?n.layout.gap:0);}
   m.width=std::max(m.width,row?max_main:sum_cross);m.height=std::max(m.height,row?sum_cross:max_main);
  }else if(flow_count){bool row=n.layout.direction==LayoutDefinition::Direction::row;double sum=0,maximum=0;for(const auto& c:m.children){if(is_absolute(*c.node))continue;const double outer_w=c.width+c.margin.left+c.margin.right,outer_h=c.height+c.margin.top+c.margin.bottom;sum+=row?outer_w:outer_h;maximum=std::max(maximum,row?outer_h:outer_w);}sum+=n.layout.gap*double(flow_count-1);m.width=std::max(m.width,row?sum:maximum);m.height=std::max(m.height,row?maximum:sum);}
  m.width+=p.left+p.right;m.height+=p.top+p.bottom;double w=allocated_width.value_or(length(n.layout.width,aw,m.width)),h=allocated_height.value_or(length(n.layout.height,ah,m.height));
  // aspect_ratio (width / height): the definite axis wins; with neither definite the content width fixes the height.
  if(n.layout.aspect_ratio&&*n.layout.aspect_ratio>0){const double ratio=*n.layout.aspect_ratio;const bool width_definite=allocated_width.has_value()||is_definite(n.layout.width),height_definite=allocated_height.has_value()||is_definite(n.layout.height);if(width_definite&&!height_definite)h=w/ratio;else if(height_definite&&!width_definite)w=h*ratio;else if(!width_definite&&!height_definite&&w>0)h=w/ratio;}
  m.width=snap(allocated_width.value_or(std::max(min_px(n.layout,true,aw),std::min(max_px(n.layout,true,aw),w))));m.height=snap(allocated_height.value_or(std::max(min_px(n.layout,false,ah),std::min(max_px(n.layout,false,ah),h))));return m;}
 static std::vector<double> allocate(const std::vector<const Measured*>& line,const std::vector<double>& bases,double space,bool row,double total,double default_shrink){
  auto minimum=[&](std::size_t i){return min_px(line[i]->node->layout,row,total);};auto maximum=[&](std::size_t i){return max_px(line[i]->node->layout,row,total);};
  auto sizes=bases;for(std::size_t i=0;i<sizes.size();i++)sizes[i]=clamp(sizes[i],minimum(i),maximum(i));std::set<std::size_t> frozen;
  for(std::size_t pass=0;pass<=line.size();pass++){double used=0;for(auto s:sizes)used+=s;double free=space-used;if(std::abs(free)<1.0/128)break;std::vector<double> weights(line.size(),0.0);double total=0;for(std::size_t i=0;i<line.size();i++){if(frozen.count(i))continue;weights[i]=free>=0?line[i]->node->layout.grow:(line[i]->node->layout.shrink_explicit?line[i]->node->layout.shrink:default_shrink)*bases[i];total+=weights[i];}if(total==0)break;bool clamped=false;for(std::size_t i=0;i<line.size();i++){if(frozen.count(i))continue;double proposed=sizes[i]+free*weights[i]/total;double bounded=clamp(proposed,minimum(i),maximum(i));sizes[i]=bounded;if(bounded!=proposed){frozen.insert(i);clamped=true;}}if(!clamped)break;}
  std::vector<double> rounded(sizes.size());double sum_sizes=0,sum_rounded=0;for(std::size_t i=0;i<sizes.size();i++){rounded[i]=std::floor(sizes[i]*64)/64;sum_sizes+=sizes[i];sum_rounded+=rounded[i];}
  double units_value=std::floor((sum_sizes-sum_rounded)*64+0.5);std::size_t units=units_value>0?std::size_t(units_value):0;for(std::size_t i=0;i<rounded.size()&&units>0;i++){if(rounded[i]+1.0/64<=maximum(i)){rounded[i]+=1.0/64;units--;}}return rounded;}
 // `overflow` limits what may paint outside a node's own box (theme drop shadows): like CSS overflow: visible, it narrows
 // only at scrolling containers, lists and the screen, while `clip` narrows at every ancestor. It defaults to `clip`.
 void place(const Measured& m,Rect bounds,Rect clip,const std::set<std::string>& busy,std::optional<Rect> overflow={}){
  const Rect limit=overflow?*overflow:clip;
  const auto& n=*m.node;const auto& theme=resolved_theme;RenderNode render;render.id=n.id;render.kind=n.kind;render.bounds=bounds;render.clip=intersect(clip,bounds);render.inset=n.layout.padding;
  auto color=[&](const std::optional<std::string>& token,const std::string& fallback){return !token||token->empty()?fallback:resolve_color(theme,*token);};
  auto themed=[&](const char* name,const char* fallback){auto i=theme.colors.find(name);return i==theme.colors.end()?std::string(fallback):i->second;};
  render.style=n.style;apply_theme_primitive(render.style,n,theme);const bool chosen_background=render.style.background&&!render.style.background->empty();render.style.foreground=color(render.style.foreground,themed("foreground","#ffffff"));render.style.background=color(render.style.background,n.component?std::string("#00000000"):themed("surface","#000000"));if(render.style.border_color&&!render.style.border_color->empty())render.style.border_color=color(render.style.border_color,themed("border","#ffffff"));
  auto interaction_it=interactions.find(n.id);if(interaction_it!=interactions.end())render.interaction=interaction_it->second;else{render.interaction.enabled=false;render.interaction.unknown=true;}
  render.interaction.focused=screen.input.focus_id==n.id;render.interaction.pressed=screen.input.pressed_id==n.id;render.interaction.busy=busy.count(n.id)>0;render.style.opacity=render.interaction.enabled?render.style.opacity.value_or(1):theme.states.disabled_opacity;
  if(!render.interaction.enabled&&n.kind==PrimitiveKind::button&&n.style.background=="accent"){
   render.style.background=resolve_color(theme,"raised");
   render.style.foreground=themed("foreground","#ffffff");
  }
  // Theme states, edges and corners. A restamp re-applies the pressed/focused part from the base kept here.
  if(record&&has_interaction_style(n,theme))record->style_sites.push_back({result.frame.nodes.size(),render.style,chosen_background,limit});
  finish_node_style(render.style,n,theme,StyleStates{render.interaction.pressed,render.interaction.focused,!render.interaction.enabled},bounds,chosen_background);
  place_shadow_clip(render,limit);
  render.text=n.text;if(!render.text&&(n.kind==PrimitiveKind::value||n.kind==PrimitiveKind::number_input||n.kind==PrimitiveKind::text_input))render.text=n.widget->value&&!std::holds_alternative<std::nullptr_t>(n.widget->value->data)?scalar_text(*n.widget->value):"Unknown";
  if(!wrap_mode(n).empty()){render.text_wrap=wrap_mode(n);}
  render.text_max_lines=n.max_lines;render.text_overflow=n.overflow;render.text_align=n.text_align; render.text_rotation=n.text_rotation; render.icon_stack=n.icon_stack;
  render.value=n.widget->value;render.min=n.widget->min;render.max=n.widget->max;render.step=n.widget->step;render.max_length=n.widget->max_length;render.placeholder=n.widget->placeholder;if(n.kind==PrimitiveKind::text_input){render.secret=n.widget->secret.value_or(false);render.charset=n.widget->charset;}if(n.widget->selected_key&&!n.widget->selected_key->empty())render.selected_key=n.widget->selected_key;if(n.asset)render.asset=AssetReference{screen.interface_id,*n.asset};
  if(n.widget->draw&&(n.kind==PrimitiveKind::canvas||n.kind==PrimitiveKind::svg)){
   if(record){record->draw_sites.push_back({result.frame.nodes.size(),render.interaction.unknown});record->draw_stamps.push_back({render.interaction.focused,render.interaction.pressed,render.interaction.busy});}
   auto drawn=evaluate_node_draw(n,bounds,*render.style.foreground,render.interaction,theme,snapshot,screen,config.limits);render.draw=std::move(drawn.primitives);if(drawn.unknown)render.interaction.unknown=true;for(auto& d:drawn.diagnostics)if(result.diagnostics.size()<config.limits.max_pending_effects)result.diagnostics.push_back(std::move(d));}
  if(n.kind==PrimitiveKind::svg&&!n.events.empty())render.interactive=true;
  if(n.a11y.description&&!n.a11y.description->empty())render.a11y.description=n.a11y.description;
  if(n.a11y.role&&!n.a11y.role->empty())render.a11y.role=n.a11y.role;
  render.a11y.label=n.a11y.label?*n.a11y.label:(n.kind==PrimitiveKind::text_input&&n.widget->secret.value_or(false)?n.id:render.text.value_or(n.id));
  if(n.kind==PrimitiveKind::list){std::size_t start=std::min(n.widget->window_start,n.widget->items.size()),end=std::min(n.widget->items.size(),start+n.widget->window_size);for(auto i=start;i<end;i++){render.list_keys.push_back(n.widget->items[i].key);render.list_items.push_back(n.widget->items[i]);}}
  const std::size_t at=result.frame.nodes.size();result.frame.nodes.push_back(std::move(render));hidden.emplace_back();
  const auto& l=n.layout;const auto& p=l.padding;bool row=l.direction==LayoutDefinition::Direction::row;Rect inner{bounds.x+p.left,bounds.y+p.top,std::max(0.0,bounds.width-p.left-p.right),std::max(0.0,bounds.height-p.top-p.bottom)};double main=row?inner.width:inner.height,cross=row?inner.height:inner.width;
  std::vector<const Measured*> flow;for(const auto& child:m.children)if(!is_absolute(*child.node))flow.push_back(&child);
  // Outer spacing along (mm, ms) and across (mc, mcs) the main axis.
  auto mm=[&](const Measured* c){return row?c->margin.left+c->margin.right:c->margin.top+c->margin.bottom;};
  auto mc=[&](const Measured* c){return row?c->margin.top+c->margin.bottom:c->margin.left+c->margin.right;};
  auto ms=[&](const Measured* c){return row?c->margin.left:c->margin.top;};
  auto mcs=[&](const Measured* c){return row?c->margin.top:c->margin.left;};
  // `basis: 0` without grow is treated as auto (section 10.4), so a zero basis cannot collapse a non-growing child.
  auto basis_size=[&](const Measured* c){const auto& cl=c->node->layout;const double natural=row?c->width:c->height;const double base=cl.basis.kind==Length::Kind::fixed&&cl.basis.value==0&&!(cl.grow>0)?natural:length(cl.basis,main,natural);return l.wrap?std::max(min_px(cl,row,main),std::min(max_px(cl,row,main),base)):base;};
  auto ratio_of=[](const Measured* c){return c->node->layout.aspect_ratio&&*c->node->layout.aspect_ratio>0?*c->node->layout.aspect_ratio:0.0;};
  // aspect_ratio child whose main size comes from its (stretched) cross size: main length auto, no basis, no grow, cross auto.
  auto main_from_cross=[&](const Measured* c,bool stretch){const auto& cl=c->node->layout;return !l.wrap&&ratio_of(c)>0&&stretch&&!is_definite(row?cl.width:cl.height)&&!is_definite(row?cl.height:cl.width)&&cl.basis.kind==Length::Kind::automatic&&!(cl.grow>0);};
  const bool align_stretch=l.align==LayoutDefinition::Align::stretch;
  auto cross_stretch=[&](const Measured* c){return align_stretch&&!is_definite(row?c->node->layout.height:c->node->layout.width);};
  std::vector<std::vector<const Measured*>> lines(1);double used=0;for(auto child:flow){double size=basis_size(child)+mm(child);auto& last=lines.back();if(l.wrap&&!last.empty()&&used+l.gap+size>main){lines.push_back({child});used=size;}else{last.push_back(child);used+=size+(last.size()>1?l.gap:0);}}
  struct Positioned{const Measured* node;Rect bounds;double end_x,end_y;};std::vector<Positioned> positioned;double cross_cursor=0;
  for(const auto& line:lines){double lc=cross;if(l.wrap){lc=0;for(auto child:line)lc=std::max(lc,(row?child->height:child->width)+mc(child));}
   std::vector<double> bases;for(auto child:line)bases.push_back(main_from_cross(child,cross_stretch(child))?std::max(0.0,row?std::max(0.0,lc-mc(child))*ratio_of(child):std::max(0.0,lc-mc(child))/ratio_of(child)):basis_size(child));
   double margins=0;for(auto child:line)margins+=mm(child);
   std::vector<double> settled_cross;settled_cross.reserve(line.size());
   const double gaps=l.gap*double(line.empty()?0:line.size()-1);auto sizes=allocate(line,bases,std::max(0.0,main-gaps-margins),row,main,l.overflow==LayoutDefinition::Overflow::scroll?0.0:1.0);if(l.wrap){lc=0;for(std::size_t i=0;i<line.size();i++){auto child=line[i];const auto& cl=child->node->layout;double natural=row?child->height:child->width;if(cl.wrap||wraps_text(*child->node)){auto settled=row?measure(*child->node,inner.width,inner.height,sizes[i],{}):measure(*child->node,inner.width,inner.height,{},sizes[i]);natural=row?settled.height:settled.width;}const double ratio=ratio_of(child);if(ratio>0&&!is_definite(row?cl.height:cl.width))natural=row?sizes[i]/ratio:sizes[i]*ratio;natural=std::max(min_px(cl,!row,cross),std::min(max_px(cl,!row,cross),natural));settled_cross.push_back(natural);lc=std::max(lc,natural+mc(child));}}
   double total=0;for(auto s:sizes)total+=s;double free=std::max(0.0,main-total-margins-gaps);double cursor=l.justify==LayoutDefinition::Justify::center?free/2:l.justify==LayoutDefinition::Justify::end?free:0;double spacing=l.gap+(l.justify==LayoutDefinition::Justify::space_between&&line.size()>1?free/double(line.size()-1):0);
   for(std::size_t i=0;i<line.size();i++){auto child=line[i];const auto& cl=child->node->layout;const double size=sizes[i];const double avail_cross=std::max(0.0,lc-mc(child));const double natural=l.wrap?settled_cross[i]:(row?child->height:child->width);const bool stretch=cross_stretch(child);
    double target=stretch?avail_cross:natural;const double ratio=ratio_of(child);if(ratio>0&&!is_definite(row?cl.height:cl.width)&&!main_from_cross(child,stretch))target=row?size/ratio:size*ratio;
    const double cs=std::max(min_px(cl,!row,cross),std::min(max_px(cl,!row,cross),target));const double shift=l.align==LayoutDefinition::Align::center?(avail_cross-cs)/2:l.align==LayoutDefinition::Align::end?avail_cross-cs:0;cursor+=ms(child);
    Rect b=row?Rect{snap(inner.x+cursor),snap(inner.y+cross_cursor+mcs(child)+shift),size,snap(cs)}:Rect{snap(inner.x+cross_cursor+mcs(child)+shift),snap(inner.y+cursor),snap(cs),size};
    positioned.push_back({child,b,b.x+b.width+child->margin.right-inner.x,b.y+b.height+child->margin.bottom-inner.y});cursor+=size+(row?child->margin.right:child->margin.bottom)+spacing;}
   cross_cursor+=lc+l.gap;}
  double ex=inner.width,ey=inner.height;for(const auto& child:positioned){ex=std::max(ex,child.end_x);ey=std::max(ey,child.end_y);}
  constexpr double scroll_epsilon=1.0/64;
  const bool scrollable=l.overflow==LayoutDefinition::Overflow::scroll;
  const bool list_above=n.kind==PrimitiveKind::list&&n.widget->window_start>0;
  const bool list_below=n.kind==PrimitiveKind::list&&n.widget->window_start+n.widget->window_size<n.widget->items.size();
  const bool horizontal_gutter=scrollable&&ex-inner.width>scroll_epsilon&&inner.width>3*scroll_marker_depth;
  const bool vertical_gutter=((scrollable&&ey-inner.height>scroll_epsilon)||list_above||list_below)&&inner.height>3*scroll_marker_depth;
  const double gx=horizontal_gutter?scroll_marker_depth:0;
  const double gy=vertical_gutter?scroll_marker_depth:0;
  const Rect window{inner.x+gx,inner.y+gy,inner.width-2*gx,inner.height-2*gy};
  auto& offset=screen.scroll[n.id];
  offset.x=scrollable?clamp(offset.x,0,ex-window.width):0;
  offset.y=scrollable?clamp(offset.y,0,ey-window.height):0;
  if(scrollable)scroll_metrics[n.id]=ScrollMetrics{window,ex,ey};
  if(scrollable&&n.kind==PrimitiveKind::container&&n.a11y.role=="region"&&
     window.height>0&&ey-window.height>scroll_epsilon)
   result.frame.nodes[at].interactive=true;
  hidden[at]=HiddenSides{
   vertical_gutter&&(offset.y>scroll_epsilon||list_above),
   vertical_gutter&&((scrollable&&ey-window.height-offset.y>scroll_epsilon)||list_below),
   horizontal_gutter&&offset.x>scroll_epsilon,
   horizontal_gutter&&ex-window.width-offset.x>scroll_epsilon,
   inner,result.frame.nodes[at].clip};
  if(n.kind==PrimitiveKind::list&&vertical_gutter){
   auto& list=result.frame.nodes[at];
   list.bounds.y+=gy;
   list.bounds.height-=2*gy;
   list.clip=intersect(list.clip,list.bounds);
  }
  // Paint order is stable by z over all children; flow children scroll with the content, absolute ones stay on the parent box.
  struct Entry{const Measured* node;Rect bounds,clip,overflow;double z;};std::vector<Entry> entries;std::size_t next=0;bool any_z=false;
  for(const auto& child:m.children){if(is_absolute(*child.node)){entries.push_back({&child,absolute_rect(child,bounds),intersect(clip,bounds),limit,child.node->layout.z});}else{const auto& item=positioned[next++];entries.push_back({item.node,Rect{snap(item.bounds.x+gx-offset.x),snap(item.bounds.y+gy-offset.y),item.bounds.width,item.bounds.height},intersect(clip,window),scrollable||n.kind==PrimitiveKind::list?intersect(limit,window):limit,child.node->layout.z});}if(entries.back().z!=0)any_z=true;}
  if(any_z)std::stable_sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b){return a.z<b.z;});
  for(const auto& entry:entries){
   const auto& child=*entry.node;
   const bool absolute=is_absolute(*child.node);
   // Flex allocation can narrow a container after its descendants were measured.
   const bool narrower_wrapped_body=child.has_wrapped_descendant&&entry.bounds.width+1.0/64<child.text_measure_width;
   if(child.node->layout.wrap||narrower_wrapped_body){
    auto settled=measure(*child.node,absolute?bounds.width:inner.width,absolute?bounds.height:inner.height,entry.bounds.width,entry.bounds.height);
    place(settled,entry.bounds,entry.clip,busy,entry.overflow);
   }else place(child,entry.bounds,entry.clip,busy,entry.overflow);
  }}
 /** Round layout of the root's flow children; mirrors layout/round.ts layout_round. Rows are only as wide as the circle
  *  (chord) or the space the corner floats leave (fractal) at their height. */
 void place_round(const Measured& root,const Viewport& vp,const std::set<std::string>& busy){
  const Rect full{0,0,vp.width,vp.height};const RoundGeometry g=round_geometry(vp);const double radius=g.radius,cy=g.cy;
  auto span_of=[&](double top,double bottom){return round_row_span(g,vp,top,bottom);};
  const auto& l=root.node->layout;const auto& pad=l.padding;const double gap=l.gap;
  Measured shell{root.node,root.width,root.height,root.margin,{}};place(shell,full,full,busy);
  std::vector<const Measured*> kids;std::vector<const Measured*> absolute;for(const auto& child:root.children)(is_absolute(*child.node)?absolute:kids).push_back(&child);
  if(!kids.empty()){
   const double margin=radius*0.1,top=cy-radius+margin+pad.top,bottom=cy+radius-margin-pad.bottom,span=std::max(0.0,bottom-top);
   std::vector<double> widths(kids.size(),2*radius*0.7);struct Row{Measured measured;Rect bounds;};std::vector<Row> placed;
   // All three refinement passes have the same row count. Retain only buffer
   // capacity between passes; measurements and diagnostics still run in order.
   std::vector<Measured> measured;std::vector<double> natural,heights,weights;
   placed.reserve(kids.size());measured.reserve(kids.size());natural.reserve(kids.size());heights.reserve(kids.size());weights.reserve(kids.size());
   for(int pass=0;pass<3;pass++){
    measured.clear();for(std::size_t k=0;k<kids.size();k++)measured.push_back(measure(*kids[k]->node,std::max(1.0,widths[k]),span,kids[k]->node->layout.wrap?std::optional<double>(std::max(1.0,widths[k])):std::nullopt));
    natural.clear();double total=gap*double(kids.size()-1);for(const auto& m:measured){natural.push_back(m.height);total+=m.height;}heights=natural;double free=span-total;
    if(free>0){double sum=0;for(auto k:kids)sum+=k->node->layout.grow;if(sum>0){for(std::size_t k=0;k<heights.size();k++)heights[k]+=free*kids[k]->node->layout.grow/sum;free=0;}}
    else if(free<0){double sum=0;weights.clear();for(std::size_t k=0;k<kids.size();k++){weights.push_back(kids[k]->node->layout.shrink*natural[k]);sum+=weights.back();}if(sum>0){for(std::size_t k=0;k<heights.size();k++)heights[k]=std::max(0.0,heights[k]+free*weights[k]/sum);free=0;}}
    double cursor=top+(l.justify==LayoutDefinition::Justify::end?std::max(0.0,free):l.justify==LayoutDefinition::Justify::center?std::max(0.0,free)/2:0.0);
    const double spacing=gap+(l.justify==LayoutDefinition::Justify::space_between&&kids.size()>1?std::max(0.0,free)/double(kids.size()-1):0.0);
    placed.clear();widths.clear();
    for(std::size_t k=0;k<kids.size();k++){
     const auto& child=measured[k];const auto& cl=child.node->layout;const double h=heights[k];auto free_span=span_of(cursor,cursor+h);
     const double avail=std::max(0.0,free_span.second-free_span.first-pad.left-pad.right),left=free_span.first+pad.left;
     const double wanted=length(cl.width,avail,child.width);const bool stretch=l.align==LayoutDefinition::Align::stretch&&cl.width.kind==Length::Kind::automatic;
     const double w=std::max(min_px(cl,true,avail),std::min({avail,max_px(cl,true,avail),stretch?avail:wanted}));
     const double x=l.align==LayoutDefinition::Align::end?left+avail-w:(l.align==LayoutDefinition::Align::start||l.align==LayoutDefinition::Align::stretch)?left:left+(avail-w)/2;
     placed.push_back({std::move(measured[k]),{snap(x),snap(cursor),snap(w),snap(h)}});widths.push_back(avail);cursor+=h+spacing;}
   }
   // Remeasure at the final width so text wraps for the band it sits in.
   for(const auto& row:placed){Measured settled=row.measured.node->layout.wrap?measure(*row.measured.node,row.bounds.width,row.bounds.height,row.bounds.width,row.bounds.height):measure(*row.measured.node,row.bounds.width,row.bounds.height);place(settled,row.bounds,intersect(full,row.bounds),busy,full);}
  }
  std::stable_sort(absolute.begin(),absolute.end(),[](const Measured* a,const Measured* b){return a->node->layout.z<b->node->layout.z;});
  for(auto child:absolute){Measured settled=measure(*child->node,full.width,full.height);const Rect assigned=absolute_rect(settled,full);if(child->node->layout.wrap)settled=measure(*child->node,full.width,full.height,assigned.width,assigned.height);place(settled,assigned,full,busy);}}
};
}
std::size_t select_screen_variant(const ScreenDefinition& screen,const Viewport& vp,const BindingSnapshot& snapshot,const Limits& limits){
 std::size_t selected=0;int priority=std::numeric_limits<int>::min();
 for(std::size_t i=0;i<screen.variants.size();i++){
  const auto& v=screen.variants[i];
  if(!variant_fits(v,vp))continue;
  if(v.when){auto parsed=parse_binding(*v.when,limits);if(!parsed.ok)continue;auto condition=evaluate_binding(parsed.value,snapshot,limits);if(!condition.known||!std::holds_alternative<bool>(condition.value.data)||!std::get<bool>(condition.value.data))continue;}
  if(!selected||v.priority>priority){selected=i+1;priority=v.priority;}
 }
 return selected;
}
static Result<SceneResult> layout_scene(double target,ScreenSession& screen,const RuntimeConfig& config,const BindingSnapshot& snapshot,std::uint64_t revision,std::uint64_t generation,const std::set<std::string>& busy,const ThemeTokens* theme_override,SceneRecord* record,TextMeasureMemo* text_memo){
 DispatchProfile scene_profile(true);
 scene_statistics.geometry_builds++;
 const auto& resolved_theme=theme_override?*theme_override:config.theme;
 const auto selected=select_screen_variant(*screen.definition,config.viewport,snapshot,config.limits);
 const NodeDefinition* root=selected?&screen.definition->variants[selected-1].root:&screen.definition->root;const auto& vp=config.viewport;
 Builder builder{screen,config,resolved_theme,snapshot,generation,{},{},{},record,text_memo,{},target,{}};builder.result.frame.revision=revision;builder.result.frame.viewport=vp;builder.result.frame.theme_tokens=(theme_override&&screen.resolved_theme.get()==theme_override)?screen.resolved_theme:std::make_shared<const ThemeTokens>(resolved_theme);builder.result.frame.screen_instance_id=screen.id;builder.result.frame.plugin_session_id=screen.plugin_session_id;builder.result.frame.focus_id=screen.input.focus_id;
 scene_profile.mark("scene_setup");auto resolved=builder.resolve(*root);scene_profile.mark("scene_resolve");
 if(resolved){
  // Every resolved node is placed once, so the node and hidden-side vectors never reallocate while placing.
  const std::size_t placed_nodes=count_nodes(*resolved);builder.result.frame.nodes.reserve(placed_nodes);builder.hidden.reserve(placed_nodes);
  std::deque<NodeDefinition> lifted;strip_overlays(*resolved,lifted);for(std::size_t i=0;i<lifted.size();i++)strip_overlays(lifted[i],lifted);
  std::vector<NodeDefinition*> overlays;for(auto& overlay:lifted)overlays.push_back(&overlay);std::stable_sort(overlays.begin(),overlays.end(),[](const NodeDefinition* a,const NodeDefinition* b){return a->layout.z<b->layout.z;});
  const bool chord=vp.shape==Viewport::Shape::round&&vp.round_layout!=Viewport::RoundLayout::safe_square&&!resolved->layout.outer_circle&&!resolved->layout.wrap;Rect safe=safe_rect(vp,resolved->layout.outer_circle||chord);auto measured=builder.measure(*resolved,safe.width,safe.height);scene_profile.mark("scene_measure");Rect bounds=safe;
  bounds.width=resolved->layout.width.kind==Length::Kind::automatic?snap(std::max(min_px(resolved->layout,true,safe.width),std::min(max_px(resolved->layout,true,safe.width),safe.width))):measured.width;bounds.height=resolved->layout.height.kind==Length::Kind::automatic?snap(std::max(min_px(resolved->layout,false,safe.height),std::min(max_px(resolved->layout,false,safe.height),safe.height))):measured.height;
  // Overlays are laid out against the full safe area and painted after (hit-tested before) everything else.
  Rect container=safe_rect(vp,true);std::vector<Measured> measured_overlays;for(auto overlay:overlays)measured_overlays.push_back(builder.measure(*overlay,container.width,container.height));
  if(chord)builder.place_round(measured,vp,busy);else builder.place(measured,bounds,safe,busy);for(const auto& overlay:measured_overlays){const Rect assigned=absolute_rect(overlay,container);if(overlay.node->layout.wrap){auto settled=builder.measure(*overlay.node,container.width,container.height,assigned.width,assigned.height);builder.place(settled,assigned,container,busy);}else builder.place(overlay,assigned,container,busy);}
  // Decorations follow content in the frame and never take input. Renderers layer hints with their owners.
  scene_profile.mark("scene_place");
  apply_hint_gutter(builder.result.frame.nodes,config.controls,[&](const RenderNode& node,double gutter){
   // Inputs already reserve a stable strip for their editable value and use
   // the host's line-entry behavior. Check the static captions on buttons.
   if(node.kind!=PrimitiveKind::button||!node.text||node.text->empty())return true;
   const auto role=node.style.text_role.value_or("body");
   // The same padding and icon the painters use.
   auto size=button_icon_size(resolved_theme,role);
   const auto& ext=builder.result.definitions.at(node.id)->widget->extensions;
   const double explicit_icon=button_fit::pixels(ext,"smoothie:icon-size");
   if(explicit_icon>0)size.first=explicit_icon;
   const double icon_width=node.asset&&!node.icon_stack?size.first+size.second:0;
   const double available=intersect(node.bounds,node.clip).width-gutter-node.inset.left-node.inset.right-icon_width;
   if(available<=0)return false;
   TextMeasureRequest caption{*node.text,role,16777216.0,resolved_theme.id,generation,"none",std::nullopt,button_fit::pixels(ext,"smoothie:font-size")};
   const auto measure=[&](){
    return text_memo?text_memo->measure(*config.measurement_port,caption,resolved_theme):
                     config.measurement_port->measure_text(caption);
   };
   const auto single_line=measure();
   if(!single_line.ok||!std::isfinite(single_line.value.width)||!std::isfinite(single_line.value.height))return false;
   const double height=intersect(node.bounds,node.clip).height;
   if(single_line.value.width<=available&&single_line.value.height<=height)return true;
   if(!node.text_wrap||(*node.text_wrap!="word"&&*node.text_wrap!="char"))return false;
   caption.max_width=available;
   caption.wrap=node.text_wrap;
   const auto wrapped=measure();
   return wrapped.ok&&std::isfinite(wrapped.value.height)&&wrapped.value.height<=height&&
          (!node.text_max_lines||(wrapped.value.lines&&*wrapped.value.lines<=double(*node.text_max_lines)));
  });
  const auto measure_paint = [&](const std::string& text,const std::string& role,double size){
   TextMeasureRequest request{text,role,16777216.0,resolved_theme.id,generation,"none",std::nullopt,size};
   return text_memo?text_memo->measure(*config.measurement_port,request,resolved_theme):config.measurement_port->measure_text(request);};
  button_fit::place(builder.result,*screen.definition,resolved_theme,measure_paint);
  value_fit::place(builder.result.frame,resolved_theme,measure_paint);
  if(record){record->content_count=builder.result.frame.nodes.size();record->hidden=builder.hidden;record->scroll_metrics=builder.scroll_metrics;}
  {auto decorations=build_decorations(builder.result.frame.nodes,builder.hidden,builder.result.definitions,config.controls,snapshot.time?snapshot.time->ms:0,screen.input.focus_id);for(auto& node:decorations)builder.result.frame.nodes.push_back(std::move(node));}}
 scene_profile.mark("scene_decorate");builder.result.frame.dirty_regions=dirty_regions(screen.frame.get(),builder.result.frame,config.limits);scene_profile.mark("scene_damage");if(builder.result.diagnostics.size()>config.limits.max_pending_effects)builder.result.diagnostics.resize(config.limits.max_pending_effects);return Result<SceneResult>::success(std::move(builder.result));}
namespace {
bool is_control(const RenderNode& n){return n.kind==PrimitiveKind::button||n.kind==PrimitiveKind::toggle||n.kind==PrimitiveKind::number_input||n.kind==PrimitiveKind::text_input||n.kind==PrimitiveKind::list;}
bool under_target(const RenderFrame& frame,double target){for(const auto& n:frame.nodes)if(is_control(n)&&n.kind!=PrimitiveKind::list&&(n.bounds.width<target-0.5||n.bounds.height<target-0.5))return true;return false;}
/** Growing controls to the touch target must not hide, push off or overlap anything; content of a scrolling region stays reachable. */
bool no_worse(const RenderFrame& before,const RenderFrame& after,const ScrollMetricsMap& scrolling){
 const Rect screen{0,0,before.viewport.width,before.viewport.height};
 auto shown=[&](const RenderNode& n){return intersect(intersect(n.bounds,n.clip),screen);};
 auto fraction=[&](const RenderNode& n){const double area=n.bounds.width*n.bounds.height;if(area<=0)return 1.0;const Rect v=shown(n);return std::max(0.0,v.width)*std::max(0.0,v.height)/area;};
 auto reachable=[&](const RenderNode& n){for(const auto& kv:scrolling){const Rect& w=kv.second.window;const double x=n.bounds.x+n.bounds.width/2;if(x>=w.x&&x<=w.x+w.width&&n.id!=kv.first){const auto cut_at_edge=[](double low,double high,double clip_low,double clip_high,double window_low,double window_high){return (low>=clip_low-0.5||std::abs(clip_low-window_low)<0.5)&&(high<=clip_high+0.5||std::abs(clip_high-window_high)<0.5);};return n.bounds.height<=w.height+0.5&&n.bounds.width<=w.width+0.5&&n.bounds.y+n.bounds.height<=w.y+kv.second.extent_y+0.5&&n.bounds.x+n.bounds.width<=w.x+kv.second.extent_x+0.5&&cut_at_edge(n.bounds.y,n.bounds.y+n.bounds.height,n.clip.y,n.clip.y+n.clip.height,w.y,w.y+w.height)&&cut_at_edge(n.bounds.x,n.bounds.x+n.bounds.width,n.clip.x,n.clip.x+n.clip.width,w.x,w.x+w.width);}}return false;};
 auto overlaps=[&](const RenderNode& a,const RenderNode& b){const Rect v=intersect(shown(a),shown(b));return v.width>1&&v.height>1;};
 std::map<std::string,const RenderNode*> next;for(const auto& n:after.nodes)next.emplace(n.id,&n);
 std::vector<std::pair<const RenderNode*,const RenderNode*>> controls;
 for(const auto& n:before.nodes){if(n.kind==PrimitiveKind::container)continue;auto found=next.find(n.id);if(found==next.end())return false;const RenderNode& now=*found->second;
  if(fraction(now)<fraction(n)-0.01&&!reachable(now))return false;
  if(is_control(n))controls.push_back({&n,&now});}
 for(std::size_t a=0;a<controls.size();a++)for(std::size_t b=a+1;b<controls.size();b++)if(overlaps(*controls[a].second,*controls[b].second)&&!overlaps(*controls[a].first,*controls[b].first))return false;
 return true;
}
}
namespace {
/** Right-to-left layout is the finished left-to-right layout seen in a mirror, with start and end text alignment swapped. */
void mirror(RenderFrame& frame,SceneRecord& record){
 const double width=frame.viewport.width;
 auto flip=[&](Rect& r){r.x=width-r.x-r.width;};
 for(auto& node:frame.nodes){flip(node.bounds);flip(node.clip);if(node.label_box)flip(*node.label_box);if(node.icon_box)flip(*node.icon_box);
  if(node.text_align){if(*node.text_align=="start")node.text_align="end";else if(*node.text_align=="end")node.text_align="start";}
  else if(node.kind!=PrimitiveKind::button&&node.kind!=PrimitiveKind::toggle)node.text_align="end";}
 for(auto& region:frame.dirty_regions)flip(region);
 for(auto& entry:record.scroll_metrics)flip(entry.second.window);
}
}
static Result<SceneResult> build_left_to_right(ScreenSession& screen,const RuntimeConfig& config,const BindingSnapshot& snapshot,std::uint64_t revision,std::uint64_t generation,const std::set<std::string>& busy,const ThemeTokens* theme_override,SceneRecord* record,TextMeasureMemo* text_memo);
Result<SceneResult> build_scene(ScreenSession& screen,const RuntimeConfig& config,const BindingSnapshot& snapshot,std::uint64_t revision,std::uint64_t generation,const std::set<std::string>& busy,const ThemeTokens* theme_override,SceneRecord* record,TextMeasureMemo* text_memo){
 if(!config.locale||!config.locale->rtl)return build_left_to_right(screen,config,snapshot,revision,generation,busy,theme_override,record,text_memo);
 SceneRecord own;auto built=build_left_to_right(screen,config,snapshot,revision,generation,busy,theme_override,&own,text_memo);
 if(built.ok){mirror(built.value.frame,own);built.value.frame.dirty_regions={Rect{0,0,config.viewport.width,config.viewport.height}};}
 if(record)*record=std::move(own);
 return built;
}
static Result<SceneResult> build_left_to_right(ScreenSession& screen,const RuntimeConfig& config,const BindingSnapshot& snapshot,std::uint64_t revision,std::uint64_t generation,const std::set<std::string>& busy,const ThemeTokens* theme_override,SceneRecord* record,TextMeasureMemo* text_memo){
 const auto& theme=theme_override?*theme_override:config.theme;
 const auto size=theme.sizing.find("minimum_target");const double target=config.viewport.pixels_per_mm<=0||size==theme.sizing.end()?0:size->second;
 SceneRecord first;auto plain=layout_scene(0,screen,config,snapshot,revision,generation,busy,theme_override,&first,text_memo);
 if(plain.ok&&target>0&&under_target(plain.value.frame,target)){
  SceneRecord second;auto grown=layout_scene(target,screen,config,snapshot,revision,generation,busy,theme_override,&second,text_memo);
  if(grown.ok&&no_worse(plain.value.frame,grown.value.frame,second.scroll_metrics)){if(record)*record=std::move(second);return grown;}
 }
 if(record)*record=std::move(first);
 return plain;
}
}

namespace smoothie_control {
Result<RenderFrame> render_screen_edit_preview(const Bytes& pack, const RuntimeConfig& config,
                                              const std::map<std::string,std::string>& arguments,
                                              const MachineSnapshot& machine,
                                              bool preserve_visual_interaction) {
 using Output=Result<RenderFrame>;
 auto limits=detail::validate_limits(config.limits);
 if(!limits.ok)return Output::failure(limits.error);
 auto viewport=detail::validate_viewport(config.viewport);
 if(!viewport.ok)return Output::failure(viewport.error);
 if(!config.measurement_port)return Output::failure(sc_error("invalid_config","Preview requires a measurement port"));
 auto header=read_pack_header(pack.data(),pack.size(),config.limits);
 if(!header.ok)return Output::failure(header.error);
 const auto& target=config.viewport;
 if((target.shape==Viewport::Shape::round&&target.width!=target.height)||
    header.value.target!=target_key(target))
  return Output::failure(sc_error("pack_target","Preview pack was compiled for a different viewport"));
 auto definition=decode_screen_pack(pack.data(),pack.size(),config.limits);
 if(!definition.ok)return Output::failure(definition.error);

 detail::ScreenSession preview;
 preview.definition=std::move(definition.value);
 if(preserve_visual_interaction)preview.input.focus_id=preview.definition->initial_focus;
 auto resolved=resolve_screen_arguments(*preview.definition,arguments);
 if(!resolved.ok)return Output::failure(resolved.error);
 for(auto& [name,value]:resolved.value)preview.parameters.emplace(name,std::move(value));
 auto bounded=detail::preflight_machine(machine,config.limits);
 if(!bounded.ok)return Output::failure(bounded.error);
 detail::BindingSnapshot snapshot{preview.definition->state_defaults,preview.definition->session_defaults,
     detail::machine_json(machine),config.capabilities,std::nullopt,JsonValue(),JsonValue(),JsonValue(),preview.parameters};
 detail::project_probe_edit(header.value.source_path,machine,snapshot);
 auto scene=detail::build_scene(preview,config,snapshot,0,0,{});
 if(!scene.ok)return Output::failure(scene.error);
 if(!preserve_visual_interaction)for(auto& node:scene.value.frame.nodes){
  node.interaction.enabled=false;
  node.interaction.focused=false;
 }
 if(preserve_visual_interaction)detail::apply_focus_contrast(scene.value.frame);
 return Output::success(std::move(scene.value.frame));
}
}
