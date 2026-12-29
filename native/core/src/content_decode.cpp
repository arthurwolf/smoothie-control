#include "internal.hpp"
#include "draw.hpp"
#include "components.hpp"
#include "document_stream.hpp"
#include "short_display.hpp"
#include "operator_navigation.hpp"
namespace smoothie_control::detail {
namespace {
bool one_of(const std::string& s,std::initializer_list<const char*> values){for(auto v:values)if(s==v)return true;return false;}
/** `animate: {fps}` on a screen or node (section 10.1): fps is an integer from 1 to 60. */
std::optional<double> animate_fps_of(const JsonValue* v,Fields& owner){if(!v)return std::nullopt;Fields a(*v,{"fps"},"animate");double fps=a.numeric("fps",0,1,60,true);if(std::floor(fps)!=fps)a.reject("invalid_content","animate.fps must be an integer from 1 to 60");if(a.error()){owner.reject(a.error()->code,a.error()->message);return std::nullopt;}return fps;}
/** Timer key grammar `^[A-Za-z_][A-Za-z0-9_.]{0,63}$` (components-v0.1 section 10.1). */
bool valid_timer_key(const std::string& key){if(key.empty()||key.size()>64)return false;auto letter=[](unsigned char c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_';};if(!letter(static_cast<unsigned char>(key[0])))return false;for(std::size_t i=1;i<key.size();++i){unsigned char c=static_cast<unsigned char>(key[i]);if(!letter(c)&&!(c>='0'&&c<='9')&&c!='.')return false;}return true;}
Result<void> allowed(const Object& o,const std::set<std::string>& keys){for(const auto& kv:o)if(!keys.count(kv.first))return Result<void>::failure(sc_error("unknown_field","Unknown field "+kv.first));return Result<void>::success();}
Result<void> ext(const JsonValue* v){
 if(!v)return Result<void>::success();
 auto o=object(*v);
 if(!o)return Result<void>::failure(sc_error("invalid_content","Extensions must be mapping"));
 for(const auto& kv:*o){
  if(kv.first.find(':')==std::string::npos)return Result<void>::failure(sc_error("invalid_content","Extensions must be namespaced"));
  if(kv.first=="smoothie:button-fit"){
   auto mode=std::get_if<std::string>(&kv.second.data);
   if(!mode||!one_of(*mode,{"page","fixed"}))return Result<void>::failure(sc_error("invalid_content","Expected page or fixed for smoothie:button-fit"));
  }
  if(kv.first=="smoothie:font-size"||kv.first=="smoothie:icon-size"){
   auto size=std::get_if<double>(&kv.second.data);
   if(!size||!(*size>=1&&*size<=512))return Result<void>::failure(sc_error("invalid_content","Expected 1..512 px for "+kv.first));
  }
 }
 return Result<void>::success();
}
/** The min and max bounds (min_width, max_height, ...) take a number or {percent: 0..100} of the parent axis (section 10.3). */
void bound_field(Fields& f,const char* key,bool is_max,double& plain_min,std::optional<double>& plain_max,std::optional<double>& percent){auto raw=f.get(key);if(!raw)return;if(auto o=object(*raw)){auto p=field(*o,"percent");if(o->size()!=1||!p||!std::holds_alternative<double>(p->data)||number(p)<0||number(p)>100){f.reject("invalid_content",std::string("Invalid ")+key);return;}percent=number(p);return;}double x=f.numeric(key,0,0);if(is_max)plain_max=x;else plain_min=x;}
Result<Length> length(const JsonValue* v){if(!v)return Result<Length>::success({});if(auto n=std::get_if<double>(&v->data)){if(*n<0||*n>16777216)return Result<Length>::failure(sc_error("invalid_content","Invalid dimension"));return Result<Length>::success(Length::fixed(*n));}if(string(v)=="auto")return Result<Length>::success({});if(auto o=object(*v)){auto p=field(*o,"percent");if(o->size()==1&&p&&std::holds_alternative<double>(p->data)&&number(p)>=0&&number(p)<=100)return Result<Length>::success(Length::percent(number(p)));}return Result<Length>::failure(sc_error("invalid_content","Invalid length"));}
std::optional<Inset> inset_of(const JsonValue* v){if(!v)return std::nullopt;if(auto n=std::get_if<double>(&v->data)){if(std::isfinite(*n)&&std::fabs(*n)<=16777216)return Inset{false,*n};return std::nullopt;}if(auto o=object(*v)){auto p=field(*o,"percent");if(o->size()==1&&p&&std::holds_alternative<double>(p->data)&&number(p)>=-100&&number(p)<=100)return Inset{true,number(p)};}return std::nullopt;}
Result<LayoutDefinition> layout(const JsonValue* v){if(!v)return Result<LayoutDefinition>::success({});Fields f(*v,{"direction","width","height","basis","grow","shrink","min_width","max_width","min_height","max_height","padding","margin","aspect_ratio","gap","align","justify","wrap","overflow","outer_circle","focus_order","position","top","right","bottom","left","z","overlay"},"layout");LayoutDefinition l;auto d=f.text("direction");if(f.get("direction")&&!one_of(d,{"row","column"}))f.reject("invalid_content","Invalid direction");l.direction=d=="row"?LayoutDefinition::Direction::row:LayoutDefinition::Direction::column;auto w=length(f.get("width")),h=length(f.get("height")),b=length(f.get("basis"));if(!w.ok)return Result<LayoutDefinition>::failure(w.error);if(!h.ok)return Result<LayoutDefinition>::failure(h.error);if(!b.ok)return Result<LayoutDefinition>::failure(b.error);l.width=w.value;l.height=h.value;l.basis=b.value;l.grow=f.numeric("grow",0,0);l.shrink=f.numeric("shrink",1,0);l.shrink_explicit=f.get("shrink")!=nullptr;bound_field(f,"min_width",false,l.min_width,l.max_width,l.min_width_percent);bound_field(f,"min_height",false,l.min_height,l.max_height,l.min_height_percent);bound_field(f,"max_width",true,l.min_width,l.max_width,l.max_width_percent);bound_field(f,"max_height",true,l.min_height,l.max_height,l.max_height_percent);if(f.get("aspect_ratio")){double ratio=f.numeric("aspect_ratio",1,0,1024);if(ratio==0)f.reject("invalid_content","aspect_ratio must be positive");l.aspect_ratio=ratio;}if((l.max_width&&l.min_width>*l.max_width)||(l.max_height&&l.min_height>*l.max_height))f.reject("invalid_content","Minimum exceeds maximum");if(auto g=f.get("gap");g&&std::holds_alternative<std::string>(g->data)){l.gap_token=std::get<std::string>(g->data);if((l.gap_token.empty()||l.gap_token.size()>64))f.reject("invalid_content","Invalid gap token");}else l.gap=f.numeric("gap",0,0);l.wrap=f.flag("wrap");l.outer_circle=f.flag("outer_circle");l.overlay=f.flag("overlay");if(f.get("focus_order"))l.focus_order=f.numeric("focus_order");auto a=f.text("align");if(f.get("align")&&!one_of(a,{"start","center","end","stretch"}))f.reject("invalid_content","Invalid align");l.align=a=="start"?LayoutDefinition::Align::start:a=="center"?LayoutDefinition::Align::center:a=="end"?LayoutDefinition::Align::end:LayoutDefinition::Align::stretch;auto j=f.text("justify");if(f.get("justify")&&!one_of(j,{"start","center","end","space_between"}))f.reject("invalid_content","Invalid justify");l.justify=j=="center"?LayoutDefinition::Justify::center:j=="end"?LayoutDefinition::Justify::end:j=="space_between"?LayoutDefinition::Justify::space_between:LayoutDefinition::Justify::start;auto overflow=f.text("overflow");if(f.get("overflow")&&!one_of(overflow,{"clip","scroll"}))f.reject("invalid_content","Invalid overflow");l.overflow=overflow=="scroll"?LayoutDefinition::Overflow::scroll:LayoutDefinition::Overflow::clip;
 auto position=f.text("position");if(f.get("position")&&!one_of(position,{"relative","absolute"}))f.reject("invalid_content","position must be relative or absolute");l.position=position=="absolute"?LayoutDefinition::Position::absolute:LayoutDefinition::Position::relative;bool has_inset=false;for(auto pair:{std::pair<const char*,std::optional<Inset>*>{"top",&l.top},{"right",&l.right},{"bottom",&l.bottom},{"left",&l.left}})if(auto raw=f.get(pair.first)){has_inset=true;*pair.second=inset_of(raw);if(!*pair.second)f.reject("invalid_content",std::string("Invalid ")+pair.first+" inset");}if(has_inset&&position!="absolute"&&!l.overlay)f.reject("invalid_content","Insets need position absolute or overlay");if(l.overlay&&position=="relative")f.reject("invalid_content","overlay is absolute; remove position relative");if(f.get("z")){double z=f.numeric("z",0,-32768,32767);if(std::floor(z)!=z)f.reject("invalid_content","z must be an integer");l.z=z;}
 for(auto spacing:{std::pair<const char*,Insets*>{"padding",&l.padding},{"margin",&l.margin}}){auto p=f.get(spacing.first);if(!p)continue;if(spacing.second==&l.padding)l.padding_set=true;if(std::holds_alternative<std::string>(p->data)){auto& token=spacing.second==&l.padding?l.padding_token:l.margin_token;token=std::get<std::string>(p->data);if((token.empty()||token.size()>64))f.reject("invalid_content","Invalid spacing token");continue;}{if(std::holds_alternative<double>(p->data)){double n=f.numeric(spacing.first,0,0);*spacing.second={n,n,n,n};}else{Fields pf(*p,{"top","right","bottom","left"},spacing.first);*spacing.second={pf.numeric("top",0,0,16777216,true),pf.numeric("right",0,0,16777216,true),pf.numeric("bottom",0,0,16777216,true),pf.numeric("left",0,0,16777216,true)};if(pf.error())return Result<LayoutDefinition>::failure(*pf.error());}}}
 return f.result(std::move(l));}
Result<NodeStyle> style(const JsonValue* v){if(!v)return Result<NodeStyle>::success({});Fields f(*v,{"foreground","background","border_color","border_width","radius","text_role","opacity"});NodeStyle s;for(auto pair:{std::pair<const char*,std::optional<std::string>*>{"foreground",&s.foreground},{"background",&s.background},{"border_color",&s.border_color},{"text_role",&s.text_role}})if(f.get(pair.first))*pair.second=f.text(pair.first,true);if(f.get("border_width"))s.border_width=f.numeric("border_width",0,0);if(f.get("radius"))s.radius=f.numeric("radius",0,0);if(f.get("opacity"))s.opacity=f.numeric("opacity",1,0,1);return f.result(s);}
/**
 * Streaming decode state (document_stream.hpp). Pieces are charged against the same byte budget and checked
 * for the same reserved key as validate_json and contains_reserved_key apply to the whole tree: the budget
 * is a sum of positive charges, so charging piece by piece exceeds it exactly when the whole tree would.
 */
struct StreamState {DocumentStream& source;std::size_t remaining;bool reserved;std::size_t json_base=1;};
/** Any streaming failure: the caller discards it and decodes the whole tree, which reports the real error. */
Result<void> decline(){return Result<void>::failure(sc_error("stream_declined","Streaming decode declined"));}
/** `self_charged`: an object whose placeholder in the parent piece already paid the object's own two bytes. */
bool admit(StreamState& st,const Limits& l,const JsonValue& v,std::size_t depth,bool self_charged){if(!charge_json(v,l,depth,st.remaining).ok)return false;if(self_charged)st.remaining+=2;return !(st.reserved&&contains_reserved_key(v));}
const DeferSpec kChildren{{"children",nullptr}};
struct Ctx {const Limits& limits;std::set<std::string>* ids;std::size_t* count;ExpansionState* expansion;StreamState* stream=nullptr;};
// Build into the parent-owned tree: returning a NodeDefinition at every level
// makes deeply nested screens exhaust the ESP32 storage worker's stack.
Result<void> node_impl(const JsonValue&,Ctx&,std::size_t,const std::string&,NodeDefinition&,const StreamPiece*);
/** `piece`: the node came from a stream and its `children` may be deferred there. */
Result<void> node(const JsonValue& value,Ctx& ctx,std::size_t depth,NodeDefinition& output,const std::string& pointer="/root",const StreamPiece* piece=nullptr){auto decoded=node_impl(value,ctx,depth,pointer,output,piece);if(!decoded.ok&&!decoded.error.details.count("content_pointer"))decoded.error.details["content_pointer"]=pointer;return decoded;}
/** Source pointer of a child: generated and spliced nodes keep the pointer of the author text they came from. */
std::string pointer_of(const JsonValue& child,const Ctx& ctx,const std::string& computed){if(ctx.expansion){auto meta=node_meta(*ctx.expansion,child);if(meta.pointer)return *meta.pointer;}return computed;}
Result<void> fail_node(const char* code,std::string message){return Result<void>::failure(sc_error(code,std::move(message)));}
// Layout and style results are large: decoding them out of line keeps them out of every recursive frame.
[[gnu::noinline]] Result<void> decode_box(Fields& f,NodeDefinition& n){auto lr=layout(f.get("layout"));if(!lr.ok)return Result<void>::failure(lr.error);n.layout=std::move(lr.value);auto sr=style(f.get("style"));if(!sr.ok)return Result<void>::failure(sr.error);n.style=std::move(sr.value);return Result<void>::success();}
// Keep canvas-only temporaries off the stack during recursive child decoding.
[[gnu::noinline]] Result<void> decode_canvas(Fields& f,NodeDefinition& n,const Limits& l,const std::string& pointer){
  const JsonValue* draw_value=f.get("draw");const JsonValue* view_box=f.get("view_box");const JsonValue* fit=f.get("fit");JsonValue svg_items,svg_view_box,svg_fit;
  if(n.kind==PrimitiveKind::svg){
   if(auto markup=f.get("markup")){
    if(draw_value||view_box||fit)return fail_node("invalid_content","svg takes markup or draw, not both; view_box and fit come from the markup");
    auto text=std::get_if<std::string>(&markup->data);if(!text)return fail_node("invalid_content","svg markup must be text");
    auto parsed=parse_svg(*text,l);
    if(!parsed.ok){ScError e=sc_error(parsed.error.code,"svg markup line "+std::to_string(parsed.error.line)+" column "+std::to_string(parsed.error.column)+": "+parsed.error.message);e.details["content_pointer"]=pointer+"/markup";e.details["markup_line"]=double(parsed.error.line);e.details["markup_column"]=double(parsed.error.column);return Result<void>::failure(std::move(e));}
    svg_items=std::move(parsed.value.items);
    const auto& box=parsed.value.view_box;
    svg_view_box=JsonValue(Array(box.begin(),box.end()));
    svg_fit=JsonValue(parsed.value.fit);
    draw_value=&svg_items;view_box=&svg_view_box;fit=&svg_fit;
   }else if(!draw_value)return fail_node("invalid_content","svg needs markup or draw");
  }
  if(draw_value){auto decoded=validate_draw_list(*draw_value,l,"draw");if(!decoded.ok)return Result<void>::failure(decoded.error);n.widget.edit().draw=std::make_shared<const JsonValue>(*draw_value);}
  if(view_box){auto box=array(*view_box);bool valid=box&&box->size()==4;if(valid)for(const auto& x:*box){auto d=std::get_if<double>(&x.data);if(!d||!std::isfinite(*d)||std::fabs(*d)>16777216)valid=false;}if(valid&&(number(&(*box)[2])<=0||number(&(*box)[3])<=0))valid=false;if(!valid)return fail_node("invalid_content","view_box must be [x, y, width, height] with positive width and height");n.widget.edit().view_box=std::array<double,4>{number(&(*box)[0]),number(&(*box)[1]),number(&(*box)[2]),number(&(*box)[3])};}
  if(fit){auto text=std::get_if<std::string>(&fit->data);if(!text||!one_of(*text,{"meet","slice","stretch","none"}))return fail_node("invalid_content","fit must be meet, slice, stretch or none");n.widget.edit().fit=*text;}
 return Result<void>::success();
}
/** `repeat: {items, max}` on a child node: the node is a template decoded `max` times. In copy i every string has `$item` replaced by
 *  `<items>.<i>` and `$index` by i, ids get `_i`, and the copy shows only while the list has an item i with a non-empty id. */
std::string repeat_text(const std::string& text,const std::string& item,const std::string& index){
 if(text.find('$')==std::string::npos)return text;
 std::string out=text;
 for(const auto& pair:{std::pair<std::string,const std::string*>{"$item",&item},{"$index",&index}})
  for(auto at=out.find(pair.first);at!=std::string::npos;at=out.find(pair.first,at+pair.second->size()))out.replace(at,pair.first.size(),*pair.second);
 return out;
}
JsonValue repeat_copy(const JsonValue& value,const std::string& item,const std::string& index){
 // A string that is exactly `$number` becomes the numeric index (intents such as set_tool take numbers).
 if(const auto* text=std::get_if<std::string>(&value.data))return *text=="$number"?JsonValue(std::stod(index)):JsonValue(repeat_text(*text,item,index));
 if(const auto* list=array(value)){JsonValue::Array out;out.reserve(list->size());for(const auto& entry:*list)out.push_back(repeat_copy(entry,item,index));return JsonValue(std::move(out));}
 if(const auto* map=object(value)){JsonValue::Object out;for(const auto& kv:*map){auto entry=repeat_copy(kv.second,item,index);if(kv.first=="id")if(const auto* id=std::get_if<std::string>(&entry.data))entry=JsonValue(*id+"_"+index);out[kv.first]=std::move(entry);}return JsonValue(std::move(out));}
 return value;
}
} // namespace
Result<std::vector<JsonValue>> repeat_copies(const JsonValue& child){
 using Out=Result<std::vector<JsonValue>>;const auto* map=object(child);
 if(!map||!map->count("repeat"))return Out::success({});
 const auto bad=[]{return Out::failure(sc_error("invalid_content","repeat needs an items path and a max from 1 to 32"));};
 const auto* spec=object(map->at("repeat"));if(!spec||!spec->count("items"))return bad();
 const auto* items=std::get_if<std::string>(&spec->at("items").data);double max=8;
 if(spec->count("max")){const auto* number=std::get_if<double>(&spec->at("max").data);if(!number)return bad();max=*number;}
 if(!items||items->empty()||max<1||max>32||max!=double(int(max)))return bad();
 std::vector<JsonValue> copies;copies.reserve(std::size_t(max));
 for(int i=0;i<int(max);i++){const std::string index=std::to_string(i),item=*items+"."+index;
  // The template is an object. Edit its expanded copy directly instead of cloning both trees per item.
  auto copy=repeat_copy(child,item,index);
  auto& out=std::get<JsonValue::Object>(copy.data);
  out.erase("repeat");
  std::string shown="(("+item+".id ?? \"\") != \"\")";
  if(out.count("visible_when"))if(const auto* own=std::get_if<std::string>(&out.at("visible_when").data))shown+=" && ("+*own+")";
  out["visible_when"]=JsonValue(std::move(shown));copies.push_back(std::move(copy));}
 return Out::success(std::move(copies));
}
namespace {
// Out of line: the copy list must not sit in every recursive frame.
[[gnu::noinline]] Result<void> decode_repeated(const JsonValue& child,Ctx& ctx,std::size_t depth,const std::string& pointer,NodeDefinition& n){
 auto copies=repeat_copies(child);if(!copies.ok)return Result<void>::failure(copies.error);
 for(const auto& copy:copies.value){n.children.emplace_back();auto c=node(copy,ctx,depth,n.children.back(),pointer);if(!c.ok)return c;}
 return Result<void>::success();
}
// Keep field-validation temporaries out of every recursive parent frame.
[[gnu::noinline]] Result<void> decode_node_fields(const Object& object,Fields& f,NodeDefinition& n,const std::string& kind,Ctx& ctx){
 const Limits& l=ctx.limits;
 {std::set<std::string> keys{"id","kind","layout","style","visible_when","enabled_when","a11y","bindings","events","on_change","animate","extensions",kMetaKey};auto add=[&](std::initializer_list<const char*> k){for(auto x:k)keys.insert(x);};
 if(kind=="container"){n.kind=PrimitiveKind::container;add({"children","outlet"});}else if(kind=="text"){n.kind=PrimitiveKind::text;add({"text","short_text","text_rotation"});}else if(kind=="image"||kind=="icon"){n.kind=kind=="image"?PrimitiveKind::image:PrimitiveKind::icon;add({"asset"});}else if(kind=="button"){n.kind=PrimitiveKind::button;add({"text","short_text","asset","icon_stack","text_rotation"});}else if(kind=="value"){n.kind=PrimitiveKind::value;add({"value","text"});}else if(kind=="progress"){n.kind=PrimitiveKind::progress;add({"value","min","max"});}else if(kind=="toggle"){n.kind=PrimitiveKind::toggle;add({"value","text"});}else if(kind=="number_input"){n.kind=PrimitiveKind::number_input;add({"value","min","max","step"});}else if(kind=="text_input"){n.kind=PrimitiveKind::text_input;add({"value","max_length","placeholder","secret","charset"});}else if(kind=="list"){n.kind=PrimitiveKind::list;add({"items","window_start","window_size","selected_key","children"});}else if(kind=="canvas"){n.kind=PrimitiveKind::canvas;add({"draw","view_box","fit"});}else{n.kind=PrimitiveKind::svg;add({"markup","draw","view_box","fit"});}
 if(n.kind==PrimitiveKind::text||n.kind==PrimitiveKind::button||n.kind==PrimitiveKind::value||n.kind==PrimitiveKind::toggle)add({"wrap","max_lines","overflow","text_align"});
 if(n.kind==PrimitiveKind::text_input)add({"text_align"});
 auto a=allowed(object,keys);if(!a.ok)return Result<void>::failure(a.error);}

 n.id=f.text("id",true);if(n.id=="~alarm.backdrop"||n.id=="~alarm.panel"||n.id=="~alarm.title"||n.id=="~alarm.reason"||n.id=="~alarm.unlock"||n.id=="~alarm.home"||n.id=="~home.backdrop"||n.id=="~home.panel"||n.id=="~home.title"||n.id=="~home.cancel"||n.id.rfind("~home.axis.",0)==0)return fail_node("invalid_content","Reserved system node id "+n.id);if(!ctx.ids->insert(n.id).second)return fail_node("invalid_content","Duplicate node id "+n.id);{auto box=decode_box(f,n);if(!box.ok)return box;}
 if(f.get("text"))n.text=f.text("text");
 if(f.get("short_text"))n.short_text=f.text("short_text");
 // Out-of-line fields: the widget block is allocated only when one of them is authored. Field order is kept for error precedence.
 for(auto pair:{std::pair<const char*,std::optional<std::string> NodeWidget::*>{"placeholder",&NodeWidget::placeholder},{"selected_key",&NodeWidget::selected_key}})if(f.get(pair.first))n.widget.edit().*pair.second=f.text(pair.first,std::string(pair.first)=="selected_key");
 for(auto pair:{std::pair<const char*,std::optional<std::string>*>{"visible_when",&n.visible_when},{"enabled_when",&n.enabled_when}})if(f.get(pair.first))*pair.second=f.text(pair.first);
 if(f.get("asset")){auto p=normalize_content_path(f.text("asset"));if(!p.ok)return Result<void>::failure(p.error);n.asset=p.value;}if(auto value=f.get("value"))n.widget.edit().value=*value;for(auto pair:{std::pair<const char*,std::optional<double> NodeWidget::*>{"min",&NodeWidget::min},{"max",&NodeWidget::max},{"step",&NodeWidget::step}})if(f.get(pair.first))n.widget.edit().*pair.second=f.numeric(pair.first,0,std::string(pair.first)=="step"?std::numeric_limits<double>::denorm_min():-16777216);if(n.widget->min&&n.widget->max&&*n.widget->min>*n.widget->max)f.reject("invalid_content","Value minimum exceeds maximum");for(auto pair:{std::pair<const char*,std::size_t NodeWidget::*>{"window_start",&NodeWidget::window_start},{"window_size",&NodeWidget::window_size}})if(f.get(pair.first)){double x=f.numeric(pair.first,0,std::string(pair.first)=="window_start"?0:1,double(l.max_sequence_items));if(!safe_integer(x))f.reject("invalid_content","Integer window required");n.widget.edit().*pair.second=std::size_t(x);}if(f.get("max_length")){double x=f.numeric("max_length",0,1,double(l.max_string_bytes));if(!safe_integer(x))f.reject("invalid_content","Integer max_length required");n.widget.edit().max_length=std::size_t(x);}if(f.get("secret"))n.widget.edit().secret=f.flag("secret");if(f.get("charset")){auto charset=f.text("charset",true);if(!one_of(charset,{"text","ssid","password","hostname","number"}))f.reject("invalid_content","Invalid text_input charset");n.widget.edit().charset=charset;}
 if(auto wrap=f.get("wrap")){if(auto flag=std::get_if<bool>(&wrap->data))n.text_wrap=*flag?"word":"none";else if(auto mode=std::get_if<std::string>(&wrap->data);mode&&one_of(*mode,{"none","word","char"}))n.text_wrap=*mode;else f.reject("invalid_content","wrap must be true, false, word, char or none");}
 if(f.get("max_lines")){double x=f.numeric("max_lines",0,1,double(l.max_text_lines));if(!safe_integer(x))f.reject("invalid_content","max_lines must be an integer");n.max_lines=std::size_t(x);}
 if(f.get("overflow")){auto text=f.text("overflow");if(!one_of(text,{"clip","ellipsis"}))f.reject("invalid_content","overflow must be clip or ellipsis");n.overflow=text;}
 if(f.get("icon_stack"))n.icon_stack=f.flag("icon_stack");
 if(f.get("text_rotation")){double angle=f.numeric("text_rotation",0,-90,90);if(angle!=0&&angle!=90&&angle!=-90)f.reject("invalid_content","text_rotation must be -90, 0 or 90");else n.text_rotation=int(angle);}
 if(f.get("text_align")){auto text=f.text("text_align");if(!one_of(text,{"start","center","end"}))f.reject("invalid_content","text_align must be start, center or end");n.text_align=text;}
 if(auto outlet=f.get("outlet")){auto flag=std::get_if<bool>(&outlet->data);if(!flag||!*flag)return fail_node("frame_invalid","outlet must be true");n.widget.edit().outlet=true;}
 if(auto fps=animate_fps_of(f.get("animate"),f))n.widget.edit().animate_fps=*fps;
 if(auto av=f.get("a11y")){Fields af(*av,{"label","description","disabled_reason","role"});if(af.get("label"))n.a11y.label=af.text("label",true);if(af.get("description"))n.a11y.description=af.text("description",true);if(af.get("disabled_reason"))n.a11y.disabled_reason=af.text("disabled_reason",true);if(af.get("role"))n.a11y.role=af.text("role",true);if(af.error())return Result<void>::failure(*af.error());}
 for(const auto& kv:f.map("bindings")){if((!one_of(kv.first,{"text","asset","value","visible","enabled","selected_key","grow","shrink","basis","width","height","min_width","max_width","min_height","max_height","gap"})&&!(kind=="list"&&kv.first=="items"))||!std::holds_alternative<std::string>(kv.second.data))return Result<void>::failure(sc_error("invalid_binding","Invalid bound property"));auto expression=std::get<std::string>(kv.second.data);auto p=parse_binding(expression,l);if(!p.ok)return Result<void>::failure(p.error);n.bindings.emplace(kv.first,expression);}for(const auto& expression:{n.visible_when,n.enabled_when})if(expression){auto p=parse_binding(*expression,l);if(!p.ok)return Result<void>::failure(p.error);}
 {auto triggers=decode_change_triggers(f.get("on_change"),l);if(!triggers.ok)return Result<void>::failure(triggers.error);n.on_change=std::move(triggers.value);}
 const bool canvas_like=n.kind==PrimitiveKind::canvas||n.kind==PrimitiveKind::svg;
 for(const auto& kv:f.map("events")){if(!one_of(kv.first,{"activate","change","submit","cancel"})&&!(canvas_like&&one_of(kv.first,{"press","drag","release","adjust"})))return fail_node("invalid_content","Unknown node event");auto actions=decode_actions(&kv.second,l);if(!actions.ok)return Result<void>::failure(actions.error);n.events.emplace(kv.first,std::move(actions.value));}
 return Result<void>::success();
}
[[gnu::noinline]] void decode_widget_rules(Fields& f,NodeDefinition& n){
 std::set<std::string> item_keys;for(const auto& item:f.items("items")){Fields it(item,{"key","text","value"});ListItem li;li.key=it.text("key",true);li.text=it.text("text",true);if(!item_keys.insert(li.key).second)it.reject("invalid_content","Duplicate list key");if(it.get("value"))li.value=*it.get("value");if(it.error()){f.reject(it.error()->code,it.error()->message);return;}n.widget.edit().items.push_back(std::move(li));}if(n.widget->value){bool invalid=(n.kind==PrimitiveKind::toggle&&!std::holds_alternative<bool>(n.widget->value->data))||(n.kind==PrimitiveKind::number_input&&!std::holds_alternative<double>(n.widget->value->data))||(n.kind==PrimitiveKind::text_input&&!std::holds_alternative<std::string>(n.widget->value->data));if(invalid)f.reject("invalid_content","Invalid editable value type");}if(n.kind==PrimitiveKind::progress){double lower=n.widget->min.value_or(0),upper=n.widget->max.value_or(1);if(lower>=upper)f.reject("invalid_content","Progress requires an increasing range");if(n.widget->value&&!std::holds_alternative<std::nullptr_t>(n.widget->value->data)&&(!std::holds_alternative<double>(n.widget->value->data)||number(&*n.widget->value)<lower||number(&*n.widget->value)>upper))f.reject("invalid_content","Progress value violates range");}
}
// The allowed-key array and the end-of-node checks stay out of the recursive frame too.
[[gnu::noinline]] Fields node_fields(const JsonValue& v){return Fields(v,{"id","kind","layout","style","visible_when","enabled_when","a11y","bindings","events","on_change","animate","wrap","max_lines","overflow","text_align","text_rotation","icon_stack","extensions","children","outlet","text","short_text","asset","value","min","max","step","max_length","placeholder","secret","charset","items","window_start","window_size","selected_key","draw","view_box","fit","markup",kMetaKey});}
[[gnu::noinline]] Result<void> decode_node_tail(Fields& f,NodeDefinition& n,Ctx& ctx,const std::string& pointer,const NodeMeta& meta){
 const Limits& l=ctx.limits;const bool canvas_like=n.kind==PrimitiveKind::canvas||n.kind==PrimitiveKind::svg;
 decode_widget_rules(f,n);
 if(f.error())return Result<void>::failure(*f.error());
 if(canvas_like){auto canvas=decode_canvas(f,n,l,pointer);if(!canvas.ok)return canvas;}
 auto ex=ext(f.get("extensions"));if(!ex.ok)return Result<void>::failure(ex.error);if(f.get("extensions"))n.widget.edit().extensions=f.map("extensions");if(meta.origin)n.component=meta.origin;if(f.error())return Result<void>::failure(*f.error());return Result<void>::success();}
[[gnu::noinline]] Result<void> expand_and_decode(const JsonValue& v,Ctx& ctx,std::size_t depth,const std::string& pointer,NodeDefinition& n,const StreamPiece* piece){
 const Limits& l=ctx.limits;NodeMeta meta;
  // Library component: expand to primitives and decode the generated tree through this same function (the use itself counted once).
  // A streamed use arrives without its children; expansion needs the whole use, so read it again in full.
  const StreamMark* deferred=piece?piece->find("children"):nullptr;JsonValue whole;
  if(deferred){if(!ctx.stream->source.full(piece->self,whole))return decline();auto kids=field(*object(whole),"children");auto list=kids?array(*kids):nullptr;if(!list)return decline();for(const auto& kid:*list)if(!admit(*ctx.stream,l,kid,ctx.stream->json_base+2*depth+2,false))return decline();}
  const JsonValue& use=deferred?whole:v;
  meta=node_meta(*ctx.expansion,use);auto expanded=expand_component(use,pointer,meta.level,*ctx.expansion);if(!expanded.ok)return Result<void>::failure(expanded.error);--*ctx.count;
  return node(expanded.value,ctx,depth,n,pointer_of(expanded.value,ctx,pointer));
}
[[gnu::noinline]] Result<void> decode_streamed_children(const StreamMark& mark,Fields& f,Ctx& ctx,std::size_t depth,const std::string& pointer,NodeDefinition& n){
 const Limits& l=ctx.limits;const StreamMark* deferred=&mark;
  // Streamed children: one partial child at a time, each decoded before the next is read.
  auto& source=ctx.stream->source;ItemCursor items;if(!array(*f.get("children"))||!source.begin_items(*deferred,items)||items.count>l.max_sequence_items)return decline();
  n.children.reserve(items.count);
  for(std::size_t i=0;i<items.count;i++){StreamPiece child;if(!source.next_item(items,kChildren,child)||!admit(*ctx.stream,l,child.value,ctx.stream->json_base+2*depth+2,false))return decline();if(const auto* fields=object(child.value);fields&&fields->count("repeat"))return decline();auto child_pointer=pointer_of(child.value,ctx,pointer+"/children/"+std::to_string(n.children.size()));n.children.emplace_back();auto c=node(child.value,ctx,depth+1,n.children.back(),child_pointer,&child);if(!c.ok)return c;}
  if(!source.end_items(items))return decline();
 return Result<void>::success();
}
Result<void> node_impl(const JsonValue& v,Ctx& ctx,std::size_t depth,const std::string& pointer,NodeDefinition& n,const StreamPiece* piece){
 const Limits& l=ctx.limits;if(depth>l.max_depth||++*ctx.count>l.max_nodes)return fail_node("limit_exceeded","Screen tree budget exceeded");auto o=object(v);if(!o)return fail_node("invalid_content","Node must be mapping");auto kind_value=field(*o,"kind");auto kind_text=kind_value?std::get_if<std::string>(&kind_value->data):nullptr;std::string kind=kind_text?*kind_text:"";
 static const char* const kPrimitiveKinds[]={"container","text","image","icon","button","value","progress","toggle","number_input","text_input","list","canvas","svg"};const NameSet primitive_kinds=name_set(kPrimitiveKinds);
 NodeMeta meta;
 if(kind_text&&ctx.expansion&&!primitive_kinds.count(kind)&&is_library_kind(*ctx.expansion,kind)){
  return expand_and_decode(v,ctx,depth,pointer,n,piece);
 }
 if(!kind_text||!primitive_kinds.count(kind))return fail_node("invalid_content","Unknown primitive kind");
 if(ctx.expansion)meta=node_meta(*ctx.expansion,v);
 Fields f=node_fields(v);
 {auto fields=decode_node_fields(*o,f,n,kind,ctx);if(!fields.ok)return fields;}
 if(const StreamMark* deferred=piece?piece->find("children"):nullptr){
  auto streamed=decode_streamed_children(*deferred,f,ctx,depth,pointer,n);if(!streamed.ok)return streamed;
 }else{
 {const auto& child_items=f.items("children");n.children.reserve(child_items.size());} // Exact size: doubling a 1.3 KB-per-node vector needs one block twice as large as the final one.
 for(const auto& child:f.items("children")){auto child_pointer=pointer_of(child,ctx,pointer+"/children/"+std::to_string(n.children.size()));
  const auto* fields=object(child);
  if(fields&&fields->count("repeat")){auto r=decode_repeated(child,ctx,depth+1,child_pointer,n);if(!r.ok)return r;continue;}
  n.children.emplace_back();auto c=node(child,ctx,depth+1,n.children.back(),child_pointer);if(!c.ok)return c;}}
 return decode_node_tail(f,n,ctx,pointer,meta);}
bool focusable(const NodeDefinition& root,const std::string& id){if(root.id==id)return root.kind==PrimitiveKind::button||root.kind==PrimitiveKind::toggle||root.kind==PrimitiveKind::number_input||root.kind==PrimitiveKind::text_input||root.kind==PrimitiveKind::list||root.kind==PrimitiveKind::canvas||(root.kind==PrimitiveKind::svg&&!root.events.empty());for(const auto& child:root.children)if(focusable(child,id))return true;return false;}
}
Result<MachineIntent> decode_intent(const JsonValue& v,const Limits&){Fields f(v,{"kind","query_kind","axes","axis","delta","feed_rate","output_id","value","unit","path","prefix","text","target","percent","tool","index","zero_axes","absolute_target"});MachineIntent i;auto k=f.text("kind",true);std::set<std::string> fields{"kind"};auto add=[&](std::initializer_list<const char*> keys){for(auto x:keys)fields.insert(x);};if(k=="connect")i.kind=MachineIntent::Kind::connect;else if(k=="disconnect")i.kind=MachineIntent::Kind::disconnect;else if(k=="refresh_status")i.kind=MachineIntent::Kind::refresh_status;else if(k=="query"){i.kind=MachineIntent::Kind::query;add({"query_kind"});i.query_kind=f.text("query_kind",true);}else if(k=="home"){i.kind=MachineIntent::Kind::home;add({"axes"});for(const auto& a:f.items("axes",true)){auto s=std::get_if<std::string>(&a.data);if(!s||s->empty())f.reject("invalid_content","Invalid axis");else i.axes.push_back(*s);}}else if(k=="jog"){i.kind=MachineIntent::Kind::jog;add({"axis","delta","feed_rate"});i.axis=f.text("axis",true);i.delta=f.numeric("delta",0,-16777216,16777216,true);i.feed_rate=f.numeric("feed_rate",0,std::numeric_limits<double>::denorm_min(),16777216,true);}else if(k=="set_output"){i.kind=MachineIntent::Kind::set_output;add({"output_id","value","unit"});i.output_id=f.text("output_id",true);i.value=f.numeric("value",0,-16777216,16777216,true);i.unit=f.text("unit",true);}else if(k=="job_list"){i.kind=MachineIntent::Kind::job_list;add({"path","prefix"});if(f.get("prefix"))i.prefix=f.text("prefix");if(f.get("path"))i.path=f.text("path",true);}else if(k=="job_move"){i.kind=MachineIntent::Kind::job_move;add({"path","target"});i.path=f.text("path",true);i.target=f.text("target",true);}else if(k=="job_select"||k=="job_delete"){i.kind=k=="job_select"?MachineIntent::Kind::job_select:MachineIntent::Kind::job_delete;add({"path"});i.path=f.text("path",true);}else if(k=="job_start"){i.kind=MachineIntent::Kind::job_start;add({"path"});if(f.get("path"))i.path=f.text("path",true);}else if(k=="job_pause")i.kind=MachineIntent::Kind::job_pause;else if(k=="job_resume")i.kind=MachineIntent::Kind::job_resume;else if(k=="job_cancel"){i.kind=MachineIntent::Kind::job_cancel;add({"path"});if(f.get("path"))i.path=f.text("path",true);}else if(k=="stop")i.kind=MachineIntent::Kind::stop;else if(k=="console_command"){i.kind=MachineIntent::Kind::console_command;add({"text"});i.text=f.text("text",true);}
 else if(k=="set_override"){i.kind=MachineIntent::Kind::set_override;add({"target","percent"});i.target=f.text("target",true);if(!one_of(i.target,{"feed","speed","flow"}))f.reject("invalid_content","set_override target must be feed, speed or flow");i.percent=f.numeric("percent",0,0,16777216,true);}
 else if(k=="set_babystep"){i.kind=MachineIntent::Kind::set_babystep;add({"axis","delta"});i.axis=f.text("axis",true);if(i.axis.empty())f.reject("invalid_content","set_babystep needs an axis");i.delta=f.numeric("delta",0,-16777216,16777216,true);}
 else if(k=="set_z_offset"){i.kind=MachineIntent::Kind::set_z_offset;add({"value"});i.value=f.numeric("value",0,-16777216,16777216,true);}
 else if(k=="set_tool"){i.kind=MachineIntent::Kind::set_tool;add({"tool"});i.tool=f.numeric("tool",0,0,255,true);if(std::floor(i.tool)!=i.tool)f.reject("invalid_content","Integer tool required");}
 else if(k=="set_work_offset"){i.kind=MachineIntent::Kind::set_work_offset;add({"index","zero_axes"});i.index=f.numeric("index",1,1,9,true);if(std::floor(i.index)!=i.index)f.reject("invalid_content","Integer index required");if(f.get("zero_axes"))i.zero_axes_present=true;if(f.get("zero_axes"))for(const auto& a:f.items("zero_axes")){auto text=std::get_if<std::string>(&a.data);if(!text||text->empty())f.reject("invalid_content","Invalid zero_axes list");else i.zero_axes.push_back(*text);}}
 else if(k=="probe_cycle"){
  i.kind=MachineIntent::Kind::probe_cycle;
  add({"target"});
  i.target=f.text("target",true);
  if(!one_of(i.target,{"review","start","apply","discard","reconcile"}))f.reject("invalid_content","Unknown probing action");
 }
 else if(k=="move_absolute_xy"){
  i.kind=MachineIntent::Kind::move_absolute_xy;
  add({"absolute_target","feed_rate"});
  i.feed_rate=f.numeric("feed_rate",0,std::numeric_limits<double>::denorm_min(),16777216,true);
  const auto* target=f.get("absolute_target");
  if(!target)return Result<MachineIntent>::failure(sc_error("invalid_content","Missing absolute_target"));
  Fields t(*target,{"x","y","origin_x","origin_y","session_id","work_offset"});
  AbsoluteMoveTarget move;
  move.x=t.numeric("x",0,-16777216,16777216,true);
  move.y=t.numeric("y",0,-16777216,16777216,true);
  move.origin_x=t.numeric("origin_x",0,-16777216,16777216,true);
  move.origin_y=t.numeric("origin_y",0,-16777216,16777216,true);
  const auto session=t.numeric("session_id",1,1,4294967295.0,true);
  const auto offset=t.numeric("work_offset",1,1,9,true);
  if(std::floor(session)!=session||std::floor(offset)!=offset)
   t.reject("invalid_content","Absolute target session and work offset must be integers");
  if(t.error())return Result<MachineIntent>::failure(*t.error());
  move.session_id=U32(session);
  move.work_offset=U32(offset);
  i.absolute_target=move;
 }
 else {f.reject("invalid_content","Unknown machine intent");}
 if(auto o=object(v)){auto r=allowed(*o,fields);if(!r.ok)return Result<MachineIntent>::failure(r.error);}return f.result(i);}
/** Setting keys: dotted lowercase segments `[a-z][a-z0-9_]*`, at most 8 segments and 64 bytes (mirrors packages/core content/actions.ts is_setting_key). */
static bool valid_setting_key(const std::string& key){
 if(key.empty()||key.size()>64)return false;
 std::size_t segments=1;bool start=true;
 for(char c:key){
  if(c=='.'){if(start)return false;segments++;start=true;continue;}
  const bool lower=c>='a'&&c<='z';
  if(start){if(!lower)return false;start=false;continue;}
  if(!(lower||(c>='0'&&c<='9')||c=='_'))return false;
 }
 return !start&&segments<=8;
}
std::optional<std::string> expression_of(const JsonValue& v){auto o=object(v);if(!o||o->size()!=1)return std::nullopt;auto e=field(*o,"expr");if(!e)return std::nullopt;if(auto s=std::get_if<std::string>(&e->data))return *s;return std::nullopt;}
/** Decodes an intent and its supported event-time expressions, replacing expressions with typed placeholders until activation. */
Result<MachineIntent> decode_intent_with_expressions(const JsonValue& v,const Limits& l,std::map<std::string,std::string>& expressions){
 auto o=object(v);if(!o)return Result<MachineIntent>::failure(sc_error("invalid_content","Machine intent must be a mapping"));auto kind=string(field(*o,"kind"));Object plain=*o;
 enum class Shape{number,text,axes};struct Entry {const char* kind;const char* name;Shape shape;double placeholder;};
 static const Entry table[]={{"jog","axis",Shape::text,0},{"jog","delta",Shape::number,0},{"jog","feed_rate",Shape::number,1},{"set_output","value",Shape::number,0},{"set_output","output_id",Shape::text,0},{"set_output","unit",Shape::text,0},{"console_command","text",Shape::text,0},{"job_list","path",Shape::text,0},{"job_list","prefix",Shape::text,0},{"job_move","target",Shape::text,0},{"job_move","path",Shape::text,0},{"job_delete","path",Shape::text,0},{"job_select","path",Shape::text,0},{"job_start","path",Shape::text,0},{"job_cancel","path",Shape::text,0},{"home","axes",Shape::axes,0},{"query","query_kind",Shape::text,0},{"set_override","percent",Shape::number,100},{"set_babystep","axis",Shape::text,0},{"set_babystep","delta",Shape::number,0.01},{"set_z_offset","value",Shape::number,0},{"set_tool","tool",Shape::number,0},{"set_work_offset","index",Shape::number,1},{"set_work_offset","zero_axes",Shape::axes,0},{"move_absolute_xy","feed_rate",Shape::number,1}};
 for(const auto& e:table){if(kind!=e.kind)continue;auto it=o->find(e.name);if(it==o->end())continue;auto expr=expression_of(it->second);if(!expr)continue;auto parsed=parse_binding(*expr,l,BindingScope::event);if(!parsed.ok){auto err=parsed.error;err.message=std::string("intent.")+e.name+": "+err.message;return Result<MachineIntent>::failure(err);}expressions[e.name]=*expr;plain[e.name]=e.shape==Shape::number?JsonValue(e.placeholder):e.shape==Shape::text?JsonValue(std::string("x")):JsonValue(Array{JsonValue(std::string("X"))});}
 if(kind=="move_absolute_xy"){
  auto it=plain.find("absolute_target");
  auto* target=it==plain.end()?nullptr:std::get_if<Object>(&it->second.data);
  if(target)for(auto& [name,value]:*target){
   if(!one_of(name,{"x","y","origin_x","origin_y","session_id","work_offset"}))continue;
   auto expr=expression_of(value);
   if(!expr)continue;
   auto parsed=parse_binding(*expr,l,BindingScope::event);
   const auto path="absolute_target."+name;
   if(!parsed.ok){
    auto err=parsed.error;
    err.message="intent."+path+": "+err.message;
    return Result<MachineIntent>::failure(err);
   }
   expressions[path]=*expr;
   value=JsonValue(name=="session_id"||name=="work_offset"?1.0:0.0);
  }
 }
 return decode_intent(JsonValue(std::move(plain)),l);}
Result<DialogDefinition> decode_dialog(const JsonValue& v,const Limits& l){Fields f(v,{"id","text","choices","cancelable","input"});DialogDefinition d;d.id=f.text("id",true);d.text=f.text("text",true);d.cancelable=f.flag("cancelable");std::set<std::string> ids;for(const auto& c:f.items("choices",true)){Fields cf(c,{"id","label"});DialogChoice choice{cf.text("id",true),cf.text("label",true)};if(!ids.insert(choice.id).second)cf.reject("invalid_content","Duplicate choice");if(cf.error())return Result<DialogDefinition>::failure(*cf.error());d.choices.push_back(std::move(choice));}if(d.choices.empty()||d.choices.size()>l.max_sequence_items)f.reject("limit_exceeded","Dialog choices required and bounded");if(auto input=f.get("input")){Fields i(*input,{"kind","max_length","min","max"});DialogInput di;auto kind=i.text("kind",true);if(!one_of(kind,{"text","number"}))i.reject("invalid_content","Invalid dialog input kind");di.kind=kind=="number"?DialogInput::Kind::number:DialogInput::Kind::text;if(i.get("max_length")){auto n=i.numeric("max_length",0,1,double(l.max_string_bytes));if(!safe_integer(n))i.reject("invalid_content","Invalid max_length");di.max_length=std::size_t(n);}if(i.get("min"))di.min=i.numeric("min");if(i.get("max"))di.max=i.numeric("max");if(di.min&&di.max&&*di.min>*di.max)i.reject("invalid_content","Dialog range invalid");if(i.error())return Result<DialogDefinition>::failure(*i.error());d.input=di;}return f.result(d);}
bool valid_parameter_name(const std::string& name) {
 const auto letter=[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';};
 return !name.empty()&&name.size()<=64&&letter(name.front())&&
     std::all_of(name.begin()+1,name.end(),[&](char c){return letter(c)||(c>='0'&&c<='9');});
}
Result<std::vector<Action>> decode_actions(const JsonValue* value,const Limits& l,std::size_t depth){if(!value)return Result<std::vector<Action>>::success({});auto a=array(*value);if(!a||a->size()>l.max_actions_per_dispatch)return Result<std::vector<Action>>::failure(sc_error("limit_exceeded","Invalid action collection"));std::vector<Action> out;for(const auto& v:*a){Fields f(v,{"kind","if","target","mode","scope","key","value","plugin_id","entry","payload","intent","asset","tone","dialog","dialog_id","result","delay_ms","repeat","then","value_expr","action","arguments","text_expr"});Action action;std::set<std::string> keys{"kind","if"};auto add=[&](std::initializer_list<const char*> fields){for(auto k:fields)keys.insert(k);};auto kind=f.text("kind",true);if(f.get("if")){auto text=f.text("if",true);auto parsed=parse_binding(text,l,BindingScope::event);if(!parsed.ok){auto err=parsed.error;err.message="action.if: "+err.message;return Result<std::vector<Action>>::failure(err);}action.condition=text;}if(kind=="navigate"){action.kind=Action::Kind::navigate;add({"target","mode","arguments"});
 const auto& arguments=f.map("arguments");
 if(arguments.size()>16)f.reject("limit_exceeded","Navigation supports at most 16 arguments");
 for(const auto& [name,raw]:arguments){
  if(!valid_parameter_name(name))f.reject("invalid_content","Invalid navigation argument name");
  if(auto expr=expression_of(raw)){
   auto parsed=parse_binding(*expr,l,BindingScope::event);
   if(!parsed.ok){
    auto error=parsed.error;
    error.message="arguments."+name+": "+error.message;
    return Result<std::vector<Action>>::failure(error);
   }
   action.expressions.emplace(name,std::move(*expr));
  }else if(const auto* text=std::get_if<std::string>(&raw.data);text&&!text->empty()&&text->size()<=64){
   action.arguments.emplace(name,*text);
  }else f.reject("invalid_content","Navigation arguments must be nonempty strings of at most 64 bytes or event expressions");
 }
 auto p=normalize_content_path(f.text("target",true));if(!p.ok)return Result<std::vector<Action>>::failure(p.error);action.target=p.value;auto mode=f.text("mode");if(f.get("mode")&&!one_of(mode,{"push","replace"}))f.reject("invalid_content","Invalid navigation mode");action.mode=mode=="replace"?Action::NavigationMode::replace:Action::NavigationMode::push;}else if(kind=="back")action.kind=Action::Kind::back;else if(kind=="set_state"){action.kind=Action::Kind::set_state;add({"scope","key","value"});auto scope=f.text("scope",true);if(!one_of(scope,{"screen","session"}))f.reject("invalid_content","Invalid state scope");action.scope=scope=="session"?Action::Scope::session:Action::Scope::screen;action.key=f.text("key",true);if(one_of(action.key,{"__proto__","prototype","constructor"})||!f.get("value"))f.reject("invalid_content","Invalid state assignment");if(f.get("value")){if(auto expr=expression_of(*f.get("value"))){auto parsed=parse_binding(*expr,l,BindingScope::event);if(!parsed.ok){auto err=parsed.error;err.message="set_state.value: "+err.message;return Result<std::vector<Action>>::failure(err);}action.value=JsonValue();action.value_expr=*expr;}else action.value=*f.get("value");}}else if(kind=="invoke_entry"){action.kind=Action::Kind::invoke_entry;}else if(kind=="gesture"){action.kind=Action::Kind::gesture;add({"action"});const auto descriptor=f.get("action");if(!descriptor)return Result<std::vector<Action>>::failure(sc_error("invalid_content","Missing gesture action"));auto decoded=decode_gesture_action(*descriptor);if(!decoded.ok)return Result<std::vector<Action>>::failure(decoded.error);action.gesture=std::move(decoded.value);}else if(kind=="set_setting"){action.kind=Action::Kind::set_setting;add({"key","value","value_expr"});action.key=f.text("key",true);if(!valid_setting_key(action.key))return Result<std::vector<Action>>::failure(sc_error("invalid_content","Setting key must be dotted lowercase segments (a-z, 0-9, _) of at most 8 segments and 64 bytes"));const bool has_value=f.get("value")!=nullptr,has_expr=f.get("value_expr")!=nullptr;if(has_value==has_expr)return Result<std::vector<Action>>::failure(sc_error("invalid_content","set_setting needs exactly one of value or value_expr"));std::optional<std::string> expr;if(has_expr){expr=f.text("value_expr",true);}else if(auto authored=expression_of(*f.get("value")))expr=*authored;else action.value=*f.get("value");if(expr){auto parsed=parse_binding(*expr,l,BindingScope::event);if(!parsed.ok){auto err=parsed.error;err.message="set_setting.value: "+err.message;return Result<std::vector<Action>>::failure(err);}action.value=JsonValue();action.value_expr=*expr;}}
 else if(kind=="run_plugin"){action.kind=Action::Kind::run_plugin;add({"plugin_id","entry","payload"});action.plugin_id=f.text("plugin_id",true);action.entry=f.text("entry",true);if(f.get("payload"))action.payload=*f.get("payload");}else if(kind=="machine_request"){action.kind=Action::Kind::machine_request;add({"intent"});if(!f.get("intent"))f.reject("invalid_content","Missing intent");else{auto r=decode_intent_with_expressions(*f.get("intent"),l,action.expressions);if(!r.ok)return Result<std::vector<Action>>::failure(r.error);action.intent=r.value;}}else if(kind=="play_sound"){action.kind=Action::Kind::play_sound;add({"asset","tone"});if(f.get("asset")){auto p=normalize_content_path(f.text("asset"));if(!p.ok)return Result<std::vector<Action>>::failure(p.error);action.asset=p.value;}if(auto tv=f.get("tone")){Fields t(*tv,{"frequency_hz","duration_ms"});action.tone=Tone{t.numeric("frequency_hz",0,20,20000,true),t.numeric("duration_ms",0,1,60000,true)};if(t.error())return Result<std::vector<Action>>::failure(*t.error());}if(bool(action.asset)==bool(action.tone))f.reject("invalid_content","Sound requires asset or tone exclusively");}else if(kind=="show_dialog"){
 action.kind=Action::Kind::show_dialog;add({"dialog","text_expr"});
 if(!f.get("dialog"))f.reject("invalid_content","Missing dialog");
 else{
  auto dialog=decode_dialog(*f.get("dialog"),l);
  if(!dialog.ok)return Result<std::vector<Action>>::failure(dialog.error);
  action.dialog=std::move(dialog.value);
 }
 if(f.get("text_expr")){
  auto expression=f.text("text_expr",true);
  auto parsed=parse_binding(expression,l,BindingScope::event);
  if(!parsed.ok)return Result<std::vector<Action>>::failure(parsed.error);
  action.value_expr=std::move(expression);
 }
}else if(kind=="close_dialog"){action.kind=Action::Kind::close_dialog;add({"dialog_id","result"});action.dialog_id=f.text("dialog_id",true);if(f.get("result"))action.result=*f.get("result");}else if(kind=="start_timer"||kind=="cancel_timer"){action.kind=kind=="start_timer"?Action::Kind::start_timer:Action::Kind::cancel_timer;add({"key"});action.key=f.text("key",true);if(!valid_timer_key(action.key))return Result<std::vector<Action>>::failure(sc_error("invalid_content","Timer key must be 1 to 64 letters, digits, underscores or dots starting with a letter or underscore"));if(kind=="start_timer"){add({"delay_ms","repeat","then"});const JsonValue* delay=f.get("delay_ms");auto delay_number=delay?std::get_if<double>(&delay->data):nullptr;if(!delay_number||!std::isfinite(*delay_number)||std::floor(*delay_number)!=*delay_number||*delay_number<1||*delay_number>86400000)return Result<std::vector<Action>>::failure(sc_error("invalid_content","delay_ms must be an integer from 1 to 86400000"));action.delay_ms=*delay_number;action.repeat=f.flag("repeat");if(depth>=2&&f.get("then"))return Result<std::vector<Action>>::failure(sc_error("limit_exceeded","Timer actions nest at most 2 levels"));auto then=decode_actions(f.get("then"),l,depth+1);if(!then.ok)return then;action.then=std::move(then.value);}}else f.reject("invalid_content","Unknown action kind");
if(auto o=object(v)){auto r=allowed(*o,keys);if(!r.ok)return Result<std::vector<Action>>::failure(r.error);}if(f.error())return Result<std::vector<Action>>::failure(*f.error());out.push_back(std::move(action));}return Result<std::vector<Action>>::success(std::move(out));}
namespace {
using ScreenResult=Result<ScreenDefinition>;
ScreenResult declined(){return ScreenResult::failure(decline().error);}
/**
 * The screen decoder. With `st` and `top`, `value` is the streamed top-level piece and `root`, `variants`,
 * variant roots and node children are read from the stream when they were deferred. With `prune`, variants
 * that cannot match that fixed viewport are validated and then kept with an empty root (indices unchanged).
 */
Result<void> decode_parameters(Fields& screen, ScreenDefinition& definition) {
 const auto& parameters=screen.map("parameters");
 if(parameters.size()>16)
  return Result<void>::failure(sc_error("limit_exceeded","A screen supports at most 16 parameters"));
 for(const auto& [name,raw]:parameters){
  if(!valid_parameter_name(name))
   return Result<void>::failure(sc_error("invalid_content","Invalid screen parameter name"));
  Fields fields(raw,{"values","default"},"parameters/"+name);
  const auto& values=fields.items("values",true);
  ScreenParameter parameter;
  parameter.default_value=fields.text("default",true);
  if(auto error=fields.error())return Result<void>::failure(*error);
  if(values.empty()||values.size()>32)
   return Result<void>::failure(sc_error("invalid_content","A screen parameter requires 1 to 32 values"));
  std::set<std::string> unique;
  for(const auto& raw_value:values){
   const auto* value=std::get_if<std::string>(&raw_value.data);
   if(!value||value->empty()||value->size()>64||!unique.insert(*value).second)
    return Result<void>::failure(sc_error("invalid_content","Screen parameter values must be distinct nonempty strings of at most 64 bytes"));
   parameter.values.push_back(*value);
  }
  if(!unique.count(parameter.default_value))
   return Result<void>::failure(sc_error("invalid_content","Screen parameter default must be a declared value"));
  definition.parameters.emplace(name,std::move(parameter));
 }
 return Result<void>::success();
}
ScreenResult screen_impl(const JsonValue& value,const Limits& l,const ComponentRegistry* registry,StreamState* st,const StreamPiece* top,const Viewport* prune){auto budget=validate_limits(l);if(!budget.ok)return ScreenResult::failure(budget.error);if(st){if(!admit(*st,l,value,0,false))return declined();}else{auto valid=validate_json(value,l);if(!valid.ok)return ScreenResult::failure(valid.error);}Fields f(value,{"schema_version","id","root","title","title_bind","icon","icon_bind","requires","theme","frame","variants","initial_focus","state_defaults","session_defaults","animate","on_enter","on_leave","on_change","extensions","parameters"});ScreenDefinition s;if(f.text("schema_version",true)!="0.1")f.reject("unsupported_schema_version","Only schema version 0.1 supported");s.id=f.text("id",true);if(f.get("title"))s.title=f.text("title");for(const char* key:{"title_bind","icon_bind"})if(f.get(key)){auto text=f.text(key);if(text.find("page.")!=std::string::npos)return Result<ScreenDefinition>::failure(sc_error("invalid_binding","title_bind and icon_bind cannot read page"));auto parsed=parse_binding(text,l);if(!parsed.ok)return Result<ScreenDefinition>::failure(parsed.error);(std::string(key)=="title_bind"?s.title_bind:s.icon_bind)=text;}if(f.get("requires")){auto text=f.text("requires");if(text.find("page.")!=std::string::npos)return Result<ScreenDefinition>::failure(sc_error("invalid_binding","requires cannot read page"));auto parsed=parse_binding(text,l);if(!parsed.ok)return Result<ScreenDefinition>::failure(parsed.error);s.requires_=text;}if(f.get("icon")){auto p=normalize_content_path(f.text("icon"));if(!p.ok)return Result<ScreenDefinition>::failure(p.error);s.icon=p.value;}if(f.get("theme")){auto p=normalize_content_path(f.text("theme"));if(!p.ok)return Result<ScreenDefinition>::failure(p.error);s.theme=p.value;}if(f.get("initial_focus"))s.initial_focus=f.text("initial_focus");if(f.get("frame")){auto text=f.text("frame");if(text!="none"){auto p=normalize_content_path(text);if(!p.ok)return Result<ScreenDefinition>::failure(p.error);text=p.value;}s.frame=text;}
 auto parameters=decode_parameters(f,s);if(!parameters.ok)return ScreenResult::failure(parameters.error);
 ExpansionPtr expansion;if(registry&&registry->count()>0){if(!st&&contains_reserved_key(value))return Result<ScreenDefinition>::failure(sc_error("invalid_content","Screen content uses a reserved key"));expansion=create_expansion_state(*registry,l);}
 std::set<std::string> ids;std::size_t count=0;Ctx ctx{l,&ids,&count,expansion.get(),st};
 // A deferred root: read without its children, charged at its JSON depth (document 0, root 1, variant root 3).
 auto streamed_root=[&](const StreamPiece* owner,std::size_t json_depth,NodeDefinition& out,const std::string& pointer)->std::optional<Result<void>>{const StreamMark* mark=owner?owner->find("root"):nullptr;if(!mark)return std::nullopt;StreamPiece root;if(!st->source.mapping(*mark,kChildren,root)||!admit(*st,l,root.value,json_depth,true))return decline();st->json_base=json_depth;return node(root.value,ctx,0,out,pointer,&root);};
 if(!f.get("root"))f.reject("invalid_content","Missing root");else{auto streamed=streamed_root(top,1,s.root,"/root");auto r=streamed?*streamed:node(*f.get("root"),ctx,0,s.root);if(!r.ok)return Result<ScreenDefinition>::failure(r.error);}if(s.initial_focus&&(!ids.count(*s.initial_focus)||!focusable(s.root,*s.initial_focus)))f.reject("invalid_content","Initial focus absent");std::size_t pruned_triggers=0;
 auto variant=[&](const JsonValue& v,const StreamPiece* piece)->std::optional<ScreenResult>{Fields vf(v,{"when","priority","min_width","max_width","min_height","max_height","shape","density","root"});ScreenVariant sv;if(vf.get("when")){sv.when=vf.text("when");auto parsed=parse_binding(*sv.when,l);if(!parsed.ok)return Result<ScreenDefinition>::failure(parsed.error);}auto priority=vf.numeric("priority",0,-2147483648.0,2147483647.0);if(!safe_integer(priority))vf.reject("invalid_content","Integer priority required");sv.priority=int(priority);for(auto pair:{std::pair<const char*,std::optional<double>*>{"min_width",&sv.min_width},{"max_width",&sv.max_width},{"min_height",&sv.min_height},{"max_height",&sv.max_height},{"density",&sv.density}})if(vf.get(pair.first))*pair.second=vf.numeric(pair.first,0,0);if((sv.min_width&&sv.max_width&&*sv.min_width>*sv.max_width)||(sv.min_height&&sv.max_height&&*sv.min_height>*sv.max_height))vf.reject("invalid_content","Variant minimum exceeds maximum");if(vf.get("shape")){auto shape=vf.text("shape");if(!one_of(shape,{"round","rect"}))vf.reject("invalid_content","Invalid shape");sv.shape=shape=="round"?Viewport::Shape::round:Viewport::Shape::rect;}std::set<std::string> variant_ids;ctx.ids=&variant_ids;if(vf.get("root")){const auto pointer="/variants/"+std::to_string(s.variants.size())+"/root";auto streamed=streamed_root(piece,3,sv.root,pointer);auto r=streamed?*streamed:node(*vf.get("root"),ctx,0,sv.root,pointer);if(!r.ok)return Result<ScreenDefinition>::failure(r.error);}else vf.reject("invalid_content","Missing variant root");if(s.initial_focus&&(!variant_ids.count(*s.initial_focus)||!focusable(sv.root,*s.initial_focus)))vf.reject("invalid_content","Initial focus absent from variant");if(vf.error())return Result<ScreenDefinition>::failure(*vf.error());
  // Pruned: validated like any variant, then emptied. Its change-trigger count is still checked below.
  if(prune&&!variant_fits(sv,*prune)){pruned_triggers=std::max(pruned_triggers,count_tree_triggers(sv.root));sv.root=NodeDefinition{};}
  s.variants.push_back(std::move(sv));return std::nullopt;};
 if(const StreamMark* mark=top?top->find("variants"):nullptr){static const DeferSpec kRoot{{"root",nullptr}};ItemCursor items;if(!st->source.begin_items(*mark,items)||items.count>l.max_sequence_items)return declined();for(std::size_t i=0;i<items.count;i++){StreamPiece item;if(!st->source.next_item(items,kRoot,item)||!admit(*st,l,item.value,2,false))return declined();if(auto failed=variant(item.value,&item))return *failed;}if(!st->source.end_items(items))return declined();}
 else{for(const auto& v:f.items("variants"))if(auto failed=variant(v,nullptr))return *failed;}
 auto enter=decode_actions(f.get("on_enter"),l),leave=decode_actions(f.get("on_leave"),l);if(!enter.ok)return Result<ScreenDefinition>::failure(enter.error);if(!leave.ok)return Result<ScreenDefinition>::failure(leave.error);s.on_enter=std::move(enter.value);s.on_leave=std::move(leave.value);s.state_defaults=f.map("state_defaults");s.session_defaults=f.map("session_defaults");if(auto fps=animate_fps_of(f.get("animate"),f))s.animate_fps=*fps;if(expansion){for(const auto& kv:expansion_state_defaults(*expansion))s.state_defaults.emplace(kv.first,kv.second);for(const auto& kv:expansion_session_defaults(*expansion))s.session_defaults.emplace(kv.first,kv.second);}if(s.state_defaults.size()>l.max_mapping_properties||s.session_defaults.size()>l.max_mapping_properties)return Result<ScreenDefinition>::failure(sc_error("limit_exceeded","State default budget exceeded"));auto ex=ext(f.get("extensions"));if(!ex.ok)return Result<ScreenDefinition>::failure(ex.error);s.extensions=f.map("extensions");
 auto alias=screen_route_alias(s,l);
 if(!alias.ok)return ScreenResult::failure(alias.error);
 if(!alias.value){operator_navigation::apply(s);auto rail=short_display::materialize(s,prune);if(!rail.ok)return ScreenResult::failure(rail.error);}
auto triggers=decode_change_triggers(f.get("on_change"),l);if(!triggers.ok)return Result<ScreenDefinition>::failure(triggers.error);s.on_change=std::move(triggers.value);auto trigger_counts=validate_trigger_counts(s);if(!trigger_counts.ok)return Result<ScreenDefinition>::failure(trigger_counts.error);if(s.on_change.size()+pruned_triggers>32)return Result<ScreenDefinition>::failure(sc_error("limit_exceeded","Screen and variant tree allow at most 32 change triggers"));return f.result(std::move(s));}
/** Locates a whole-tree validation error in the source, as screen_from_document always has. */
void locate_error(ScError& error,const std::map<std::string,SourceLocation>& locations,const ContentPath& path){error.path=path;auto at=error.details.find("content_pointer");auto pointer=at==error.details.end()?std::string{}:string(&at->second);auto location=locations.find(pointer);if(location==locations.end())location=locations.find("");if(location!=locations.end()){error.source_line=location->second.source_line;error.source_column=location->second.source_column;error.details["byte_offset"]=double(location->second.byte_offset);}}
}
Result<std::optional<Action>> screen_route_alias(const ScreenDefinition& screen,const Limits& limits){
 using Output=Result<std::optional<Action>>;
 const auto found=screen.extensions.find(kScreenRouteAlias);
 if(found==screen.extensions.end())return Output::success(std::nullopt);
 const auto* fields=object(found->second);
 if(!fields||fields->size()!=3||string(field(*fields,"kind"))!="navigate"||
    !fields->count("target")||!fields->count("arguments")||!screen.parameters.empty())
  return Output::failure(sc_error("invalid_content","A screen route alias requires a destination and fixed arguments"));
 const JsonValue authored=Array{found->second};
 auto decoded=decode_actions(&authored,limits);
 if(!decoded.ok)return Output::failure(decoded.error);
 auto& action=decoded.value.front();
 const bool shared_relocation=action.target.compare(0,7,"shared/")==0;
 if(!action.expressions.empty()||(action.arguments.empty()&&!shared_relocation))
  return Output::failure(sc_error("invalid_content","A screen route alias requires literal arguments"));
 return Output::success(std::move(action));
}
Result<ScreenDefinition> validate_screen(const JsonValue& value,const Limits& l,const ComponentRegistry* registry,const Viewport* prune){return screen_impl(value,l,registry,nullptr,nullptr,prune);}
Result<ScreenDefinition> stream_screen(DocumentStream& source,const Limits& l,const ComponentRegistry* registry,const Viewport* prune){static const DeferSpec kTop{{"root","variants"}};StreamPiece top;if(!source.top(kTop,top))return declined();StreamState st{source,l.max_document_bytes,registry&&registry->count()>0};return screen_impl(top.value,l,registry,&st,&top,prune);}
Result<ScreenDefinition> decode_screen_bytes(const Bytes& bytes,const Limits& limits,const ContentPath& path,const ComponentRegistry* registry,const Viewport* prune){
 if(auto stream=yaml_stream(bytes,limits,path)){auto decoded=stream_screen(*stream,limits,registry,prune);if(decoded.ok)return decoded;}
 // Declined (in practice: invalid). The whole-tree decode with source locations reports exactly the error it always did.
 auto parsed=read_yaml_document(bytes,limits,path,true);if(!parsed.ok)return Result<ScreenDefinition>::failure(parsed.error);return screen_from_document(parsed.value.value,parsed.value.locations,limits,path,registry,prune);}
Result<ScreenDefinition> screen_from_document(const JsonValue& value,const std::map<std::string,SourceLocation>& locations,const Limits& limits,const ContentPath& path,const ComponentRegistry* registry,const Viewport* prune){auto decoded=validate_screen(value,limits,registry,prune);if(!decoded.ok)locate_error(decoded.error,locations,path);return decoded;}
}
namespace smoothie_control {
Result<ScreenDefinition> decode_screen_value(const JsonValue& value,const Limits& limits,const ComponentRegistry* registry){return detail::validate_screen(value,limits,registry);}
Result<ScreenDefinition> decode_screen(const Bytes& bytes,const Limits& limits,const ContentPath& path,const ComponentRegistry* registry){return detail::decode_screen_bytes(bytes,limits,path,registry,nullptr);}

// package.yaml has no recursively nested user values: the deepest valid
// value is a plugin limit at root/plugins/item/limits/value. Bound the YAML
// reader before parsing untrusted metadata so invalid nesting cannot consume
// the screen parser's much larger recursion budget. Preserve stricter caller
// limits and validate the original configuration before narrowing it.
// Parsing and schema validation have substantial stack frames. Keep them
// separate so metadata reads do not retain validation locals during parsing.
[[gnu::noinline]] static Result<PackageMetadata> validate_metadata_document(const detail::YamlDocument& document){using namespace detail;Fields f(document.value,{"schema_version","package_id","package_version","entry_screen","files","theme","frame","required_capabilities","required_content","plugins"},"package.yaml");PackageMetadata m;if(f.text("schema_version",true)!="0.1")f.reject("unsupported_schema_version","Only schema version 0.1 supported");m.package_id=f.text("package_id",true);m.package_version=f.text("package_version",true);auto entry=normalize_content_path(f.text("entry_screen",true));if(!entry.ok)return Result<PackageMetadata>::failure(entry.error);m.entry_screen=entry.value;if(f.get("theme")){auto p=normalize_content_path(f.text("theme"));if(!p.ok)return Result<PackageMetadata>::failure(p.error);m.theme=p.value;}if(f.get("frame")){auto p=normalize_content_path(f.text("frame"));if(!p.ok)return Result<PackageMetadata>::failure(p.error);m.frame=p.value;}
 // Files are read by plain path now; a legacy inventory (paths, lengths, hashes) is no longer authoritative.
 if(f.get("files"))m.warnings.push_back("package.yaml files list is ignored; files are read by path");
 const auto& required_content=f.items("required_content");
 if(required_content.size()>384)f.reject("limit_exceeded","At most 384 required content paths are supported");
 else {
  std::set<ContentPath> paths;
  for(const auto& raw:required_content){
   const auto* text=std::get_if<std::string>(&raw.data);
   auto path=normalize_content_path(text?*text:std::string{});
   if(!path.ok||!paths.insert(path.value).second)f.reject("invalid_content","Invalid or duplicate required content path");
   else m.required_content.push_back(std::move(path.value));
  }
 }
 std::set<std::string> capabilities;for(const auto& c:f.items("required_capabilities")){auto s=std::get_if<std::string>(&c.data);if(!s||s->empty()||!capabilities.insert(*s).second)f.reject("invalid_content","Invalid capability");else m.required_capabilities.push_back(*s);}
 std::set<std::string> plugins;for(const auto& p:f.items("plugins")){Fields pf(p,{"id","wasm_path","permissions","limits"});PluginDeclaration plugin;plugin.id=pf.text("id",true);auto path=normalize_content_path(pf.text("wasm_path",true));if(!path.ok)return Result<PackageMetadata>::failure(path.error);plugin.wasm_path=path.value;if(!plugins.insert(plugin.id).second)pf.reject("invalid_content","Duplicate plugin");std::set<std::string> permission_names;for(const auto& permission:pf.items("permissions",true)){auto s=std::get_if<std::string>(&permission.data);if(!s||!one_of(*s,{"scene","navigation","dialogs","state","assets","sound","machine.observe","machine.movement","machine.homing","machine.output","machine.console","machine.job","machine.connection"})||!permission_names.insert(*s).second)pf.reject("invalid_content","Invalid permission");else plugin.permissions.push_back(*s);}for(const auto& kv:pf.map("limits")){auto n=std::get_if<double>(&kv.second.data);if(!one_of(kv.first,{"max_module_bytes","max_memory_pages","max_stack_bytes","max_guest_calls","max_event_bytes","max_queue_depth","max_handles","max_asset_bytes","max_scene_nodes","execution_timeout_ms"})||!n||!safe_integer(*n)||*n<=0)pf.reject("invalid_content","Invalid plugin limit");else plugin.limits.emplace(kv.first,*n);}if(pf.error())return Result<PackageMetadata>::failure(*pf.error());m.plugins.push_back(std::move(plugin));}
 return f.result(std::move(m));}
Result<PackageMetadata> decode_package_metadata(const Bytes& b,const Limits& l){using namespace detail;auto valid=validate_limits(l);if(!valid.ok)return Result<PackageMetadata>::failure(valid.error);auto parse_limits=l;parse_limits.max_depth=std::min(parse_limits.max_depth,std::size_t{4});auto document=detail::read_yaml_document(b,parse_limits,"package.yaml");if(!document.ok)return Result<PackageMetadata>::failure(document.error);auto result=validate_metadata_document(document.value);if(!result.ok){result.error.path="package.yaml";auto at=document.value.locations.find("");if(at!=document.value.locations.end()){result.error.source_line=at->second.source_line;result.error.source_column=at->second.source_column;}}return result;}
}
