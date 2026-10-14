#include "internal.hpp"
#include <cmath>
#include <charconv>
#include <system_error>
#include <cstdio>
#include <algorithm>
namespace smoothie_control::plugins {
namespace {
struct Reader {
 const Bytes& bytes;const Budgets& limits;std::size_t at=0,nodes=0;ScError error;
 bool fail(const char* message){if(error.code.empty())error=sc_error("invalid_envelope",message);return false;}
 void ws(){while(at<bytes.size()&&(bytes[at]==' '||bytes[at]=='\t'||bytes[at]=='\r'||bytes[at]=='\n'))++at;}
 bool take(char c){ws();if(at<bytes.size()&&bytes[at]==c){++at;return true;}return false;}
 bool hex(U32& cp){cp=0;for(unsigned n=0;n<4;++n){if(at>=bytes.size())return fail("Truncated Unicode escape");auto c=bytes[at++];unsigned v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;if(v>15)return fail("Invalid Unicode escape");cp=(cp<<4)|v;}return true;}
 void append(std::string& s,U32 cp){if(cp<128)s.push_back(char(cp));else if(cp<2048){s.push_back(char(0xc0|(cp>>6)));s.push_back(char(0x80|(cp&63)));}else if(cp<65536){s.push_back(char(0xe0|(cp>>12)));s.push_back(char(0x80|((cp>>6)&63)));s.push_back(char(0x80|(cp&63)));}else{s.push_back(char(0xf0|(cp>>18)));s.push_back(char(0x80|((cp>>12)&63)));s.push_back(char(0x80|((cp>>6)&63)));s.push_back(char(0x80|(cp&63)));}}
 bool string(std::string& s){
  if(!take('"'))return fail("Expected string");
  while(at<bytes.size()){
   auto c=bytes[at++];if(c=='"')return utf8(s)||fail("Invalid UTF-8");if(c<32)return fail("Control in string");
   if(c!='\\'){s.push_back(char(c));continue;}if(at>=bytes.size())return fail("Truncated escape");c=bytes[at++];
   switch(c){case '"':case '\\':case '/':s.push_back(char(c));break;case 'b':s+='\b';break;case 'f':s+='\f';break;case 'n':s+='\n';break;case 'r':s+='\r';break;case 't':s+='\t';break;
   case 'u':{U32 cp=0;if(!hex(cp))return false;if(cp>=0xd800&&cp<=0xdbff){if(at+2>bytes.size()||bytes[at++]!='\\'||bytes[at++]!='u')return fail("Missing low surrogate");U32 low=0;if(!hex(low)||low<0xdc00||low>0xdfff)return fail("Invalid low surrogate");cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);}else if(cp>=0xdc00&&cp<=0xdfff)return fail("Unpaired surrogate");append(s,cp);break;}
   default:return fail("Invalid escape");}
  }return fail("Unterminated string");
 }
 bool value(JsonValue& out,std::size_t depth){
  ws();if(depth>limits.json_depth||++nodes>limits.json_bytes)return fail("JSON structure budget");if(at>=bytes.size())return fail("Truncated JSON");auto c=bytes[at];
  if(c=='"'){std::string s;if(!string(s))return false;out=JsonValue(std::move(s));return true;}
  if(c=='{'){
   ++at;JsonValue::Object object;if(take('}')){out=JsonValue(std::move(object));return true;}
   for(;;){std::string key;if(!string(key)||!take(':'))return fail("Object syntax");if(object.size()>=256)return fail("Mapping property limit");if(object.count(key))return fail("Duplicate JSON key");JsonValue item;if(!value(item,depth+1))return false;object.emplace(std::move(key),std::move(item));if(take('}'))break;if(!take(','))return fail("Object delimiter");}out=JsonValue(std::move(object));return true;
  }
  if(c=='['){++at;JsonValue::Array array;if(take(']')){out=JsonValue(std::move(array));return true;}for(;;){JsonValue item;if(!value(item,depth+1))return false;array.push_back(std::move(item));if(take(']'))break;if(!take(','))return fail("Array delimiter");}out=JsonValue(std::move(array));return true;}
  for(const char* literal:{"true","false","null"}){std::size_t length=std::char_traits<char>::length(literal);if(length<=bytes.size()-at&&std::equal(literal,literal+length,bytes.begin()+at)){at+=length;out=literal[0]=='n'?JsonValue():JsonValue(literal[0]=='t');return true;}}
  const auto begin=at;if(bytes[at]=='-')++at;if(at>=bytes.size())return fail("Truncated number");
  if(bytes[at]=='0')++at;else{if(bytes[at]<'1'||bytes[at]>'9')return fail("Expected number");while(at<bytes.size()&&bytes[at]>='0'&&bytes[at]<='9')++at;}
  if(at<bytes.size()&&bytes[at]=='.'){++at;auto before=at;while(at<bytes.size()&&bytes[at]>='0'&&bytes[at]<='9')++at;if(before==at)return fail("Fraction syntax");}
  if(at<bytes.size()&&(bytes[at]=='e'||bytes[at]=='E')){++at;if(at<bytes.size()&&(bytes[at]=='+'||bytes[at]=='-'))++at;auto before=at;while(at<bytes.size()&&bytes[at]>='0'&&bytes[at]<='9')++at;if(before==at)return fail("Exponent syntax");}
  std::string token(bytes.begin()+begin,bytes.begin()+at);double n=0;auto parsed=std::from_chars(token.data(),token.data()+token.size(),n,std::chars_format::general);
  if(parsed.ec==std::errc::result_out_of_range){
   // from_chars reports underflow as range failure; JSON binary64 semantics retain signed zero.
   std::size_t start=token[0]=='-'?1:0,exponent_at=token.find_first_of("eE"),dot=token.find('.');auto mantissa_end=exponent_at==std::string::npos?token.size():exponent_at;auto integers=(dot==std::string::npos||dot>mantissa_end?mantissa_end:dot)-start;std::size_t leading=0;bool nonzero=false;
   for(auto p=start;p<mantissa_end;++p){if(token[p]=='.')continue;if(token[p]!='0'){nonzero=true;break;}++leading;}
   int exponent=0;if(exponent_at!=std::string::npos){auto p=exponent_at+1;bool negative=token[p]=='-';if(token[p]=='+'||negative)++p;for(;p<token.size();++p)if(exponent<1000000)exponent=exponent*10+token[p]-'0';if(negative)exponent=-exponent;}
   if(nonzero&&std::int64_t(integers)-std::int64_t(leading)-1+exponent>=-308)return fail("Number outside exact range");
   n=start?-0.0:0.0;
  }else if(parsed.ec!=std::errc()||parsed.ptr!=token.data()+token.size())return fail("Number syntax");
  if(!std::isfinite(n)||(std::floor(n)==n&&std::abs(n)>9007199254740991.0))return fail("Number outside exact range");
  out=JsonValue(n);
  return true;
 }
};
struct Writer {
 Bytes bytes;const Budgets& limits;bool valid=true;
 void append(const std::string& s){if(s.size()>limits.json_bytes-bytes.size()){valid=false;return;}bytes.insert(bytes.end(),s.begin(),s.end());}
 void string(const std::string& s){if(!utf8(s)){valid=false;return;}append("\"");for(unsigned char c:s){switch(c){case '"':append("\\\"");break;case '\\':append("\\\\");break;default:if(c<32){char text[7];std::snprintf(text,sizeof(text),"\\u%04x",c);append(text);}else append(std::string(1,char(c)));}}append("\"");}
 void value(const JsonValue& v,std::size_t depth){if(!valid)return;if(depth>limits.json_depth){valid=false;return;}std::visit([&](const auto& item){using T=std::decay_t<decltype(item)>;
  if constexpr(std::is_same_v<T,std::nullptr_t>)append("null");else if constexpr(std::is_same_v<T,bool>)append(item?"true":"false");else if constexpr(std::is_same_v<T,double>){if(!std::isfinite(item)||(std::floor(item)==item&&std::abs(item)>9007199254740991.0)){valid=false;return;}char text[32];auto encoded=std::to_chars(text,text+sizeof(text),item,std::chars_format::general);if(encoded.ec!=std::errc()){valid=false;return;}append(std::string(text,encoded.ptr));}else if constexpr(std::is_same_v<T,std::string>)string(item);else if constexpr(std::is_same_v<T,JsonValue::Array>){append("[");bool first=true;for(const auto& child:item){if(!first)append(",");first=false;value(child,depth+1);}append("]");}else{if(item.size()>256){valid=false;return;}append("{");bool first=true;for(const auto& pair:item){if(!first)append(",");first=false;string(pair.first);append(":");value(pair.second,depth+1);}append("}");}},v.data);
 }
};
}
bool utf8(const std::string& s){for(std::size_t at=0;at<s.size();){U32 cp=static_cast<unsigned char>(s[at++]);if(cp<128)continue;unsigned count=cp>=0xc2&&cp<=0xdf?1:cp>=0xe0&&cp<=0xef?2:cp>=0xf0&&cp<=0xf4?3:0;if(!count||count>s.size()-at)return false;U32 minimum=count==1?0x80:count==2?0x800:0x10000;cp&=count==1?31:count==2?15:7;for(unsigned n=0;n<count;++n){auto next=static_cast<unsigned char>(s[at++]);if((next&0xc0)!=0x80)return false;cp=(cp<<6)|(next&63);}if(cp<minimum||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;}return true;}
Result<JsonValue> decode_json(const Bytes& bytes,const Budgets& limits){if(bytes.size()>limits.json_bytes)return Result<JsonValue>::failure(sc_error("resource_exhausted","JSON bytes"));Reader reader{bytes,limits};JsonValue value;if(!reader.value(value,0))return Result<JsonValue>::failure(reader.error);reader.ws();if(reader.at!=bytes.size())return Result<JsonValue>::failure(sc_error("invalid_envelope","Trailing JSON"));return Result<JsonValue>::success(std::move(value));}
Result<Bytes> encode_json(const JsonValue& value,const Budgets& limits){Writer writer{{},limits};writer.value(value,0);return writer.valid?Result<Bytes>::success(std::move(writer.bytes)):Result<Bytes>::failure(sc_error("invalid_envelope","Cannot encode bounded JSON"));}
const JsonValue* field(const JsonValue& value,const std::string& name){auto object=std::get_if<JsonValue::Object>(&value.data);if(!object)return nullptr;auto it=object->find(name);return it==object->end()?nullptr:&it->second;}
std::optional<std::string> text(const JsonValue* value){if(value)if(auto p=std::get_if<std::string>(&value->data))return *p;return {};}
std::optional<double> number(const JsonValue* value){if(value)if(auto p=std::get_if<double>(&value->data))return *p;return {};}
bool fields(const JsonValue& value,std::initializer_list<const char*> allowed,std::initializer_list<const char*> required){auto o=std::get_if<JsonValue::Object>(&value.data);if(!o)return false;for(const auto& pair:*o){bool found=false;for(auto key:allowed)found|=pair.first==key;if(!found)return false;}for(auto key:required)if(!o->count(key))return false;return true;}
Result<Bytes> request_bytes(const GuestRequest& request,const Budgets& limits){return encode_json(JsonValue::Object{{"abi_version",1},{"request_id",0},{"operation",request.operation},{"payload",request.payload}},limits);}
Result<GuestRequest> decode_request(const Bytes& bytes,const Budgets& limits){auto parsed=decode_json(bytes,limits);if(!parsed.ok)return Result<GuestRequest>::failure(parsed.error);const auto& v=parsed.value;if(!fields(v,{"abi_version","request_id","operation","payload"},{"abi_version","request_id","operation","payload"}))return Result<GuestRequest>::failure(sc_error("invalid_envelope","Request fields"));if(number(field(v,"abi_version"))!=1)return Result<GuestRequest>::failure(sc_error("unsupported_abi","ABI version"));if(number(field(v,"request_id"))!=0)return Result<GuestRequest>::failure(sc_error("invalid_identity","Guest request_id must be zero"));auto operation=text(field(v,"operation"));static const std::set<std::string> operations={"scene.present","navigation.request","dialog.open","dialog.close","state.get","state.set","machine.request","sound.play","asset.read","lifecycle.finish"};if(!operation||!operations.count(*operation))return Result<GuestRequest>::failure(sc_error("unsupported_operation","Unknown operation"));const auto* payload=field(v,"payload");if(!payload||!std::holds_alternative<JsonValue::Object>(payload->data))return Result<GuestRequest>::failure(sc_error("invalid_payload","Object payload required"));return Result<GuestRequest>::success({*operation,0,*payload});}
I32 abi_status(const ScError& e){if(e.code.find("denied")!=std::string::npos||e.code.find("permission")!=std::string::npos||e.code.find("capability")!=std::string::npos)return -4;if(e.code.find("exhaust")!=std::string::npos||e.code.find("limit")!=std::string::npos||e.code.find("queue")!=std::string::npos)return -5;if(e.code.find("unsupported")!=std::string::npos)return -3;if(e.code.find("retired")!=std::string::npos||e.code=="disposed")return -8;if(e.code.find("state")!=std::string::npos)return -6;if(e.code.find("identity")!=std::string::npos)return -7;if(e.code.find("unavailable")!=std::string::npos)return -9;if(e.code.find("internal")!=std::string::npos)return -10;return -1;}
Result<Budgets> budgets(const PluginConfig& config){Budgets b;b.module_bytes=config.limits.max_module_bytes;b.memory_pages=config.limits.max_memory_pages;b.stack_bytes=config.limits.max_stack_bytes;b.json_bytes=config.limits.max_event_bytes;b.queue_depth=config.limits.max_queue_depth;b.pending_requests=b.queue_depth;b.scene_nodes=config.limits.max_scene_nodes;b.handles=config.limits.max_handles;b.asset_bytes=std::min<std::size_t>(1024,config.limits.max_asset_bytes);b.calls_per_turn=config.limits.max_guest_calls;b.deadline_ms=config.limits.execution_timeout_ms;for(auto v:{b.module_bytes,b.memory_pages,b.stack_bytes,b.json_bytes,b.queue_depth,b.handles,b.asset_bytes,b.scene_nodes,b.calls_per_turn})if(!v||v>0x7fffffff)return Result<Budgets>::failure(sc_error("invalid_limits","Plugin budget range"));if(b.module_bytes>524288||b.memory_pages>32||b.stack_bytes>1048576||b.json_bytes>65536||b.queue_depth>32||b.handles>128||b.scene_nodes>256||b.calls_per_turn>32||b.deadline_ms>30000||b.json_bytes>b.queue_bytes||!b.deadline_ms)return Result<Budgets>::failure(sc_error("invalid_limits","Plugin budget combination"));return Result<Budgets>::success(b);}
Result<Budgets> intersect_declared_limits(const Budgets& host,const std::map<std::string,double>& declared){
 Budgets b=host;
 for(const auto& entry:declared){
  const auto value=entry.second;if(!std::isfinite(value)||std::floor(value)!=value||value<1||value>0x7fffffff)return Result<Budgets>::failure(sc_error("invalid_limits","Invalid declared plugin limit"));
  std::size_t* target=nullptr;const auto& name=entry.first;
  if(name=="max_module_bytes")target=&b.module_bytes;else if(name=="max_memory_pages")target=&b.memory_pages;else if(name=="max_stack_bytes")target=&b.stack_bytes;else if(name=="max_guest_calls")target=&b.calls_per_turn;else if(name=="max_event_bytes")target=&b.json_bytes;else if(name=="max_queue_depth")target=&b.queue_depth;else if(name=="max_handles")target=&b.handles;else if(name=="max_asset_bytes")target=&b.asset_bytes;else if(name=="max_scene_nodes")target=&b.scene_nodes;else if(name=="execution_timeout_ms"){b.deadline_ms=std::min(b.deadline_ms,std::uint64_t(value));continue;}else return Result<Budgets>::failure(sc_error("invalid_limits","Unknown declared plugin limit"));
  *target=std::min(*target,std::size_t(value));
 }
 b.pending_requests=std::min(b.pending_requests,b.queue_depth);return Result<Budgets>::success(b);
}

}
namespace smoothie_control::plugins {
std::string delivery_name(DeliveryState state){switch(state){case DeliveryState::not_sent:return "not_sent";case DeliveryState::partially_sent:return "partially_sent";case DeliveryState::sent_unacknowledged:return "sent_unacknowledged";case DeliveryState::acknowledged:return "acknowledged";case DeliveryState::outcome_unknown:return "outcome_unknown";}return "outcome_unknown";}
/** Preserve an incomplete final UTF-8 scalar; malformed interior bytes remain errors. */
Result<JsonValue> asset_result(const Bytes& bytes,double offset,bool as_text){
 JsonValue::Object result{{"offset",offset},{"next_offset",offset+double(bytes.size())}};JsonValue::Array trailing;
 if(!as_text){for(auto byte:bytes)trailing.emplace_back(int(byte));result["bytes"]=std::move(trailing);return Result<JsonValue>::success(std::move(result));}
 std::size_t position=0,prefix=bytes.size();
 while(position<bytes.size()){
  const auto begin=position;auto lead=bytes[position++];if(lead<128)continue;
  unsigned count=lead>=0xc2&&lead<=0xdf?1:lead>=0xe0&&lead<=0xef?2:lead>=0xf0&&lead<=0xf4?3:0;
  if(!count)return Result<JsonValue>::failure(sc_error("invalid_encoding","Asset UTF-8 lead byte"));
  auto available=std::min<std::size_t>(count,bytes.size()-position);
  for(std::size_t n=0;n<available;++n){auto byte=bytes[position+n];if((byte&0xc0)!=0x80||(!n&&((lead==0xe0&&byte<0xa0)||(lead==0xed&&byte>=0xa0)||(lead==0xf0&&byte<0x90)||(lead==0xf4&&byte>=0x90))))return Result<JsonValue>::failure(sc_error("invalid_encoding","Asset UTF-8 scalar"));}
  if(available<count){prefix=begin;break;}position+=count;
 }
 result["text"]=std::string(bytes.begin(),bytes.begin()+prefix);for(std::size_t n=prefix;n<bytes.size();++n)trailing.emplace_back(int(bytes[n]));result["trailing_bytes"]=std::move(trailing);return Result<JsonValue>::success(std::move(result));
}
}
