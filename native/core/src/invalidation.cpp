#include "scene_cache.hpp"
namespace smoothie_control::detail {
namespace {
template<class Map,class Equal> bool same_theme_map(const Map& a,const Map& b,Equal equal){
 if(a.size()!=b.size())return false;
 auto right=b.begin();
 for(const auto& left:a){if(left.first!=right->first||!equal(left.second,right->second))return false;++right;}
 return true;
}
bool same_part_length(const std::optional<PartLength>& a,const std::optional<PartLength>& b){
 if(bool(a)!=bool(b))return false;
 if(!a)return true;
 // Match theme_json: the inactive PartLength member is not serialized.
 return a->is_token==b->is_token&&(a->is_token?a->token==b->token:a->value==b->value);
}
bool same_edges(const std::vector<EdgeRing>& a,const std::vector<EdgeRing>& b){
 if(a.size()!=b.size())return false;
 for(std::size_t i=0;i<a.size();i++)if(a[i].top_left!=b[i].top_left||a[i].bottom_right!=b[i].bottom_right||a[i].width!=b[i].width)return false;
 return true;
}
bool same_shadows(const std::vector<BoxShadow>& a,const std::vector<BoxShadow>& b){
 if(a.size()!=b.size())return false;
 for(std::size_t i=0;i<a.size();i++)if(a[i].x!=b[i].x||a[i].y!=b[i].y||a[i].blur!=b[i].blur||a[i].spread!=b[i].spread||a[i].color!=b[i].color)return false;
 return true;
}
bool same_optional_shadows(const std::optional<std::vector<BoxShadow>>& a,const std::optional<std::vector<BoxShadow>>& b){return bool(a)==bool(b)&&(!a||same_shadows(*a,*b));}
bool same_optional_edges(const std::optional<std::vector<EdgeRing>>& a,const std::optional<std::vector<EdgeRing>>& b){return bool(a)==bool(b)&&(!a||same_edges(*a,*b));}
bool same_brackets(const std::optional<CornerBrackets>& a,const std::optional<CornerBrackets>& b){return bool(a)==bool(b)&&(!a||(a->size==b->size&&a->width==b->width&&a->inset==b->inset&&a->color==b->color));}
bool same_backdrop(const std::optional<ThemeBackdrop>& a,const std::optional<ThemeBackdrop>& b){
 if(bool(a)!=bool(b))return false;
 if(!a)return true;
 if(a->angle!=b->angle||a->stops!=b->stops||a->shapes.size()!=b->shapes.size()||bool(a->grid)!=bool(b->grid))return false;
 for(std::size_t i=0;i<a->shapes.size();i++){const auto& x=a->shapes[i];const auto& y=b->shapes[i];if(x.x!=y.x||x.y!=y.y||x.radius!=y.radius||x.color!=y.color||x.softness!=y.softness)return false;}
 return !a->grid||(a->grid->size==b->grid->size&&a->grid->color==b->grid->color&&a->grid->width==b->grid->width);
}
bool same_part_style(const PartStyle& a,const PartStyle& b){
 if(a.backdrop_blur!=b.backdrop_blur||!same_optional_shadows(a.text_shadows,b.text_shadows)||!same_brackets(a.brackets,b.brackets))return false;
 if(!same_optional_edges(a.edges,b.edges)||!same_optional_shadows(a.shadows,b.shadows))return false;
 return a.background==b.background&&a.foreground==b.foreground&&a.border_color==b.border_color&&a.text_role==b.text_role&&same_part_length(a.border_width,b.border_width)&&same_part_length(a.radius,b.radius)&&a.opacity==b.opacity;
}
}
bool same_theme_tokens(const ThemeTokens& a,const ThemeTokens& b){
 // Compare the canonical theme values directly; building two JSON trees here
 // consumed most of the damage-computation time on the ESP32.
 if(a.schema_version!=b.schema_version||a.id!=b.id||a.extends!=b.extends||a.colors!=b.colors||a.spacing!=b.spacing||a.radii!=b.radii||a.borders!=b.borders||a.sizing!=b.sizing||a.ramps!=b.ramps||a.size_classes.size()!=b.size_classes.size()||a.short_labels!=b.short_labels)return false;
 if(a.focus.color!=b.focus.color||a.focus.width!=b.focus.width||a.states.disabled_opacity!=b.states.disabled_opacity||a.states.busy_label!=b.states.busy_label||a.states.error_label!=b.states.error_label||a.sound.enabled!=b.sound.enabled||a.sound.volume!=b.sound.volume)return false;
 if(!same_theme_map(a.text,b.text,[](const TextToken& x,const TextToken& y){return x.size==y.size&&x.weight==y.weight&&x.line_height==y.line_height&&x.letter_spacing==y.letter_spacing&&x.uppercase==y.uppercase&&x.mono==y.mono;}))return false;
 return same_theme_map(a.components,b.components,[](const auto& x,const auto& y){
  return same_theme_map(x,y,[](const ThemePartStyle& left,const ThemePartStyle& right){return same_part_style(left,right)&&same_theme_map(left.variants,right.variants,same_part_style)&&same_theme_map(left.states,right.states,same_part_style);});
 })&&same_theme_map(a.primitives,b.primitives,[](const ThemePartStyle& left,const ThemePartStyle& right){return same_part_style(left,right)&&same_theme_map(left.states,right.states,same_part_style);})
  &&a.corners.mode==b.corners.mode&&a.corners.radius==b.corners.radius&&a.corners.controls==b.corners.controls&&a.corners.pill_controls==b.corners.pill_controls&&a.corners.fields==b.corners.fields&&same_backdrop(a.backdrop,b.backdrop);
}
bool same_viewport(const Viewport& a,const Viewport& b){return a.pixels_per_mm==b.pixels_per_mm&&a.width==b.width&&a.height==b.height&&a.scale==b.scale&&a.shape==b.shape&&a.round_layout==b.round_layout&&(a.round_layout!=Viewport::RoundLayout::fractal||a.round_depth==b.round_depth)&&a.density==b.density&&a.orientation==b.orientation&&a.safe_insets.top==b.safe_insets.top&&a.safe_insets.right==b.safe_insets.right&&a.safe_insets.bottom==b.safe_insets.bottom&&a.safe_insets.left==b.safe_insets.left;}
namespace {
bool same_rect(const Rect& a,const Rect& b){return a.x==b.x&&a.y==b.y&&a.width==b.width&&a.height==b.height;}
bool same_node(const RenderNode& a,const RenderNode& b){
 if(a.font_size!=b.font_size||a.id!=b.id||a.kind!=b.kind||!same_rect(a.bounds,b.bounds)||!same_rect(a.clip,b.clip)||bool(a.label_box)!=bool(b.label_box)||(a.label_box&&!same_rect(*a.label_box,*b.label_box))||bool(a.icon_box)!=bool(b.icon_box)||(a.icon_box&&!same_rect(*a.icon_box,*b.icon_box))||bool(a.shadow_clip)!=bool(b.shadow_clip)||(a.shadow_clip&&!same_rect(*a.shadow_clip,*b.shadow_clip))||a.text!=b.text||a.value!=b.value||a.list_keys!=b.list_keys||a.selected_key!=b.selected_key||a.min!=b.min||a.max!=b.max||a.step!=b.step||a.max_length!=b.max_length||a.placeholder!=b.placeholder||a.secret!=b.secret||a.charset!=b.charset)return false;
 const auto& x=a.style;const auto& y=b.style;
 if(x.foreground!=y.foreground||x.background!=y.background||x.border_color!=y.border_color||x.text_role!=y.text_role||x.border_width!=y.border_width||x.radius!=y.radius||x.opacity!=y.opacity||!same_edges(x.edges,y.edges)||!same_shadows(x.shadows,y.shadows)||x.backdrop_blur!=y.backdrop_blur||!same_shadows(x.text_shadows,y.text_shadows)||!same_brackets(x.brackets,y.brackets))return false;
 const auto& i=a.interaction;const auto& j=b.interaction;
 if(i.enabled!=j.enabled||i.unknown!=j.unknown||i.focused!=j.focused||i.pressed!=j.pressed||i.busy!=j.busy||i.disabled_reason!=j.disabled_reason||i.error_reason!=j.error_reason)return false;
 if(a.a11y.label!=b.a11y.label||a.a11y.description!=b.a11y.description||a.a11y.disabled_reason!=b.a11y.disabled_reason||a.a11y.role!=b.a11y.role||a.interactive!=b.interactive||a.decoration!=b.decoration||a.content_inset_right!=b.content_inset_right||bool(a.asset)!=bool(b.asset))return false;
 if(a.asset&&(a.asset->path!=b.asset->path||a.asset->interface_id!=b.asset->interface_id))return false;
 if(a.list_items.size()!=b.list_items.size()||a.draw.size()!=b.draw.size())return false;
 for(std::size_t k=0;k<a.list_items.size();k++){const auto& c=a.list_items[k];const auto& d=b.list_items[k];if(c.key!=d.key||c.text!=d.text||c.value!=d.value)return false;}
 for(std::size_t k=0;k<a.draw.size();k++){const auto& c=a.draw[k];const auto& d=b.draw[k];if(c.kind!=d.kind||c.x!=d.x||c.y!=d.y||c.width!=d.width||c.height!=d.height||c.radius!=d.radius||c.start_angle!=d.start_angle||c.end_angle!=d.end_angle||c.color!=d.color||c.text!=d.text||c.text_role!=d.text_role||c.asset!=d.asset||c.thickness!=d.thickness||c.rx!=d.rx||c.ry!=d.ry||c.closed!=d.closed||c.has_angles!=d.has_angles||c.anchor!=d.anchor||c.baseline!=d.baseline||c.from!=d.from||c.to!=d.to||c.direction!=d.direction||c.points.size()!=d.points.size())return false;for(std::size_t n=0;n<c.points.size();n++)if(c.points[n].x!=d.points[n].x||c.points[n].y!=d.points[n].y)return false;}
 return true;
}
}
std::vector<Rect> dirty_regions(const RenderFrame* previous,const RenderFrame& next,const Limits& limits){
 const std::vector<Rect> full{{0,0,next.viewport.width,next.viewport.height}};
 if(!previous||!same_viewport(previous->viewport,next.viewport)||bool(previous->theme_tokens)!=bool(next.theme_tokens))return full;
 if(previous->theme_tokens&&!same_theme_tokens(*previous->theme_tokens,*next.theme_tokens))return full;
 std::map<std::string,const RenderNode*> old;for(const auto& node:previous->nodes)old.emplace(node.id,&node);
 // Inserted/removed decorations only damage their bounds. Retained nodes
 // changing relative paint order can change overlap, even when counts differ.
 std::optional<std::size_t> last_position;
 for(const auto& node:next.nodes){auto entry=old.find(node.id);if(entry==old.end())continue;const auto position=std::size_t(entry->second-previous->nodes.data());if(last_position&&position<*last_position)return full;last_position=position;}
 std::vector<Rect> dirty;
 for(const auto& node:next.nodes){auto entry=old.find(node.id);if(entry==old.end())dirty.push_back(paint_area(node));else{if(!same_node(*entry->second,node)){dirty.push_back(paint_area(*entry->second));dirty.push_back(paint_area(node));}old.erase(entry);}if(dirty.size()>limits.max_dirty_regions)return full;}
 // Removed nodes are reported in previous-frame order (the reference iterates a Map in insertion order).
 for(const auto& node:previous->nodes){auto entry=old.find(node.id);if(entry==old.end())continue;dirty.push_back(paint_area(*entry->second));}
 if(dirty.size()>limits.max_dirty_regions)return full;
 return dirty;
}

std::vector<Rect> restamp_dirty_regions(const RenderFrame& previous,const RenderFrame& next,std::size_t content_count,const std::vector<std::size_t>& touched,const Limits& limits){
 // Preconditions (guaranteed by equal SceneInputs): same viewport and theme, content nodes aligned by index, unique node ids.
 const std::vector<Rect> full{{0,0,next.viewport.width,next.viewport.height}};
 std::vector<Rect> dirty;
 for(const auto index:touched){const auto& before=previous.nodes[index];const auto& after=next.nodes[index];if(!same_node(before,after)){dirty.push_back(paint_area(before));dirty.push_back(paint_area(after));}}
 // Decorations carry no stable index: match them by id, like dirty_regions does for every node.
 std::map<std::string,std::size_t> old_position;
 for(std::size_t i=content_count;i<previous.nodes.size();i++)old_position.emplace(previous.nodes[i].id,i);
 std::optional<std::size_t> last_position;
 for(std::size_t i=content_count;i<next.nodes.size();i++){auto entry=old_position.find(next.nodes[i].id);if(entry==old_position.end())continue;if(last_position&&entry->second<*last_position)return full;last_position=entry->second;}
 for(std::size_t i=content_count;i<next.nodes.size();i++){
  const auto& node=next.nodes[i];auto entry=old_position.find(node.id);
  if(entry==old_position.end()){dirty.push_back(paint_area(node));continue;}
  const auto& before=previous.nodes[entry->second];if(!same_node(before,node)){dirty.push_back(paint_area(before));dirty.push_back(paint_area(node));}
  old_position.erase(entry);}
 // Removed decorations are reported in previous-frame order.
 for(std::size_t i=content_count;i<previous.nodes.size();i++)if(old_position.count(previous.nodes[i].id))dirty.push_back(paint_area(previous.nodes[i]));
 if(dirty.size()>limits.max_dirty_regions)return full;
 return dirty;
}
}
