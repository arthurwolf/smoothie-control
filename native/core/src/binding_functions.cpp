#include "internal.hpp"
#include "file_size.hpp"
#include <array>
#include <set>
// Closed function table of the expression language (contracts/spec/components-v0.1.md section 2).
// Only IEEE add/sub/mul/div/sqrt/floor and fixed constants are used so the
// results are bit-identical across hosts; build with -ffp-contract=off. No libm transcendental function is called.
namespace smoothie_control::detail {
namespace {
struct NamedFunction {const char* name;FunctionSpec spec;};
const NamedFunction kFunctions[]={
 {"file_size",{1,1,false}},{"file_rows",{3,4,false}},{"file_history",{2,2,false}},
 {"min",{2,8,false}},{"max",{2,8,false}},{"clamp",{3,3,false}},{"abs",{1,1,false}},{"floor",{1,1,false}},{"ceil",{1,1,false}},
 {"round",{1,1,false}},{"trunc",{1,1,false}},{"sqrt",{1,1,false}},{"pow",{2,2,false}},{"sin",{1,1,false}},{"cos",{1,1,false}},
 {"tan",{1,1,false}},{"atan2",{2,2,false}},{"pi",{0,0,false}},{"mix",{3,3,false}},{"map",{5,5,false}},{"sign",{1,1,false}},
 {"mod",{2,2,false}},{"len",{1,1,false}},{"at",{2,2,false}},{"fmt",{1,2,false}},{"concat",{1,16,false}},{"color",{1,1,true}},
 {"alpha",{2,2,true}},{"mix_color",{3,3,true}},{"ramp",{2,2,true}},{"token",{1,1,true}},{"lerp_angle",{3,3,false}},
 {"sum",{1,2,false}},{"min_of",{1,2,false}},{"max_of",{1,2,false}},{"avg",{1,2,false}},{"join",{1,2,false}},{"substr",{2,3,false}},
 {"split",{2,2,false}},{"contains",{2,2,false}},{"lower",{1,1,false}},{"upper",{1,1,false}}};
FunctionOutcome ok(JsonValue v){FunctionOutcome o;o.ok=true;o.value=std::move(v);return o;}
FunctionOutcome bad(std::string message,std::string code="unknown_value"){FunctionOutcome o;o.code=std::move(code);o.message=std::move(message);return o;}
FunctionOutcome arithmetic(std::string message){return bad(std::move(message),"arithmetic_error");}
FunctionOutcome checked(double n){if(!std::isfinite(n)||(std::floor(n)==n&&!safe_integer(n)))return arithmetic("Arithmetic overflow");return ok(JsonValue(n==0?0.0:n));}
const double PI_VALUE=3.141592653589793,DEG_TO_RAD=0.017453292519943295,RAD_TO_DEG=57.29577951308232;
double sin_small(double t){double x=t*DEG_TO_RAD,x2=x*x;return x*(1+x2*(-1.0/6+x2*(1.0/120+x2*(-1.0/5040+x2*(1.0/362880+x2*(-1.0/39916800+x2*(1.0/6227020800.0+x2*(-1.0/1307674368000.0))))))));}
double cos_small(double t){double x=t*DEG_TO_RAD,x2=x*x;return 1+x2*(-1.0/2+x2*(1.0/24+x2*(-1.0/720+x2*(1.0/40320+x2*(-1.0/3628800+x2*(1.0/479001600+x2*(-1.0/87178291200.0)))))));}
double reduce_degrees(double d){double r=d-360*std::floor(d/360);if(r<0)r+=360;if(r>=360)r-=360;return r;}
double atan_series(double u){double u2=u*u,sum=0;for(int k=23;k>=0;k--)sum=(k%2==0?1.0:-1.0)/double(2*k+1)+u2*sum;return u*sum;}
double atan_unit(double t){if(t<=0.41421356237309503)return atan_series(t);return PI_VALUE/4-atan_series((1-t)/(1+t));}
bool hex_digit(char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');}
int hex_value(char c){return c<='9'?c-'0':c-'a'+10;}
std::optional<double> num(const JsonValue& v){if(auto n=std::get_if<double>(&v.data))return *n;return std::nullopt;}
std::size_t code_points(const std::string& s){std::size_t n=0;for(unsigned char c:s)if((c&0xC0)!=0x80)n++;return n;}
/** Byte offsets of every Unicode scalar boundary of valid UTF-8 text, including the end. */
std::vector<std::size_t> scalar_offsets(const std::string& s){std::vector<std::size_t> out;for(std::size_t p=0;p<s.size();p++)if(((unsigned char)s[p]&0xC0)!=0x80)out.push_back(p);out.push_back(s.size());return out;}
std::string ascii_case(const std::string& text,bool upper){std::string out=text;for(auto& c:out){if(upper&&c>='a'&&c<='z')c=char(c-32);else if(!upper&&c>='A'&&c<='Z')c=char(c+32);}return out;}
/** Numeric entries of a list, or of one field of each record, in order. */
bool list_numbers(const std::vector<JsonValue>& args,const std::string& name,std::vector<double>& out,FunctionOutcome& failure){
 auto list=array(args[0]);if(!list){failure=bad(name+" needs a list");return false;}
 const std::string* field_name=nullptr;if(args.size()>1){field_name=std::get_if<std::string>(&args[1].data);if(!field_name){failure=bad(name+" field must be text");return false;}}
 for(const auto& item:*list){const JsonValue* v=&item;if(field_name){auto record=object(item);v=record?field(*record,*field_name):nullptr;}
  auto n=v?num(*v):std::nullopt;if(!n){failure=bad(name+" needs numeric list entries");return false;}out.push_back(*n);}
 return true;}
}
const FunctionSpec* find_function(const std::string& name){for(const auto& entry:kFunctions)if(name==entry.name)return &entry.spec;return nullptr;}
double sin_degrees(double d){double r=reduce_degrees(d),q=std::floor((r+45)/90),t=r-90*q;switch(int(q)%4){case 0:return sin_small(t);case 1:return cos_small(t);case 2:return -sin_small(t);default:return -cos_small(t);}}
double cos_degrees(double d){double r=reduce_degrees(d),q=std::floor((r+45)/90),t=r-90*q;switch(int(q)%4){case 0:return cos_small(t);case 1:return -sin_small(t);case 2:return -cos_small(t);default:return sin_small(t);}}
double atan2_degrees(double y,double x){if(x==0&&y==0)return 0;double a=std::fabs(y),b=std::fabs(x);double deg=(a<=b?atan_unit(a/b):PI_VALUE/2-atan_unit(b/a))*RAD_TO_DEG;if(x<0)deg=180-deg;if(y<0)deg=-deg;return deg==0?0:deg;}
std::optional<double> pow_integer(double base,double exponent){if(std::floor(exponent)!=exponent||exponent<-64||exponent>64)return std::nullopt;if(base==0&&exponent<0)return std::nullopt;double n=std::fabs(exponent),result=1,factor=base;while(n>0){if(std::fmod(n,2)==1)result*=factor;factor*=factor;n=std::floor(n/2);}return exponent<0?1/result:result;}
double floored_mod(double a,double b){return a-b*std::floor(a/b);}
std::optional<Rgba> parse_hex(const std::string& text){std::string s=text;for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');if((s.size()!=7&&s.size()!=9)||s[0]!='#')return std::nullopt;for(std::size_t i=1;i<s.size();i++)if(!hex_digit(s[i]))return std::nullopt;auto byte=[&](std::size_t i){return hex_value(s[i])*16+hex_value(s[i+1]);};return Rgba{byte(1),byte(3),byte(5),s.size()==9?byte(7):255};}
std::string format_hex(const Rgba& c){static const char* digits="0123456789abcdef";std::string out="#";auto put=[&](int v){out+=digits[v>>4];out+=digits[v&15];};put(c.r);put(c.g);put(c.b);if(c.a!=255)put(c.a);return out;}
std::optional<std::string> resolve_color_text(const std::string& text,const ThemeTokens* theme,int depth){
 if(auto direct=parse_hex(text))return format_hex(*direct);
 if(theme&&depth<4){auto i=theme->colors.find(text);if(i!=theme->colors.end())return resolve_color_text(i->second,theme,depth+1);}
 if(text=="transparent")return std::string("#00000000");
 return std::nullopt;}
Rgba mix_rgba(const Rgba& a,const Rgba& b,double t){double u=t<0?0:t>1?1:t;auto channel=[&](int x,int y){return int(std::floor(x+(y-x)*u+0.5));};return Rgba{channel(a.r,b.r),channel(a.g,b.g),channel(a.b,b.b),channel(a.a,b.a)};}
std::optional<std::string> ramp_color(const std::vector<std::string>& stops,double t,const ThemeTokens* theme){
 if(stops.size()<2)return std::nullopt;
 double u=t<0?0:t>1?1:t,pos=u*double(stops.size()-1);
 std::size_t i=std::min<std::size_t>(std::size_t(std::floor(pos)),stops.size()-2);
 double f=pos-double(i);
 auto a=resolve_color_text(stops[i],theme),b=resolve_color_text(stops[i+1],theme);if(!a||!b)return std::nullopt;auto pa=parse_hex(*a),pb=parse_hex(*b);if(!pa||!pb)return std::nullopt;return format_hex(mix_rgba(*pa,*pb,f));}
std::optional<std::string> scalar_text_opt(const JsonValue& v){if(auto s=std::get_if<std::string>(&v.data))return *s;if(std::holds_alternative<std::nullptr_t>(v.data))return std::string("null");if(auto b=std::get_if<bool>(&v.data))return std::string(*b?"true":"false");if(auto n=std::get_if<double>(&v.data))return format_number(*n,6,true);return std::nullopt;}
// Display projections never replace the exact controller key. Accept controller
// entries and host program lists, retaining only plain list fields for painting.
FunctionOutcome file_rows(const std::vector<JsonValue>& args){
 const auto* entries=array(args[0]);
 const auto* order=std::get_if<std::string>(&args[1].data);
 const auto limit=num(args[2]);
 if(!entries||!order||!limit||*limit<12||*limit>256)return bad("Invalid file view");
 const auto width=std::size_t(*limit);
 const auto* recent=args.size()>3?array(args[3]):nullptr;
 struct Row {std::string key,label,size;int group;std::size_t rank;};
 std::vector<Row> rows;
 std::set<std::string> seen;
 for(const auto& item:*entries){
  const auto* record=object(item);
  if(!record)return bad("Invalid file record");
  auto get=[](const Object& obj,const char* key){
   const auto* value=field(obj,key);
   return value?scalar_text_opt(*value).value_or(""):std::string{};
  };
  auto key=get(*record,"path");
  const bool local=key.empty();
  if(local)key=get(*record,"key");
  if(key.empty()||!seen.insert(key).second)continue;
  const bool folder=get(*record,"kind")=="directory";
  const bool parent=folder&&key.back()=='/';
  auto label=local?get(*record,"text"):key.substr(key.rfind('/')+1);
  if(label.empty())label=key;
  auto bytes=get(*record,"bytes");
  if(const auto* value=field(*record,"value"))if(const auto* meta=object(*value))bytes=get(*meta,"bytes");
  bytes=byte_digits(bytes);
  std::size_t rank=0;
  if(*order=="Recent"){
   if(!recent||folder)continue;
   for(const auto& path:*recent){if(scalar_text_opt(path)==key)break;++rank;}
   if(rank==recent->size())continue;
  }
  rows.push_back({key,label,bytes,parent?0:folder?1:2,rank});
 }
 if(*order!="Card"){
  std::stable_sort(rows.begin(),rows.end(),[&](const Row& a,const Row& b){
   if(a.group!=b.group)return a.group<b.group;
   if(*order=="Recent")return a.rank<b.rank;
   if(*order=="Size"&&a.size!=b.size)return a.size.size()!=b.size.size()?a.size.size()>b.size.size():a.size>b.size;
   return a.label<b.label;
  });
 }
 Array result;
 for(auto& row:rows){
  const auto size=row.group==2&&width>=26&&!row.size.empty()?file_size_label(row.size):std::string{};
  const auto room=width-std::min(width-10,size.size()+2);
  const auto points=scalar_offsets(row.label);
  if(points.size()>room+1){
   const auto tail=std::min<std::size_t>(11,room-4);
   row.label=row.label.substr(0,points[room-tail-1])+"…"+row.label.substr(points[points.size()-1-tail]);
  }
  std::string suffix;
  if(!size.empty()){
   const auto used=std::min(room,points.size()-1);
   suffix=std::string(width>used+size.size()?width-used-size.size():2,' ')+size;
  }
  result.emplace_back(Object{{"key",row.key},{"text",row.group==0?"‹  Up":row.group==1?"›  "+row.label+"/":row.label+suffix}});
 }
 return ok(JsonValue(std::move(result)));
}
FunctionOutcome binding_at(const JsonValue& a,const JsonValue& index,const FunctionContext& context){
  if(auto mapping=object(a)){auto key=std::get_if<std::string>(&index.data);if(!key||key->empty()||*key=="__proto__"||*key=="prototype"||*key=="constructor"||!valid_utf8(*key))return bad("at needs a non-empty safe mapping key");if(key->size()>context.limits->max_string_bytes)return bad("Mapping key too long","limit_exceeded");auto found=mapping->find(*key);return found==mapping->end()?bad("Mapping key not found"):ok(found->second);}
  auto i=num(index);if(!i||std::floor(*i)!=*i||*i<0)return bad("at needs a non-negative integer index");if(auto l=array(a))return *i<double(l->size())?ok((*l)[std::size_t(*i)]):bad("Index out of range");if(auto s=std::get_if<std::string>(&a.data)){std::size_t n=0;for(std::size_t p=0;p<s->size();){std::size_t start=p;p++;while(p<s->size()&&((unsigned char)(*s)[p]&0xC0)==0x80)p++;if(double(n)==*i)return ok(JsonValue(s->substr(start,p-start)));n++;}return bad("Index out of range");}return bad("at needs a list, string or mapping");}
FunctionOutcome call_function(const std::string& name,const std::vector<JsonValue>& args,const FunctionContext& context){
 const FunctionSpec* spec=find_function(name);if(!spec||int(args.size())<spec->min||int(args.size())>spec->max)return bad("Invalid call to "+name);
 if(name=="file_size")return ok(JsonValue(file_size_label(scalar_text_opt(args[0]).value_or(""))));
 if(name=="file_rows")return file_rows(args);
 if(name=="file_history"){
  const auto* key=std::get_if<std::string>(&args[1].data);
  if(!key||key->empty())return bad("Expected a file path");
  Array result{args[1]};
  if(const auto* previous=array(args[0]))for(const auto& item:*previous){
   if(result.size()==8)break;
   if(const auto* path=std::get_if<std::string>(&item.data);path&&*path!=*key)result.push_back(item);
  }
  return ok(JsonValue(std::move(result)));
 }
 if(name=="concat"){std::string out;for(const auto& a:args){auto t=scalar_text_opt(a);if(!t)return bad("concat needs scalar arguments");out+=*t;if(out.size()>context.limits->max_string_bytes)return bad("String result too long","limit_exceeded");}return ok(JsonValue(out));}
 if(name=="len"){const auto& a=args[0];if(auto s=std::get_if<std::string>(&a.data))return ok(JsonValue(double(code_points(*s))));if(auto l=array(a))return ok(JsonValue(double(l->size())));return bad("len needs a string or list");}
 if(name=="at")return binding_at(args[0],args[1],context);

 if(name=="sum"||name=="min_of"||name=="max_of"||name=="avg"){
  std::vector<double> values;FunctionOutcome failure;if(!list_numbers(args,name,values,failure))return failure;
  double total=0;for(double v:values)total+=v;
  if(name=="sum")return checked(total);
  if(values.empty())return bad(name+" of an empty list");
  if(name=="min_of"||name=="max_of"){double m=values[0];for(std::size_t i=1;i<values.size();i++)if(name=="min_of"?values[i]<m:values[i]>m)m=values[i];return checked(m);}
  return checked(total/double(values.size()));}
 if(name=="join"){
  auto list=array(args[0]);auto separator=args.size()>1?std::get_if<std::string>(&args[1].data):nullptr;static const std::string empty;
  if(!list||(args.size()>1&&!separator))return bad("join needs a list and a separator text");
  std::string out;bool first=true;for(const auto& item:*list){auto text=scalar_text_opt(item);if(!text)return bad("join needs scalar list entries");if(!first)out+=separator?*separator:empty;first=false;out+=*text;}
  return out.size()>context.limits->max_string_bytes?bad("String result too long","limit_exceeded"):ok(JsonValue(out));}
 if(name=="substr"){
  auto text=std::get_if<std::string>(&args[0].data);auto start=num(args[1]);std::optional<double> length;if(args.size()>2)length=num(args[2]);
  if(!text||!start||std::floor(*start)!=*start||*start<0||(args.size()>2&&(!length||std::floor(*length)!=*length||*length<0)))return bad("substr needs text, a non-negative start and an optional non-negative length");
  auto offsets=scalar_offsets(*text);double count=double(offsets.size()-1);
  double from=std::min(*start,count),to=length?std::min(*start+*length,count):count;
  if(to<from)to=from;
  return ok(JsonValue(text->substr(offsets[std::size_t(from)],offsets[std::size_t(to)]-offsets[std::size_t(from)])));}
 if(name=="split"){
  auto text=std::get_if<std::string>(&args[0].data),separator=std::get_if<std::string>(&args[1].data);
  if(!text||!separator||separator->empty())return bad("split needs text and a non-empty separator");
  Array parts;std::size_t from=0;for(;;){auto at=text->find(*separator,from);if(at==std::string::npos){parts.push_back(JsonValue(text->substr(from)));break;}parts.push_back(JsonValue(text->substr(from,at-from)));from=at+separator->size();}
  if(parts.size()>context.limits->max_sequence_items)return bad("split produced too many parts","limit_exceeded");
  return ok(JsonValue(std::move(parts)));}
 if(name=="contains"){
  auto haystack=std::get_if<std::string>(&args[0].data),needle=std::get_if<std::string>(&args[1].data);
  if(haystack&&needle)return ok(JsonValue(haystack->find(*needle)!=std::string::npos));
  if(auto list=array(args[0])){const bool scalar=!array(args[1])&&!object(args[1]);if(scalar)for(const auto& item:*list)if(!array(item)&&!object(item)&&item==args[1])return ok(JsonValue(true));return ok(JsonValue(false));}
  return bad("contains needs text and text, or a list and a scalar");}
 if(name=="lower"||name=="upper"){auto text=std::get_if<std::string>(&args[0].data);return text?ok(JsonValue(ascii_case(*text,name=="upper"))):bad(name+" needs text");}
 if(name=="fmt"){const auto& v=args[0];if(args.size()==1){auto t=scalar_text_opt(v);return t?ok(JsonValue(*t)):bad("fmt needs a scalar");}auto p=num(args[1]);auto value=num(v);if(!value||!p||std::floor(*p)!=*p||*p<0||*p>6)return bad("fmt needs a number and precision 0..6");auto t=format_number(*value,unsigned(*p));return t?ok(JsonValue(*t)):arithmetic("Number outside deterministic formatting range");}
 if(spec->color){
  const ThemeTokens* theme=context.theme;
  if(name=="color"||name=="token"){auto s=std::get_if<std::string>(&args[0].data);if(!s)return bad("Color name must be text");if(name=="token"&&(parse_hex(*s)||!theme||(!theme->colors.count(*s)&&*s!="transparent")))return bad("Unknown theme token "+*s);auto c=resolve_color_text(*s,theme);return c?ok(JsonValue(*c)):bad("Unknown color "+*s);}
  if(name=="alpha"){auto s=std::get_if<std::string>(&args[0].data);std::optional<std::string> c;if(s)c=resolve_color_text(*s,theme);auto a=num(args[1]);std::optional<Rgba> p;if(c)p=parse_hex(*c);if(!p||!a)return bad("alpha needs a color and a number");double u=*a<0?0:*a>1?1:*a;p->a=int(std::floor(u*255+0.5));return ok(JsonValue(format_hex(*p)));}
  if(name=="mix_color"){auto sa=std::get_if<std::string>(&args[0].data),sb=std::get_if<std::string>(&args[1].data);std::optional<std::string> ca,cb;if(sa)ca=resolve_color_text(*sa,theme);if(sb)cb=resolve_color_text(*sb,theme);auto t=num(args[2]);std::optional<Rgba> pa,pb;if(ca)pa=parse_hex(*ca);if(cb)pb=parse_hex(*cb);if(!pa||!pb||!t)return bad("mix_color needs two colors and a number");return ok(JsonValue(format_hex(mix_rgba(*pa,*pb,*t))));}
  auto rn=std::get_if<std::string>(&args[0].data);const std::vector<std::string>* ramp=nullptr;if(rn&&theme){auto i=theme->ramps.find(*rn);if(i!=theme->ramps.end())ramp=&i->second;}auto t=num(args[1]);if(!ramp||!t)return bad("Unknown ramp or non-numeric position");auto c=ramp_color(*ramp,*t,theme);return c?ok(JsonValue(*c)):bad("Ramp has an invalid stop");
 }
 std::vector<double> a;for(const auto& v:args){auto n=num(v);if(!n)return bad(name+" needs numbers");a.push_back(*n);}
 double x=a.empty()?0:a[0],y=a.size()>1?a[1]:0;
 if(name=="min"){double m=a[0];for(std::size_t i=1;i<a.size();i++)if(a[i]<m)m=a[i];return checked(m);}
 if(name=="max"){double m=a[0];for(std::size_t i=1;i<a.size();i++)if(a[i]>m)m=a[i];return checked(m);}
 if(name=="clamp"){double lo=a[1],hi=a[2];if(lo>hi)return arithmetic("clamp needs lo <= hi");return checked(std::min(std::max(x,lo),hi));}
 if(name=="abs")return checked(std::fabs(x));
 if(name=="floor")return checked(std::floor(x));
 if(name=="ceil")return checked(std::ceil(x));
 if(name=="trunc")return checked(std::trunc(x));
 if(name=="round")return checked(std::floor(x+0.5));
 if(name=="sign")return ok(JsonValue(x>0?1.0:x<0?-1.0:0.0));
 if(name=="sqrt")return x<0?arithmetic("sqrt of a negative number"):checked(std::sqrt(x));
 if(name=="pow"){auto r=pow_integer(x,y);return r?checked(*r):arithmetic("pow needs an integer exponent in -64..64 and no zero base with a negative exponent");}
 if(name=="sin")return checked(sin_degrees(x));
 if(name=="cos")return checked(cos_degrees(x));
 if(name=="tan"){double c=cos_degrees(x);return c==0?arithmetic("tan is undefined here"):checked(sin_degrees(x)/c);}
 if(name=="atan2")return checked(atan2_degrees(x,y));
 if(name=="pi")return ok(JsonValue(PI_VALUE));
 if(name=="mix")return checked(x+(y-x)*a[2]);
 if(name=="map"){double lo=y,hi=a[2],c=a[3],d=a[4];if(lo==hi)return arithmetic("map needs distinct input bounds");return checked((x-lo)*(d-c)/(hi-lo)+c);}
 if(name=="mod")return y==0?arithmetic("mod by zero"):checked(floored_mod(x,y));
 if(name=="lerp_angle"){double delta=floored_mod(y-x+180,360)-180;return checked(x+delta*a[2]);}
 return bad("Unknown function "+name);
}
}
