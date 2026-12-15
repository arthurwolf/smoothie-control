#include "draw.hpp"
// Style resolution for library components (components-v0.1 section 6); mirrors packages/core/src/render/part_style.ts.
namespace smoothie_control::detail {
namespace {
struct DerivedColor {const char* name;const char* next[3];}; // fallback chain, nullptr-terminated
const DerivedColor kDerived[]={
 {"surface_variant",{"raised","surface",nullptr}},{"outline",{"border","foreground",nullptr}},{"on_accent",{"background",nullptr}},{"success",{"accent",nullptr}},
 {"warning",{"accent",nullptr}},{"info",{"accent",nullptr}},{"heat_cold",{"info","accent",nullptr}},{"heat_hot",{"error",nullptr}},
 {"grid",{"border","outline",nullptr}},{"axis_x",{"error",nullptr}},{"axis_y",{"success","accent",nullptr}},{"axis_z",{"info","accent",nullptr}},
 {"axis_e",{"warning","accent",nullptr}},{"overlay",{"surface",nullptr}},{"scrim",{"background",nullptr}},{"border",{"foreground",nullptr}},
 {"raised",{"surface",nullptr}},{"muted",{"disabled",nullptr}},{"focus",{"accent",nullptr}},{"danger_surface",{"surface",nullptr}},
 {"diagram",{"accent",nullptr}}};
PartStyle merge(const PartStyle& a,const PartStyle* b){PartStyle r=a;if(!b)return r;if(b->background)r.background=b->background;if(b->foreground)r.foreground=b->foreground;if(b->border_color)r.border_color=b->border_color;if(b->text_role)r.text_role=b->text_role;if(b->border_width)r.border_width=b->border_width;if(b->radius)r.radius=b->radius;if(b->opacity)r.opacity=b->opacity;return r;}
std::optional<double> token_number(const std::map<std::string,double>& group,const std::optional<PartLength>& value){if(!value)return std::nullopt;if(!value->is_token)return value->value;auto i=group.find(value->token);if(i==group.end())return std::nullopt;return i->second;}
}
std::optional<std::string> theme_color(const ThemeTokens& theme,const std::string& name,int depth){
 if(depth>6)return std::nullopt;
 auto i=theme.colors.find(name);
 if(i!=theme.colors.end())return i->second;
 for(const auto& d:kDerived)if(name==d.name){for(const char* const* next=d.next;*next;++next){auto c=theme_color(theme,*next,depth+1);if(c)return c;}break;}
 if(name=="transparent")return std::string("#00000000");
 return std::nullopt;}
std::string resolve_color(const ThemeTokens& theme,const std::string& text){auto c=theme_color(theme,text);return c?*c:text;}

namespace {
double relative_luminance(const Rgba& color) {
    const auto linear = [](int channel) {
        const double srgb = channel / 255.0;
        return srgb <= 0.04045 ? srgb / 12.92 : std::pow((srgb + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.r) + 0.7152 * linear(color.g) + 0.0722 * linear(color.b);
}
}

void apply_focus_contrast(RenderFrame& frame) {
    frame.focus_color.reset();
    if (!frame.focus_id || !frame.theme_tokens) return;
    for (const auto& node : frame.nodes) {
        if (node.id != *frame.focus_id) continue;
        if (!node.style.background || node.style.opacity.value_or(1) < 1) return;
        const auto fill = parse_hex(*node.style.background);
        if (!fill || fill->a != 255) return;

        const double fill_luminance = relative_luminance(*fill);
        const auto contrast = [&](const std::string& text) {
            const auto color = parse_hex(text);
            if (!color || color->a != 255) return 0.0;
            const double luminance = relative_luminance(*color);
            return (std::max(luminance, fill_luminance) + 0.05) /
                   (std::min(luminance, fill_luminance) + 0.05);
        };
        if (contrast(frame.theme_tokens->focus.color) >= 3) return;
        if (node.style.foreground && contrast(*node.style.foreground) >= 3) {
            frame.focus_color = node.style.foreground;
            return;
        }
        frame.focus_color = contrast("#000000") >= contrast("#ffffff") ? "#000000" : "#ffffff";
        return;
    }
}

std::string with_alpha(const std::string& color,double alpha){if(alpha>=1)return color;auto p=parse_hex(color);if(!p)return color;double u=alpha<0?0:alpha;Rgba q=*p;q.a=int(std::floor(double(p->a)*u+0.5));return format_hex(q);}
PartStyle part_style(const ComponentOrigin* origin,const ThemeTokens& theme,const std::string* part){
 if(!origin)return PartStyle();
 const std::string& name=part?*part:origin->part;
 const ThemePartStyle* themed=nullptr;
 auto k=theme.components.find(origin->kind);if(k!=theme.components.end()){auto p=k->second.find(name);if(p!=k->second.end())themed=&p->second;}
 PartStyle base;if(origin->parts){auto d=origin->parts->find(name);if(d!=origin->parts->end())base=d->second;}
 PartStyle style=merge(base,themed);
 if(origin->variant&&themed){auto v=themed->variants.find(*origin->variant);if(v!=themed->variants.end())style=merge(style,&v->second);}
 return style;}
NodeStyle node_style_for_part(const ComponentOrigin& origin,const ThemeTokens& theme){
 PartStyle s=part_style(&origin,theme);NodeStyle out;out.foreground=s.foreground;out.background=s.background;out.border_color=s.border_color;out.border_width=token_number(theme.borders,s.border_width);out.radius=token_number(theme.radii,s.radius);out.text_role=s.text_role;out.opacity=s.opacity;return out;}
std::optional<std::string> part_color(const ComponentOrigin* origin,const ThemeTokens& theme,const std::string& reference){
 std::string rest=reference.substr(5),name=rest,property="foreground";auto dot=rest.find('.');if(dot!=std::string::npos){name=rest.substr(0,dot);std::string tail=rest.substr(dot+1);auto d2=tail.find('.');property=d2==std::string::npos?tail:tail.substr(0,d2);}
 if(!origin||name.empty()||(property!="background"&&property!="foreground"&&property!="border_color"))return std::nullopt;
 PartStyle s=part_style(origin,theme,&name);const std::optional<std::string>& token=property=="background"?s.background:property=="foreground"?s.foreground:s.border_color;
 if(!token)return std::nullopt;
 return resolve_color(theme,*token);}

namespace {
const char* primitive_name(PrimitiveKind kind){
 static const char* const names[]={"container","text","image","icon","button","value","progress","toggle","number_input","text_input","list","canvas","svg"};
 const auto index=std::size_t(kind);return index<sizeof(names)/sizeof(names[0])?names[index]:"";}
bool is_control(PrimitiveKind kind){return kind==PrimitiveKind::button||kind==PrimitiveKind::toggle||kind==PrimitiveKind::number_input||kind==PrimitiveKind::text_input;}
/** Kinds that read as boxes; text, values, icons and drawings keep their corners under a rounded policy. */
bool is_box(PrimitiveKind kind){return is_control(kind)||kind==PrimitiveKind::container||kind==PrimitiveKind::list||kind==PrimitiveKind::progress||kind==PrimitiveKind::image;}
/** Copies every field `layer` sets over `style` (state overrides beat authored values: they are momentary feedback). */
void overlay(NodeStyle& style,const PartStyle& layer,const ThemeTokens& theme){
 if(layer.background)style.background=layer.background;
 if(layer.foreground)style.foreground=layer.foreground;
 if(layer.border_color)style.border_color=layer.border_color;
 if(layer.text_role)style.text_role=layer.text_role;
 if(auto w=token_number(theme.borders,layer.border_width))style.border_width=w;
 if(auto r=token_number(theme.radii,layer.radius))style.radius=r;
 if(layer.opacity)style.opacity=layer.opacity;
 if(layer.edges)style.edges=*layer.edges;
 if(layer.shadows)style.shadows=*layer.shadows;
 if(layer.backdrop_blur)style.backdrop_blur=layer.backdrop_blur;
 if(layer.text_shadows)style.text_shadows=*layer.text_shadows;
 if(layer.brackets)style.brackets=layer.brackets;}
bool transparent(const std::optional<std::string>& color){if(!color||color->empty())return true;auto c=parse_hex(*color);return c&&c->a==0;}
}
const ThemePartStyle* theme_layer(const NodeDefinition& node,const ThemeTokens& theme){
 // A library part that sets its own edges or states uses them; any other node, library parts included, takes the
 // theme's style for its primitive kind (a retro theme bevels every button without naming each component part).
 if(node.component){auto k=theme.components.find(node.component->kind);if(k!=theme.components.end()){auto p=k->second.find(node.component->part);if(p!=k->second.end()&&(p->second.edges||p->second.shadows||p->second.backdrop_blur||p->second.text_shadows||p->second.brackets||!p->second.states.empty()))return &p->second;}}
 auto i=theme.primitives.find(primitive_name(node.kind));return i==theme.primitives.end()?nullptr:&i->second;}
void apply_theme_primitive(NodeStyle& style,const NodeDefinition& node,const ThemeTokens& theme){
 if(node.component)return;
 auto i=theme.primitives.find(primitive_name(node.kind));if(i==theme.primitives.end())return;const PartStyle& layer=i->second;
 // Authored values win; the theme only fills what the screen left open.
 if(!style.background&&layer.background)style.background=layer.background;
 if(!style.foreground&&layer.foreground)style.foreground=layer.foreground;
 if(!style.border_color&&layer.border_color)style.border_color=layer.border_color;
 if(!style.text_role&&layer.text_role)style.text_role=layer.text_role;
 if(!style.border_width)style.border_width=token_number(theme.borders,layer.border_width);
 if(!style.radius)style.radius=token_number(theme.radii,layer.radius);
 if(!style.opacity&&layer.opacity)style.opacity=layer.opacity;
 if(style.edges.empty()&&layer.edges)style.edges=*layer.edges;
 if(style.shadows.empty()&&layer.shadows)style.shadows=*layer.shadows;
 if(!style.backdrop_blur)style.backdrop_blur=layer.backdrop_blur;
 if(style.text_shadows.empty()&&layer.text_shadows)style.text_shadows=*layer.text_shadows;
 if(!style.brackets)style.brackets=layer.brackets;}
bool has_interaction_style(const NodeDefinition& node,const ThemeTokens& theme){
 const ThemePartStyle* layer=theme_layer(node,theme);return layer&&(layer->states.count("pressed")||layer->states.count("focused"));}
void finish_node_style(NodeStyle& style,const NodeDefinition& node,const ThemeTokens& theme,const StyleStates& states,const Rect& bounds,bool chosen_background){
 if(const ThemePartStyle* layer=theme_layer(node,theme)){
  // Library nodes take their rings here (from their part or their primitive kind); a primitive got them in apply_theme_primitive.
  if(node.component&&style.edges.empty()&&layer->edges)style.edges=*layer->edges;
  if(node.component&&style.shadows.empty()&&layer->shadows)style.shadows=*layer->shadows;
  if(node.component){if(!style.backdrop_blur)style.backdrop_blur=layer->backdrop_blur;if(style.text_shadows.empty()&&layer->text_shadows)style.text_shadows=*layer->text_shadows;if(!style.brackets)style.brackets=layer->brackets;}
  for(auto pair:{std::pair<const char*,bool>{"disabled",states.disabled},{"focused",states.focused},{"pressed",states.pressed}}){if(!pair.second)continue;auto s=layer->states.find(pair.first);if(s!=layer->states.end()){overlay(style,s->second,theme);if(s->second.background)chosen_background=true;}}
 }
 // With a backdrop, a box filled with the page color is the page itself: it paints nothing so the backdrop shows.
 if(theme.backdrop&&style.background&&(*style.background=="background"||resolve_color(theme,*style.background)==resolve_color(theme,"background"))&&(node.kind==PrimitiveKind::container||node.kind==PrimitiveKind::list))style.background=std::string("transparent");
 for(auto* color:{&style.background,&style.foreground,&style.border_color})if(*color&&!(*color)->empty())**color=resolve_color(theme,**color);
 const bool bordered=style.border_width.value_or(0)>0&&!transparent(style.border_color);
 // Rings on a box whose fill nobody chose would frame plain layout rows and labels: such boxes stay flat.
 const bool painted=(chosen_background&&!transparent(style.background))||bordered;
 if(!painted){style.edges.clear();style.shadows.clear();style.brackets.reset();style.backdrop_blur.reset();}
 if(style.brackets&&!(style.brackets->size>0))style.brackets.reset();
 if(style.brackets)style.brackets->color=resolve_color(theme,style.brackets->color);
 for(auto& shadow:style.text_shadows)shadow.color=resolve_color(theme,shadow.color);
 for(auto& ring:style.edges){ring.top_left=resolve_color(theme,ring.top_left);ring.bottom_right=resolve_color(theme,ring.bottom_right);}
 for(auto& shadow:style.shadows)shadow.color=resolve_color(theme,shadow.color);
 const auto& corners=theme.corners;const double half=std::max(0.0,std::min(bounds.width,bounds.height)/2);
 if(corners.mode==ThemeCorners::Mode::square){if(style.radius)style.radius=0.0;}
 else if(corners.mode==ThemeCorners::Mode::rounded&&painted&&is_box(node.kind)){
  double r=std::max(style.radius.value_or(0),corners.radius);
  if(is_control(node.kind))r=corners.pill_controls?half:std::max(style.radius.value_or(0),corners.controls>0?corners.controls:corners.radius);
  if(corners.fields>0&&(node.kind==PrimitiveKind::text_input||node.kind==PrimitiveKind::number_input))r=std::max(style.radius.value_or(0),corners.fields);
  style.radius=std::min(r,half);}
}
Rect shadow_reach(const Rect& bounds,const std::vector<BoxShadow>& shadows){
 if(shadows.empty())return bounds;
 double left=bounds.x,top=bounds.y,right=bounds.x+bounds.width,bottom=bounds.y+bounds.height;
 for(const auto& s:shadows){const double grow=s.spread+s.blur;if(bounds.width+2*s.spread<=0||bounds.height+2*s.spread<=0)continue;
  left=std::min(left,bounds.x+s.x-grow);top=std::min(top,bounds.y+s.y-grow);right=std::max(right,bounds.x+bounds.width+s.x+grow);bottom=std::max(bottom,bounds.y+bounds.height+s.y+grow);}
 return Rect{left,top,right-left,bottom-top};}
void place_shadow_clip(RenderNode& node,const Rect& parent_clip){
 if(node.style.shadows.empty()){node.shadow_clip.reset();return;}
 node.shadow_clip=intersect(parent_clip,shadow_reach(node.bounds,node.style.shadows));}
Rect paint_area(const RenderNode& node){
 if(!node.shadow_clip)return node.bounds;
 const Rect& a=node.bounds;const Rect& b=*node.shadow_clip;
 const double left=std::min(a.x,b.x),top=std::min(a.y,b.y);
 return Rect{left,top,std::max(a.x+a.width,b.x+b.width)-left,std::max(a.y+a.height,b.y+b.height)-top};}

}

