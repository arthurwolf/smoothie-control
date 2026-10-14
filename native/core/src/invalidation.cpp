#include "internal.hpp"
namespace smoothie_control::detail {
namespace {
bool same_rect(const Rect& a,const Rect& b){return a.x==b.x&&a.y==b.y&&a.width==b.width&&a.height==b.height;}
bool same_viewport(const Viewport& a,const Viewport& b){return a.width==b.width&&a.height==b.height&&a.scale==b.scale&&a.shape==b.shape&&a.density==b.density&&a.orientation==b.orientation&&a.safe_insets.top==b.safe_insets.top&&a.safe_insets.right==b.safe_insets.right&&a.safe_insets.bottom==b.safe_insets.bottom&&a.safe_insets.left==b.safe_insets.left;}
bool same_node(const RenderNode& a,const RenderNode& b){
 if(a.id!=b.id||a.kind!=b.kind||!same_rect(a.bounds,b.bounds)||!same_rect(a.clip,b.clip)||a.text!=b.text||a.value!=b.value||a.list_keys!=b.list_keys||a.selected_key!=b.selected_key||a.min!=b.min||a.max!=b.max||a.step!=b.step||a.max_length!=b.max_length||a.placeholder!=b.placeholder)return false;
 const auto& x=a.style;const auto& y=b.style;
 if(x.foreground!=y.foreground||x.background!=y.background||x.border_color!=y.border_color||x.text_role!=y.text_role||x.border_width!=y.border_width||x.radius!=y.radius||x.opacity!=y.opacity)return false;
 const auto& i=a.interaction;const auto& j=b.interaction;
 if(i.enabled!=j.enabled||i.unknown!=j.unknown||i.focused!=j.focused||i.pressed!=j.pressed||i.busy!=j.busy||i.disabled_reason!=j.disabled_reason||i.error_reason!=j.error_reason)return false;
 if(a.a11y.label!=b.a11y.label||a.a11y.description!=b.a11y.description||a.a11y.disabled_reason!=b.a11y.disabled_reason||bool(a.asset)!=bool(b.asset))return false;
 if(a.asset&&(a.asset->path!=b.asset->path||a.asset->package_revision!=b.asset->package_revision))return false;
 if(a.list_items.size()!=b.list_items.size()||a.draw.size()!=b.draw.size())return false;
 for(std::size_t k=0;k<a.list_items.size();k++){const auto& c=a.list_items[k];const auto& d=b.list_items[k];if(c.key!=d.key||c.text!=d.text||c.value!=d.value)return false;}
 for(std::size_t k=0;k<a.draw.size();k++){const auto& c=a.draw[k];const auto& d=b.draw[k];if(c.kind!=d.kind||c.x!=d.x||c.y!=d.y||c.width!=d.width||c.height!=d.height||c.radius!=d.radius||c.start_angle!=d.start_angle||c.end_angle!=d.end_angle||c.color!=d.color||c.text!=d.text||c.text_role!=d.text_role||c.asset!=d.asset||c.points.size()!=d.points.size())return false;for(std::size_t n=0;n<c.points.size();n++)if(c.points[n].x!=d.points[n].x||c.points[n].y!=d.points[n].y)return false;}
 return true;
}
}
std::vector<Rect> dirty_regions(const std::optional<RenderFrame>& previous,const RenderFrame& next,const Limits& limits){
 const std::vector<Rect> full{{0,0,next.viewport.width,next.viewport.height}};
 if(!previous||!same_viewport(previous->viewport,next.viewport)||bool(previous->theme_tokens)!=bool(next.theme_tokens))return full;
 if(previous->theme_tokens&&theme_json(*previous->theme_tokens)!=theme_json(*next.theme_tokens))return full;
 if(previous->nodes.size()==next.nodes.size())for(std::size_t i=0;i<next.nodes.size();i++)if(previous->nodes[i].id!=next.nodes[i].id)return full;
 std::map<std::string,const RenderNode*> old;for(const auto& node:previous->nodes)old.emplace(node.id,&node);
 std::vector<Rect> dirty;
 for(const auto& node:next.nodes){auto entry=old.find(node.id);if(entry==old.end())dirty.push_back(node.bounds);else{if(!same_node(*entry->second,node)){dirty.push_back(entry->second->bounds);dirty.push_back(node.bounds);}old.erase(entry);}if(dirty.size()>limits.max_dirty_regions)return full;}
 for(const auto& entry:old){dirty.push_back(entry.second->bounds);if(dirty.size()>limits.max_dirty_regions)return full;}
 return dirty;
}
}
