#include "internal.hpp"
namespace smoothie_control::detail {
namespace {
bool color(const std::string& s){return (s.size()==7||s.size()==9)&&s[0]=='#'&&s.find_first_not_of("0123456789abcdefABCDEF",1)==std::string::npos;}
bool token_name(const std::string& s){if(s.empty()||s.size()>40||s[0]<'a'||s[0]>'z')return false;for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return false;return true;}
bool color_token(const std::string& s){return color(s)||token_name(s);}
struct Problem {std::string code,message;};
/** components-v0.1 section 6: one part (or variant) style; mirrors validate_components in render/theme_resolver.ts. */
/** Bevel rings (theme part `edges`): at most four rings, each two color tokens and a width of 0.5..16 px. */
std::optional<Problem> parse_edges(const JsonValue& value,const std::string& where,std::vector<EdgeRing>& out){
 auto bad=[&](std::string message)->std::optional<Problem>{return Problem{"invalid_theme",where+".edges "+std::move(message)};};
 auto list=std::get_if<Array>(&value.data);if(!list)return bad("must be a list of rings");if(list->size()>4)return bad("has more than 4 rings");
 for(const auto& item:*list){auto ring=object(item);if(!ring)return bad("ring must be a mapping");EdgeRing r;
  for(const auto& kv:*ring)if(kv.first!="top_left"&&kv.first!="bottom_right"&&kv.first!="width")return Problem{"unknown_field","Unknown field "+kv.first};
  for(auto pair:{std::pair<const char*,std::string*>{"top_left",&r.top_left},{"bottom_right",&r.bottom_right}}){auto i=ring->find(pair.first);auto s=i==ring->end()?nullptr:std::get_if<std::string>(&i->second.data);if(!s||!color_token(*s))return bad(std::string(pair.first)+" must be a color token or hex");*pair.second=*s;}
  auto w=ring->find("width");if(w!=ring->end()){auto n=std::get_if<double>(&w->second.data);if(!n||!(*n>=0.5&&*n<=16))return bad("width must be 0.5..16");r.width=*n;}
  out.push_back(std::move(r));}
 return std::nullopt;}
/** Drop shadows (theme part `shadows`, CSS box-shadow meaning): at most four, offsets and spread -32..32 px, blur 0..64 px. */
std::optional<Problem> parse_shadows(const JsonValue& value,const std::string& where,std::vector<BoxShadow>& out){
 auto bad=[&](std::string message)->std::optional<Problem>{return Problem{"invalid_theme",where+".shadows "+std::move(message)};};
 auto list=std::get_if<Array>(&value.data);if(!list)return bad("must be a list of shadows");if(list->size()>4)return bad("has more than 4 shadows");
 for(const auto& item:*list){auto shadow=object(item);if(!shadow)return bad("shadow must be a mapping");BoxShadow s;
  for(const auto& kv:*shadow)if(kv.first!="x"&&kv.first!="y"&&kv.first!="blur"&&kv.first!="spread"&&kv.first!="color")return Problem{"unknown_field","Unknown field "+kv.first};
  auto c=shadow->find("color");auto text=c==shadow->end()?nullptr:std::get_if<std::string>(&c->second.data);if(!text||!color_token(*text))return bad("color must be a color token or hex");s.color=*text;
  for(auto field:{std::tuple<const char*,double*,double,double>{"x",&s.x,-32,32},{"y",&s.y,-32,32},{"blur",&s.blur,0,64},{"spread",&s.spread,-32,32}}){
   auto i=shadow->find(std::get<0>(field));if(i==shadow->end())continue;auto n=std::get_if<double>(&i->second.data);
   if(!n||!(*n>=std::get<2>(field)&&*n<=std::get<3>(field)))return bad(std::string(std::get<0>(field))+" must be "+(std::get<2>(field)<0?"-32..32":"0..64"));
   *std::get<1>(field)=*n;}
  out.push_back(std::move(s));}
 return std::nullopt;}
/** A number field of `object` within [low, high]; absent keeps `out`. Returns false when present and invalid. */
bool bounded_number(const Object& object,const char* key,double low,double high,double& out){
 auto i=object.find(key);if(i==object.end())return true;auto n=std::get_if<double>(&i->second.data);if(!n||!(*n>=low&&*n<=high))return false;out=*n;return true;}
/** A required colour (token or hex) field of `object`. */
bool required_color(const Object& object,const char* key,std::string& out){
 auto i=object.find(key);if(i==object.end())return false;auto text=std::get_if<std::string>(&i->second.data);if(!text||!color_token(*text))return false;out=*text;return true;}
bool only_fields(const Object& object,std::initializer_list<const char*> names){
 for(const auto& kv:object){bool known=false;for(const char* name:names)known=known||kv.first==name;if(!known)return false;}return true;}
/** HUD corner marks (theme part `brackets`). */
std::optional<Problem> parse_brackets(const JsonValue& value,const std::string& where,CornerBrackets& out){
 auto o=object(value);
 if(!o||!only_fields(*o,{"size","width","inset","color"})||!required_color(*o,"color",out.color)||!bounded_number(*o,"size",0,64,out.size)||!bounded_number(*o,"width",0.5,8,out.width)||!bounded_number(*o,"inset",0,32,out.inset))
  return Problem{"invalid_theme",where+".brackets needs color, size 0..64, width 0.5..8 and inset 0..32"};
 return std::nullopt;}
/** Interaction state names a theme part or primitive may restyle (`states`). */
bool state_name(const std::string& s){return s=="pressed"||s=="focused"||s=="disabled";}
std::optional<Problem> parse_part_style(const JsonValue& value,bool allow_variants,const std::string& where,PartStyle& out,std::map<std::string,PartStyle>* variants,std::map<std::string,PartStyle>* states=nullptr){
 auto bad=[](std::string message)->std::optional<Problem>{return Problem{"invalid_theme",std::move(message)};};
 auto o=object(value);if(!o)return bad(where+" must be a mapping");
 std::optional<Problem> unknown;for(const auto& kv:*o){bool known=kv.first=="background"||kv.first=="foreground"||kv.first=="border_color"||kv.first=="border_width"||kv.first=="radius"||kv.first=="text_role"||kv.first=="opacity"||kv.first=="edges"||kv.first=="shadows"||kv.first=="backdrop_blur"||kv.first=="text_shadows"||kv.first=="brackets"||(allow_variants&&kv.first=="variants")||(states&&kv.first=="states");if(!known&&!unknown)unknown=Problem{"unknown_field","Unknown field "+kv.first};}
 for(auto key:{"background","foreground","border_color"}){auto i=o->find(key);if(i==o->end())continue;auto s=std::get_if<std::string>(&i->second.data);if(!s||!color_token(*s))return bad(where+"."+key+" must be a color token or hex");}
 for(auto key:{"border_width","radius"}){auto i=o->find(key);if(i==o->end())continue;if(auto n=std::get_if<double>(&i->second.data)){if(!(*n>=0&&*n<=4096))return bad(where+"."+key+" must be pixels or a token name");}else{auto s=std::get_if<std::string>(&i->second.data);if(!s||!token_name(*s))return bad(where+"."+key+" must be pixels or a token name");}}
 auto role=o->find("text_role");if(role!=o->end()){auto s=std::get_if<std::string>(&role->second.data);if(!s||!token_name(*s))return bad(where+".text_role must be a text role name");}
 auto opacity=o->find("opacity");if(opacity!=o->end()){auto n=std::get_if<double>(&opacity->second.data);if(!n||!(*n>=0&&*n<=1))return bad(where+".opacity must be 0..1");}
 if(unknown)return unknown;
 auto text_of=[&](const char* key)->std::optional<std::string>{auto i=o->find(key);if(i==o->end())return std::nullopt;return std::get<std::string>(i->second.data);};
 out.background=text_of("background");out.foreground=text_of("foreground");out.border_color=text_of("border_color");out.text_role=text_of("text_role");
 auto length_of=[&](const char* key)->std::optional<PartLength>{auto i=o->find(key);if(i==o->end())return std::nullopt;PartLength l;if(auto n=std::get_if<double>(&i->second.data))l.value=*n;else{l.is_token=true;l.token=std::get<std::string>(i->second.data);}return l;};
 out.border_width=length_of("border_width");out.radius=length_of("radius");if(opacity!=o->end())out.opacity=std::get<double>(opacity->second.data);
 {auto e=o->find("edges");if(e!=o->end()){std::vector<EdgeRing> rings;auto r=parse_edges(e->second,where,rings);if(r)return r;out.edges=std::move(rings);}}
 {auto e=o->find("shadows");if(e!=o->end()){std::vector<BoxShadow> shadows;auto r=parse_shadows(e->second,where,shadows);if(r)return r;out.shadows=std::move(shadows);}}
 if(o->count("backdrop_blur")){double blur=0;if(!bounded_number(*o,"backdrop_blur",0,64,blur))return bad(where+".backdrop_blur must be 0..64");out.backdrop_blur=blur;}
 {auto e=o->find("text_shadows");if(e!=o->end()){std::vector<BoxShadow> shadows;auto r=parse_shadows(e->second,where,shadows);if(r)return r;out.text_shadows=std::move(shadows);}}
 {auto e=o->find("brackets");if(e!=o->end()){CornerBrackets brackets;auto r=parse_brackets(e->second,where,brackets);if(r)return r;out.brackets=std::move(brackets);}}
 if(states){auto st=o->find("states");if(st!=o->end()){auto so=object(st->second);if(!so)return bad(where+".states must be a mapping");for(const auto& kv:*so){if(!state_name(kv.first))return bad(where+" state "+kv.first+" must be pressed, focused or disabled");PartStyle style;auto r=parse_part_style(kv.second,false,where+".states."+kv.first,style,nullptr);if(r)return r;states->emplace(kv.first,std::move(style));}}}
 if(allow_variants&&variants){auto v=o->find("variants");if(v!=o->end()){auto vo=object(v->second);if(!vo)return Problem{"invalid_content","Expected map variants"};if(vo->size()>32)return bad(where+".variants has too many entries");for(const auto& kv:*vo){if(!token_name(kv.first))return bad(where+" variant name "+kv.first+" is invalid");PartStyle style;auto r=parse_part_style(kv.second,false,where+".variants."+kv.first,style,nullptr);if(r)return r;variants->emplace(kv.first,std::move(style));}}}
 return std::nullopt;}
std::optional<Problem> parse_components(const Object& components,const Object& ramps,ThemeTokens& out){
 auto bad=[](std::string message)->std::optional<Problem>{return Problem{"invalid_theme",std::move(message)};};
 if(components.size()>256)return bad("Too many component kinds in theme");
 for(const auto& kind:components){if(!token_name(kind.first))return bad("Component kind "+kind.first+" is invalid");auto parts=object(kind.second);if(!parts)return bad("components."+kind.first+" must be a mapping");if(parts->size()>32)return bad("components."+kind.first+" has too many parts");auto& into=out.components[kind.first];for(const auto& part:*parts){if(!token_name(part.first))return bad("Component part "+part.first+" is invalid");ThemePartStyle style;std::map<std::string,PartStyle> variants,states;auto r=parse_part_style(part.second,true,"components."+kind.first+"."+part.first,style,&variants,&states);if(r)return r;style.variants=std::move(variants);style.states=std::move(states);into.emplace(part.first,std::move(style));}}
 if(ramps.size()>32)return bad("Too many ramps");
 for(const auto& ramp:ramps){auto stops=std::get_if<Array>(&ramp.second.data);bool good=token_name(ramp.first)&&stops&&stops->size()>=2&&stops->size()<=64;std::vector<std::string> list;if(good)for(const auto& stop:*stops){auto s=std::get_if<std::string>(&stop.data);if(!s||!color(*s)){good=false;break;}list.push_back(*s);}if(!good)return bad("Ramp "+ramp.first+" needs 2..64 literal hex stops");out.ramps.emplace(ramp.first,std::move(list));}
 return std::nullopt;}
}
/** Theme styles of screen primitives, keyed by primitive kind (button, container, text_input, ...). No variants. */
std::optional<Problem> parse_primitives(const Object& primitives,ThemeTokens& out){
 if(primitives.size()>32)return Problem{"invalid_theme","Too many primitive kinds in theme"};
 for(const auto& kind:primitives){if(!token_name(kind.first))return Problem{"invalid_theme","Primitive kind "+kind.first+" is invalid"};ThemePartStyle style;std::map<std::string,PartStyle> states;auto r=parse_part_style(kind.second,false,"primitives."+kind.first,style,nullptr,&states);if(r)return r;style.states=std::move(states);out.primitives.emplace(kind.first,std::move(style));}
 return std::nullopt;}
/** `corners: {mode: authored|square|rounded, radius: px, controls: px|pill}`. */
std::optional<Problem> parse_corners(const Object& corners,ThemeTokens& out){
 Fields f(corners,{"mode","radius","controls","fields"});auto mode=f.text("mode",true);
 if(mode=="authored")out.corners.mode=ThemeCorners::Mode::authored;else if(mode=="square")out.corners.mode=ThemeCorners::Mode::square;else if(mode=="rounded")out.corners.mode=ThemeCorners::Mode::rounded;else f.reject("invalid_theme","corners.mode must be authored, square or rounded");
 out.corners.radius=f.numeric("radius",0,0,4096);
 if(auto c=f.get("controls")){if(auto s=std::get_if<std::string>(&c->data)){if(*s=="pill")out.corners.pill_controls=true;else f.reject("invalid_theme","corners.controls must be pixels or pill");}else out.corners.controls=f.numeric("controls",0,0,4096);}
 out.corners.fields=f.numeric("fields",0,0,4096);
 if(f.error())return Problem{f.error()->code,f.error()->message};
 return std::nullopt;}
/** `backdrop: {angle, stops, shapes, grid}`: what is painted behind a screen. */
std::optional<Problem> parse_backdrop(const Object& value,ThemeTokens& out){
 auto bad=[](std::string message){return Problem{"invalid_theme","backdrop"+std::move(message)};};
 if(!only_fields(value,{"angle","stops","shapes","grid"}))return bad(" has an unknown field");
 ThemeBackdrop backdrop;
 if(!bounded_number(value,"angle",-360,360,backdrop.angle))return bad(".angle must be -360..360");
 auto stops=value.find("stops");
 if(stops!=value.end()){auto list=std::get_if<Array>(&stops->second.data);if(!list||list->size()==1||list->size()>8)return bad(".stops needs 0 or 2..8 colors");for(const auto& item:*list){auto text=std::get_if<std::string>(&item.data);if(!text||!color_token(*text))return bad(".stops entries must be color tokens or hex");backdrop.stops.push_back(*text);}}
 auto shapes=value.find("shapes");
 if(shapes!=value.end()){auto list=std::get_if<Array>(&shapes->second.data);if(!list||list->size()>8)return bad(".shapes needs at most 8 discs");
  for(const auto& item:*list){auto o=object(item);BackdropShape shape;
   if(!o||!only_fields(*o,{"x","y","radius","color","softness"})||!o->count("x")||!o->count("y")||!o->count("radius")||!required_color(*o,"color",shape.color)||!bounded_number(*o,"x",-0.5,1.5,shape.x)||!bounded_number(*o,"y",-0.5,1.5,shape.y)||!bounded_number(*o,"radius",0,2,shape.radius)||!bounded_number(*o,"softness",0,1,shape.softness))
    return bad(".shapes needs x and y -0.5..1.5, radius 0..2, color and softness 0..1");
   backdrop.shapes.push_back(std::move(shape));}}
 auto grid=value.find("grid");
 if(grid!=value.end()){auto o=object(grid->second);BackdropGrid lines;
  if(!o||!only_fields(*o,{"size","color","width"})||!o->count("size")||!required_color(*o,"color",lines.color)||!bounded_number(*o,"size",8,512,lines.size)||!bounded_number(*o,"width",0.5,4,lines.width))return bad(".grid needs size 8..512, color and width 0.5..4");
  backdrop.grid=std::move(lines);}
 out.backdrop=std::move(backdrop);
 return std::nullopt;}
std::optional<Problem> parse_size_classes(const Array& list,ThemeTokens& out){
 if(list.size()>16)return Problem{"invalid_theme","Too many size_classes"};
 for(const auto& entry:list){Fields f(entry,{"min_width","max_width","min_height","max_height","density","shape","spacing","radii","insets","text_roles","short_labels"});ThemeSizeClass c;if(f.get("short_labels"))c.short_labels=f.flag("short_labels");
  for(auto pair:{std::pair<const char*,std::optional<double>*>{"min_width",&c.min_width},{"max_width",&c.max_width},{"min_height",&c.min_height},{"max_height",&c.max_height},{"density",&c.density}})if(f.get(pair.first))*pair.second=f.numeric(pair.first,0,0,65536);
  if(f.get("shape")){auto s=f.text("shape");if(s=="rect")c.shape=Viewport::Shape::rect;else if(s=="round")c.shape=Viewport::Shape::round;else f.reject("invalid_theme","size_classes shape must be rect or round");}
  for(auto pair:{std::pair<const char*,std::map<std::string,double>*>{"spacing",&c.spacing},{"radii",&c.radii},{"insets",&c.insets}})for(const auto& kv:f.map(pair.first)){auto n=std::get_if<double>(&kv.second.data);if(!token_name(kv.first)||!n||*n<0||*n>4096)f.reject("invalid_theme","Invalid size class token");else pair.second->emplace(kv.first,*n);}
  for(const auto& kv:f.map("text_roles")){auto n=std::get_if<std::string>(&kv.second.data);if(!token_name(kv.first)||!n||!token_name(*n))f.reject("invalid_theme","Invalid size class text role");else c.text_roles.emplace(kv.first,*n);}
  if(f.error())return Problem{f.error()->code,f.error()->message};
  out.size_classes.push_back(std::move(c));}
 return std::nullopt;}
Result<ThemeTokens> validate_theme(const JsonValue& v,const Limits& limits){auto valid=validate_json(v,limits);if(!valid.ok)return Result<ThemeTokens>::failure(valid.error);Fields f(v,{"schema_version","id","extends","colors","text","spacing","radii","borders","focus","states","sound","sizing","components","ramps","size_classes","primitives","corners","backdrop","insets"});ThemeTokens t;if(f.text("schema_version",true)!="0.1")f.reject("unsupported_schema_version","Only schema 0.1 supported");t.id=f.text("id",true);if(f.get("extends")){auto p=normalize_content_path(f.text("extends"));if(!p.ok)return Result<ThemeTokens>::failure(p.error);t.extends=p.value;}for(const auto& kv:f.map("colors",true)){auto s=std::get_if<std::string>(&kv.second.data);if(!s||!color(*s))f.reject("invalid_theme","Color must be literal hex");else t.colors.emplace(kv.first,*s);}for(auto key:{"background","surface","foreground","accent","error","disabled"})if(!t.colors.count(key))f.reject("invalid_theme",std::string("Missing color ")+key);for(auto pair:{std::pair<const char*,std::map<std::string,double>*>{"spacing",&t.spacing},{"radii",&t.radii},{"borders",&t.borders},{"sizing",&t.sizing},{"insets",&t.insets}}){for(const auto& kv:f.map(pair.first,std::string(pair.first)!="sizing"&&std::string(pair.first)!="insets")){auto n=std::get_if<double>(&kv.second.data);if(!n||*n<0||*n>4096)f.reject("invalid_theme","Invalid sizing token");else pair.second->emplace(kv.first,*n);}}for(const auto& kv:f.map("text",true)){Fields tf(kv.second,{"size","weight","line_height","letter_spacing","uppercase","mono"});TextToken token{tf.numeric("size",16,1,512,true),tf.numeric("weight",400,100,900,true),tf.numeric("line_height",1.25,0.5,4,true)};if(tf.get("letter_spacing"))token.letter_spacing=tf.numeric("letter_spacing",0,-0.2,1);if(tf.get("uppercase"))token.uppercase=tf.flag("uppercase");if(tf.get("mono"))token.mono=tf.flag("mono");if(tf.error())return Result<ThemeTokens>::failure(*tf.error());t.text.emplace(kv.first,token);}if(!t.text.count("body"))f.reject("invalid_theme","Body text token required");Fields ff(f.map("focus",true),{"color","width"});t.focus.color=ff.text("color",true);if(!color(t.focus.color))ff.reject("invalid_theme","Invalid focus color");t.focus.width=ff.numeric("width",2,0,64,true);if(ff.error())return Result<ThemeTokens>::failure(*ff.error());Fields st(f.map("states",true),{"disabled_opacity","busy_label","error_label"});t.states.disabled_opacity=st.numeric("disabled_opacity",0.5,0,1,true);t.states.busy_label=st.text("busy_label",true);t.states.error_label=st.text("error_label",true);if(st.error())return Result<ThemeTokens>::failure(*st.error());Fields so(f.map("sound",true),{"enabled","volume"});if(!so.get("enabled"))so.reject("invalid_theme","Missing sound enabled");t.sound.enabled=so.flag("enabled");t.sound.volume=so.numeric("volume",0.5,0,1,true);if(so.error())return Result<ThemeTokens>::failure(*so.error());{auto extra=parse_components(f.map("components"),f.map("ramps"),t);if(extra)f.reject(extra->code,extra->message);}if(f.get("size_classes")){auto sc=parse_size_classes(f.items("size_classes"),t);if(sc)f.reject(sc->code,sc->message);}if(f.get("primitives")){auto pr=parse_primitives(f.map("primitives"),t);if(pr)f.reject(pr->code,pr->message);}if(f.get("corners")){auto co=parse_corners(f.map("corners"),t);if(co)f.reject(co->code,co->message);}if(f.get("backdrop")){auto bd=parse_backdrop(f.map("backdrop"),t);if(bd)f.reject(bd->code,bd->message);}return f.result(t);}
}
namespace smoothie_control {
Result<Locale> decode_locale(const Bytes& bytes,const Limits& limits,const ContentPath& path){
 auto document=detail::read_yaml_document(bytes,limits,path,false);if(!document.ok)return Result<Locale>::failure(document.error);
 const auto* root=std::get_if<JsonValue::Object>(&document.value.value.data);
 auto bad=[&](const char* why){auto error=sc_error("invalid_locale",why);error.path=path;return Result<Locale>::failure(error);};
 if(!root)return bad("A catalogue is an object");
 Locale locale;
 auto direction=root->find("direction");
 if(direction!=root->end()){const auto* name=std::get_if<std::string>(&direction->second.data);if(!name||(*name!="ltr"&&*name!="rtl"))return bad("direction is ltr or rtl");locale.rtl=*name=="rtl";}
 auto strings=root->find("strings");const auto* table=strings==root->end()?nullptr:std::get_if<JsonValue::Object>(&strings->second.data);
 if(!table)return bad("strings must be an object");
 for(const auto& entry:*table){const auto* text=std::get_if<std::string>(&entry.second.data);if(!text)return bad("Every translation is a string");locale.strings.emplace(entry.first,*text);}
 return Result<Locale>::success(std::move(locale));
}
Result<ThemeTokens> decode_theme(const Bytes& bytes,const Limits& limits,const ContentPath& path){auto p=detail::read_yaml_document(bytes,limits,path,false);if(!p.ok)return Result<ThemeTokens>::failure(p.error);auto t=detail::validate_theme(p.value.value,limits);if(!t.ok){t.error.path=path;auto at=p.value.locations.find("");if(at!=p.value.locations.end()){t.error.source_line=at->second.source_line;t.error.source_column=at->second.source_column;t.error.details["byte_offset"]=double(at->second.byte_offset);}}return t;}
}
namespace smoothie_control {
namespace {
/** Themes are drawn for the 7.5 px/mm of the small panels; much denser displays enlarge text and padding, and every known display gets a 7 mm touch target. */
ThemeTokens apply_physical_size(ThemeTokens tokens,const Viewport& v){
 if(v.pixels_per_mm<=0)return tokens;
 const double factor=std::min(2.0,std::max(1.0,std::round(v.pixels_per_mm/7.5*4)/4));
 if(factor>1){
  for(auto& kv:tokens.text)kv.second.size=std::round(kv.second.size*factor);
  for(auto* map:{&tokens.spacing,&tokens.insets})for(auto& kv:*map)kv.second=std::round(kv.second*factor);
 }
 auto& target=tokens.sizing["minimum_target"];target=std::max(target,std::round(7*v.pixels_per_mm));
 return tokens;
}
}
ThemeTokens apply_size_class(ThemeTokens tokens,const Viewport& v){
 for(const auto& c:tokens.size_classes){
  if((c.min_width&&v.width<*c.min_width)||(c.max_width&&v.width>*c.max_width)||(c.min_height&&v.height<*c.min_height)||(c.max_height&&v.height>*c.max_height)||(c.density&&v.density!=*c.density)||(c.shape&&v.shape!=*c.shape))continue;
  for(const auto& kv:c.spacing)tokens.spacing[kv.first]=kv.second;
  for(const auto& kv:c.radii)tokens.radii[kv.first]=kv.second;
  for(const auto& kv:c.insets)tokens.insets[kv.first]=kv.second;
  for(const auto& kv:c.text_roles){auto to=tokens.text.find(kv.second);if(to!=tokens.text.end()){auto copy=to->second;tokens.text[kv.first]=copy;}}
  tokens.short_labels=c.short_labels;
  break;}
 tokens.size_classes.clear();return apply_physical_size(std::move(tokens),v);}
ThemeResolution resolve_theme(const ThemeResolutionConfig& config){using namespace detail;ThemeResolution out;out.tokens=config.base;auto limits=validate_limits(config.limits);if(!limits.ok){out.diagnostics.push_back(limits.error);return out;}std::set<std::string> seen;std::vector<const ThemeTokens*> chain;const ThemeTokens* next=config.package_theme?&*config.package_theme:nullptr;while(next){if(seen.count(next->id)||chain.size()>=config.limits.max_theme_depth){out.diagnostics.push_back(sc_error("invalid_theme","Theme cycle/depth exceeded"));chain.clear();break;}auto bounded=preflight_theme(*next,config.limits);if(!bounded.ok){out.diagnostics.push_back(bounded.error);chain.clear();break;}seen.insert(next->id);chain.push_back(next);if(next->extends){auto i=config.parents.find(*next->extends);if(i==config.parents.end()){out.diagnostics.push_back(sc_error("invalid_theme","Missing parent theme"));chain.clear();break;}next=&i->second;}else next=nullptr;}auto merge=[](Object base,const Object& layer){
 // A layer with primitive styles is a complete look: its components replace the lower layers' instead of merging into them,
 // so a picked retro or roobot theme is not cancelled by an interface set's flat component overrides.
 if(layer.count("primitives")){base.erase("components");base.erase("backdrop");}
 static const std::set<std::string> groups{"colors","text","spacing","radii","borders","focus","states","sound","sizing","ramps","corners","insets"};for(const auto& kv:layer){if(kv.first=="components"){auto existing=base.find("components");auto a=existing==base.end()?nullptr:object(existing->second);auto b=object(kv.second);if(a&&b){Object combined=*a;for(const auto& kind:*b){auto ak=combined.find(kind.first);auto left=ak==combined.end()?nullptr:object(ak->second);auto right=object(kind.second);if(!right||!left){combined[kind.first]=kind.second;continue;}Object parts=*left;for(const auto& part:*right){auto ap=parts.find(part.first);auto pl=ap==parts.end()?nullptr:object(ap->second);auto pr=object(part.second);if(!pl||!pr){parts[part.first]=part.second;continue;}Object merged=*pl;for(const auto& field:*pr){if(field.first=="variants"){auto lv=merged.find("variants");auto a2=lv==merged.end()?nullptr:object(lv->second);auto b2=object(field.second);if(a2&&b2){Object vs=*a2;for(const auto& v:*b2){auto old_v=vs.find(v.first);auto ov=old_v==vs.end()?nullptr:object(old_v->second);auto nv=object(v.second);if(ov&&nv){Object m=*ov;for(const auto& f2:*nv)m[f2.first]=f2.second;vs[v.first]=std::move(m);}else vs[v.first]=v.second;}merged["variants"]=std::move(vs);continue;}}merged[field.first]=field.second;}parts[part.first]=std::move(merged);}combined[kind.first]=std::move(parts);}base["components"]=std::move(combined);continue;}}if(kv.first=="primitives"){auto existing=base.find("primitives");auto a=existing==base.end()?nullptr:object(existing->second);auto b=object(kv.second);if(a&&b){Object combined=*a;for(const auto& kind:*b){auto ak=combined.find(kind.first);auto left=ak==combined.end()?nullptr:object(ak->second);auto right=object(kind.second);if(!left||!right){combined[kind.first]=kind.second;continue;}Object merged=*left;for(const auto& field:*right)merged[field.first]=field.second;combined[kind.first]=std::move(merged);}base["primitives"]=std::move(combined);continue;}}if(groups.count(kv.first)){auto existing=base.find(kv.first);auto a=existing==base.end()?nullptr:object(existing->second);auto b=object(kv.second);if(a&&b){Object combined=*a;for(const auto& field:*b)combined[field.first]=field.second;base[kv.first]=std::move(combined);continue;}}base[kv.first]=kv.second;}return base;};auto apply=[&](const Object& layer){auto base=theme_json(out.tokens);auto candidate=validate_theme(JsonValue(merge(*object(base),layer)),config.limits);if(candidate.ok)out.tokens=std::move(candidate.value);else out.diagnostics.push_back(candidate.error);};for(auto i=chain.rbegin();i!=chain.rend();i++){auto value=theme_json(**i);apply(*object(value));}if(config.user_override){auto bounded=validate_json(JsonValue(*config.user_override),config.limits);if(bounded.ok)apply(*config.user_override);else out.diagnostics.push_back(bounded.error);}return out;}
}
