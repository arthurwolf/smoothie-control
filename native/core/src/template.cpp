#include "components.hpp"
#include <charconv>
// Lexical side of component templates (components-v0.1 section 5): `{{placeholder}}` scanning and the decode-time
// condition grammar used by `if:` and `when:`. Mirrors packages/core/src/components/template.ts.
namespace smoothie_control::detail {
namespace {
bool lower(char c){return c>='a'&&c<='z';}
bool digit(char c){return c>='0'&&c<='9';}
bool body_char(char c){return lower(c)||digit(c)||c=='_';}
std::string trim_ascii(const std::string& s){std::size_t a=0,b=s.size();auto is_space=[](char c){return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\f'||c=='\v';};while(a<b&&is_space(s[a]))a++;while(b>a&&is_space(s[b-1]))b--;return s.substr(a,b-a);}
/** BODY = ^([a-z][a-z0-9_]*(?:\.[a-z0-9_]+)*)(?:\|([a-z]+))?$ */
bool parse_body(const std::string& body,Placeholder& out,std::string& filter_error){
 std::size_t i=0;if(i>=body.size()||!lower(body[i]))return false;
 std::string segment;while(i<body.size()&&body_char(body[i]))segment+=body[i++];out.path.push_back(segment);
 while(i<body.size()&&body[i]=='.'){i++;segment.clear();while(i<body.size()&&body_char(body[i]))segment+=body[i++];if(segment.empty())return false;out.path.push_back(segment);}
 if(i<body.size()&&body[i]=='|'){i++;std::string filter;while(i<body.size()&&lower(body[i]))filter+=body[i++];if(filter.empty())return false;if(filter!="auto"){filter_error="Unknown placeholder filter "+filter;return true;}out.filter=filter;}
 return i==body.size();}
}
ScanResult scan_placeholders(const std::string& text){
 ScanResult result;if(text.find("{{")==std::string::npos&&text.find("}}")==std::string::npos)return result;
 std::string rest;std::size_t at=0,i=0;
 while(i+1<text.size()){
  if(text[i]=='{'&&text[i+1]=='{'){std::size_t j=i+2;while(j<text.size()&&text[j]!='{'&&text[j]!='}')j++;
   if(j+1<text.size()&&text[j]=='}'&&text[j+1]=='}'){
    Placeholder ref;std::string filter_error;const std::string whole=text.substr(i,j+2-i);
    {const std::string body=trim_ascii(text.substr(i+2,j-i-2));
     if(!body.empty()&&body[0]=='='){const std::string expr=trim_ascii(body.substr(1));if(expr.empty()||expr.size()>256){result.ok=false;result.message="Malformed placeholder "+whole;return result;}
      ref.is_expr=true;ref.expr=expr;ref.start=i;ref.end=j+2;result.refs.push_back(std::move(ref));rest+=text.substr(at,i-at);i=j+2;at=i;continue;}}
    if(!parse_body(trim_ascii(text.substr(i+2,j-i-2)),ref,filter_error)){result.ok=false;result.message="Malformed placeholder "+whole;return result;}
    if(!filter_error.empty()){result.ok=false;result.message=filter_error;return result;}
    ref.start=i;ref.end=j+2;result.refs.push_back(std::move(ref));rest+=text.substr(at,i-at);i=j+2;at=i;continue;}
  }
  i++;
 }
 rest+=text.substr(at);
 if(rest.find("{{")!=std::string::npos||rest.find("}}")!=std::string::npos){result.ok=false;result.message="Unbalanced braces in template text";result.refs.clear();}
 return result;}
std::optional<std::string> literal_text(const JsonValue& value){
 if(std::holds_alternative<std::nullptr_t>(value.data))return std::string("null");
 if(auto n=std::get_if<double>(&value.data)){if(!std::isfinite(*n))return std::nullopt;std::string text=js_number_text(*n);return (*n<0||(*n==0&&std::signbit(*n)))?"("+text+")":text;}
 if(auto b=std::get_if<bool>(&value.data))return std::string(*b?"true":"false");
 if(auto s=std::get_if<std::string>(&value.data)){std::string out="'";for(char c:*s){if(c=='\\')out+="\\\\";else if(c=='\'')out+="\\'";else out+=c;}out+="'";return out;}
 return std::nullopt;}
std::optional<std::string> plain_text(const JsonValue& value){
 if(auto s=std::get_if<std::string>(&value.data))return *s;
 if(auto n=std::get_if<double>(&value.data))return std::isfinite(*n)?std::optional<std::string>(js_number_text(*n)):std::nullopt;
 if(auto b=std::get_if<bool>(&value.data))return std::string(*b?"true":"false");
 return std::nullopt;}
namespace {
struct Token {enum class Kind{ref,lit,unset,op};Kind kind=Kind::op;Placeholder ref;JsonValue value;std::string op;};
/** First UTF-8 sequence of the text (the TypeScript message shows the first UTF-16 unit). */
std::string first_character(const std::string& s){if(s.empty())return "";std::size_t n=1;unsigned char c=static_cast<unsigned char>(s[0]);if(c>=0xF0)n=4;else if(c>=0xE0)n=3;else if(c>=0xC0)n=2;return s.substr(0,std::min(n,s.size()));}
bool tokenize(const std::string& text,std::vector<Token>& tokens,std::string& problem){
 std::size_t i=0;
 while(i<text.size()){
  char c=text[i];
  if(c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\f'||c=='\v'){i++;continue;}
  if(c=='{'&&i+1<text.size()&&text[i+1]=='{'){std::size_t j=i+2;while(j<text.size()&&text[j]!='{'&&text[j]!='}')j++;if(j+1<text.size()&&text[j]=='}'&&text[j+1]=='}'){auto s=scan_placeholders(text.substr(i,j+2-i));if(!s.ok||s.refs.size()!=1){problem=s.ok?"Malformed placeholder":s.message;return false;}Token t;t.kind=Token::Kind::ref;t.ref=s.refs[0];tokens.push_back(std::move(t));i=j+2;continue;}}
  if(c=='\''||c=='"'){std::size_t j=i+1;bool closed=false;while(j<text.size()){if(text[j]=='\\'){if(j+1>=text.size())break;j+=2;continue;}if(text[j]==c){closed=true;break;}j++;}
   if(closed){std::string out;for(std::size_t k=i+1;k<j;k++){if(text[k]=='\\'&&k+1<j){out+=text[k+1];k++;}else out+=text[k];}Token t;t.kind=Token::Kind::lit;t.value=JsonValue(out);tokens.push_back(std::move(t));i=j+1;continue;}}
  {std::size_t j=i;if(j<text.size()&&text[j]=='-')j++;
   if(j<text.size()&&digit(text[j])){if(text[j]=='0')j++;else while(j<text.size()&&digit(text[j]))j++;
    if(j+1<text.size()&&text[j]=='.'&&digit(text[j+1])){j++;while(j<text.size()&&digit(text[j]))j++;}
    double number=0;std::string piece=text.substr(i,j-i);std::from_chars(piece.data(),piece.data()+piece.size(),number);Token t;t.kind=Token::Kind::lit;t.value=JsonValue(number);tokens.push_back(std::move(t));i=j;continue;}}
  if(lower(c)){std::size_t j=i;while(j<text.size()&&lower(text[j]))j++;std::string word=text.substr(i,j-i);Token t;if(word=="true"||word=="false"){t.kind=Token::Kind::lit;t.value=JsonValue(word=="true");}else if(word=="unset")t.kind=Token::Kind::unset;else{problem="Unknown word "+word+" in condition";return false;}tokens.push_back(std::move(t));i=j;continue;}
  {static const char* ops[]={"==","!=","<=",">=","&&","||","<",">","!","(",")"};bool found=false;for(const char* op:ops){std::size_t n=std::char_traits<char>::length(op);if(text.compare(i,n,op)==0){Token t;t.kind=Token::Kind::op;t.op=op;tokens.push_back(std::move(t));i+=n;found=true;break;}}if(found)continue;}
  problem="Unexpected character "+first_character(text.substr(i))+" in condition";return false;
 }
 return true;}
/** A condition operand: a value, "unset", or a bound prop (only its presence may be tested). */
struct Operand {enum class Kind{value,unset,bound};Kind kind=Kind::unset;JsonValue value;};
struct Evaluator {
 std::vector<Token> tokens;const Resolver& resolve;std::size_t position=0;std::string problem;bool has_problem=false;
 std::optional<Operand> fail(const std::string& message){if(!has_problem){problem=message;has_problem=true;}return std::nullopt;}
 std::optional<bool> fail_bool(const std::string& message){fail(message);return std::nullopt;}
 const Token* peek() const{return position<tokens.size()?&tokens[position]:nullptr;}
 bool take_op(const char* op){auto t=peek();if(t&&t->kind==Token::Kind::op&&t->op==op){position++;return true;}return false;}
 std::optional<Operand> operand(const Token& token){
  Operand o;if(token.kind==Token::Kind::lit){o.kind=Operand::Kind::value;o.value=token.value;return o;}if(token.kind==Token::Kind::unset){o.kind=Operand::Kind::unset;return o;}
  if(token.kind==Token::Kind::ref){auto r=resolve(token.ref);if(r.kind==Resolved::Kind::error)return fail(r.text);if(r.kind==Resolved::Kind::lookup)return fail("A state lookup is not available in decode-time conditions");if(r.kind==Resolved::Kind::unset){o.kind=Operand::Kind::unset;return o;}if(r.kind==Resolved::Kind::bound){o.kind=Operand::Kind::bound;return o;}o.kind=Operand::Kind::value;o.value=r.value;return o;}
  return std::nullopt;}
 std::optional<bool> truth(const std::optional<Operand>& o,const char* what){
  if(!o)return std::nullopt;
  if(o->kind==Operand::Kind::unset)return false;
  if(o->kind==Operand::Kind::bound)return fail_bool(std::string("A bound prop cannot be used as a value in ")+what+"; only compare it with unset");
  auto b=std::get_if<bool>(&o->value.data);if(!b)return fail_bool(std::string(what)+" needs a boolean");return *b;}
 std::optional<Operand> boolean_operand(bool v){Operand o;o.kind=Operand::Kind::value;o.value=JsonValue(v);return o;}
 std::optional<Operand> unary(){
  auto token=peek();if(!token)return fail("Condition ends unexpectedly");
  if(token->kind==Token::Kind::op&&token->op=="!"){position++;auto inner=unary();auto b=truth(inner,"!");if(!b)return std::nullopt;return boolean_operand(!*b);}
  if(token->kind==Token::Kind::op&&token->op=="("){position++;auto v=disjunction();if(!take_op(")"))return fail("Missing closing parenthesis");if(!v)return std::nullopt;return boolean_operand(*v);}
  if(token->kind==Token::Kind::op)return fail("Unexpected "+token->op);
  position++;return operand(*token);}
 std::optional<bool> equal(const Operand& a,const Operand& b){
  if(a.kind==Operand::Kind::unset||b.kind==Operand::Kind::unset){const Operand& other=a.kind==Operand::Kind::unset?b:a;if(other.kind==Operand::Kind::unset)return true;return false;}
  if(a.kind==Operand::Kind::bound||b.kind==Operand::Kind::bound)return fail_bool("A bound prop can only be compared with unset");
  if(std::holds_alternative<JsonValue::Array>(a.value.data)||std::holds_alternative<JsonValue::Object>(a.value.data)||std::holds_alternative<JsonValue::Array>(b.value.data)||std::holds_alternative<JsonValue::Object>(b.value.data))return false;
  return a.value==b.value;}
 std::optional<Operand> compare(){
  auto left=unary();auto token=peek();
  if(token&&token->kind==Token::Kind::op&&(token->op=="=="||token->op=="!="||token->op=="<"||token->op=="<="||token->op==">"||token->op==">=")){
   const std::string op=token->op;position++;auto right=unary();if(!left||!right)return std::nullopt;
   if(op=="=="||op=="!="){
    bool presence_left=left->kind==Operand::Kind::unset,presence_right=right->kind==Operand::Kind::unset;
    if((left->kind==Operand::Kind::bound||right->kind==Operand::Kind::bound)&&!(presence_left||presence_right))return fail("A bound prop can only be compared with unset");
    auto same=equal(*left,*right);if(!same)return std::nullopt;return boolean_operand(op=="=="?*same:!*same);}
   if(left->kind!=Operand::Kind::value||right->kind!=Operand::Kind::value)return boolean_operand(false);
   const JsonValue& a=left->value;const JsonValue& b=right->value;
   if(std::holds_alternative<double>(a.data)&&std::holds_alternative<double>(b.data)){double x=std::get<double>(a.data),y=std::get<double>(b.data);return boolean_operand(op=="<"?x<y:op=="<="?x<=y:op==">"?x>y:x>=y);}
   if(std::holds_alternative<std::string>(a.data)&&std::holds_alternative<std::string>(b.data)){const auto& x=std::get<std::string>(a.data);const auto& y=std::get<std::string>(b.data);return boolean_operand(op=="<"?x<y:op=="<="?x<=y:op==">"?x>y:x>=y);}
   return fail("Ordering comparison needs two numbers or two strings");}
  return left;}
 std::optional<bool> conjunction(){
  auto first=truth(compare(),"&&");if(!first)return std::nullopt;bool value=*first;
  while(take_op("&&")){auto next=truth(compare(),"&&");if(!next)return std::nullopt;value=value&&*next;}
  return value;}
 std::optional<bool> disjunction(){
  auto first=conjunction();if(!first)return std::nullopt;bool value=*first;
  while(take_op("||")){auto next=conjunction();if(!next)return std::nullopt;value=value||*next;}
  return value;}
};
}
ConditionResult evaluate_condition(const std::string& text,const Resolver& resolve){
 ConditionResult out;if(text.size()>512){out.message="Condition is too long";return out;}
 Evaluator evaluator{{},resolve,0,{},false};std::string problem;if(!tokenize(text,evaluator.tokens,problem)){out.message=problem;return out;}
 auto result=evaluator.disjunction();
 if(evaluator.has_problem){out.message=evaluator.problem;return out;}
 if(evaluator.position<evaluator.tokens.size()){out.message="Unexpected trailing tokens in condition";return out;}
 if(!result){out.message="Condition could not be evaluated";return out;}
 out.ok=true;out.value=*result;return out;}

// ---- decode-time arithmetic: {{= expr}} (components-v0.1 section 10.7) ----
namespace {
struct FoldTok {enum class Kind{num,str,id,op};Kind kind=Kind::op;double number=0;std::string text;};
/** Value of one operand: nullopt is "unset". */
using FoldValue=std::optional<JsonValue>;
struct Folder {
 const Resolver& resolve;std::vector<FoldTok> tokens;std::size_t at=0;int depth=0;std::string problem;bool failed=false;
 explicit Folder(const Resolver& r):resolve(r){}
 void fail(const std::string& message){if(!failed){failed=true;problem=message;}}
 bool tokenize(const std::string& text){
  std::size_t i=0;
  while(i<text.size()){
   char c=text[i];
   if(c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\f'||c=='\v'){i++;continue;}
   if(digit(c)){std::size_t j=i;if(text[j]=='0')j++;else while(j<text.size()&&digit(text[j]))j++;
    if(j+1<text.size()&&text[j]=='.'&&digit(text[j+1])){j++;while(j<text.size()&&digit(text[j]))j++;}
    FoldTok t;t.kind=FoldTok::Kind::num;const std::string piece=text.substr(i,j-i);std::from_chars(piece.data(),piece.data()+piece.size(),t.number);tokens.push_back(std::move(t));i=j;continue;}
   if(c=='\''||c=='"'){std::size_t j=i+1;bool closed=false;while(j<text.size()){if(text[j]=='\\'){if(j+1>=text.size())break;j+=2;continue;}if(text[j]==c){closed=true;break;}j++;}
    if(closed){FoldTok t;t.kind=FoldTok::Kind::str;for(std::size_t k=i+1;k<j;k++){if(text[k]=='\\'&&k+1<j){t.text+=text[k+1];k++;}else t.text+=text[k];}tokens.push_back(std::move(t));i=j+1;continue;}}
   if(lower(c)||c=='_'){std::size_t j=i;auto id_char=[&](char ch){return lower(ch)||digit(ch)||ch=='_';};while(j<text.size()&&id_char(text[j]))j++;
    while(j+1<text.size()&&text[j]=='.'&&id_char(text[j+1])){j++;while(j<text.size()&&id_char(text[j]))j++;}
    FoldTok t;t.kind=FoldTok::Kind::id;t.text=text.substr(i,j-i);tokens.push_back(std::move(t));i=j;continue;}
   {static const char* ops[]={"==","!=","<=",">=","&&","||","-","+","*","/","%","<",">","!","(",")",","};bool found=false;for(const char* op:ops){const std::size_t n=std::char_traits<char>::length(op);if(text.compare(i,n,op)==0){FoldTok t;t.kind=FoldTok::Kind::op;t.text=op;tokens.push_back(std::move(t));i+=n;found=true;break;}}if(found)continue;}
   fail("Unexpected character "+first_character(text.substr(i))+" in arithmetic");return false;
  }
  return true;}
 const FoldTok* peek() const{return at<tokens.size()?&tokens[at]:nullptr;}
 bool op(const char* v){auto t=peek();if(t&&t->kind==FoldTok::Kind::op&&t->text==v){at++;return true;}return false;}
 double num(const FoldValue& v,const std::string& what){if(!v){fail(what+" needs a number");return 0;}auto n=std::get_if<double>(&v->data);if(!n||!std::isfinite(*n)){fail(what+" needs a number");return 0;}return *n;}
 double fin(double v){if(!std::isfinite(v)||std::fabs(v)>16777216){fail("Arithmetic result is out of range");return 0;}return v;}
 bool boolean(const FoldValue& v,const std::string& what){if(!v){fail(what+" needs a boolean");return false;}auto b=std::get_if<bool>(&v->data);if(!b){fail(what+" needs a boolean");return false;}return *b;}
 void enter(){if(++depth>16)fail("Arithmetic is nested too deeply");}
 FoldValue name(const std::string& id){
  Placeholder ref;std::size_t from=0;while(true){std::size_t dot=id.find('.',from);if(dot==std::string::npos){ref.path.push_back(id.substr(from));break;}ref.path.push_back(id.substr(from,dot-from));from=dot+1;}
  auto r=resolve(ref);
  if(r.kind==Resolved::Kind::error){fail(r.text);return std::nullopt;}
  if(r.kind==Resolved::Kind::unset)return std::nullopt;
  if(r.kind==Resolved::Kind::bound){fail("Bound prop "+id+" cannot be used in decode-time arithmetic");return std::nullopt;}
  if(r.kind==Resolved::Kind::lookup){fail("State lookup "+id+" cannot be used in decode-time arithmetic");return std::nullopt;}
  return r.value;}
 static FoldValue of(double v){return JsonValue(v);}
 static FoldValue of(bool v){return JsonValue(v);}
 FoldValue primary(){
  if(at>=tokens.size()){fail("Arithmetic ends unexpectedly");return std::nullopt;}
  const FoldTok t=tokens[at++];
  if(t.kind==FoldTok::Kind::num)return of(t.number);
  if(t.kind==FoldTok::Kind::str)return JsonValue(t.text);
  if(t.kind==FoldTok::Kind::op){
   if(t.text=="("){enter();auto v=disjunction();depth--;if(failed)return std::nullopt;if(!op(")")){fail("Missing closing parenthesis");return std::nullopt;}return v;}
   fail("Unexpected "+t.text);return std::nullopt;}
  if(t.text=="true"){return of(true);}
  if(t.text=="false"){return of(false);}
  if(t.text=="unset"){return std::nullopt;}
  if(op("(")){
   if(t.text=="len"){
    const FoldTok* id=at<tokens.size()?&tokens[at++]:nullptr;if(!id||id->kind!=FoldTok::Kind::id){fail("len takes a prop name");return std::nullopt;}
    if(!op(")")){fail("Missing closing parenthesis");return std::nullopt;}
    auto v=name(id->text);if(failed)return std::nullopt;
    if(!v)return of(0.0);
    if(auto a=std::get_if<Array>(&v->data))return of(double(a->size()));
    if(auto s=std::get_if<std::string>(&v->data)){std::size_t n=0;for(char ch:*s)if((static_cast<unsigned char>(ch)&0xC0)!=0x80)n++;return of(double(n));}
    fail("len needs a list or text");return std::nullopt;}
   if(t.text=="if"){
    enter();auto c=disjunction();const bool cond=boolean(c,"if");if(failed)return std::nullopt;
    if(!op(",")){fail("if takes three arguments");return std::nullopt;}
    auto a=disjunction();if(failed)return std::nullopt;
    if(!op(",")){fail("if takes three arguments");return std::nullopt;}
    auto b=disjunction();depth--;if(failed)return std::nullopt;
    if(!op(")")){fail("Missing closing parenthesis");return std::nullopt;}
    return cond?a:b;}
   struct Arity {const char* name;std::size_t lo,hi;};
   static const Arity kArity[]={{"min",2,8},{"max",2,8},{"abs",1,1},{"floor",1,1},{"ceil",1,1},{"round",1,1},{"clamp",3,3}};
   const Arity* arity=nullptr;for(const auto& a:kArity)if(t.text==a.name)arity=&a;
   if(!arity){fail("Unknown function "+t.text);return std::nullopt;}
   std::vector<FoldValue> args;
   if(!op(")")){do{enter();args.push_back(disjunction());depth--;if(failed)return std::nullopt;}while(op(","));if(!op(")")){fail("Missing closing parenthesis");return std::nullopt;}}
   if(args.size()<arity->lo||args.size()>arity->hi){fail(t.text+" takes "+(arity->lo==arity->hi?std::to_string(arity->lo):std::to_string(arity->lo)+" to "+std::to_string(arity->hi))+" arguments");return std::nullopt;}
   std::vector<double> n;for(const auto& a:args){n.push_back(num(a,t.text));if(failed)return std::nullopt;}
   double result=0;
   if(t.text=="min"){result=n[0];for(double x:n)result=std::min(result,x);}
   else if(t.text=="max"){result=n[0];for(double x:n)result=std::max(result,x);}
   else if(t.text=="abs")result=std::fabs(n[0]);
   else if(t.text=="floor")result=std::floor(n[0]);
   else if(t.text=="ceil")result=std::ceil(n[0]);
   else if(t.text=="round")result=std::floor(n[0]+0.5);
   else result=std::max(n[1],std::min(n[2],n[0]));
   return of(fin(result));}
  return name(t.text);}
 FoldValue unary(){
  if(op("-")){enter();auto v=unary();const double n=num(v,"-");depth--;if(failed)return std::nullopt;return of(fin(-n));}
  if(op("!")){enter();auto v=unary();const bool b=boolean(v,"!");depth--;if(failed)return std::nullopt;return of(!b);}
  return primary();}
 FoldValue multiplicative(){
  auto left=unary();
  for(;;){if(failed)return std::nullopt;auto t=peek();if(!t||t->kind!=FoldTok::Kind::op||(t->text!="*"&&t->text!="/"&&t->text!="%"))return left;
   const std::string o=t->text;at++;const double l=num(left,o);if(failed)return std::nullopt;auto right=unary();const double r=num(right,o);if(failed)return std::nullopt;
   if((o=="/"||o=="%")&&r==0){fail("Division by zero");return std::nullopt;}
   left=of(fin(o=="*"?l*r:o=="/"?l/r:l-std::trunc(l/r)*r));}}
 FoldValue additive(){
  auto left=multiplicative();
  for(;;){if(failed)return std::nullopt;auto t=peek();if(!t||t->kind!=FoldTok::Kind::op||(t->text!="+"&&t->text!="-"))return left;
   const std::string o=t->text;at++;auto right=multiplicative();if(failed)return std::nullopt;
   const bool text_left=left&&std::holds_alternative<std::string>(left->data),text_right=right&&std::holds_alternative<std::string>(right->data);
   if(o=="+"&&(text_left||text_right)){
    std::optional<std::string> a,b;if(left)a=plain_text(*left);if(right)b=plain_text(*right);
    if(!a||!b){fail("+ needs numbers or text");return std::nullopt;}left=JsonValue(*a+*b);}
   else{const double l=num(left,o),r=num(right,o);if(failed)return std::nullopt;left=of(fin(o=="+"?l+r:l-r));}}}
 FoldValue relational(){
  auto left=additive();
  for(;;){if(failed)return std::nullopt;auto t=peek();if(!t||t->kind!=FoldTok::Kind::op||(t->text!="<"&&t->text!="<="&&t->text!=">"&&t->text!=">="))return left;
   const std::string o=t->text;at++;auto right=additive();if(failed)return std::nullopt;
   auto compare=[&](auto a,auto b){return o=="<"?a<b:o=="<="?a<=b:o==">"?a>b:a>=b;};
   if(left&&right&&std::holds_alternative<double>(left->data)&&std::holds_alternative<double>(right->data))left=of(compare(std::get<double>(left->data),std::get<double>(right->data)));
   else if(left&&right&&std::holds_alternative<std::string>(left->data)&&std::holds_alternative<std::string>(right->data))left=of(compare(std::get<std::string>(left->data),std::get<std::string>(right->data)));
   else{fail("Ordering comparison needs two numbers or two texts");return std::nullopt;}}}
 FoldValue equality(){
  auto left=relational();
  for(;;){if(failed)return std::nullopt;auto t=peek();if(!t||t->kind!=FoldTok::Kind::op||(t->text!="=="&&t->text!="!="))return left;
   const std::string o=t->text;at++;auto right=relational();if(failed)return std::nullopt;
   bool same=false;
   if(!left&&!right)same=true;
   else if(left&&right&&!std::holds_alternative<Array>(left->data)&&!std::holds_alternative<Object>(left->data)&&!std::holds_alternative<Array>(right->data)&&!std::holds_alternative<Object>(right->data))same=left->data==right->data;
   left=of(o=="=="?same:!same);}}
 FoldValue conjunction(){
  auto left=equality();
  while(!failed&&op("&&")){auto right=equality();if(failed)return std::nullopt;const bool l=boolean(left,"&&");if(failed)return std::nullopt;bool r=false;if(l){r=boolean(right,"&&");if(failed)return std::nullopt;}left=of(l&&r);}
  return left;}
 FoldValue disjunction(){
  auto left=conjunction();
  while(!failed&&op("||")){auto right=conjunction();if(failed)return std::nullopt;const bool l=boolean(left,"||");if(failed)return std::nullopt;bool r=false;if(!l){r=boolean(right,"||");if(failed)return std::nullopt;}left=of(l||r);}
  return left;}
};
}
FoldResult fold_expression(const std::string& text,const Resolver& resolve){
 FoldResult out;Folder folder(resolve);
 if(!folder.tokenize(text)){out.message=folder.problem;return out;}
 auto value=folder.disjunction();
 if(folder.failed){out.message=folder.problem;return out;}
 if(folder.at<folder.tokens.size()){out.message="Unexpected trailing tokens in arithmetic";return out;}
 if(!value){out.message="Arithmetic produced an unset value";return out;}
 if(std::holds_alternative<Array>(value->data)||std::holds_alternative<Object>(value->data)){out.message="Arithmetic must produce a number, text or boolean";return out;}
 out.ok=true;out.value=*value;return out;}
}
