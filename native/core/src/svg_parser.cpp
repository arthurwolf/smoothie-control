#include "draw.hpp"
#include <charconv>
#include <cstring>
#include <cctype>
// Bounded SVG subset (components-v0.1 section 3.1) converted to the authored draw vocabulary.
// Mirrors packages/core/src/content/svg_parser.ts. No exceptions: every step reports through `fail_` and an empty optional.
namespace smoothie_control::detail {
namespace {
struct Element {std::string name;std::vector<std::pair<std::string,std::string>> attrs;std::vector<Element> children;std::string text;std::size_t offset=0;
 const std::string* get(const std::string& key) const{for(const auto& a:attrs)if(a.first==key)return &a.second;return nullptr;}};
bool is_ws(char c){return c==' '||c=='\t'||c=='\n'||c=='\r';}
bool is_js_space(char c){return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f';}
bool is_digit(char c){return c>='0'&&c<='9';}
bool is_alpha(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z');}
bool name_char(char c){return is_alpha(c)||is_digit(c)||c=='_'||c=='.'||c==':'||c=='-';}
bool valid_name(const std::string& s){if(s.empty())return false;if(!(is_alpha(s[0])||s[0]=='_'))return false;for(char c:s)if(!name_char(c))return false;return true;}
std::string trim(const std::string& s){std::size_t a=0,b=s.size();while(a<b&&is_js_space(s[a]))a++;while(b>a&&is_js_space(s[b-1]))b--;return s.substr(a,b-a);}
void put_utf8(std::string& out,unsigned code){if(code<0x80)out+=char(code);else if(code<0x800){out+=char(0xC0|(code>>6));out+=char(0x80|(code&63));}else if(code<0x10000){out+=char(0xE0|(code>>12));out+=char(0x80|((code>>6)&63));out+=char(0x80|(code&63));}else{out+=char(0xF0|(code>>18));out+=char(0x80|((code>>12)&63));out+=char(0x80|((code>>6)&63));out+=char(0x80|(code&63));}}
struct RejectedElement {const char* name;const char* reason;};
const RejectedElement kRejected[]={
 {"image","images are not supported"},{"use","use/external references are not supported"},{"defs","defs are not supported"},
 {"style","CSS is not supported"},{"script","scripts are not supported"},{"foreignObject","foreignObject is not supported"},
 {"mask","masks are not supported"},{"clipPath","clipPath is not supported (use a group clip in a canvas)"},{"linearGradient","gradients are not supported (use gradient_rect)"},
 {"radialGradient","gradients are not supported (use gradient_rect)"},{"pattern","patterns are not supported"},{"symbol","symbols are not supported"},
 {"marker","markers are not supported"},{"filter","filters are not supported"},{"tspan","tspan is not supported"},
 {"a","links are not supported"},{"switch","switch is not supported"},{"animate","animation is not supported"},
 {"set","animation is not supported"},{"animateTransform","animation is not supported"}};
const char* const kIgnoredAttributes[]={"id","class","xmlns","version","xml:space","stroke-miterlimit","clip-rule","role","focusable","data-name"};
const NameSet ignored_attributes_set=name_set(kIgnoredAttributes);
struct ShapeAttributes {const char* element;const char* attributes[7];}; // nullptr-terminated
const ShapeAttributes kShapeAttributes[]={
 {"rect",{"x","y","width","height","rx","ry",nullptr}},{"circle",{"cx","cy","r",nullptr}},{"ellipse",{"cx","cy","rx","ry",nullptr}},
 {"line",{"x1","y1","x2","y2",nullptr}},{"polyline",{"points",nullptr}},{"polygon",{"points",nullptr}},
 {"path",{"d",nullptr}},{"text",{"x","y",nullptr}},{"g",{nullptr}},
 {"svg",{"viewBox","width","height","preserveAspectRatio",nullptr}},{"title",{nullptr}},{"desc",{nullptr}}};
const ShapeAttributes* shape_attributes_of(const std::string& element){for(const auto& entry:kShapeAttributes)if(element==entry.element)return &entry;return nullptr;}
const char* const kStyleAttributes[]={"fill","stroke","stroke-width","fill-opacity","stroke-opacity","stroke-linecap","stroke-linejoin","stroke-dasharray","opacity","transform","text-anchor","data-role","fill-rule"};
const NameSet style_attributes_set=name_set(kStyleAttributes);
struct Style {std::string fill="current",stroke="none";double stroke_width=1,fill_opacity=1,stroke_opacity=1;std::string cap="butt",join="miter";std::optional<std::array<double,2>> dash;std::optional<std::string> role,anchor;};
struct Stage {std::optional<std::array<double,2>> translate;std::optional<double> rotate;std::optional<std::array<double,2>> scale;};
double clean_number(double v){return std::floor(v*1e9+0.5)/1e9;}
JsonValue num(double v){return JsonValue(v);}
class Converter {
public:
 const Limits& limits;std::string code,message;std::size_t offset=0;bool failed=false;
 explicit Converter(const Limits& l):limits(l){}
 bool reject(std::size_t at,const std::string& text,const std::string& c="invalid_content"){if(!failed){failed=true;code=c;message=text;offset=at;}return false;}
 // Replaces entities; two passes exactly like the TypeScript regular expressions (the second pass sees the first pass output).
 std::optional<std::string> entities(const std::string& text,std::size_t at){
  if(text.find('&')==std::string::npos)return text;
  std::string first;
  for(std::size_t i=0;i<text.size();){
   if(text[i]!='&'){first+=text[i++];continue;}
   std::size_t j=i+1;std::string name;bool matched=false;
   if(j+1<text.size()&&text[j]=='#'&&text[j+1]=='x'){std::size_t k=j+2,digits=0;while(k<text.size()&&digits<6&&std::isxdigit((unsigned char)text[k])){k++;digits++;}if(digits>=1&&k<text.size()&&text[k]==';'){name=text.substr(j,k-j);j=k+1;matched=true;}}
   if(!matched&&j<text.size()&&text[j]=='#'){std::size_t k=j+1,digits=0;while(k<text.size()&&digits<7&&is_digit(text[k])){k++;digits++;}if(digits>=1&&k<text.size()&&text[k]==';'){name=text.substr(j,k-j);j=k+1;matched=true;}}
   if(!matched){std::size_t k=j;while(k<text.size()&&is_alpha(text[k]))k++;if(k>j&&k<text.size()&&text[k]==';'){name=text.substr(j,k-j);j=k+1;matched=true;}}
   if(!matched){first+=text[i++];continue;}
   std::string whole=text.substr(i,j-i);
   if(name=="amp")first+='&';else if(name=="lt")first+='<';else if(name=="gt")first+='>';else if(name=="quot")first+='"';else if(name=="apos")first+='\'';
   else if(name[0]=='#'){unsigned long code_point=name.size()>1&&name[1]=='x'?std::stoul(name.substr(2),nullptr,16):std::stoul(name.substr(1),nullptr,10);if(code_point>0&&code_point<=0x10ffff&&!(code_point>=0xd800&&code_point<=0xdfff)&&code_point!=0xfffe&&code_point!=0xffff)put_utf8(first,unsigned(code_point));else{reject(at,"Unsupported entity "+whole);return std::nullopt;}}
   else{reject(at,"Unsupported entity "+whole);return std::nullopt;}
   i=j;}
  for(std::size_t i=0;i<first.size();i++)if(first[i]=='&'&&!(i+1<first.size()&&(is_alpha(first[i+1])||first[i+1]=='#'))){reject(at,"Stray ampersand");return std::nullopt;}
  return first;}
 std::optional<Element> tokenize(const std::string& markup,std::size_t max_elements){
  std::size_t i=0;const std::size_t n=markup.size();std::optional<Element> root;std::vector<Element*> stack;std::size_t count=0;
  // Elements are owned by their parents; the stack holds stable pointers (children vectors are reserved before pointers are taken).
  if(n>=3&&(unsigned char)markup[0]==0xEF&&(unsigned char)markup[1]==0xBB&&(unsigned char)markup[2]==0xBF)i=3;
  while(i<n){
   if(markup[i]!='<'){
    std::size_t end=markup.find('<',i);std::size_t stop=end==std::string::npos?n:end;std::string raw=markup.substr(i,stop-i);Element* top=stack.empty()?nullptr:stack.back();
    if(!trim(raw).empty()){if(!top){reject(i,"Text outside the root element");return std::nullopt;}if(top->name!="text"&&top->name!="title"&&top->name!="desc"){reject(i,"Text is only allowed inside <text> (found in <"+top->name+">)");return std::nullopt;}auto e=entities(raw,i);if(!e)return std::nullopt;top->text+=*e;}
    else if(top&&top->name=="text")top->text+=" ";
    i=stop;continue;}
   if(markup.compare(i,4,"<!--")==0){std::size_t end=markup.find("-->",i+4);if(end==std::string::npos){reject(i,"Unterminated comment");return std::nullopt;}i=end+3;continue;}
   if(markup.compare(i,2,"<?")==0){if(!stack.empty()||root){reject(i,"Processing instructions are only allowed before the root element");return std::nullopt;}std::size_t end=markup.find("?>",i+2);if(end==std::string::npos){reject(i,"Unterminated processing instruction");return std::nullopt;}i=end+2;continue;}
   if(markup.compare(i,9,"<![CDATA[")==0){reject(i,"CDATA is not supported");return std::nullopt;}
   if(markup.compare(i,2,"<!")==0){reject(i,"DOCTYPE and entity declarations are not supported");return std::nullopt;}
   if(markup.compare(i,2,"</")==0){
    std::size_t end=markup.find('>',i);if(end==std::string::npos){reject(i,"Unterminated end tag");return std::nullopt;}std::string name=trim(markup.substr(i+2,end-i-2));
    if(stack.empty()||stack.back()->name!=name){reject(i,"Mismatched end tag </"+name+">");return std::nullopt;}stack.pop_back();i=end+1;continue;}
   std::size_t start=i;i++;std::size_t ns=i;while(i<n&&name_char(markup[i]))i++;std::string name=markup.substr(ns,i-ns);
   if(!valid_name(name)){reject(start,"Invalid element name");return std::nullopt;}
   if(name.find(':')!=std::string::npos){reject(start,"Namespaced element <"+name+"> is not supported");return std::nullopt;}
   if(++count>max_elements){reject(start,"Too many elements","limit_exceeded");return std::nullopt;}
   Element element;element.name=name;element.offset=start;bool self_closed=false;
   for(;;){
    while(i<n&&is_ws(markup[i]))i++;
    if(i>=n){reject(start,"Unterminated start tag");return std::nullopt;}
    if(markup[i]=='>'){i++;break;}
    if(markup[i]=='/'&&i+1<n&&markup[i+1]=='>'){i+=2;self_closed=true;break;}
    std::size_t as=i;while(i<n&&name_char(markup[i]))i++;std::string attr=markup.substr(as,i-as);if(attr.empty()||!valid_name(attr)){reject(as,"Invalid attribute name");return std::nullopt;}
    while(i<n&&is_ws(markup[i]))i++;
    if(i>=n||markup[i]!='='){reject(as,"Attribute "+attr+" needs a value");return std::nullopt;}i++;
    while(i<n&&is_ws(markup[i]))i++;
    char quote=i<n?markup[i]:'\0';if(quote!='"'&&quote!='\''){reject(i,"Attribute "+attr+" value must be quoted");return std::nullopt;}std::size_t vend=markup.find(quote,i+1);if(vend==std::string::npos){reject(i,"Unterminated attribute value");return std::nullopt;}
    std::string value=markup.substr(i+1,vend-i-1);if(value.find('<')!=std::string::npos){reject(i,"'<' is not allowed in attribute values");return std::nullopt;}
    if(element.get(attr)){reject(as,"Duplicate attribute "+attr);return std::nullopt;}auto e=entities(value,i);if(!e)return std::nullopt;element.attrs.emplace_back(attr,*e);i=vend+1;}
   Element* placed=nullptr;
   if(!stack.empty()){stack.back()->children.push_back(std::move(element));placed=&stack.back()->children.back();}
   else{if(root){reject(start,"Only one root element is allowed");return std::nullopt;}root=std::move(element);placed=&*root;}
   if(!self_closed){if(stack.size()+1>32){reject(start,"Element nesting is too deep","limit_exceeded");return std::nullopt;}stack.push_back(placed);}
  }
  if(!stack.empty()){reject(i,"Unclosed element <"+stack.back()->name+">");return std::nullopt;}
  if(!root){reject(i,"No root element");return std::nullopt;}
  return root;}
 std::optional<double> number(const std::string* text,const Element& e,const std::string& what,std::optional<double> fallback=std::nullopt){
  if(!text){if(!fallback){reject(e.offset,"<"+e.name+"> needs "+what);return std::nullopt;}return fallback;}
  const std::string& s=*text;std::size_t a=0,b=s.size();while(a<b&&is_js_space(s[a]))a++;while(b>a&&is_js_space(s[b-1]))b--;
  std::size_t p=a;if(p<b&&(s[p]=='+'||s[p]=='-'))p++;std::size_t q=p,d=0;while(q<b&&is_digit(s[q])){q++;d++;}
  bool ok=false;if(d>0){ok=true;if(q<b&&s[q]=='.'){q++;while(q<b&&is_digit(s[q]))q++;}}else if(q<b&&s[q]=='.'){std::size_t r=q+1,f=0;while(r<b&&is_digit(s[r])){r++;f++;}if(f){ok=true;q=r;}}
  if(ok&&q<b&&(s[q]=='e'||s[q]=='E')){std::size_t r=q+1;if(r<b&&(s[r]=='+'||s[r]=='-'))r++;std::size_t x=0;while(r<b&&is_digit(s[r])){r++;x++;}if(x)q=r;}
  std::size_t mantissa_end=q;if(ok&&q+2<=b&&s[q]=='p'&&s[q+1]=='x')q+=2;
  if(!ok||q!=b){reject(e.offset,"<"+e.name+"> "+what+" must be a plain number (units other than px are not supported): "+s.substr(0,24));return std::nullopt;}
  std::string literal=s.substr(a,mantissa_end-a);if(!literal.empty()&&literal[0]=='+')literal.erase(0,1);double v=0;auto r=std::from_chars(literal.data(),literal.data()+literal.size(),v);
  if(r.ec!=std::errc()||!std::isfinite(v)||std::fabs(v)>16777216){reject(e.offset,"<"+e.name+"> "+what+" is out of range");return std::nullopt;}return v;}
 std::optional<std::vector<double>> numbers(const std::string& text,const Element& e,const std::string& what,std::size_t limit){
  std::vector<std::string> parts;std::string current;std::string t=trim(text);for(char c:t){if(is_js_space(c)||c==','){if(!current.empty()){parts.push_back(current);current.clear();}}else current+=c;}if(!current.empty())parts.push_back(current);
  if(parts.size()>limit){reject(e.offset,"<"+e.name+"> "+what+" has too many values","limit_exceeded");return std::nullopt;}
  std::vector<double> out;for(const auto& part:parts){auto v=number(&part,e,what);if(!v)return std::nullopt;out.push_back(*v);}return out;}
 std::optional<std::string> color(const std::string& text,const Element& e,const std::string& what){
  std::string t=trim(text);if(t=="none")return std::string("none");if(t=="currentColor")return std::string("current");
  if(t.rfind("token:",0)==0){std::string name=t.substr(6);bool ok=!name.empty()&&name[0]>='a'&&name[0]<='z';for(char c:name)if(!((c>='a'&&c<='z')||is_digit(c)||c=='_'))ok=false;if(!ok){reject(e.offset,"<"+e.name+"> "+what+" has an invalid theme token");return std::nullopt;}return name;}
  if(!t.empty()&&t[0]=='#'&&(t.size()==4||t.size()==7||t.size()==9)){bool hex=true;for(std::size_t i=1;i<t.size();i++)if(!std::isxdigit((unsigned char)t[i]))hex=false;if(hex){std::string h=t.substr(1);for(auto& c:h)if(c>='A'&&c<='F')c=char(c-'A'+'a');if(h.size()==3)return std::string("#")+h[0]+h[0]+h[1]+h[1]+h[2]+h[2];return "#"+h;}}
  reject(e.offset,"<"+e.name+"> "+what+" \""+t.substr(0,24)+"\" is not supported (use #rgb, #rrggbb, none, currentColor or token:name)");return std::nullopt;}
 // Returns outer nullopt on failure; inner nullopt when absent.
 bool unit_interval(const std::string* text,const Element& e,const std::string& what,std::optional<double>& out){
  out.reset();if(!text)return true;auto v=number(text,e,what);if(!v)return false;if(*v<0||*v>1)return reject(e.offset,"<"+e.name+"> "+what+" must be between 0 and 1");out=*v;return true;}
 bool inherit(Style& s,const Element& e){
  if(auto v=e.get("fill")){auto c=color(*v,e,"fill");if(!c)return false;s.fill=*c;}
  if(auto v=e.get("stroke")){auto c=color(*v,e,"stroke");if(!c)return false;s.stroke=*c;}
  if(auto v=e.get("stroke-width")){auto w=number(v,e,"stroke-width");if(!w)return false;if(*w<0)return reject(e.offset,"<"+e.name+"> stroke-width must not be negative");s.stroke_width=*w;}
  std::optional<double> o;if(!unit_interval(e.get("fill-opacity"),e,"fill-opacity",o))return false;if(o)s.fill_opacity=*o;
  if(!unit_interval(e.get("stroke-opacity"),e,"stroke-opacity",o))return false;
  if(o)s.stroke_opacity=*o;
  if(auto v=e.get("stroke-linecap")){if(*v!="butt"&&*v!="round"&&*v!="square")return reject(e.offset,"<"+e.name+"> stroke-linecap "+*v+" is not supported");s.cap=*v;}
  if(auto v=e.get("stroke-linejoin")){if(*v!="miter"&&*v!="round"&&*v!="bevel")return reject(e.offset,"<"+e.name+"> stroke-linejoin "+*v+" is not supported");s.join=*v;}
  if(auto v=e.get("stroke-dasharray")){std::string t=trim(*v);if(t=="none")s.dash.reset();else{auto d=numbers(t,e,"stroke-dasharray",4);if(!d)return false;if(d->size()==1)s.dash=std::array<double,2>{(*d)[0],(*d)[0]};else if(d->size()==2)s.dash=std::array<double,2>{(*d)[0],(*d)[1]};else return reject(e.offset,"<"+e.name+"> stroke-dasharray supports one or two values");if((*s.dash)[0]<=0||(*s.dash)[1]<0)s.dash.reset();}}
  if(auto v=e.get("text-anchor")){if(*v!="start"&&*v!="middle"&&*v!="end")return reject(e.offset,"<"+e.name+"> text-anchor "+*v+" is not supported");s.anchor=*v;}
  if(auto v=e.get("data-role"))s.role=*v;
  if(auto v=e.get("fill-rule"))if(*v!="nonzero")return reject(e.offset,"<"+e.name+"> fill-rule evenodd is not supported");
  return true;}
 bool check_attributes(const Element& e){
  const ShapeAttributes* shape=shape_attributes_of(e.name);NameSet allowed;if(shape){std::size_t n=0;while(shape->attributes[n])n++;allowed=NameSet{shape->attributes,n};}
  for(const auto& kv:e.attrs){const std::string& key=kv.first;
   if(allowed.count(key)||style_attributes_set.count(key)||ignored_attributes_set.count(key)||key.rfind("aria-",0)==0)continue;
   if(key=="style")return reject(e.offset,"The style attribute (CSS) is not supported; use presentation attributes");
   if(key.rfind("xlink:",0)==0||key=="href"||key.rfind("xmlns:",0)==0)return reject(e.offset,"External reference attribute "+key+" is not supported");
   return reject(e.offset,"Attribute "+key+" on <"+e.name+"> is not supported");}
  return true;}
 std::optional<std::vector<Stage>> transform_stages(const std::string& text,const Element& e){
  std::vector<Stage> stages;Stage current;int last=-1;
  auto has_any=[&](const Stage& s){return s.translate||s.rotate||s.scale;};
  auto flush=[&]{if(has_any(current))stages.push_back(current);current=Stage();last=-1;};
  auto put=[&](int order,const Stage& patch){if(order<=last)flush();if(patch.translate)current.translate=patch.translate;if(patch.rotate)current.rotate=patch.rotate;if(patch.scale)current.scale=patch.scale;last=order;};
  std::size_t position=0;
  while(position<text.size()){
   std::size_t p=position;while(p<text.size()&&is_js_space(text[p]))p++;
   std::string fn;for(const char* word:{"translate","scale","rotate","matrix"}){std::size_t len=std::strlen(word);if(text.compare(p,len,word)==0){fn=word;p+=len;break;}}
   bool matched=false;std::string body;
   if(!fn.empty()){while(p<text.size()&&is_js_space(text[p]))p++;if(p<text.size()&&text[p]=='('){std::size_t q=p+1;while(q<text.size()&&text[q]!='('&&text[q]!=')')q++;if(q<text.size()&&text[q]==')'){body=text.substr(p+1,q-p-1);p=q+1;while(p<text.size()&&is_js_space(text[p]))p++;if(p<text.size()&&text[p]==',')p++;matched=true;}}}
   if(!matched){if(trim(text.substr(position)).empty())break;reject(e.offset,"<"+e.name+"> transform \""+text.substr(0,32)+"\" is not supported (translate, scale, rotate, matrix only)");return std::nullopt;}
   position=p;auto vv=numbers(body,e,"transform",6);if(!vv)return std::nullopt;const auto& v=*vv;
   if(fn=="translate"){if(v.size()<1||v.size()>2){reject(e.offset,"<"+e.name+"> translate needs 1 or 2 numbers");return std::nullopt;}Stage s;s.translate=std::array<double,2>{v[0],v.size()>1?v[1]:0};put(0,s);}
   else if(fn=="scale"){if(v.size()<1||v.size()>2){reject(e.offset,"<"+e.name+"> scale needs 1 or 2 numbers");return std::nullopt;}Stage s;s.scale=std::array<double,2>{v[0],v.size()>1?v[1]:v[0]};put(2,s);}
   else if(fn=="rotate"){
    if(v.size()==1){Stage s;s.rotate=v[0];put(1,s);}
    else if(v.size()==3){Stage t;t.translate=std::array<double,2>{v[1],v[2]};put(0,t);Stage r;r.rotate=v[0];put(1,r);flush();Stage u;u.translate=std::array<double,2>{-v[1],-v[2]};put(0,u);}
    else{reject(e.offset,"<"+e.name+"> rotate needs 1 or 3 numbers");return std::nullopt;}
   }else{
    if(v.size()!=6){reject(e.offset,"<"+e.name+"> matrix needs 6 numbers");return std::nullopt;}
    double a=v[0],b=v[1],c=v[2],d=v[3],tx=v[4],ty=v[5];double sx=std::sqrt(a*a+b*b),det=a*d-b*c;
    if(sx==0||std::fabs(a*c+b*d)>1e-6*(sx*sx)||det<=0){reject(e.offset,"<"+e.name+"> matrix with skew, reflection or zero scale is not supported");return std::nullopt;}
    double sy=det/sx,rot=atan2_degrees(b,a);Stage t;t.translate=std::array<double,2>{tx,ty};put(0,t);if(rot!=0){Stage r;r.rotate=rot;put(1,r);}if(sx!=1||sy!=1){Stage s;s.scale=std::array<double,2>{sx,sy};put(2,s);}
   }
  }
  flush();return stages;}
 std::optional<Array> wrap(Array items,const std::string* transform,double opacity,const Element& e){
  Array out=std::move(items);
  if(opacity<1&&!out.empty()){Array inner=std::move(out);out=Array{};out.emplace_back(Object{{"kind","group"},{"opacity",num(opacity)},{"draw",JsonValue(std::move(inner))}});}
  if(transform){auto stages=transform_stages(*transform,e);if(!stages)return std::nullopt;
   for(std::size_t k=stages->size();k-->0;){const Stage& st=(*stages)[k];Object tr;
    if(st.translate)tr["translate"]=Array{num(clean_number((*st.translate)[0])),num(clean_number((*st.translate)[1]))};
    if(st.rotate)tr["rotate"]=num(clean_number(*st.rotate));
    if(st.scale)tr["scale"]=Array{num((*st.scale)[0]),num((*st.scale)[1])};
    Array inner=std::move(out);out=Array{};out.emplace_back(Object{{"kind","group"},{"transform",JsonValue(std::move(tr))},{"draw",JsonValue(std::move(inner))}});}}
  return out;}
 static JsonValue make(const std::string& kind,const Object& geometry,const Object& extra){Object o=geometry;o["kind"]=kind;for(const auto& kv:extra)o[kv.first]=kv.second;return JsonValue(std::move(o));}
 static Object stroke_fields(const Style& s){Object o{{"stroke",s.stroke},{"stroke_width",num(s.stroke_width)}};if(s.dash)o["dash"]=Array{num((*s.dash)[0]),num((*s.dash)[1])};if(s.cap!="butt")o["cap"]=s.cap;if(s.join!="miter")o["join"]=s.join;return o;}
 static Array paint(const Style& s,const Object& geometry,const std::string& kind,bool fillable,bool stroke_only=false){
  Array out;bool fill_visible=fillable&&!stroke_only&&s.fill!="none"&&s.fill_opacity>0,stroke_visible=s.stroke!="none"&&s.stroke_width>0&&s.stroke_opacity>0;
  Object strokes=stroke_fields(s);
  if(stroke_only){if(stroke_visible){Object extra=strokes;if(s.stroke_opacity<1)extra["opacity"]=num(s.stroke_opacity);out.push_back(make(kind,geometry,extra));}return out;}
  if(fill_visible&&stroke_visible&&s.fill_opacity!=s.stroke_opacity){Object a{{"fill",s.fill},{"stroke","none"}};if(s.fill_opacity<1)a["opacity"]=num(s.fill_opacity);out.push_back(make(kind,geometry,a));Object b=strokes;b["fill"]="none";if(s.stroke_opacity<1)b["opacity"]=num(s.stroke_opacity);out.push_back(make(kind,geometry,b));return out;}
  if(fill_visible||stroke_visible){double opacity=fill_visible?s.fill_opacity:s.stroke_opacity;Object extra{{"fill",fill_visible?s.fill:std::string("none")}};if(stroke_visible)for(const auto& kv:strokes)extra[kv.first]=kv.second;else extra["stroke"]="none";if(opacity<1)extra["opacity"]=num(opacity);out.push_back(make(kind,geometry,extra));}
  return out;}
 std::optional<Array> points(const Element& e,std::size_t min,std::size_t limit){
  auto text=e.get("points");std::string value=text?*text:std::string();auto v=numbers(value,e,"points",limit*2);if(!v)return std::nullopt;
  if(v->size()%2!=0||v->size()/2<min){reject(e.offset,"<"+e.name+"> points needs at least "+std::to_string(min)+" coordinate pairs");return std::nullopt;}
  Array out;for(std::size_t k=0;k<v->size();k+=2)out.emplace_back(Object{{"x",num((*v)[k])},{"y",num((*v)[k+1])}});return out;}
 std::optional<Array> convert(const Element& e,const Style& parent,std::size_t limit){
  if(!check_attributes(e))return std::nullopt;
  for(const auto& bad:kRejected)if(e.name==bad.name){reject(e.offset,"<"+e.name+"> "+bad.reason);return std::nullopt;}
  if(!shape_attributes_of(e.name)){reject(e.offset,"Element <"+e.name+"> is not supported");return std::nullopt;}
  if(e.name=="title"||e.name=="desc")return Array{};
  Style s=parent;if(!inherit(s,e))return std::nullopt;
  std::optional<double> opacity_value;if(!unit_interval(e.get("opacity"),e,"opacity",opacity_value))return std::nullopt;double opacity=opacity_value.value_or(1);
  Array items;
  auto n=[&](const char* key,std::optional<double> fallback=std::nullopt)->std::optional<double>{return number(e.get(key),e,key,fallback);};
  if(e.name=="g"){for(const auto& child:e.children){auto c=convert(child,s,limit);if(!c)return std::nullopt;for(auto& item:*c)items.push_back(std::move(item));}}
  else if(e.name=="svg"){reject(e.offset,"Nested <svg> is not supported");return std::nullopt;}
  else if(e.name=="rect"){auto w=n("width"),h=n("height");if(!w||!h)return std::nullopt;if(*w<0||*h<0){reject(e.offset,"<rect> width and height must not be negative");return std::nullopt;}
   double rx=0,ry=0;if(e.get("rx")){auto v=n("rx");if(!v)return std::nullopt;rx=*v;}else if(e.get("ry")){auto v=n("ry");if(!v)return std::nullopt;rx=*v;}
   if(e.get("ry")){auto v=n("ry");if(!v)return std::nullopt;ry=*v;}else ry=rx;
   double radius=std::min(rx,ry);auto x=n("x",0.0),y=n("y",0.0);if(!x||!y)return std::nullopt;
   Object g{{"x",num(*x)},{"y",num(*y)},{"width",num(*w)},{"height",num(*h)}};if(radius>0)g["radius"]=num(radius);items=paint(s,g,radius>0?"rounded_rect":"rect",true);}
  else if(e.name=="circle"){auto r=n("r");if(!r)return std::nullopt;if(*r<0){reject(e.offset,"<circle> r must not be negative");return std::nullopt;}auto cx=n("cx",0.0),cy=n("cy",0.0);if(!cx||!cy)return std::nullopt;items=paint(s,Object{{"x",num(*cx)},{"y",num(*cy)},{"radius",num(*r)}},"circle",true);}
  else if(e.name=="ellipse"){auto rx=n("rx"),ry=n("ry");if(!rx||!ry)return std::nullopt;if(*rx<0||*ry<0){reject(e.offset,"<ellipse> radii must not be negative");return std::nullopt;}auto cx=n("cx",0.0),cy=n("cy",0.0);if(!cx||!cy)return std::nullopt;items=paint(s,Object{{"x",num(*cx)},{"y",num(*cy)},{"rx",num(*rx)},{"ry",num(*ry)}},"ellipse",true);}
  else if(e.name=="line"){auto x1=n("x1",0.0),y1=n("y1",0.0),x2=n("x2",0.0),y2=n("y2",0.0);if(!x1||!y1||!x2||!y2)return std::nullopt;items=paint(s,Object{{"points",Array{Object{{"x",num(*x1)},{"y",num(*y1)}},Object{{"x",num(*x2)},{"y",num(*y2)}}}}},"line",false,true);}
  else if(e.name=="polyline"){auto pts=points(e,2,limit);if(!pts)return std::nullopt;
   if(s.fill!="none"&&s.fill_opacity>0&&pts->size()>=3){for(auto& item:paint(s,Object{{"points",JsonValue(*pts)}},"polygon",true)){auto o=std::get<Object>(item.data);o["stroke"]="none";auto f=o.find("fill");if(f!=o.end()&&std::get_if<std::string>(&f->second.data)&&std::get<std::string>(f->second.data)=="none")continue;items.emplace_back(std::move(o));}}
   for(auto& item:paint(s,Object{{"points",JsonValue(*pts)}},"polyline",false,true))items.push_back(std::move(item));}
  else if(e.name=="polygon"){auto pts=points(e,3,limit);if(!pts)return std::nullopt;items=paint(s,Object{{"points",JsonValue(*pts)}},"polygon",true);}
  else if(e.name=="path"){auto d=e.get("d");if(!d||trim(*d).empty()){reject(e.offset,"<path> needs d");return std::nullopt;}items=paint(s,Object{{"d",*d}},"path",true);}
  else if(e.name=="text"){
   if(!e.children.empty()){reject(e.offset,"<text> children (tspan) are not supported");return std::nullopt;}
   std::string content;bool pending=false;for(char c:e.text){if(is_js_space(c))pending=true;else{if(pending&&!content.empty())content+=' ';else if(pending)content+=' ';pending=false;content+=c;}}if(pending)content+=' ';content=trim(content);
   if(content.empty())return Array{};
   if(content[0]=='='){reject(e.offset,"<text> content must not start with \"=\" (reserved for expressions)");return std::nullopt;}
   if(s.fill!="none"&&s.fill_opacity>0){auto x=n("x",0.0),y=n("y",0.0);if(!x||!y)return std::nullopt;Object o{{"kind","text"},{"x",num(*x)},{"y",num(*y)},{"text",content},{"fill",s.fill},{"anchor",s.anchor.value_or("start")},{"baseline","alphabetic"}};if(s.role)o["text_role"]=*s.role;if(s.fill_opacity<1)o["opacity"]=num(s.fill_opacity);items.emplace_back(std::move(o));}}
  return wrap(std::move(items),e.get("transform"),opacity,e);}
};
}
SvgResult parse_svg(const std::string& markup,const Limits& limits){
 SvgResult result;Converter c(limits);
 auto locate=[&](std::size_t offset){std::size_t line=1,column=1;for(std::size_t k=0;k<offset&&k<markup.size();k++){unsigned char ch=(unsigned char)markup[k];if(ch=='\n'){line++;column=1;}else if((ch&0xC0)!=0x80)column+=ch>=0xF0?2:1;}return std::pair<std::size_t,std::size_t>{line,column};};
 auto finish=[&]{auto at=locate(c.offset);result.ok=false;result.error=SvgFailure{c.code,c.message,at.first,at.second};return result;};
 if(markup.size()>limits.max_svg_bytes){result.error=SvgFailure{"limit_exceeded","SVG markup exceeds "+std::to_string(limits.max_svg_bytes)+" bytes",1,1};return result;}
 auto root=c.tokenize(markup,limits.max_draw_primitives);if(!root)return finish();
 if(root->name!="svg"){c.reject(root->offset,"Root element must be <svg>, found <"+root->name+">");return finish();}
 if(!c.check_attributes(*root))return finish();
 std::array<double,4> view_box{};
 if(auto vb=root->get("viewBox")){auto v=c.numbers(*vb,*root,"viewBox",4);if(!v)return finish();if(v->size()!=4||(*v)[2]<=0||(*v)[3]<=0){c.reject(root->offset,"viewBox needs 4 numbers with positive width and height");return finish();}for(int i=0;i<4;i++)view_box[i]=(*v)[i];}
 else{auto w=c.number(root->get("width"),*root,"width"),h=w?c.number(root->get("height"),*root,"height"):std::nullopt;if(!w||!h)return finish();if(*w<=0||*h<=0){c.reject(root->offset,"svg width and height must be positive");return finish();}view_box={0,0,*w,*h};}
 std::string fit="meet";
 if(auto par=root->get("preserveAspectRatio")){std::string p=trim(*par);
  if(p=="none")fit="stretch";
  else{bool aligned=false;std::string rest;if(p.size()>=8&&p[0]=='x'&&(p.compare(1,3,"Min")==0||p.compare(1,3,"Mid")==0||p.compare(1,3,"Max")==0)&&p[4]=='Y'&&(p.compare(5,3,"Min")==0||p.compare(5,3,"Mid")==0||p.compare(5,3,"Max")==0)){aligned=true;rest=p.substr(8);}
   if(aligned){bool good=rest.empty();if(!good){std::size_t i=0;while(i<rest.size()&&is_js_space(rest[i]))i++;std::string word=rest.substr(i);good=i>0&&(word=="meet"||word=="slice");}aligned=good;}
   if(!aligned){c.reject(root->offset,"Unsupported preserveAspectRatio");return finish();}
   if(p.rfind("xMidYMid",0)!=0){c.reject(root->offset,"Only xMidYMid alignment is supported");return finish();}
   fit=p.size()>=5&&p.compare(p.size()-5,5,"slice")==0?"slice":"meet";}}
 Style style;if(!c.inherit(style,*root))return finish();
 if(!trim(root->text).empty()){c.reject(root->offset,"Text is only allowed inside <text>");return finish();}
 Array items;for(const auto& child:root->children){auto converted=c.convert(child,style,limits.max_sequence_items);if(!converted)return finish();for(auto& item:*converted)items.push_back(std::move(item));}
 std::optional<double> opacity;if(!c.unit_interval(root->get("opacity"),*root,"opacity",opacity))return finish();
 auto wrapped=c.wrap(std::move(items),root->get("transform"),opacity.value_or(1),*root);if(!wrapped)return finish();
 result.ok=true;result.value.items=JsonValue(std::move(*wrapped));result.value.view_box=view_box;result.value.fit=fit;return result;
}
}
