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
}
