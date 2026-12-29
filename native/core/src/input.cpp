#include "internal.hpp"
#include <charconv>
#include <cctype>
namespace smoothie_control::detail {
namespace {
bool interactive(PrimitiveKind kind){return kind==PrimitiveKind::button||kind==PrimitiveKind::toggle||kind==PrimitiveKind::number_input||kind==PrimitiveKind::text_input||kind==PrimitiveKind::list||kind==PrimitiveKind::canvas;}
bool interactive(const RenderNode& n){return interactive(n.kind)||((n.kind==PrimitiveKind::svg||n.kind==PrimitiveKind::container)&&n.interactive);}
/** Parent id of every node in a definition map. */
std::map<std::string,std::string> parent_map(const NodeDefinitions& defs){std::map<std::string,std::string> parents;for(const auto& entry:defs)for(const auto& child:entry.second->children)if(defs.count(child.id))parents[child.id]=entry.first;return parents;}
/** A node a scroll window hides entirely stays focusable: scrolling brings it in (controls-and-indicators-v0.1 section 7). Lookup tables are built only when such a node appears. */
struct ScrolledOutCheck{
 const std::vector<RenderNode>& nodes;const NodeDefinitions& defs;std::map<std::string,const RenderNode*> by_id;std::map<std::string,std::string> parents;bool ready=false;
 bool focusable(const RenderNode& n){
  if(n.clip.width>0&&n.clip.height>0)return true;
  if(n.bounds.width<=0||n.bounds.height<=0)return false;
  if(!ready){for(const auto& item:nodes)by_id[item.id]=&item;parents=parent_map(defs);ready=true;}
  auto at=parents.find(n.id);
  for(std::size_t depth=0;at!=parents.end()&&depth<=defs.size();depth++){const auto& id=at->second;auto def=defs.find(id);auto holder=by_id.find(id);if(def!=defs.end()&&def->second->layout.overflow==LayoutDefinition::Overflow::scroll&&holder!=by_id.end()&&holder->second->clip.width>0&&holder->second->clip.height>0)return true;at=parents.find(id);}
  return false;}};
/** Admit pointers over the full visible circle for round layouts using its side bands. */
bool in_pointer_region(const Viewport& viewport,double x,double y){
 if(viewport.shape!=Viewport::Shape::round||viewport.round_layout==Viewport::RoundLayout::safe_square){
  return contains(safe_rect(viewport),x,y);
 }
 const auto circle=round_geometry(viewport,false);
 const double dx=x-circle.cx,dy=y-circle.cy;
 return dx*dx+dy*dy<=circle.radius*circle.radius;
}
const RenderNode* hit(const RenderFrame& frame,double x,double y){if(!in_pointer_region(frame.viewport,x,y))return nullptr;for(auto i=frame.nodes.rbegin();i!=frame.nodes.rend();i++)if(i->interaction.enabled&&i->kind!=PrimitiveKind::container&&interactive(*i)&&contains(i->bounds,x,y)&&contains(i->clip,x,y))return &*i;
 // A touch in a gap goes to the nearest control whose 7 mm target covers it; a touch on a control is never taken from it.
 const double target=7*frame.viewport.pixels_per_mm;const RenderNode* nearest=nullptr;double best=0;
 for(auto i=frame.nodes.rbegin();target>0&&i!=frame.nodes.rend();i++){if(!i->interaction.enabled||i->kind==PrimitiveKind::container||!interactive(*i)||i->clip.width<=0||i->clip.height<=0)continue;
  const double dx=std::max({i->clip.x-x,0.0,x-i->clip.x-i->clip.width}),dy=std::max({i->clip.y-y,0.0,y-i->clip.y-i->clip.height});
  if(dx>std::max(0.0,target-i->clip.width)/2||dy>std::max(0.0,target-i->clip.height)/2)continue;
  if(!nearest||dx*dx+dy*dy<best){nearest=&*i;best=dx*dx+dy*dy;}}
 return nearest;}
std::optional<std::string> move(const std::vector<std::string>& order,const std::optional<std::string>& focus,int delta){return move_focus(order,focus,delta);}
constexpr double drag_threshold=8;
bool is_surface(const RenderNode* n){return n&&(n->kind==PrimitiveKind::canvas||n->kind==PrimitiveKind::svg);}
const RenderNode* find_node(const RenderFrame& frame,const std::string& id){for(const auto& n:frame.nodes)if(n.id==id)return &n;return nullptr;}
/** Move within a focused list before moving focus to another control. */
bool step_list_selection(int direction,const std::optional<std::string>& focus,const RenderFrame& frame,const NodeDefinitions& defs,RoutedInput& routed){
 if(!focus)return false;
 auto definition=defs.find(*focus);const auto* rendered=find_node(frame,*focus);if(definition==defs.end()||definition->second->kind!=PrimitiveKind::list||!rendered)return false;
 const auto& items=definition->second->widget->items;if(items.empty())return false;const auto selected=rendered->selected_key?rendered->selected_key:definition->second->widget->selected_key;
 auto current=std::find_if(items.begin(),items.end(),[&](const ListItem& item){return selected&&item.key==*selected;});std::size_t next=0;
 if(current==items.end())next=direction>0?0:items.size()-1;else{const auto index=std::size_t(current-items.begin());if(direction>0){if(index+1>=items.size())return false;next=index+1;}else{if(index==0)return false;next=index-1;}}
 routed.select=std::make_pair(*focus,items[next].key);routed.state.focus_id=*focus;return true;
}
PointerRoute local(const RenderNode& n,double x,double y,double last_x,double last_y,PointerRoute::Phase phase,bool pressed){double lx=snap(x-n.bounds.x),ly=snap(y-n.bounds.y),w=n.bounds.width,h=n.bounds.height;auto unit=[](double v,double total){return total>0?std::max(0.0,std::min(1.0,v/total)):0.0;};PointerRoute p;p.node_id=n.id;p.phase=phase;p.x=lx;p.y=ly;p.u=unit(lx,w);p.v=unit(ly,h);p.dx=snap(lx-last_x);p.dy=snap(ly-last_y);p.pressed=pressed;p.width=w;p.height=h;return p;}
std::size_t scalar_count(const std::string& text){std::size_t n=0;for(auto c:text)if((static_cast<unsigned char>(c)&0xc0)!=0x80)n++;return n;}
}
std::optional<std::string> move_focus(const std::vector<std::string>& order,const std::optional<std::string>& focus,int delta){if(order.empty())return {};auto i=focus?std::find(order.begin(),order.end(),*focus):order.end();int n=int(order.size()),at=i==order.end()?(delta>0?-1:0):int(i-order.begin());return order[std::size_t((at+delta+n)%n)];}
static std::optional<std::string> scroll_parent(const std::string& id,const NodeDefinitions& defs,const std::map<std::string,std::string>& parents){auto at=parents.find(id);for(std::size_t depth=0;at!=parents.end()&&depth<=defs.size();depth++){auto def=defs.find(at->second);if(def!=defs.end()&&def->second->layout.overflow==LayoutDefinition::Overflow::scroll)return at->second;at=parents.find(at->second);}return std::nullopt;}
std::optional<std::string> spatial_target(const std::vector<RenderNode>& nodes,const std::vector<std::string>& order,const std::optional<std::string>& focus,InputEvent::Direction direction,const NodeDefinitions& defs){
 using D=InputEvent::Direction;std::map<std::string,const RenderNode*> by_id;for(const auto& n:nodes)by_id[n.id]=&n;
 const RenderNode* from=nullptr;if(focus){auto found=by_id.find(*focus);if(found!=by_id.end())from=found->second;}
 const bool forward=direction==D::down||direction==D::right;
 if(!from){if(order.empty())return {};return forward?order.front():order.back();}
 const double fx=from->bounds.x+from->bounds.width/2,fy=from->bounds.y+from->bounds.height/2;std::optional<std::string> best;double best_score=0;
 const bool vertical=direction==D::up||direction==D::down;
 // Scrolled rows can lie geometrically behind a fixed footer. Traverse
 // aligned rows in the current scroll window before leaving that window.
 const auto parents=vertical?parent_map(defs):std::map<std::string,std::string>{};
 const auto holder=vertical?scroll_parent(from->id,defs,parents):std::nullopt;
 bool best_in_window=false;
 const auto cross_start=[vertical](const Rect& r){return vertical?r.x:r.y;};
 const auto cross_end=[vertical](const Rect& r){return vertical?r.x+r.width:r.y+r.height;};
 for(const auto& id:order){
  if(focus&&id==*focus)continue;
  auto found=by_id.find(id);
  if(found==by_id.end())continue;
  const RenderNode& n=*found->second;
  const double cx=n.bounds.x+n.bounds.width/2,cy=n.bounds.y+n.bounds.height/2;
  const double primary=direction==D::up?fy-cy:direction==D::down?cy-fy:direction==D::left?fx-cx:cx-fx;if(!(primary>1.0/64))continue;
  // Prefer aligned controls without ignoring a much closer diagonal connection.
  const bool aligned=std::min(cross_end(from->bounds),cross_end(n.bounds))-
                     std::max(cross_start(from->bounds),cross_start(n.bounds))>1.0/64;
  const double diagonal_penalty=aligned?1.0:1.3;
  const double score=(primary+2*std::abs(vertical?cx-fx:cy-fy))*diagonal_penalty;
  const bool in_window=aligned&&holder&&scroll_parent(id,defs,parents)==holder;
  if(!best||(in_window!=best_in_window?in_window:score<best_score)){
   best=id;best_score=score;best_in_window=in_window;
  }
 }
 return best;}
std::vector<std::string> focus_order(const RenderFrame& frame,const NodeDefinitions& defs){return focus_order(frame.nodes,defs);}
std::vector<std::string> focus_order(const std::vector<RenderNode>& nodes,const NodeDefinitions& defs){struct Item{std::string id;double order;std::size_t source;};std::vector<Item> items;ScrolledOutCheck scrolled_out{nodes,defs,{},{}};for(std::size_t index=0;index<nodes.size();index++){const auto& n=nodes[index];if(!n.interaction.enabled||!interactive(n)||!scrolled_out.focusable(n))continue;auto d=defs.find(n.id);
 // A drawing that answers no event is a picture, not a control: keys and the encoder pass over it.
 if(n.kind==PrimitiveKind::canvas&&d!=defs.end()&&d->second->events.empty())continue;
 items.push_back({n.id,d==defs.end()?double(index):d->second->layout.focus_order.value_or(double(index)),index});}std::stable_sort(items.begin(),items.end(),[](const Item& a,const Item& b){return a.order<b.order;});std::vector<std::string> order;for(const auto& item:items)order.push_back(item.id);return order;}
bool allows_context_hold(const InputEvent& event,const RenderFrame& frame,const NodeDefinitions& definitions){
 if(!in_pointer_region(frame.viewport,event.x,event.y))return false;
 auto node=hit(frame,event.x,event.y);
 if(!node)return true;
 if(node->kind==PrimitiveKind::text_input||node->kind==PrimitiveKind::number_input||is_surface(node))return false;
 const auto definition=definitions.find(node->id);
 return definition==definitions.end()||!definition->second->events.count("press");
}
const ScrollIndex::Entry* ScrollIndex::find(const std::vector<RenderNode>& nodes,const std::string& id)const{
 auto it=std::lower_bound(entries.begin(),entries.end(),id,[&](const Entry& entry,const std::string& key){return nodes[entry.node].id<key;});
 return it!=entries.end()&&nodes[it->node].id==id?&*it:nullptr;
}
void ScrollIndex::build(const std::vector<RenderNode>& nodes,std::size_t count,const NodeDefinitions& definitions){
 entries.clear();
 entries.reserve(count);
 for(std::size_t i=0;i<count;++i)entries.push_back({i,count});
 std::sort(entries.begin(),entries.end(),[&](const Entry& a,const Entry& b){return nodes[a.node].id<nodes[b.node].id;});
 for(const auto& [id,definition]:definitions){
  auto parent=find(nodes,id);
  if(!parent)continue;
  for(const auto& child:definition->children){
   if(auto item=find(nodes,child.id))entries[std::size_t(item-entries.data())].parent=parent->node;
  }
 }
}
// A transient change also invalidates the tap, even if a later frame restores the button.
bool press_target_changed(const InputState& input,const RenderFrame& previous,const RenderFrame& next){
 if(!input.capture||input.capture->surface)return false;
 const auto& id=input.capture->node_id;
 const auto* old=find_node(previous,id);
 const auto* now=find_node(next,id);
 if(!old||!now||!now->interaction.enabled||old->kind!=now->kind)return true;
 const auto changed=[](const Rect& a,const Rect& b){
  return a.x!=b.x||a.y!=b.y||a.width!=b.width||a.height!=b.height;
 };
 return changed(old->bounds,now->bounds)||changed(old->clip,now->clip)||
        (now->kind==PrimitiveKind::button&&(old->text!=now->text||old->a11y.label!=now->a11y.label));
}
RoutedInput route_input(const InputEvent& e,const InputState& original,const RenderFrame& frame,const NodeDefinitions& defs,U32 instance,const ScrollMetricsMap* metrics,const std::map<std::string,ScrollOffset>& offsets,const std::vector<std::string>* retained_order,const ScrollIndex* scroll_index){
 RoutedInput r;r.state=original;
 std::vector<std::string> computed;
 if(!retained_order)computed=focus_order(frame,defs);
 const auto& order=retained_order?*retained_order:computed;
 if(r.state.focus_id&&std::find(order.begin(),order.end(),*r.state.focus_id)==order.end())r.state.focus_id.reset();
 auto focus=r.state.focus_id;using K=InputEvent::Kind;constexpr std::uint64_t long_press_ms=600,repeat_delay_ms=350,repeat_interval_ms=80;
 bool repeatable=e.kind==K::focus_next||e.kind==K::focus_previous||e.kind==K::focus_move||e.kind==K::adjust||(e.kind==K::key&&e.pressed&&(e.key=="Tab"||e.key=="ArrowDown"||e.key=="ArrowRight"||e.key=="ArrowUp"||e.key=="ArrowLeft"));
 if(repeatable){auto signature=std::to_string(int(e.kind))+":"+std::to_string(int(e.source))+":"+(e.kind==K::key?e.key:e.kind==K::adjust?std::to_string(e.delta<0?-1:e.delta>0?1:0):e.kind==K::focus_move?std::string(e.direction==InputEvent::Direction::up?"up":e.direction==InputEvent::Direction::down?"down":e.direction==InputEvent::Direction::left?"left":"right"):std::string());auto& gate=r.state.repeat_gate;if(e.repeat){if(!gate||gate->signature!=signature||e.timestamp<gate->started_at||e.timestamp<gate->last_at||e.timestamp-gate->started_at<repeat_delay_ms||e.timestamp-gate->last_at<repeat_interval_ms)return r;gate->last_at=e.timestamp;}else gate=InputState::RepeatGate{signature,e.timestamp,e.timestamp};}else if(!e.repeat)r.state.repeat_gate.reset();
 const double joystick_axis=e.kind==K::joystick?(std::abs(e.y)>=std::abs(e.x)?e.y:e.x):0;
 const int joystick_direction=std::abs(joystick_axis)>0.5?(joystick_axis<0?-1:1):0;
 // Browser gamepads begin with joystick input and hold with focus-repeat events.
 if(!e.repeat&&joystick_direction&&joystick_direction!=original.joystick_direction){
  const auto kind=joystick_direction>0?K::focus_next:K::focus_previous;
  r.state.repeat_gate=InputState::RepeatGate{std::to_string(int(kind))+":"+std::to_string(int(e.source))+":",e.timestamp,e.timestamp};
 }
 const auto* focused=focus?find_node(frame,*focus):nullptr;
const auto action_focus=focused&&focused->kind==PrimitiveKind::container?std::nullopt:focus;
auto scroll_reading=[&](int direction){
 const auto* node=focused;
 if(!metrics||!node||node->kind!=PrimitiveKind::container||!node->interactive)return false;
 const auto found=metrics->find(node->id);
 if(found==metrics->end())return false;
 const auto& layout=found->second;
 const auto offset=offsets.find(node->id);
 const double current=offset==offsets.end()?0:offset->second.y;
 const double next=snap(clamp(current+direction*std::max(1.0,layout.window.height*0.75),
                              0,layout.extent_y-layout.window.height));
 if(next==current)return false;
 r.scroll=RoutedInput::Scroll{node->id,0,next-current};
 return true;
};
if(r.state.capture&&!r.state.capture->surface){
 const auto& press=*r.state.capture;
 const bool drag=(e.kind==K::pointer_move||e.kind==K::pointer_up)&&press.id==e.id&&
                 std::hypot(e.x-press.down_x,e.y-press.down_y)>drag_threshold;
 if(drag||e.kind==K::scroll){
  r.state.capture.reset();
  r.state.pressed_id.reset();
 }
}
switch(e.kind){case K::pointer_down:if(!r.state.capture){auto n=hit(frame,e.x,e.y);if(n){r.state.capture=InputState::Capture{e.id,n->id,instance,e.timestamp,std::nullopt,e.x,e.y};r.state.pressed_id=n->id;r.state.focus_id=n->id;if(is_surface(n)){auto p=local(*n,e.x,e.y,snap(e.x-n->bounds.x),snap(e.y-n->bounds.y),PointerRoute::Phase::press,true);r.state.capture->surface=InputState::Surface{p.x,p.y,p.x,p.y,false};r.pointer=p;}}}break;case K::pointer_move:if(r.state.capture&&r.state.capture->id==e.id){auto node=r.state.capture->surface?find_node(frame,r.state.capture->node_id):nullptr;if(r.state.capture->surface&&is_surface(node)){auto& surface=*r.state.capture->surface;auto p=local(*node,e.x,e.y,surface.last_x,surface.last_y,PointerRoute::Phase::drag,true);bool moved=surface.moved||std::abs(p.x-surface.start_x)>drag_threshold||std::abs(p.y-surface.start_y)>drag_threshold;surface.last_x=p.x;surface.last_y=p.y;surface.moved=moved;r.state.pressed_id=node->id;r.pointer=p;}else{auto n=hit(frame,e.x,e.y);if(n&&n->id==r.state.capture->node_id)r.state.pressed_id=n->id;else r.state.pressed_id.reset();}}break;case K::pointer_up:if(r.state.capture&&r.state.capture->id==e.id){auto n=hit(frame,e.x,e.y);auto node=r.state.capture->surface?find_node(frame,r.state.capture->node_id):nullptr;bool moved=r.state.capture->surface&&r.state.capture->surface->moved;if(r.state.capture->surface&&is_surface(node)){
 const auto& surface=*r.state.capture->surface;
 r.pointer=local(*node,e.x,e.y,surface.last_x,surface.last_y,PointerRoute::Phase::release,false);
 moved=moved||std::abs(r.pointer->x-surface.start_x)>drag_threshold||
              std::abs(r.pointer->y-surface.start_y)>drag_threshold;
}if(!e.repeat&&e.timestamp>=r.state.capture->started_at&&e.timestamp-r.state.capture->started_at<long_press_ms&&n&&n->id==r.state.capture->node_id&&r.state.capture->instance_id==instance&&!moved)r.activate_id=n->id;r.state.capture.reset();r.state.pressed_id.reset();}break;case K::pointer_cancel:{auto node=r.state.capture&&r.state.capture->surface?find_node(frame,r.state.capture->node_id):nullptr;if(r.state.capture&&r.state.capture->surface&&is_surface(node)){const auto& surface=*r.state.capture->surface;r.pointer=local(*node,node->bounds.x+surface.last_x,node->bounds.y+surface.last_y,surface.last_x,surface.last_y,PointerRoute::Phase::release,false);}r.state.capture.reset();r.state.pressed_id.reset();break;}case K::select_item:{auto def=defs.find(e.node_id);auto rendered=std::find_if(frame.nodes.begin(),frame.nodes.end(),[&](const RenderNode& n){return n.id==e.node_id;});if(def!=defs.end()&&def->second->kind==PrimitiveKind::list&&rendered!=frame.nodes.end()&&std::find(order.begin(),order.end(),e.node_id)!=order.end()&&std::find(rendered->list_keys.begin(),rendered->list_keys.end(),e.item_key)!=rendered->list_keys.end()){r.state.focus_id=e.node_id;r.select=std::make_pair(e.node_id,e.item_key);}break;}
 case K::scroll: {
  ScrollIndex fallback;
  if(!scroll_index||scroll_index->entries.empty()){
   fallback.build(frame.nodes,frame.nodes.size(),defs);
   scroll_index=&fallback;
  }
  auto id=e.node_id;
  for(std::size_t depth=0;depth<=defs.size();depth++){
   const auto entry=scroll_index->find(frame.nodes,id);
   if(!entry)break;
   const auto* rendered=&frame.nodes[entry->node];
   if(rendered->clip.width<=0||rendered->clip.height<=0)break;
   const auto def=defs.find(id);
   // A disabled child can cover the viewport. Let the wheel reach its
   // enabled scroller without routing focus or activation to that child.
   if(rendered->interaction.enabled&&def!=defs.end()&&def->second->layout.overflow==LayoutDefinition::Overflow::scroll){
    r.scroll=RoutedInput::Scroll{id,e.dx,e.dy};
    break;
   }
   if(entry->parent>=scroll_index->entries.size())break;
   id=frame.nodes[entry->parent].id;
  }
  break;
 }
 case K::focus:if(std::find(order.begin(),order.end(),e.node_id)!=order.end()){r.state.focus_id=e.node_id;r.explicit_focus=true;}break;case K::focus_move:{if((e.direction==InputEvent::Direction::up||e.direction==InputEvent::Direction::down)&&(scroll_reading(e.direction==InputEvent::Direction::up?-1:1)||step_list_selection(e.direction==InputEvent::Direction::up?-1:1,focus,frame,defs,r)))break;auto target=spatial_target(frame.nodes,order,focus,e.direction,defs);if(target)r.state.focus_id=target;break;}case K::focus_next:if(!scroll_reading(1)&&!step_list_selection(1,focus,frame,defs,r))r.state.focus_id=move(order,focus,1);break;case K::focus_previous:if(!scroll_reading(-1)&&!step_list_selection(-1,focus,frame,defs,r))r.state.focus_id=move(order,focus,-1);break;case K::activate:if(!e.repeat)r.activate_id=action_focus;break;case K::back:r.back=true;break;case K::adjust:if(focus){auto kind=defs.at(*focus)->kind;if(kind==PrimitiveKind::number_input||kind==PrimitiveKind::toggle||kind==PrimitiveKind::list)r.adjust=std::make_pair(*focus,e.delta);else if(kind==PrimitiveKind::canvas||kind==PrimitiveKind::svg)r.surface_adjust=std::make_pair(*focus,e.delta);}break;case K::key:if(e.pressed){if(!e.repeat&&action_focus&&(e.key=="Enter"||(e.key==" "&&defs.at(*focus)->kind!=PrimitiveKind::text_input&&defs.at(*focus)->kind!=PrimitiveKind::number_input))){r.activate_id=action_focus;r.submit=e.key=="Enter";}else if(e.key=="Escape")r.back=true;else if(e.key=="Tab"){bool reverse=std::find(e.modifiers.begin(),e.modifiers.end(),"shift")!=e.modifiers.end();r.state.focus_id=move(order,focus,reverse?-1:1);}else if(e.key=="ArrowDown"||e.key=="ArrowUp"){int direction=e.key=="ArrowDown"?1:-1;if(!scroll_reading(direction)&&!step_list_selection(direction,focus,frame,defs,r)){bool reverse=direction<0||std::find(e.modifiers.begin(),e.modifiers.end(),"shift")!=e.modifiers.end();r.state.focus_id=move(order,focus,reverse?-1:1);}}else if(e.key=="ArrowRight"||e.key=="ArrowLeft"){bool reverse=e.key=="ArrowLeft"||std::find(e.modifiers.begin(),e.modifiers.end(),"shift")!=e.modifiers.end();r.state.focus_id=move(order,focus,reverse?-1:1);}else if(e.key=="Backspace"&&focus)r.text=std::make_pair(*focus,e);}break;case K::text:case K::composition_start:case K::composition_update:case K::composition_end:if(focus)r.text=std::make_pair(*focus,e);break;case K::joystick:{const int direction=joystick_direction;if(direction&&direction!=r.state.joystick_direction&&!scroll_reading(direction<0?-1:1)&&!step_list_selection(direction<0?-1:1,focus,frame,defs,r))r.state.focus_id=move(order,focus,direction);if(e.pressed&&!r.state.joystick_pressed&&!e.repeat)r.activate_id=focus;r.state.joystick_direction=direction;r.state.joystick_pressed=e.pressed;break;}}return r;}
/** Offset that brings [start, start+size) into the window with the reveal margin (section 7); unchanged when it already fits. */
static double revealed_offset(double start,double size,double window_start,double window_size,double offset){
 constexpr double reveal_margin=8;const double free=window_size-size;if(free<=0)return offset+(start-window_start);
 const double margin=std::min(reveal_margin,free/2),low=window_start+margin,high=window_start+window_size-margin;
 if(start<low)return offset+(start-low);
 if(start+size>high)return offset+(start+size-high);
 return offset;}
/** An authored readback can share a focus reveal with its sibling button. */
static std::optional<Rect> focus_context_bounds(const std::vector<RenderNode>& nodes,const NodeDefinitions& definitions,
 const std::map<std::string,std::string>& parents,const RenderNode& target,const Rect& target_bounds){
 if(target.kind!=PrimitiveKind::button)return std::nullopt;
 const auto definition=definitions.find(target.id);
 if(definition==definitions.end())return std::nullopt;
 const auto& extensions=definition->second->widget->extensions;
 const auto setting=extensions.find("smoothie-control:focus-context");
 if(setting==extensions.end())return std::nullopt;
 const auto* context_id=std::get_if<std::string>(&setting->second.data);
 if(!context_id)return std::nullopt;
 const auto parent=parents.find(target.id);
 const auto context_parent=parents.find(*context_id);
 if(parent==parents.end()||context_parent==parents.end()||parent->second!=context_parent->second)return std::nullopt;
 const auto context=std::find_if(nodes.begin(),nodes.end(),[&](const RenderNode& node){return node.id==*context_id;});
 if(context==nodes.end()||context->kind!=PrimitiveKind::text||context->bounds.width<=0||context->bounds.height<=0)
  return std::nullopt;
 const Rect& text=context->bounds;
 const double left=std::min(target_bounds.x,text.x),top=std::min(target_bounds.y,text.y);
 return Rect{left,top,std::max(target_bounds.x+target_bounds.width,text.x+text.width)-left,
                      std::max(target_bounds.y+target_bounds.height,text.y+text.height)-top};
}
bool reveal_node(const std::vector<RenderNode>& nodes,const NodeDefinitions& defs,const ScrollMetricsMap& metrics,std::map<std::string,ScrollOffset>& scroll,const std::string& target_id,std::optional<Rect> target_bounds){
 const RenderNode* target=nullptr;for(const auto& n:nodes)if(n.id==target_id){target=&n;break;}
 if(!target||target->bounds.width<=0||target->bounds.height<=0)return false;
 const auto parents=parent_map(defs);Rect rect=target_bounds.value_or(target->bounds);bool changed=false;auto at=parents.find(target_id);
 auto context_bounds=focus_context_bounds(nodes,defs,parents,*target,rect);
 for(std::size_t depth=0;at!=parents.end()&&depth<=defs.size();depth++){
  const std::string id=at->second;auto found=metrics.find(id);
  if(found!=metrics.end()){
   const auto& m=found->second;ScrollOffset old;auto existing=scroll.find(id);if(existing!=scroll.end())old=existing->second;
   const Rect& reveal=context_bounds&&context_bounds->width<=m.window.width&&context_bounds->height<=m.window.height?*context_bounds:rect;
   const double next_x=snap(clamp(revealed_offset(reveal.x,reveal.width,m.window.x,m.window.width,old.x),0,m.extent_x-m.window.width));
   const double next_y=snap(clamp(revealed_offset(reveal.y,reveal.height,m.window.y,m.window.height,old.y),0,m.extent_y-m.window.height));
   if(next_x!=old.x||next_y!=old.y){
    const double dx=next_x-old.x,dy=next_y-old.y;
    rect.x-=dx;rect.y-=dy;
    if(context_bounds){context_bounds->x-=dx;context_bounds->y-=dy;}
    scroll[id]=ScrollOffset{next_x,next_y};changed=true;
   }}
  at=parents.find(id);}
 return changed;}
std::optional<std::string> follow_scroll_target(const std::vector<RenderNode>& nodes,const NodeDefinitions& defs,const std::string& focus){
 std::map<std::string,const RenderNode*> by_id;for(const auto& n:nodes)by_id[n.id]=&n;
 auto found=by_id.find(focus);if(found==by_id.end())return std::nullopt;const RenderNode& from=*found->second;if(from.clip.width>0&&from.clip.height>0)return std::nullopt;
 const auto parents=parent_map(defs);
 const auto holder=scroll_parent(focus,defs,parents);if(!holder)return std::nullopt;
 const double fx=from.bounds.x+from.bounds.width/2,fy=from.bounds.y+from.bounds.height/2;std::optional<std::string> best;bool best_whole=false;double best_distance=0;
 for(const auto& id:focus_order(nodes,defs)){
  auto it=by_id.find(id);if(it==by_id.end()||id==focus)continue;const RenderNode& n=*it->second;if(n.clip.width<=0||n.clip.height<=0||scroll_parent(id,defs,parents)!=holder)continue;
  const bool whole=n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height;const double dx=n.bounds.x+n.bounds.width/2-fx,dy=n.bounds.y+n.bounds.height/2-fy,distance=dx*dx+dy*dy;
  if(!best||(whole&&!best_whole)||(whole==best_whole&&distance<best_distance)){best=id;best_whole=whole;best_distance=distance;}}
 return best;}
Result<JsonValue> adjust_value(const NodeDefinition& node,const JsonValue& current,double delta){if(!std::isfinite(delta))return Result<JsonValue>::failure(sc_error("invalid_content","Nonfinite adjustment"));if(node.kind==PrimitiveKind::toggle){auto b=std::get_if<bool>(&current.data);if(!b)return Result<JsonValue>::failure(sc_error("unknown_value","Toggle unknown"));return Result<JsonValue>::success(JsonValue(delta==0?*b:!*b));}if(node.kind==PrimitiveKind::number_input){auto n=std::get_if<double>(&current.data);if(!n)return Result<JsonValue>::failure(sc_error("unknown_value","Number unknown"));double value=*n+delta*node.widget->step.value_or(1);if(!std::isfinite(value)||std::abs(value)>9007199254740991.0)return Result<JsonValue>::failure(sc_error("arithmetic_error","Adjustment overflow"));return Result<JsonValue>::success(JsonValue(clamp(value,node.widget->min.value_or(-16777216),node.widget->max.value_or(16777216))));}if(node.kind==PrimitiveKind::list){if(node.widget->items.empty())return Result<JsonValue>::success({});auto selected=std::get_if<std::string>(&current.data);int old=-1;for(std::size_t i=0;i<node.widget->items.size();i++)if(selected&&node.widget->items[i].key==*selected)old=int(i);int at=std::max(0,std::min(int(node.widget->items.size())-1,(old<0?0:old)+(delta==0?0:delta<0?-1:1)));return Result<JsonValue>::success(JsonValue(node.widget->items[std::size_t(at)].key));}return Result<JsonValue>::failure(sc_error("invalid_content","Control is not adjustable"));}
Result<double> commit_number(const std::string& text,const NodeDefinition& node){
 auto invalid=[](){return Result<double>::failure(sc_error("invalid_input","Enter a number"));};
 const auto rejected=[](std::string message){return Result<double>::failure(sc_error("invalid_input",std::move(message)));};
 std::size_t p=0;if(p<text.size()&&text[p]=='-')p++;if(p==text.size())return invalid();
 if(text[p]=='0')p++;else if(text[p]>='1'&&text[p]<='9'){while(p<text.size()&&std::isdigit(static_cast<unsigned char>(text[p])))p++;}else return invalid();
 if(p<text.size()&&text[p]=='.'){auto start=++p;while(p<text.size()&&std::isdigit(static_cast<unsigned char>(text[p])))p++;if(start==p)return invalid();}
 if(p<text.size()&&(text[p]=='e'||text[p]=='E')){p++;if(p<text.size()&&(text[p]=='+'||text[p]=='-'))p++;auto start=p;while(p<text.size()&&std::isdigit(static_cast<unsigned char>(text[p])))p++;if(start==p)return invalid();}
 if(p!=text.size())return invalid();
 double value=0;auto parsed=std::from_chars(text.data(),text.data()+text.size(),value);
 if(parsed.ec!=std::errc()||parsed.ptr!=text.data()+text.size()||!std::isfinite(value)||std::abs(value)>9007199254740991.0)return invalid();
 const double low=node.widget->min.value_or(-16777216),high=node.widget->max.value_or(16777216);
 if(value<low||value>high)return rejected("Enter "+scalar_text(JsonValue(low))+" to "+scalar_text(JsonValue(high)));
 double units=(value-node.widget->min.value_or(0))/node.widget->step.value_or(1);if(!std::isfinite(units)||std::abs(units-std::round(units))>1e-9*std::max(1.0,std::abs(units)))return rejected("Use steps of "+scalar_text(JsonValue(node.widget->step.value_or(1))));return Result<double>::success(value);
}
Result<TextDraft> edit_text(const TextDraft& state,const std::string& kind,const std::string& text,std::size_t max_length,std::size_t max_bytes){auto next=state;if(kind=="cancel"){next.draft=next.committed;next.composition.clear();next.is_composing=false;return Result<TextDraft>::success(next);}if(kind=="composition_start"){next.is_composing=true;next.composition.clear();return Result<TextDraft>::success(next);}if(kind=="composition_update")next.composition=text;else if(kind=="composition_end"||kind=="composition_replace"){if(kind=="composition_replace")next.draft=text;else next.draft+=text;next.composition.clear();next.is_composing=false;}else if(kind=="append")next.draft+=text;else if(kind=="replace")next.draft=text;else if(kind=="backspace"&&!next.draft.empty()){std::size_t at=next.draft.size()-1;while(at>0&&(static_cast<unsigned char>(next.draft[at])&0xc0)==0x80)at--;next.draft.resize(at);}else if(kind=="commit"){if(next.is_composing)return Result<TextDraft>::failure(sc_error("invalid_content","Composition unfinished"));next.committed=next.draft;}if(!valid_utf8(next.draft)||!valid_utf8(next.composition)||scalar_count(next.draft)>max_length||next.draft.size()+next.composition.size()>max_bytes)return Result<TextDraft>::failure(sc_error("limit_exceeded","Text edit exceeds bounds"));return Result<TextDraft>::success(next);}
}
