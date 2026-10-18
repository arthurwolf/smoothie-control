#include "draw.hpp"
// Authored draw vocabulary validation (components-v0.1 section 3). Mirrors packages/core/src/content/draw_decoder.ts:
// the list is only checked; the authored JSON stays the single source for evaluation.
namespace smoothie_control::detail {
namespace {
struct DrawKindFields {const char* kind;const char* fields[15];}; // nullptr-terminated
const DrawKindFields kKindFields[]={
 {"rect",{"x","y","width","height","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},{"rounded_rect",{"x","y","width","height","radius","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},
 {"line",{"points","width","color","stroke","stroke_width","opacity","dash","cap","join",nullptr}},{"polyline",{"points","width","color","stroke","stroke_width","opacity","dash","cap","join",nullptr}},
 {"polygon",{"points","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},{"triangle",{"points","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},
 {"circle",{"x","y","radius","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},{"ellipse",{"x","y","rx","ry","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},
 {"arc",{"x","y","radius","start_angle","end_angle","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},{"ring",{"x","y","radius","thickness","start_angle","end_angle","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},
 {"path",{"d","color","fill","stroke","stroke_width","opacity","dash","cap","join",nullptr}},{"text",{"x","y","text","text_role","color","fill","anchor","baseline","opacity",nullptr}},
 {"image",{"x","y","width","height","asset","opacity",nullptr}},{"gradient_rect",{"x","y","width","height","from","to","direction","opacity",nullptr}},
 {"group",{"transform","clip","draw","opacity",nullptr}},{"repeat",{"var","count","items",nullptr}}};
struct DrawKindRequired {const char* kind;const char* fields[7];}; // nullptr-terminated
const DrawKindRequired kKindRequired[]={
 {"rect",{"x","y","width","height",nullptr}},{"rounded_rect",{"x","y","width","height",nullptr}},
 {"line",{"points",nullptr}},{"polyline",{"points",nullptr}},
 {"polygon",{"points",nullptr}},{"triangle",{"points",nullptr}},
 {"circle",{"x","y","radius",nullptr}},{"ellipse",{"x","y","rx","ry",nullptr}},
 {"arc",{"x","y","radius","start_angle","end_angle",nullptr}},{"ring",{"x","y","radius","thickness",nullptr}},
 {"path",{"d",nullptr}},{"text",{"x","y","text",nullptr}},
 {"image",{"x","y","width","height","asset",nullptr}},{"gradient_rect",{"x","y","width","height","from","to",nullptr}},
 {"group",{"draw",nullptr}},{"repeat",{"count","items",nullptr}}};
const DrawKindFields* fields_of(const std::string& kind){for(const auto& e:kKindFields)if(kind==e.kind)return &e;return nullptr;}
bool has(const DrawKindFields& entry,const std::string& key){for(const char* const* f=entry.fields;*f;++f)if(key==*f)return true;return false;}
const char* const kNumericKeys[]={"x","y","width","height","radius","rx","ry","start_angle","end_angle","thickness","stroke_width","opacity","count"};
bool is_numeric_key(const std::string& k){return name_set(kNumericKeys).count(k)>0;}
bool is_color_key(const std::string& k){return k=="color"||k=="fill"||k=="stroke"||k=="from"||k=="to";}
ScError bad_error(const std::string& where,const std::string& message,const std::string& code="invalid_content"){return sc_error(code,where+": "+message);}
Result<bool> bad(const std::string& where,const std::string& message,const std::string& code="invalid_content"){return Result<bool>::failure(bad_error(where,message,code));}
Result<bool> ok(){return Result<bool>::success(true);}
Result<bool> expression(const std::string& text,const Limits& limits,const std::string& where){auto parsed=parse_binding(text.substr(1),limits,BindingScope::draw);if(parsed.ok)return ok();auto e=parsed.error;e.message=where+": "+e.message;return Result<bool>::failure(e);}
bool starts_eq(const std::string& s){return !s.empty()&&s[0]=='=';}
Result<bool> number_value(const JsonValue* value,const std::string& where,const Limits& limits){
 if(!value)return bad(where,"expected a number or an \"=\" expression");
 if(auto n=std::get_if<double>(&value->data))return std::isfinite(*n)&&std::fabs(*n)<=16777216?ok():bad(where,"number out of range");
 if(auto s=std::get_if<std::string>(&value->data))if(starts_eq(*s))return expression(*s,limits,where);
 return bad(where,"expected a number or an \"=\" expression");}
Result<bool> text_value(const JsonValue* value,const std::string& where,const Limits& limits){
 auto s=value?std::get_if<std::string>(&value->data):nullptr;if(!s||s->size()>limits.max_string_bytes)return bad(where,"expected bounded text");
 return starts_eq(*s)?expression(*s,limits,where):ok();}
Result<bool> point_list(const JsonValue* value,const std::string& kind,const std::string& where,const Limits& limits){
 std::size_t minimum=kind=="line"||kind=="polyline"?2:3;auto list=value?array(*value):nullptr;
 if(!list||list->size()<minimum||list->size()>limits.max_sequence_items||(kind=="triangle"&&list->size()!=3))return bad(where,kind=="triangle"?"triangle needs exactly 3 points":"needs "+std::to_string(minimum)+" to "+std::to_string(limits.max_sequence_items)+" points");
 for(const auto& p:*list){auto o=object(p);if(!o)return bad(where,"point must be {x,y}");for(const auto& kv:*o)if(kv.first!="x"&&kv.first!="y")return bad(where,"point must be {x,y}");for(const char* k:{"x","y"}){auto r=number_value(field(*o,k),where+"."+k,limits);if(!r.ok)return r;}}
 return ok();}
Result<bool> pair_value(const JsonValue* value,const std::string& where,const Limits& limits){
 auto list=value?array(*value):nullptr;if(!list||list->size()!=2)return bad(where,"expected [a, b]");for(const auto& v:*list){auto r=number_value(&v,where,limits);if(!r.ok)return r;}return ok();}
struct Budget {std::size_t count=0;};
bool one_of(const JsonValue* v,std::initializer_list<const char*> values){auto s=v?std::get_if<std::string>(&v->data):nullptr;if(!s)return false;for(auto x:values)if(*s==x)return true;return false;}
Result<bool> item(const JsonValue& value,const Limits& limits,Budget& budget,std::size_t depth,const std::string& where){
 std::size_t max_depth=limits.max_group_depth,max_items=limits.max_draw_primitives;
 if(++budget.count>max_items)return bad("draw","Draw item budget exceeded","limit_exceeded");
 auto o=object(value);auto kind_value=o?field(*o,"kind"):nullptr;auto kind_text=kind_value?std::get_if<std::string>(&kind_value->data):nullptr;
 if(!o||!kind_text)return bad(where,"draw item must be a mapping with kind");
 const std::string& kind=*kind_text;auto allowed=fields_of(kind);if(!allowed)return bad(where,"unknown draw kind "+kind);
 for(const auto& kv:*o)if(kv.first!="kind"&&kv.first!="if"&&!has(*allowed,kv.first))return Result<bool>::failure(sc_error("unknown_field",where+": unknown field "+kv.first));
 if(auto guard=field(*o,"if")){if(auto s=std::get_if<std::string>(&guard->data)){if(!starts_eq(*s))return bad(where+".if","if must be a boolean, a number or an \"=\" expression");auto r=expression(*s,limits,where+".if");if(!r.ok)return r;}else if(!std::holds_alternative<bool>(guard->data)&&!std::holds_alternative<double>(guard->data))return bad(where+".if","if must be a boolean, a number or an \"=\" expression");}
 for(const char* const* key_name=allowed->fields;*key_name;++key_name){const std::string key=*key_name;auto v=field(*o,key);if(!v)continue;std::string here=where+"."+key;
  if(key=="points"){auto r=point_list(v,kind,here,limits);if(!r.ok)return r;continue;}
  if(key=="dash"){auto r=pair_value(v,here,limits);if(!r.ok)return r;continue;}
  if(key=="draw"||key=="items"){auto list=array(*v);if(!list||list->size()>max_items)return bad(here,"expected a list of draw items");if(depth+1>max_depth)return bad(where,"group nesting exceeds "+std::to_string(max_depth),"limit_exceeded");for(std::size_t i=0;i<list->size();i++){auto r=item((*list)[i],limits,budget,depth+1,here+"["+std::to_string(i)+"]");if(!r.ok)return r;}continue;}
  if(key=="transform"){auto t=object(*v);if(!t)return bad(here,"transform allows translate, rotate, scale");for(const auto& kv:*t)if(kv.first!="translate"&&kv.first!="rotate"&&kv.first!="scale")return bad(here,"transform allows translate, rotate, scale");
   if(auto x=field(*t,"translate")){auto r=pair_value(x,here+".translate",limits);if(!r.ok)return r;}if(auto x=field(*t,"rotate")){auto r=number_value(x,here+".rotate",limits);if(!r.ok)return r;}
   if(auto x=field(*t,"scale")){auto r=array(*x)?pair_value(x,here+".scale",limits):number_value(x,here+".scale",limits);if(!r.ok)return r;}continue;}
  if(key=="clip"){auto c=object(*v);if(!c)return bad(here,"clip needs x y width height");for(const auto& kv:*c)if(kv.first!="x"&&kv.first!="y"&&kv.first!="width"&&kv.first!="height")return bad(here,"clip needs x y width height");for(const char* k:{"x","y","width","height"}){auto r=number_value(field(*c,k),here+"."+k,limits);if(!r.ok)return r;}continue;}
  if(key=="asset"){auto s=std::get_if<std::string>(&v->data);if(!s)return bad(here,"asset must be a content path");auto p=normalize_content_path(*s);if(!p.ok)return Result<bool>::failure(p.error);continue;}
  if(key=="cap"){if(!one_of(v,{"butt","round","square"}))return bad(here,"cap must be butt, round or square");continue;}
  if(key=="join"){if(!one_of(v,{"miter","round","bevel"}))return bad(here,"join must be miter, round or bevel");continue;}
  if(key=="anchor"){if(!one_of(v,{"start","middle","end"}))return bad(here,"anchor must be start, middle or end");continue;}
  if(key=="baseline"){if(!one_of(v,{"top","middle","bottom","alphabetic"}))return bad(here,"baseline must be top, middle, bottom or alphabetic");continue;}
  if(key=="direction"){if(!one_of(v,{"horizontal","vertical"}))return bad(here,"direction must be horizontal or vertical");continue;}
  if(key=="var"){if(!one_of(v,{"i","j","k"}))return bad(here,"var must be i, j or k");continue;}
  if(key=="text_role"){auto s=std::get_if<std::string>(&v->data);if(!s||s->empty())return bad(here,"text_role must be a name");continue;}
  if(key=="d"){auto r=text_value(v,here,limits);if(!r.ok)return r;auto s=std::get_if<std::string>(&v->data);if(s&&!starts_eq(*s)){auto flat=flatten_path(*s,limits.max_path_segments,limits.max_flattened_points);if(!flat.ok)return Result<bool>::failure(sc_error(flat.code,here+": "+flat.message+" at offset "+std::to_string(flat.offset)));}continue;}
  if(is_color_key(key)||key=="text"){auto r=text_value(v,here,limits);if(!r.ok)return r;continue;}
  if(key=="count"){if(auto n=std::get_if<double>(&v->data)){if(std::floor(*n)!=*n||*n<0||*n>double(limits.max_repeat_count))return bad(here,"repeat count must be an integer 0.."+std::to_string(limits.max_repeat_count),"limit_exceeded");}}
  if(is_numeric_key(key)){auto r=number_value(v,here,limits);if(!r.ok)return r;continue;}
 }
 for(const auto& e:kKindRequired)if(kind==e.kind)for(const char* const* k=e.fields;*k;++k)if(!field(*o,*k))return bad(where,kind+" requires "+*k);
 return ok();}
}
Result<bool> validate_draw_list(const JsonValue& value,const Limits& limits,const std::string& where){
 auto list=array(value);if(!list)return bad(where,"must be a list");
 if(list->size()>limits.max_draw_primitives)return bad("draw","Draw primitive budget exceeded","limit_exceeded");
 Budget budget;for(std::size_t i=0;i<list->size();i++){auto r=item((*list)[i],limits,budget,0,where+"["+std::to_string(i)+"]");if(!r.ok)return r;}
 return ok();}
}
