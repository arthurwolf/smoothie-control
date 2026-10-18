#include "components.hpp"
#include <charconv>
// Strict JSON text reader (registry projections, parity fixtures) and the ECMAScript number-to-string rules the
// template expander needs so substituted numbers read back as the same double.
namespace smoothie_control::detail {
namespace {
struct Reader {
 const std::string& s;std::size_t i=0;int depth=0;std::string problem{};
 bool fail(const char* message){if(problem.empty())problem=message;return false;}
 void space(){while(i<s.size()&&(s[i]==' '||s[i]=='\t'||s[i]=='\n'||s[i]=='\r'))i++;}
 static void utf8(std::string& out,unsigned long cp){if(cp<0x80)out+=char(cp);else if(cp<0x800){out+=char(0xC0|(cp>>6));out+=char(0x80|(cp&0x3F));}else if(cp<0x10000){out+=char(0xE0|(cp>>12));out+=char(0x80|((cp>>6)&0x3F));out+=char(0x80|(cp&0x3F));}else{out+=char(0xF0|(cp>>18));out+=char(0x80|((cp>>12)&0x3F));out+=char(0x80|((cp>>6)&0x3F));out+=char(0x80|(cp&0x3F));}}
 bool hex4(unsigned long& out){if(i+4>s.size())return fail("Truncated unicode escape");out=0;for(int k=0;k<4;k++){char c=s[i+k];out<<=4;if(c>='0'&&c<='9')out|=unsigned(c-'0');else if(c>='a'&&c<='f')out|=unsigned(c-'a'+10);else if(c>='A'&&c<='F')out|=unsigned(c-'A'+10);else return fail("Bad unicode escape");}i+=4;return true;}
 bool text(std::string& out){
  if(i>=s.size()||s[i]!='"')return fail("Expected string");
  i++;
  while(i<s.size()){char c=s[i++];if(c=='"')return true;if(static_cast<unsigned char>(c)<0x20)return fail("Control character in string");
   if(c!='\\'){out+=c;continue;}
   if(i>=s.size())return fail("Truncated escape");
   char e=s[i++];
   switch(e){case '"':out+='"';break;case '\\':out+='\\';break;case '/':out+='/';break;case 'b':out+='\b';break;case 'f':out+='\f';break;case 'n':out+='\n';break;case 'r':out+='\r';break;case 't':out+='\t';break;
    case 'u':{unsigned long cp=0;if(!hex4(cp))return false;if(cp>=0xD800&&cp<0xDC00){unsigned long low=0;if(i+2<=s.size()&&s[i]=='\\'&&s[i+1]=='u'){i+=2;if(!hex4(low))return false;if(low<0xDC00||low>0xDFFF)return fail("Bad surrogate pair");cp=0x10000+((cp-0xD800)<<10)+(low-0xDC00);}else return fail("Lone surrogate");}else if(cp>=0xDC00&&cp<=0xDFFF)return fail("Lone surrogate");utf8(out,cp);break;}
    default:return fail("Bad escape");}
  }
  return fail("Unterminated string");}
 bool value(JsonValue& out){
  space();if(i>=s.size())return fail("Unexpected end of JSON");if(++depth>96)return fail("JSON nesting too deep");bool ok=value_inner(out);depth--;return ok;}
 bool value_inner(JsonValue& out){
  char c=s[i];
  if(c=='{'){i++;Object o;space();if(i<s.size()&&s[i]=='}'){i++;out=JsonValue(std::move(o));return true;}
   while(true){space();std::string key;if(!text(key))return false;space();if(i>=s.size()||s[i]!=':')return fail("Expected colon");i++;JsonValue v;if(!value(v))return false;if(o.count(key))return fail("Duplicate key");o.emplace(std::move(key),std::move(v));space();if(i>=s.size())return fail("Unterminated object");if(s[i]==','){i++;continue;}if(s[i]=='}'){i++;break;}return fail("Expected comma or brace");}
   out=JsonValue(std::move(o));return true;}
  if(c=='['){i++;Array a;space();if(i<s.size()&&s[i]==']'){i++;out=JsonValue(std::move(a));return true;}
   while(true){JsonValue v;if(!value(v))return false;a.push_back(std::move(v));space();if(i>=s.size())return fail("Unterminated array");if(s[i]==','){i++;continue;}if(s[i]==']'){i++;break;}return fail("Expected comma or bracket");}
   out=JsonValue(std::move(a));return true;}
  if(c=='"'){std::string t;if(!text(t))return false;out=JsonValue(std::move(t));return true;}
  if(s.compare(i,4,"true")==0){i+=4;out=JsonValue(true);return true;}
  if(s.compare(i,5,"false")==0){i+=5;out=JsonValue(false);return true;}
  if(s.compare(i,4,"null")==0){i+=4;out=JsonValue(nullptr);return true;}
  std::size_t start=i;if(i<s.size()&&s[i]=='-')i++;
  if(i>=s.size()||s[i]<'0'||s[i]>'9')return fail("Unexpected character");
  if(s[i]=='0')i++;else while(i<s.size()&&s[i]>='0'&&s[i]<='9')i++;
  if(i<s.size()&&s[i]=='.'){i++;if(i>=s.size()||s[i]<'0'||s[i]>'9')return fail("Bad fraction");while(i<s.size()&&s[i]>='0'&&s[i]<='9')i++;}
  if(i<s.size()&&(s[i]=='e'||s[i]=='E')){i++;if(i<s.size()&&(s[i]=='+'||s[i]=='-'))i++;if(i>=s.size()||s[i]<'0'||s[i]>'9')return fail("Bad exponent");while(i<s.size()&&s[i]>='0'&&s[i]<='9')i++;}
  double number=0;auto parsed=std::from_chars(s.data()+start,s.data()+i,number);if(parsed.ec==std::errc::result_out_of_range)return fail("Number out of range");if(parsed.ec!=std::errc()||parsed.ptr!=s.data()+i)return fail("Bad number");
  out=JsonValue(number);return true;}
};
}
Result<JsonValue> parse_json_text(const std::string& text){
 Reader reader{text,0,0,{}};JsonValue value;if(!reader.value(value))return Result<JsonValue>::failure(sc_error("invalid_content","JSON: "+reader.problem+" at byte "+std::to_string(reader.i)));
 reader.space();if(reader.i!=text.size())return Result<JsonValue>::failure(sc_error("invalid_content","JSON: trailing content at byte "+std::to_string(reader.i)));
 return Result<JsonValue>::success(std::move(value));}
std::string js_number_text(double value){
 if(value==0)return "0";
 if(!std::isfinite(value))return std::isnan(value)?"NaN":value<0?"-Infinity":"Infinity";
 char buffer[64];auto result=std::to_chars(buffer,buffer+sizeof buffer,std::fabs(value),std::chars_format::scientific);std::string sci(buffer,result.ptr);
 auto e=sci.find('e');std::string mantissa=sci.substr(0,e);int exponent=std::atoi(sci.c_str()+e+1);std::string digits;for(char c:mantissa)if(c!='.')digits+=c;
 const int k=int(digits.size()),n=exponent+1;std::string out=value<0?"-":"";
 if(k<=n&&n<=21){out+=digits;out.append(std::size_t(n-k),'0');}
 else if(0<n&&n<=21){out+=digits.substr(0,std::size_t(n));out+='.';out+=digits.substr(std::size_t(n));}
 else if(-6<n&&n<=0){out+="0.";out.append(std::size_t(-n),'0');out+=digits;}
 else{int x=n-1;out+=digits[0];if(k>1){out+='.';out+=digits.substr(1);}out+='e';out+=x<0?'-':'+';out+=std::to_string(x<0?-x:x);}
 return out;}
}
