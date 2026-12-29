#include "internal.hpp"
#include <array>
// Decoration layer (controls-and-indicators-v0.1): engine-generated canvas nodes appended after all content nodes.
namespace smoothie_control::detail {
namespace {
enum class Glyph{up,down,left,right,cw,ccw,next};
enum class Side{top,bottom,left,right};
constexpr int hint_cap_alpha=0x38,hint_glyph_alpha=0xb3,more_pill_alpha=0x59,more_chevron_alpha=0xb3;
constexpr double hint_min_size=8,hint_max_size=16,hint_right_inset=6,hint_gutter_pad=2;
constexpr double more_length=28,more_inset=1,more_thickness=scroll_marker_depth-more_inset,more_travel=1,
 more_chevron_half_width=4,more_chevron_half_height=1,more_radius=2.5,more_chevron_width=1,more_period_ms=500;

/** Owner foreground with its alpha channel replaced; an unparsable color falls back to opaque white before the replacement. */
std::string tint(const std::optional<std::string>& color,int alpha){Rgba parsed=parse_hex(color.value_or("")).value_or(Rgba{255,255,255,255});parsed.a=alpha;return format_hex(parsed);}
/** Ease-in-out quadratic blip, 0..1..0 over one period. */
double blip_ease(double now_ms){const double phase=std::fmod(now_ms,more_period_ms)/more_period_ms,w=1-std::abs(2*phase-1);return w<0.5?2*w*w:1-2*(1-w)*(1-w);}
Point point(double x,double y){return {snap(x),snap(y)};}
DrawPrimitive triangle(const Point& apex,const Point& b0,const Point& b1,const std::string& color){DrawPrimitive p;p.kind=DrawPrimitive::Kind::triangle;p.points={apex,b0,b1};p.color=color;return p;}
DrawPrimitive ring(double x,double y,double radius,double thickness,const std::string& color,double start,double end){DrawPrimitive p;p.kind=DrawPrimitive::Kind::ring;p.x=x;p.y=y;p.radius=radius;p.thickness=thickness;p.color=color;p.start_angle=start;p.end_angle=end;p.has_angles=true;return p;}
DrawPrimitive rect(double x,double y,double width,double height,const std::string& color){DrawPrimitive p;p.kind=DrawPrimitive::Kind::rect;p.x=x;p.y=y;p.width=width;p.height=height;p.color=color;return p;}
DrawPrimitive rounded_rect(double x,double y,double width,double height,double radius,const std::string& color){DrawPrimitive p;p.kind=DrawPrimitive::Kind::rounded_rect;p.x=x;p.y=y;p.width=width;p.height=height;p.radius=radius;p.color=color;return p;}

/** Glyph primitives in key-cap local coordinates (decorations.ts glyph_primitives). */
std::vector<DrawPrimitive> glyph_primitives(Glyph glyph,double s,const std::string& color){
 const double m=s/2,a=s*0.22,r=s*0.28,t=s*0.12,d=s*0.16,h=s*0.1,g=s*0.08;std::vector<DrawPrimitive> out;
 switch(glyph){
  case Glyph::up:out.push_back(triangle(point(m,m-r),point(m-r,m+a),point(m+r,m+a),color));break;
  case Glyph::down:out.push_back(triangle(point(m,m+r),point(m-r,m-a),point(m+r,m-a),color));break;
  case Glyph::left:out.push_back(triangle(point(m-r,m),point(m+a,m-r),point(m+a,m+r),color));break;
  case Glyph::right:out.push_back(triangle(point(m+r,m),point(m-a,m-r),point(m-a,m+r),color));break;
  case Glyph::cw:out.push_back(triangle(point(m,m+r+d),point(m-r,m-a+d),point(m+r,m-a+d),color));out.push_back(ring(snap(m),snap(m),snap(r),snap(t),color,180,360));break;
  case Glyph::ccw:out.push_back(triangle(point(m,m-r-d),point(m-r,m+a-d),point(m+r,m+a-d),color));out.push_back(ring(snap(m),snap(m),snap(r),snap(t),color,0,180));break;
  case Glyph::next:out.push_back(triangle(point(m+r-h,m),point(m-a-h,m-r),point(m-a-h,m+r),color));out.push_back(rect(snap(m+r-h+g),snap(m-r),snap(t),snap(r*2),color));break;}
 return out;}

std::optional<RenderNode> decoration(const std::string& id,const RenderNode& owner,const Rect& bounds,const Rect& owner_clip,std::vector<DrawPrimitive> draw){
 const Rect clip=intersect(bounds,owner_clip);if(clip.width<=0||clip.height<=0)return std::nullopt;
 RenderNode node;node.id=id;node.kind=PrimitiveKind::canvas;node.bounds=bounds;node.clip=clip;node.style.foreground=owner.style.foreground.value_or("#ffffff");node.style.background="#00000000";node.draw=std::move(draw);node.decoration=true;
 node.interaction.enabled=false;node.interaction.focused=false;node.interaction.pressed=false;node.interaction.busy=false;node.interaction.unknown=false;node.a11y.label="";node.a11y.role="presentation";
 return node;}

bool uses_hint_gutter(PrimitiveKind kind){
 return kind==PrimitiveKind::button||kind==PrimitiveKind::toggle||
        kind==PrimitiveKind::text_input||kind==PrimitiveKind::number_input;
}
/** Key cap `~hint.<id>`: right-aligned, centered unless a canvas reserves its bottom-right corner. */
double hint_size(double height){return snap(std::min(hint_max_size,std::max(hint_min_size,std::floor(height-8))));}
std::optional<RenderNode> hint_node(const RenderNode& owner,Glyph glyph,bool bottom_right){
 const Rect c=intersect(owner.bounds,owner.clip);if(c.width<=0||c.height<=0)return std::nullopt;
 const double s=hint_size(c.height);
 if(c.width<s+hint_right_inset)return std::nullopt;
 const double hint_y=bottom_right && c.height>=s+hint_right_inset ? c.y+c.height-hint_right_inset-s : c.y+c.height/2-s/2;
 const Rect bounds{snap(c.x+c.width-hint_right_inset-s),snap(hint_y),s,s};
 // Without a reserved strip the badge occupies the same region available to the caption.
 const bool shares_caption_space=owner.content_inset_right<=0&&
     (uses_hint_gutter(owner.kind)||owner.text.has_value());
 const int opacity_divisor=shares_caption_space?3:1;
 std::vector<DrawPrimitive> draw;draw.push_back(rounded_rect(0,0,s,s,snap(s/4),tint(owner.style.foreground,hint_cap_alpha/opacity_divisor)));
 for(auto& p:glyph_primitives(glyph,s,tint(owner.style.foreground,hint_glyph_alpha/opacity_divisor)))draw.push_back(std::move(p));
 return decoration("~hint."+owner.id,owner,bounds,owner.clip,std::move(draw));}

/** Chevron vertices relative to the pill center, pointing toward the hidden content. */
std::array<std::array<double,2>,3> chevron(Side side){
 switch(side){
  case Side::top:return {{{-more_chevron_half_width,more_chevron_half_height},{0,-more_chevron_half_height},{more_chevron_half_width,more_chevron_half_height}}};
  case Side::bottom:return {{{-more_chevron_half_width,-more_chevron_half_height},{0,more_chevron_half_height},{more_chevron_half_width,-more_chevron_half_height}}};
  case Side::left:return {{{more_chevron_half_height,-more_chevron_half_width},{-more_chevron_half_height,0},{more_chevron_half_height,more_chevron_half_width}}};
  case Side::right:break;}
 return {{{-more_chevron_half_height,-more_chevron_half_width},{more_chevron_half_height,0},{-more_chevron_half_height,more_chevron_half_width}}};}
const char* side_name(Side side){return side==Side::top?"top":side==Side::bottom?"bottom":side==Side::left?"left":"right";}
/** Indicator `~more.<id>.<side>`: the pill's travel region sits flush on the owner's clipped edge; the pill rests `more_inset` inside it and blips toward the edge by `offset`. */
std::optional<RenderNode> more_node(const RenderNode& owner,const HiddenSides& sides,Side side,double offset){
 const Rect& c=sides.marker_region;const bool vertical=side==Side::left||side==Side::right;const double depth=scroll_marker_depth;
 if((vertical?c.height:c.width)<more_length)return std::nullopt;
 const Rect bounds=vertical?Rect{snap(side==Side::left?c.x:c.x+c.width-depth),snap(c.y+c.height/2-more_length/2),depth,more_length}:Rect{snap(c.x+c.width/2-more_length/2),snap(side==Side::top?c.y:c.y+c.height-depth),more_length,depth};
 const double along=side==Side::top||side==Side::left?snap(more_inset-offset):snap(offset);
 const double px=vertical?along:0,py=vertical?0:along,pw=vertical?more_thickness:more_length,ph=vertical?more_length:more_thickness;
 const double cx=px+pw/2,cy=py+ph/2;
 std::vector<DrawPrimitive> draw;draw.push_back(rounded_rect(px,py,pw,ph,more_radius,tint(owner.style.foreground,more_pill_alpha)));
 DrawPrimitive line;line.kind=DrawPrimitive::Kind::polyline;for(const auto& d:chevron(side))line.points.push_back(point(cx+d[0],cy+d[1]));line.color=tint(owner.style.foreground,more_chevron_alpha);line.width=more_chevron_width;draw.push_back(std::move(line));
 return decoration(std::string("~more.")+owner.id+"."+side_name(side),owner,bounds,sides.marker_clip,std::move(draw));}

/** Glyph for each reachable target; the first direction in scheme order claims a target, the focused node is never hinted. */
std::map<std::string,Glyph> hint_targets(const std::vector<RenderNode>& nodes,const std::vector<std::string>& order,const std::optional<std::string>& focus,ControlScheme scheme,const NodeDefinitions& definitions){
 std::map<std::string,Glyph> out;
 auto claim=[&](const std::optional<std::string>& target,Glyph glyph){if(target&&(!focus||*target!=*focus)&&!out.count(*target))out.emplace(*target,glyph);};
 using D=InputEvent::Direction;
 if(scheme==ControlScheme::cross){claim(spatial_target(nodes,order,focus,D::up,definitions),Glyph::up);claim(spatial_target(nodes,order,focus,D::down,definitions),Glyph::down);claim(spatial_target(nodes,order,focus,D::left,definitions),Glyph::left);claim(spatial_target(nodes,order,focus,D::right,definitions),Glyph::right);}
 else if(scheme==ControlScheme::encoder&&order.size()>1){claim(move_focus(order,focus,1),Glyph::cw);claim(move_focus(order,focus,-1),Glyph::ccw);}
 else if(scheme==ControlScheme::two_button)claim(move_focus(order,focus,1),Glyph::next);
 return out;}
}
/** Reserve room for hints on controls that paint a caption or editable value. */
std::optional<double> spacing_token(const ThemeTokens& theme,const std::string& name){
 auto own=theme.spacing.find(name);if(own!=theme.spacing.end())return own->second;
 // Standard sizes, so shared components lay out the same under a theme that does not define them.
 static const std::map<std::string,double> standard{{"none",0},{"small",4},{"snug",6},{"medium",8},{"roomy",10},{"wide",12},{"large",16},{"extra",24}};
 auto found=standard.find(name);if(found==standard.end())return std::nullopt;return found->second;
}
void apply_default_padding(NodeDefinition& node,const ThemeTokens& theme){
 auto& p=node.layout.padding;
 if(node.layout.padding_set||!node.layout.padding_token.empty()||p.top!=0||p.right!=0||p.bottom!=0||p.left!=0)return;
 const char* kind=node.kind==PrimitiveKind::button?"button":node.kind==PrimitiveKind::toggle?"toggle":node.kind==PrimitiveKind::text_input?"text_input":node.kind==PrimitiveKind::number_input?"number_input":node.kind==PrimitiveKind::list?"list":nullptr;
 if(!kind||node.text_rotation)return;
 auto value=[&](const char* axis){auto i=theme.insets.find(std::string(kind)+axis);return i==theme.insets.end()?0.0:i->second;};
 const double x=value("_x"),y=value("_y");p={y,x,y,x};}
std::pair<double,double> button_icon_size(const ThemeTokens& theme,const std::string& role){
 auto token=theme.text.find(role);if(token==theme.text.end())token=theme.text.find("body");
 const double em=token==theme.text.end()?16:token->second.size;
 return {std::floor(std::min(24.0,em*1.25)),std::floor(std::max(4.0,em*.4))};}
void apply_content_boxes(RenderNode& n,const ThemeTokens& theme,const std::function<Result<TextMetrics>(const std::string&,const std::string&)>& measure,double explicit_icon){
 n.label_box.reset();n.icon_box.reset();
 const bool button=n.kind==PrimitiveKind::button;
 if(n.decoration||n.text_rotation||!(button||n.kind==PrimitiveKind::toggle||n.kind==PrimitiveKind::text_input||n.kind==PrimitiveKind::number_input||n.kind==PrimitiveKind::list))return;
 const bool icon=button&&n.asset;
 const auto& in=n.inset;
 if(!icon&&in.top==0&&in.right==0&&in.bottom==0&&in.left==0)return;
 const std::string role=n.style.text_role.value_or("body");
 const std::string text=n.text.value_or("");
 double text_width=0,line_height=0;
 if(!text.empty()){auto metric=measure(text,role);if(metric.ok&&std::isfinite(metric.value.width)&&std::isfinite(metric.value.height)){text_width=std::ceil(metric.value.width);line_height=std::ceil(metric.value.height);}}
 auto size=button_icon_size(theme,role);
 if(explicit_icon>0)size.first=explicit_icon;
 const double width=std::max(0.0,n.bounds.width-n.content_inset_right);
 // The padding yields where the box is too small for one line of content: it never takes room the caption needs.
 const double wanted=text_width+(icon?size.first+(text.empty()?0:size.second):0);
 const double spare_x=std::max(0.0,width-wanted),spare_y=std::max(0.0,n.bounds.height-line_height);
 const double wanted_x=in.left+in.right,wanted_y=in.top+in.bottom;
 const double scale_x=wanted_x>spare_x?spare_x/wanted_x:1,scale_y=wanted_y>spare_y?spare_y/wanted_y:1;
 const double left=std::floor(in.left*scale_x),top=std::floor(in.top*scale_y);
 Rect box{n.bounds.x+left,n.bounds.y+top,std::max(0.0,width-left-std::floor(in.right*scale_x)),std::max(0.0,n.bounds.height-top-std::floor(in.bottom*scale_y))};
 if(!icon){n.label_box=box;return;}
 double side=std::max(1.0,std::min(size.first,std::min(box.width,box.height)));
 const bool start=n.text_align&&*n.text_align=="start",end=n.text_align&&*n.text_align=="end";
 const auto offset=[&](double used){const double free=std::max(0.0,box.width-used);return start?0:end?free:std::floor(free/2);};
 if(text.empty()){n.icon_box=Rect{box.x+offset(side),box.y+std::floor((box.height-side)/2),side,side};n.label_box=Rect{box.x,box.y,0,box.height};return;}
 double gap=size.second;
 // A centred button tall enough for the icon above one line of caption stacks them, so neighbours in a row stay alike whether or not a caption would fit beside its icon.
 bool stacked=n.icon_stack||(!start&&!end&&box.height>=line_height+size.first+8+2*std::max(in.top,in.bottom));
 if(!explicit_icon&&!stacked&&side+gap+text_width>box.width){
  const double available=box.width-text_width-gap;
  if(available>=12)side=std::min(side,available);
  else if(box.height-line_height-2>=12){stacked=true;side=std::min(side,box.height-line_height-2);}
  else side=std::min(side,std::max(8.0,std::floor(box.width/3)));
 }
 // A short round-display chord may only have room for the navigation
 // symbol. Keep the accessible caption and the entire touch target.
 if((text=="Back"||text=="Home"||text=="Stop"||text=="Stop…") &&
    (text_width>box.width||(!stacked&&side+gap+text_width>box.width))){
  if(text_width<=box.width){
   n.icon_box=Rect{box.x,box.y,0,0};
   n.label_box=box;
  }else{
   n.icon_box=Rect{box.x+offset(side),box.y+std::floor((box.height-side)/2),side,side};
   n.label_box=Rect{box.x,box.y,0,box.height};
  }
  return;
 }
 if(stacked){
  gap=2;side=std::max(1.0,std::min(side,box.height-line_height-gap));
  // Icon and caption form one group centred in the box. A caption on one line takes only its own height, so the painter's centring inside the label box keeps the group centred; one that wraps or is cut takes the rest.
  const double caption=text_width<=box.width?line_height:std::max(line_height,box.height-side-gap);
  const double y=box.y+std::floor(std::max(0.0,box.height-side-gap-caption)/2);
  n.icon_box=Rect{box.x+std::floor((box.width-side)/2),y,side,side};
  // A caption that fits is placed exactly, so the painter's own text alignment cannot move it off the icon's centre line; one that wraps takes the full width.
  const double label=text_width<=box.width?text_width:box.width;
  n.label_box=Rect{box.x+offset(label),y+side+gap,label,std::min(caption,std::max(0.0,box.y+box.height-y-side-gap))};
  return;
 }
 const double label=std::max(0.0,std::min(text_width,box.width-side-gap));
 const double x=box.x+offset(side+gap+label);
 n.icon_box=Rect{x,box.y+std::floor((box.height-side)/2),side,side};
 n.label_box=Rect{x+side+gap,box.y,label,box.height};}
void apply_hint_gutter(std::vector<RenderNode>& nodes,ControlScheme controls,
                       const std::function<bool(const RenderNode&,double)>& caption_fits){
 if(controls==ControlScheme::none)return;
 for(auto& n:nodes){
  if(n.decoration||!n.interaction.enabled)continue;
  if(!uses_hint_gutter(n.kind))continue;
  const Rect c=intersect(n.bounds,n.clip);if(c.width<=0||c.height<=0)continue;
  const double gutter=snap(hint_size(c.height)+hint_right_inset+hint_gutter_pad);
  if(c.width>=3*gutter&&caption_fits(n,gutter))n.content_inset_right=gutter;}}
std::vector<RenderNode> build_decorations(const std::vector<RenderNode>& nodes,const std::vector<HiddenSides>& hidden,const NodeDefinitions& definitions,ControlScheme controls,double now_ms,const std::optional<std::string>& focus_id,const std::vector<std::string>* precomputed_order){
 std::vector<RenderNode> out;
 if(controls!=ControlScheme::none){
  // A retained scene passes the order it already computed: it depends only on geometry, which has not changed.
  std::vector<std::string> computed_order;if(!precomputed_order)computed_order=focus_order(nodes,definitions);const std::vector<std::string>& order=precomputed_order?*precomputed_order:computed_order;std::optional<std::string> focus;if(focus_id&&std::find(order.begin(),order.end(),*focus_id)!=order.end())focus=focus_id;
  const auto targets=hint_targets(nodes,order,focus,controls,definitions);
  if(!targets.empty())for(const auto& owner:nodes){
   const auto target=targets.find(owner.id);
   if(target==targets.end())continue;
   bool bottom_right=false;
   if(owner.kind==PrimitiveKind::canvas){
    // Keep passive illustrations in focus order so keys can reveal them in a scroll area.
    const auto definition=definitions.find(owner.id);
    if(definition==definitions.end()||definition->second->events.empty())continue;
    const auto& extensions=definition->second->widget->extensions;
    const auto setting=extensions.find("smoothie-control:hint-placement");
    if(setting!=extensions.end()){
     const auto* placement=std::get_if<std::string>(&setting->second.data);
     bottom_right=placement && *placement=="bottom-right";
    }
   }
   if(auto node=hint_node(owner,target->second,bottom_right))out.push_back(std::move(*node));
  }}
 const double offset=snap(more_travel*blip_ease(now_ms));
 for(std::size_t i=0;i<hidden.size()&&i<nodes.size();i++){
  const RenderNode& owner=nodes[i];
  const HiddenSides& sides=hidden[i];const std::pair<bool,Side> wanted[]={{sides.top,Side::top},{sides.bottom,Side::bottom},{sides.left,Side::left},{sides.right,Side::right}};
  for(const auto& want:wanted)if(want.first)if(auto node=more_node(owner,sides,want.second,offset))out.push_back(std::move(*node));}
 return out;}
}
