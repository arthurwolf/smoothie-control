#include "internal.hpp"
#include "smoothie_control/input_availability.hpp"
#include <charconv>
#include <cctype>
namespace smoothie_control {
namespace {
struct Token {enum class Kind{number,string,name,symbol,end};Kind kind=Kind::end;std::string text;std::size_t offset=0;};
int precedence(const std::string& op){if(op=="??")return 1;if(op=="||")return 2;if(op=="&&")return 3;if(op=="=="||op=="!=")return 4;if(op=="<"||op=="<="||op==">"||op==">=")return 5;if(op=="+"||op=="-")return 6;if(op=="*"||op=="/"||op=="%")return 7;return -1;}
bool in_list(const std::string& n,std::initializer_list<const char*> names){for(auto x:names)if(n==x)return true;return false;}
bool root_allowed(BindingScope scope,const std::string& n){if(in_list(n,{"screen","session","parameters","page","machine","settings","network","live","capabilities","time"}))return true;if(scope==BindingScope::draw)return in_list(n,{"theme","pointer","component"});if(scope==BindingScope::event)return n=="pointer";return false;}
bool ident_allowed(BindingScope scope,const std::string& n){if(scope==BindingScope::draw)return in_list(n,{"w","h","canvas_width","canvas_height","i","j","k","n"});if(scope==BindingScope::event)return in_list(n,{"w","h","delta"});return false;}
class Parser {
 const Limits& limits_;BindingScope scope_;std::vector<Token> tokens_;std::size_t cursor_=0;std::optional<ScError> error_;
 const Token& peek()const{return tokens_[std::min(cursor_,tokens_.size()-1)];}
 Token take(){auto t=peek();if(cursor_<tokens_.size())cursor_++;return t;}
 void fail(const std::string& m){if(!error_){error_=sc_error("invalid_binding",m);error_->source_column=U32(peek().offset+1);}}
 bool bounded_tree(const BindingExpression& e,std::size_t depth=0)const{if(depth>limits_.max_binding_depth)return false;if(e.left&&!bounded_tree(*e.left,depth+1))return false;if(e.right&&!bounded_tree(*e.right,depth+1))return false;if(e.third&&!bounded_tree(*e.third,depth+1))return false;for(const auto& a:e.args)if(!bounded_tree(*a,depth+1))return false;return true;}
 BindingExpression literal(JsonValue v){BindingExpression e;e.value=std::move(v);return e;}
 std::optional<std::string> quoted(const Token& t){if(!t.text.empty()&&t.text[0]=='\''){const std::string body=t.text.substr(1);std::string out;bool closed=false;for(std::size_t k=0;k<body.size();k++){char ch=body[k];if(ch=='\\'){char nx=++k<body.size()?body[k]:'\0';if(nx=='\\'||nx=='\'')out+=nx;else if(nx=='n')out+='\n';else{fail("Invalid escape in quoted literal");return {};}}else if(ch=='\''){closed=k==body.size()-1;break;}else out+=ch;}if(!closed){fail("Invalid quoted literal");return {};}if(!detail::valid_utf8(out)||out.size()>limits_.max_string_bytes){fail("Expected bounded Unicode scalar string");return {};}return out;}Bytes bytes(t.text.begin(),t.text.end());auto p=read_restricted_yaml(bytes,limits_);if(!p.ok){fail("Invalid quoted literal");return {};}auto v=&p.value;if(!v||!std::holds_alternative<std::string>(v->data)){fail("Expected string literal");return {};}return std::get<std::string>(v->data);}
 bool segment_ok(const Token& p)const{if(p.kind==Token::Kind::name)return p.text!="__proto__"&&p.text!="prototype"&&p.text!="constructor";if(p.kind!=Token::Kind::number||p.text.empty())return false;for(char c:p.text)if(c<'0'||c>'9')return false;return p.text.size()==1||p.text[0]!='0';}
 BindingExpression expression(int minimum,std::size_t depth){if(depth>limits_.max_binding_depth){fail("Binding nesting exceeded");return literal({});}auto t=take();BindingExpression e;bool parenthesized=false;
 if(t.kind==Token::Kind::number){if(!t.text.empty()&&(t.text.back()=='.'||t.text.back()=='e'||t.text.back()=='E'||t.text.back()=='+'||t.text.back()=='-'))fail("Invalid decimal representation");double n=0;auto r=std::from_chars(t.text.data(),t.text.data()+t.text.size(),n);if(r.ec!=std::errc()||r.ptr!=t.text.data()+t.text.size()||!std::isfinite(n)||(std::floor(n)==n&&!detail::safe_integer(n)))fail("Invalid binding number");e=literal(JsonValue(n));}
 else if(t.kind==Token::Kind::string){auto s=quoted(t);e=literal(JsonValue(s.value_or("")));}
 else if(t.text=="true"||t.text=="false"||t.text=="null")e=literal(t.text=="null"?JsonValue():JsonValue(t.text=="true"));
 else if(t.text=="!"||t.text=="-"){e.kind=BindingExpression::Kind::unary;e.operation=t.text;e.left=std::make_shared<BindingExpression>(expression(8,depth+1));}
 else if(t.text=="("){e=expression(0,depth+1);if(take().text!=")")fail("Expected closing parenthesis");parenthesized=true;}
 else if((t.text=="number"||t.text=="text"||t.text=="unit")&&peek().text=="("){take();e.kind=BindingExpression::Kind::format;e.operation=t.text;e.left=std::make_shared<BindingExpression>(expression(0,depth+1));if(t.text=="unit"){if(take().text!=",")fail("Unit requires explicit string");auto u=quoted(take());e.unit=u.value_or("");}if(peek().text==","){if(t.text=="text")fail("Text formatter has no precision argument");take();auto p=take();double n=0;auto r=std::from_chars(p.text.data(),p.text.data()+p.text.size(),n);if(p.kind!=Token::Kind::number||r.ec!=std::errc()||r.ptr!=p.text.data()+p.text.size()||!detail::safe_integer(n)||n<0||n>6)fail("Precision must be 0..6");else e.precision=unsigned(n);}if(take().text!=")")fail("Expected formatter closing parenthesis");}
 else if(t.kind==Token::Kind::name&&peek().text=="("){const auto* spec=detail::find_function(t.text);if(!spec){fail("Unknown function");e=literal({});}else{take();e.kind=BindingExpression::Kind::call;e.operation=t.text;if(peek().text!=")"){for(;;){e.args.push_back(std::make_shared<BindingExpression>(expression(0,depth+1)));if(error_)break;if(peek().text==","){take();if(int(e.args.size())>=spec->max){fail("Too many function arguments");break;}continue;}break;}}if(!error_&&take().text!=")")fail("Expected closing parenthesis after arguments");if(!error_&&(int(e.args.size())<spec->min||int(e.args.size())>spec->max))fail("Wrong number of function arguments");}}
 else if(t.kind==Token::Kind::name&&root_allowed(scope_,t.text)){e.kind=BindingExpression::Kind::lookup;e.path.push_back(t.text);while(peek().text=="."){take();auto p=take();if(!segment_ok(p))fail("Invalid lookup segment");e.path.push_back(p.text);}if(e.path.size()<2)fail("Lookup needs property");}
 else if(t.kind==Token::Kind::name&&ident_allowed(scope_,t.text)&&peek().text!="."){e.kind=BindingExpression::Kind::ident;e.operation=t.text;}
 else{fail("Expected literal or permitted lookup");e=literal({});}
 while(!error_&&peek().text=="."&&(e.kind==BindingExpression::Kind::call||e.kind==BindingExpression::Kind::member||parenthesized)){take();auto p=take();if(!segment_ok(p))fail("Invalid member name");BindingExpression member;member.kind=BindingExpression::Kind::member;member.operation=p.text;member.left=std::make_shared<BindingExpression>(std::move(e));e=std::move(member);}
 while(!error_){auto p=precedence(peek().text);if(p<minimum)break;auto op=take();BindingExpression binary;binary.kind=BindingExpression::Kind::binary;binary.operation=op.text;binary.left=std::make_shared<BindingExpression>(std::move(e));binary.right=std::make_shared<BindingExpression>(expression(binary.operation=="??"?p:p+1,depth+1));e=std::move(binary);if(!bounded_tree(e))fail("Binding tree depth exceeded");}
 if(!error_&&minimum==0&&peek().text=="?"){take();BindingExpression ternary;ternary.kind=BindingExpression::Kind::ternary;ternary.left=std::make_shared<BindingExpression>(std::move(e));ternary.right=std::make_shared<BindingExpression>(expression(0,depth+1));if(!error_&&take().text!=":")fail("Expected ':' in conditional expression");ternary.third=std::make_shared<BindingExpression>(error_?literal({}):expression(0,depth+1));e=std::move(ternary);if(!error_&&!bounded_tree(e))fail("Binding tree depth exceeded");}
 return e;
 }
public:
 Parser(const std::string& s,const Limits& limits,BindingScope scope):limits_(limits),scope_(scope){std::size_t i=0;while(i<s.size()){if((s[i]==' '||s[i]=='\t'||s[i]=='\r'||s[i]=='\n')){i++;continue;}std::size_t start=i;Token t;t.offset=i;if(s[i]=='"'||s[i]=='\''){const char quote=s[i];t.kind=Token::Kind::string;i++;bool escaped=false;while(i<s.size()){char c=s[i++];if(!escaped&&c==quote)break;escaped=!escaped&&c=='\\';}}else if(std::isdigit(static_cast<unsigned char>(s[i]))){t.kind=Token::Kind::number;if(s[i]=='0')i++;else while(i<s.size()&&std::isdigit(static_cast<unsigned char>(s[i])))i++;if(i+1<s.size()&&s[i]=='.'&&std::isdigit(static_cast<unsigned char>(s[i+1]))){i++;while(i<s.size()&&std::isdigit(static_cast<unsigned char>(s[i])))i++;}if(i<s.size()&&(s[i]=='e'||s[i]=='E')){std::size_t j=i+1;if(j<s.size()&&(s[j]=='+'||s[j]=='-'))j++;if(j<s.size()&&std::isdigit(static_cast<unsigned char>(s[j]))){while(j<s.size()&&std::isdigit(static_cast<unsigned char>(s[j])))j++;i=j;}}}else if(((s[i]>='A'&&s[i]<='Z')||(s[i]>='a'&&s[i]<='z'))||s[i]=='_'){t.kind=Token::Kind::name;while(i<s.size()&&(((s[i]>='A'&&s[i]<='Z')||(s[i]>='a'&&s[i]<='z')||(s[i]>='0'&&s[i]<='9'))||s[i]=='_'))i++;}else{t.kind=Token::Kind::symbol;auto pair=s.substr(i,2);if(pair=="??"||pair=="||"||pair=="&&"||pair=="=="||pair=="!="||pair=="<="||pair==">=")i+=2;else{if(!in_list(std::string(1,s[i]),{"<",">","+","-","*","/","%","!","(",")",",",".","?",":"})){error_=sc_error("invalid_binding","Invalid token at "+std::to_string(i+1));error_->source_column=U32(i+1);break;}i++;}}t.text=s.substr(start,i-start);tokens_.push_back(t);if(tokens_.size()>limits.max_binding_operations){error_=sc_error("limit_exceeded","Binding token budget exceeded");break;}}tokens_.push_back({Token::Kind::end,"",s.size()});}
 Result<BindingExpression> parse(){if(error_)return Result<BindingExpression>::failure(*error_);auto e=expression(0,0);if(peek().kind!=Token::Kind::end)fail("Trailing binding tokens");if(!bounded_tree(e))fail("Binding tree depth exceeded");return error_?Result<BindingExpression>::failure(*error_):Result<BindingExpression>::success(std::move(e));}
};
}
Result<BindingExpression> parse_binding(const std::string& text,const Limits& limits,BindingScope scope){auto budget=detail::validate_limits(limits);if(!budget.ok)return Result<BindingExpression>::failure(budget.error);if(text.size()>limits.max_string_bytes||!detail::valid_utf8(text))return Result<BindingExpression>::failure(sc_error("limit_exceeded","Invalid or excessive binding text"));Parser p(text,limits,scope);return p.parse();}
}
namespace smoothie_control::detail {
namespace {
BoundValue unknown(std::string message,std::string code="unknown_value"){return {false,{},sc_error(std::move(code),std::move(message))};}
BoundValue known(JsonValue value){return {true,std::move(value),{}};}
/** State dictionaries are flat: a dotted key such as "slider1.value" is addressed as screen.slider1.value. The longest existing flat key wins, then the rest walks nested values. */
/** One lookup step: objects by own key, lists by canonical non-negative integer index (components-v0.1 section 10). */
const JsonValue* step(const JsonValue* value,const std::string& part){
 if(!value)return nullptr;
 if(auto list=array(*value)){if(part.empty()||part.size()>15||(part.size()>1&&part[0]=='0'))return nullptr;std::size_t index=0;for(char c:part){if(c<'0'||c>'9')return nullptr;index=index*10+std::size_t(c-'0');}return index<list->size()?&(*list)[index]:nullptr;}
 if(auto o=object(*value))return field(*o,part);
 return nullptr;}
const JsonValue* flat_lookup(const Object& root,const std::vector<std::string>& path){for(std::size_t n=path.size();n>=2;n--){std::string key;for(std::size_t i=1;i<n;i++){if(i>1)key+='.';key+=path[i];}auto it=root.find(key);if(it==root.end())continue;const JsonValue* value=&it->second;for(std::size_t i=n;i<path.size();i++){value=step(value,path[i]);if(!value)return nullptr;}return value;}return nullptr;}
// Canvas tuples use at(list, i * stride + field). For small integral
// operands the arithmetic is exact. Preserve the five nested visits in
// the budget and let the normal interpreter diagnose every other case.
const JsonValue* tuple_element(const BindingExpression& index,const Array& values,const EvalContext& context){
 using K=BindingExpression::Kind;
 if(!context.locals||index.kind!=K::binary||index.operation!="+"||!index.left||!index.right||
    index.right->kind!=K::literal)return nullptr;
 const auto& mul=*index.left;
 if(mul.kind!=K::binary||mul.operation!="*"||!mul.left||!mul.right||
    mul.left->kind!=K::ident||mul.right->kind!=K::literal)return nullptr;
 const auto stride=std::get_if<double>(&mul.right->value.data);
 const auto offset=std::get_if<double>(&index.right->value.data);
 const auto found=context.locals->find(mul.left->operation);
 const auto small=[](double n){return n>=0&&n<=65535&&n==std::floor(n);};
 if(!stride||!offset||found==context.locals->end()||
    !small(*stride)||!small(*offset)||!small(found->second))return nullptr;
 const double pos=found->second*(*stride)+*offset;
 return pos<values.size()?&values[std::size_t(pos)]:nullptr;
}
class Evaluator {
 const BindingSnapshot& snapshot_;const Limits& limits_;const EvalContext& context_;std::size_t work_=0;
 const JsonValue* theme_value(){if(!context_.theme)return nullptr;if(!context_.theme_cache)context_.theme_cache=std::make_shared<JsonValue>(theme_json(*context_.theme));return context_.theme_cache.get();}
public:
 Evaluator(const BindingSnapshot& s,const Limits& l,const EvalContext& c):snapshot_(s),limits_(l),context_(c){}
 BoundValue visit(const BindingExpression& e,std::size_t depth){if(++work_>limits_.max_binding_operations||depth>limits_.max_binding_depth)return unknown("Binding evaluation budget exceeded","limit_exceeded");if(e.kind==BindingExpression::Kind::literal)return known(e.value);
 if(e.kind==BindingExpression::Kind::ident){if(context_.locals){auto i=context_.locals->find(e.operation);if(i!=context_.locals->end())return known(JsonValue(i->second));}return unknown("Identifier "+e.operation+" has no value here");}
 if(e.kind==BindingExpression::Kind::ternary){if(!e.left||!e.right||!e.third)return unknown("Malformed expression");auto c=visit(*e.left,depth+1);if(!c.known)return c;auto flag=std::get_if<bool>(&c.value.data);if(!flag)return unknown("Conditional needs a boolean condition");return visit(*(*flag?e.right:e.third),depth+1);}
 if(e.kind==BindingExpression::Kind::call){
  // Repeated canvas coordinates read the same immutable list hundreds
  // of times. Borrow it for the duration of this call. The selected
  // element still has value semantics, including nested objects.
  if(((e.operation=="at"&&e.args.size()==2)||(e.operation=="len"&&e.args.size()==1))&&
     e.args[0]&&e.args[0]->kind==BindingExpression::Kind::lookup){
   const auto& path=e.args[0]->path;
   if(path.size()>=2&&(path[0]=="screen"||path[0]=="session")){
    const auto* source=flat_lookup(path[0]=="screen"?snapshot_.screen:snapshot_.session,path);
    if(source&&array(*source)){
     if(++work_>limits_.max_binding_operations||depth+1>limits_.max_binding_depth)
      return unknown("Binding evaluation budget exceeded","limit_exceeded");
     if(e.operation=="len")return known(JsonValue(double(array(*source)->size())));
     if(depth+3<=limits_.max_binding_depth&&limits_.max_binding_operations-work_>=5){
      if(const auto* item=tuple_element(*e.args[1],*array(*source),context_)){
       work_+=5;
       return known(*item);
      }
     }
     auto index=visit(*e.args[1],depth+1);
     if(!index.known)return index;
     FunctionContext fc;fc.limits=&limits_;fc.theme=context_.theme;
     auto r=binding_at(*source,index.value,fc);
     return r.ok?known(std::move(r.value)):unknown(r.message,r.code);
    }
   }
  }
  std::vector<JsonValue> args;for(const auto& a:e.args){auto v=visit(*a,depth+1);if(!v.known)return v;args.push_back(std::move(v.value));}FunctionContext fc;fc.limits=&limits_;fc.theme=context_.theme;auto r=call_function(e.operation,args,fc);return r.ok?known(std::move(r.value)):unknown(r.message,r.code);}
 if(e.kind==BindingExpression::Kind::lookup){auto missing=[&e]{std::string joined;for(const auto& part:e.path){if(!joined.empty())joined+='.';joined+=part;}return "Missing "+joined;};if(e.path.size()<2)return unknown(missing());const std::string& root=e.path[0];
  if(root=="page"){
   // `title_bind` / `icon_bind` make page.title / page.icon live expressions (they cannot read `page`, checked when the screen is decoded).
   if(e.path.size()==2&&(e.path[1]=="title"||e.path[1]=="icon")){
    const auto* bind=field(snapshot_.page,e.path[1]+"_bind");const auto* source=bind?std::get_if<std::string>(&bind->data):nullptr;
    if(source){auto parsed=parse_binding(*source,limits_);if(parsed.ok){auto live=evaluate_binding(parsed.value,snapshot_,limits_,context_);if(live.known&&std::holds_alternative<std::string>(live.value.data))return live;}}
   }
   const auto* value=flat_lookup(snapshot_.page,e.path);return value?known(*value):unknown(missing());}
  if(root=="parameters"){const auto* value=flat_lookup(snapshot_.parameters,e.path);return value?known(*value):unknown(missing());}
  if(root=="screen"||root=="session"){const JsonValue* v=flat_lookup(root=="screen"?snapshot_.screen:snapshot_.session,e.path);return v?known(*v):unknown(missing());}
  if(root=="capabilities"){
   if(e.path.size()!=2)return unknown(missing());
   const auto capability=snapshot_.capabilities.find(e.path[1]);
   if(const auto* input=input_availability_for(e.path[1])){
    const auto* declared=step(step(&snapshot_.settings,"inputs"),input->method);
    if(const auto* setting=declared?std::get_if<std::string>(&declared->data):nullptr){
     if(*setting=="available")return known(JsonValue(true));
     if(*setting=="unavailable")return known(JsonValue(false));
    }
    return known(JsonValue(capability!=snapshot_.capabilities.end()&&capability->second));
   }
   return capability==snapshot_.capabilities.end()?unknown(missing()):known(JsonValue(capability->second));
  }
  if(root=="time"){if(!snapshot_.time||e.path.size()!=2)return unknown(missing());const std::string& key=e.path[1];if(key=="ms")return known(JsonValue(snapshot_.time->ms));if(key=="s")return known(JsonValue(snapshot_.time->s));if(key=="frame")return known(JsonValue(snapshot_.time->frame));return unknown(missing());}
  const JsonValue* v=root=="machine"?&snapshot_.machine:root=="settings"?&snapshot_.settings:root=="network"?&snapshot_.network:root=="live"?&snapshot_.live:root=="theme"?theme_value():root=="pointer"?context_.pointer:root=="component"?context_.component:nullptr;
  for(std::size_t i=1;i<e.path.size();i++){v=step(v,e.path[i]);if(!v)return unknown(missing());}
  return v?known(*v):unknown(missing());}
 if(e.kind==BindingExpression::Kind::member){if(!e.left)return unknown("Malformed expression");auto o=visit(*e.left,depth+1);if(!o.known)return o;const JsonValue* v=step(&o.value,e.operation);return v?known(*v):unknown("Missing member "+e.operation);}
 if(!e.left)return unknown("Malformed expression");
 auto a=visit(*e.left,depth+1);if(e.kind==BindingExpression::Kind::unary){if(!a.known)return a;if(e.operation=="!"&&std::holds_alternative<bool>(a.value.data))return known(JsonValue(!std::get<bool>(a.value.data)));if(e.operation=="-"&&std::holds_alternative<double>(a.value.data))return known(JsonValue(-std::get<double>(a.value.data)));return unknown("Invalid unary operand");}
 if(e.kind==BindingExpression::Kind::format){if(!a.known)return a;if(e.operation=="text"){if(std::holds_alternative<Object>(a.value.data)||std::holds_alternative<Array>(a.value.data))return unknown("Text formatter needs scalar");if(auto n=std::get_if<double>(&a.value.data)){auto text=format_number(*n,6,true);return text?known(JsonValue(*text)):unknown("Number outside deterministic formatting range","arithmetic_error");}return known(JsonValue(scalar_text(a.value)));}auto n=std::get_if<double>(&a.value.data);if(!n)return unknown("Numeric formatter needs number");auto text=format_number(*n,e.precision.value_or(2));if(!text)return unknown("Number outside deterministic formatting range","arithmetic_error");return known(JsonValue(*text+(e.operation=="unit"?" "+e.unit:"")));}

 if(!e.right)return unknown("Malformed binary expression");
 if(e.operation=="??"&&(!a.known||std::holds_alternative<std::nullptr_t>(a.value.data)))return visit(*e.right,depth+1);
 if(!a.known)return a;
 if(e.operation=="??")return a;
 if(e.operation=="&&"&&std::holds_alternative<bool>(a.value.data)&&!std::get<bool>(a.value.data))return known(JsonValue(false));
 if(e.operation=="||"&&std::holds_alternative<bool>(a.value.data)&&std::get<bool>(a.value.data))return known(JsonValue(true));
 auto b=visit(*e.right,depth+1);
 if(!b.known)return b;
 if(e.operation=="??")return a;
 if(e.operation=="==")return known(JsonValue(a.value==b.value));
 if(e.operation=="!=")return known(JsonValue(a.value!=b.value));
 if(e.operation=="&&"||e.operation=="||"){auto av=std::get_if<bool>(&a.value.data),bv=std::get_if<bool>(&b.value.data);
 if(!av||!bv)return unknown("Boolean operands required");
 return known(JsonValue(e.operation=="&&"?*av&&*bv:*av||*bv));
 }auto av=std::get_if<double>(&a.value.data),bv=std::get_if<double>(&b.value.data);
 if(!av||!bv)return unknown("Numeric operands required");
 if(e.operation=="<")return known(JsonValue(*av<*bv));
 if(e.operation=="<=")return known(JsonValue(*av<=*bv));
 if(e.operation==">")return known(JsonValue(*av>*bv));
 if(e.operation==">=")return known(JsonValue(*av>=*bv));
 if((e.operation=="/"||e.operation=="%")&&*bv==0)return unknown("Division by zero","arithmetic_error");
 double n=0;
 if(e.operation=="+")n=*av+*bv;
 else if(e.operation=="-")n=*av-*bv;
 else if(e.operation=="*")n=*av**bv;
 else if(e.operation=="/")n=*av/ *bv;
 else if(e.operation=="%")n=std::fmod(*av,*bv);
 else return unknown("Unknown operator");
 if(!std::isfinite(n)||(std::floor(n)==n&&!safe_integer(n)))return unknown("Arithmetic overflow","arithmetic_error");
 return known(JsonValue(n));

 }
};
}
BoundValue evaluate_binding(const BindingExpression& e,const BindingSnapshot& s,const Limits& l,const EvalContext& context){Evaluator evaluator(s,l,context);return evaluator.visit(e,0);}
std::set<std::string> dependencies(const BindingExpression& e){
 std::set<std::string> paths;
 std::function<void(const BindingExpression&)> walk=[&](const BindingExpression& n){
  if(n.kind==BindingExpression::Kind::lookup && !in_list(n.path[0],{"theme","pointer","component"})){
   std::string path;
   for(const auto& p:n.path){if(!path.empty())path+='.';path+=p;}
   paths.insert(path);
   if(n.path.size()==2&&n.path[0]=="capabilities")
    if(const auto* input=input_availability_for(n.path[1]))paths.insert(std::string("settings.")+input->setting);
  }
  if(n.left)walk(*n.left);
  if(n.right)walk(*n.right);
  if(n.third)walk(*n.third);
  for(const auto& a:n.args)walk(*a);
 };
 walk(e);
 return paths;
}
BindingCache::DrawParse BindingCache::parse_draw(const std::string& text,const Limits& limits){auto found=draw_parses->find(text);if(found!=draw_parses->end())return found->second;auto parsed=parse_binding(text,limits,BindingScope::draw);DrawParse result=parsed.ok?DrawParse::success(std::make_shared<const BindingExpression>(std::move(parsed.value))):DrawParse::failure(parsed.error);if(draw_parses->size()>=2048)draw_parses->clear();draw_parses->emplace(text,result);return result;}
void BindingCache::invalidate(const std::vector<std::string>& paths){
 // Do not detach a transaction's map unless a clean entry actually changes.
 auto affected=[&](const auto& pair){
  if(pair.second.dirty)return false;
  for(const auto& dependency:pair.second.dependency_paths)for(const auto& path:paths)
   if(dependency==path||dependency.rfind(path+".",0)==0||path.rfind(dependency+".",0)==0)return true;
  return false;
 };
 if(std::none_of(entries->begin(),entries->end(),affected))return;
 for(auto& pair:writable())if(affected(pair))pair.second.dirty=true;
}
BoundValue BindingCache::evaluate(const std::string& id,const std::string& text,const BindingSnapshot& s,const Limits& l){
 auto existing=entries->find(id);
 if(existing!=entries->end()&&existing->second.text==text&&!existing->second.dirty)return existing->second.value;
 auto& map=writable();
 auto i=map.find(id);
 if(i==map.end()||i->second.text!=text){
  auto p=parse_binding(text,l);if(!p.ok)return {false,{},p.error};
  auto paths=dependencies(p.value);
  i=map.insert_or_assign(id,Entry{std::move(p.value),{},true,std::move(paths),text}).first;
 }
 i->second.value=evaluate_binding(i->second.expression,s,l);
 i->second.dirty=false;
 return i->second.value;
}
Result<void> set_state(Object& store,std::uint64_t& revision,const std::string& key,const JsonValue& value,const Limits& l){if(key.empty()||key.size()>l.max_string_bytes||!valid_utf8(key)||key=="__proto__"||key=="prototype"||key=="constructor")return Result<void>::failure(sc_error("invalid_content","Invalid state key"));if(!store.count(key)&&store.size()>=l.max_mapping_properties)return Result<void>::failure(sc_error("limit_exceeded","State property budget exceeded"));auto v=validate_json(value,l);if(!v.ok)return v;auto old=store.find(key);if(old!=store.end()&&old->second==value)return Result<void>::success();if(revision>=9007199254740991ULL)return Result<void>::failure(sc_error("request_exhausted","State revision exhausted"));Object next=store;next[key]=value;auto bounded=validate_json(JsonValue(next),l);if(!bounded.ok)return bounded;store=std::move(next);revision++;return Result<void>::success();}
}
