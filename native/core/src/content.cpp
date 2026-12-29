#include "internal.hpp"
#include "document_stream.hpp"
#include <charconv>
#include <cctype>
#include <cstring>
#include <string_view>
namespace smoothie_control::detail {
bool valid_utf8(const std::string& s){return valid_utf8(std::string_view(s));}
bool valid_utf8(std::string_view s){for(std::size_t i=0;i<s.size();){unsigned c=static_cast<unsigned char>(s[i++]);if(c<128)continue;unsigned cp=0,n=0,min=0;if(c>=0xc2&&c<=0xdf){n=1;cp=c&31;min=128;}else if(c>=0xe0&&c<=0xef){n=2;cp=c&15;min=2048;}else if(c>=0xf0&&c<=0xf4){n=3;cp=c&7;min=65536;}else return false;if(i+n>s.size())return false;while(n--){c=static_cast<unsigned char>(s[i++]);if((c&0xc0)!=0x80)return false;cp=(cp<<6)|(c&63);}if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;}return true;}
Result<void> validate_limits(const Limits& l){const std::size_t values[]={l.max_document_bytes,l.max_depth,l.max_nodes,l.max_mapping_properties,l.max_sequence_items,l.max_string_bytes,l.max_binding_depth,l.max_binding_operations,l.max_navigation_depth,l.max_theme_depth,l.max_pending_effects,l.max_package_files,l.max_package_bytes,l.max_asset_bytes,l.max_actions_per_dispatch,l.max_dialogs,l.max_draw_primitives,l.max_dirty_regions,l.max_path_segments,l.max_repeat_count,l.max_group_depth,l.max_expanded_nodes,l.max_expansion_depth,l.max_svg_bytes,l.max_draw_operations,l.max_flattened_points,l.max_animation_fps,l.max_timers,l.max_text_lines};for(auto n:values)if(!n||static_cast<long double>(n)>9007199254740991.0L)return Result<void>::failure(sc_error("invalid_config","Zero resource limit"));if(!l.request_timeout_ms||!valid_time(l.request_timeout_ms)||l.max_string_bytes>1048576||l.max_mapping_properties>65536||l.max_sequence_items>65536||l.max_pending_effects>4096||l.max_navigation_depth>128||l.max_theme_depth>128||l.max_package_files>65536||l.max_actions_per_dispatch>65536||l.max_dialogs>128||l.max_draw_primitives>65536||l.max_dirty_regions>4096||l.max_depth>128||l.max_binding_operations>65536||l.max_binding_depth>128||l.max_nodes>65536||l.max_document_bytes>16777216||l.max_path_segments>65536||l.max_repeat_count>65536||l.max_group_depth>128||l.max_expanded_nodes>65536||l.max_expansion_depth>16||l.max_svg_bytes>1048576||l.max_draw_operations>16777216||l.max_flattened_points>65536||l.max_animation_fps>60||l.max_timers>64||l.max_text_lines>256)return Result<void>::failure(sc_error("invalid_config","Portable hard ceiling exceeded"));return Result<void>::success();}
namespace {
Result<void> json_walk(const JsonValue& v,const Limits& l,std::size_t depth,std::size_t& remaining){
 auto charge=[&](std::size_t bytes){if(bytes>remaining)return false;remaining-=bytes;return true;};
 auto excess=[](){return Result<void>::failure(sc_error("limit_exceeded","Data depth, scalar or aggregate byte budget exceeded"));};
 if(depth>l.max_depth||!charge(2))return excess();
 if(auto n=std::get_if<double>(&v.data)){if(!charge(14))return excess();if(!std::isfinite(*n)||(std::floor(*n)==*n&&!safe_integer(*n)))return Result<void>::failure(sc_error("invalid_content","Nonfinite or inexact integer"));}
 else if(auto text=std::get_if<std::string>(&v.data)){if(text->size()>l.max_string_bytes||!valid_utf8(*text)||!charge(text->size()))return excess();}
 else if(auto a=array(v)){if(a->size()>l.max_sequence_items)return excess();for(const auto& item:*a){auto r=json_walk(item,l,depth+1,remaining);if(!r.ok)return r;}}
 else if(auto o=object(v)){if(o->size()>l.max_mapping_properties)return excess();for(const auto& pair:*o){if(pair.first.empty()||pair.first=="__proto__"||pair.first=="prototype"||pair.first=="constructor")return Result<void>::failure(sc_error("invalid_content","Reserved mapping key"));if(depth+1>l.max_depth||pair.first.size()>l.max_string_bytes||!valid_utf8(pair.first)||!charge(pair.first.size()+2))return excess();auto r=json_walk(pair.second,l,depth+1,remaining);if(!r.ok)return r;}}
 else if(!charge(6))return excess();
 return Result<void>::success();
}
}
Result<void> validate_json(const JsonValue& value,const Limits& limits,std::size_t depth){std::size_t remaining=limits.max_document_bytes;return json_walk(value,limits,depth,remaining);}
Result<void> charge_json(const JsonValue& value,const Limits& limits,std::size_t depth,std::size_t& remaining){return json_walk(value,limits,depth,remaining);}
Fields::Fields(const JsonValue& v,std::initializer_list<const char*> allowed,std::string path):data_(object(v)),path_(std::move(path)){if(!data_){reject("invalid_content","Expected mapping");return;}for(const auto& kv:*data_){bool found=false;for(auto k:allowed)if(kv.first==k)found=true;if(!found)reject("unknown_field","Unknown field "+kv.first);}}
Fields::Fields(const Object& o,std::initializer_list<const char*> allowed,std::string path):data_(&o),path_(std::move(path)){for(const auto& kv:o){bool found=false;for(auto k:allowed)if(kv.first==k)found=true;if(!found)reject("unknown_field","Unknown field "+kv.first);}}
void Fields::reject(std::string code,std::string message){if(!error_){error_=sc_error(std::move(code),std::move(message));error_->path=path_;}}
const JsonValue* Fields::get(const std::string& k) const{return data_?field(*data_,k):nullptr;}
// Identifier-like fields stay on one line (mirrors SINGLE_LINE_FIELDS in validation.ts): a `|` block string must not smuggle a trailing newline into an id, kind or key that other content refers to by exact text.
static bool single_line_field(const std::string& k){for(const char* name:{"id","kind","key","schema_version","package_id","package_version","plugin_id","output_id","dialog_id","scope","axis","role","unit","query_kind","charset","media_type","entry_screen","wasm_path","path","target"})if(k==name)return true;return false;}
std::string Fields::text(const std::string& k,bool required){auto v=get(k);if(!v){if(required)reject("invalid_content","Missing "+k);return "";}auto s=std::get_if<std::string>(&v->data);if(!s||(required&&s->empty()))reject("invalid_content","Expected string "+k);else if(single_line_field(k)&&std::any_of(s->begin(),s->end(),[](unsigned char c){return c<0x20||c==0x7f;}))reject("invalid_content",k+" must be a single line without control characters");return s?*s:"";}
double Fields::numeric(const std::string& k,double fallback,double min,double max,bool required){auto v=get(k);if(!v){if(required)reject("invalid_content","Missing "+k);return fallback;}auto n=std::get_if<double>(&v->data);if(!n||!std::isfinite(*n)||*n<min||*n>max){reject("invalid_content","Expected bounded number "+k);return fallback;}return *n;}
bool Fields::flag(const std::string& k,bool fallback){auto v=get(k);if(!v)return fallback;auto b=std::get_if<bool>(&v->data);if(!b){reject("invalid_content","Expected boolean "+k);return fallback;}return *b;}
const Array& Fields::items(const std::string& k,bool required){static const Array empty;auto v=get(k);if(!v&&!required)return empty;if(!v||!array(*v)){reject("invalid_content","Expected array "+k);return empty;}return *array(*v);}
const Object& Fields::map(const std::string& k,bool required){static const Object empty;auto v=get(k);if(!v&&!required)return empty;if(!v||!object(*v)){reject("invalid_content","Expected map "+k);return empty;}return *object(*v);}
namespace {
std::string_view trim(std::string_view s){auto a=s.find_first_not_of(" \t");if(a==std::string::npos)return "";auto b=s.find_last_not_of(" \t");return s.substr(a,b-a+1);}
std::size_t colon(std::string_view s,bool flow=false){char quote=0;int depth=0;for(std::size_t i=0;i<s.size();i++){char c=s[i];if(quote){if(c=='\\'&&quote=='"'){i++;continue;}if(c==quote){if(quote=='\''&&i+1<s.size()&&s[i+1]=='\''){i++;continue;}quote=0;}continue;}if(c=='"'||c=='\''){quote=c;continue;}if(c=='['||c=='{')depth++;if(c==']'||c=='}')depth--;if(c==':'&&depth==0&&(flow||i+1==s.size()||(s[i+1]==' '||s[i+1]=='\t')))return i;}return std::string::npos;}
std::string_view clean(std::string_view s){
 if(s.find('#')==std::string_view::npos)return trim(s);
 char quote=0;int depth=0;for(std::size_t i=0;i<s.size();i++){char c=s[i];if(quote){if(c=='\\'&&quote=='"'){i++;continue;}if(c==quote){if(quote=='\''&&i+1<s.size()&&s[i+1]=='\''){i++;continue;}quote=0;}continue;}if(c=='"'||c=='\'')quote=c;else if(c=='['||c=='{')depth++;else if(c==']'||c=='}')depth--;else if(c=='#'&&depth==0&&(i==0||(s[i-1]==' '||s[i-1]=='\t')))return trim(s.substr(0,i));}return trim(s);}
void append_utf8(std::string& s,unsigned cp){if(cp<128)s.push_back(char(cp));else if(cp<2048){s.push_back(char(0xc0|(cp>>6)));s.push_back(char(0x80|(cp&63)));}else if(cp<65536){s.push_back(char(0xe0|(cp>>12)));s.push_back(char(0x80|((cp>>6)&63)));s.push_back(char(0x80|(cp&63)));}else{s.push_back(char(0xf0|(cp>>18)));s.push_back(char(0x80|((cp>>12)&63)));s.push_back(char(0x80|((cp>>6)&63)));s.push_back(char(0x80|(cp&63)));}}
// Lines view the caller's source bytes instead of copying them; an edited line owns its replacement text.
struct Line {std::size_t indent=0,number=0;std::string_view view;std::string owned;bool edited=false;std::size_t offset=0;std::string_view raw()const{return edited?std::string_view(owned):view;}std::string_view text()const{return raw().substr(indent);}
 // Indentation has already consumed leading whitespace. Block strings handle '#' as content.
 bool ignored()const{auto s=text();return s.empty()||s.front()=='#';}
 // Only noncanonical spacing after a sequence dash needs a synthetic prefix.
 void strip_comment(){view=view.substr(0,indent+clean(text()).size());}
 void edit(std::string replacement){owned=std::move(replacement);edited=true;}};
bool is_seq_text(std::string_view s){return s=="-"||(s.size()>1&&s[0]=='-'&&(s[1]==' '||s[1]=='\t'));}
// Joins collected block-string lines per YAML 1.2 section 8.1 (mirrors assemble_block_scalar in yaml_reader.ts): `>` folds a single break between ordinary lines into a space and keeps n-1 newlines for n breaks; lines starting with white space are never folded; then chomping ('-' strip, clip, '+' keep).
std::string assemble_block_scalar(const std::vector<std::string>& lines,bool folded,char chomp){
 std::size_t first=0;while(first<lines.size()&&lines[first].empty())first++;
 if(first==lines.size())return chomp=='+'?std::string(lines.size(),'\n'):std::string();
 std::size_t last=lines.size()-1;while(lines[last].empty())last--;
 auto ordinary=[](const std::string& text){return text[0]!=' '&&text[0]!='\t';};
 std::string out(first,'\n');
 for(std::size_t i=first;i<last;i++){std::size_t next=i+1;while(lines[next].empty())next++;const std::size_t breaks=next-i;out+=lines[i];if(folded&&ordinary(lines[i])&&ordinary(lines[next]))out+=breaks==1?std::string(1,' '):std::string(breaks-1,'\n');else out+=std::string(breaks,'\n');i=next-1;}
 out+=lines[last];
 if(chomp=='-')return out;
 return out+std::string(chomp=='+'?1+lines.size()-1-last:1,'\n');
}
class Reader {
 // Forward cursor over the caller's bytes: only the current line is decoded, so the reader holds neither a copy of
 // the text nor a table of lines. seek() returns to a position a stream recorded earlier.
 const Limits& limits_;std::string path_;std::string_view source_;std::size_t bom_=0;std::size_t pos_=0,number_=1,next_pos_=0;bool more_=false;Line line_;std::optional<ScError> error_;std::map<std::string,SourceLocation>* locations_;bool collect_locations_;
 // Streaming: block members of mappings at depth defer_depth_ that defer_ wants are skipped and recorded in deferred_.
 const DeferSpec* defer_=nullptr;std::size_t defer_depth_=0;std::vector<Deferred>* deferred_=nullptr;
 void load(){more_=pos_<source_.size()||(pos_==source_.size()&&(source_.empty()||source_.back()!='\n'));if(!more_)return;auto end=source_.find('\n',pos_);if(end==std::string_view::npos)end=source_.size();next_pos_=end+1;std::string_view raw=source_.substr(pos_,end-pos_);if(!raw.empty()&&raw.back()=='\r')raw.remove_suffix(1);std::size_t indent=0;while(indent<raw.size()&&(raw[indent]==' '||raw[indent]=='\t'))indent++;line_=Line{indent,number_,raw,std::string(),false,pos_+bom_};}
 bool more()const{return more_;}
 const Line& cur()const{return line_;}
 void next(){pos_=next_pos_;number_++;load();}
 void seek(std::size_t pos,std::size_t number){pos_=pos;number_=number;load();}
 // Only editors asking for locations need a JSON pointer per member.
 std::string pointer_child(const std::string& parent,const std::string& key)const{
  if(!collect_locations_)return {};
  std::string out;
  out.reserve(parent.size()+1+key.size());
  out+=parent;
  out+='/';
  for(char c:key){
   if(c=='~')out+="~0";
   else if(c=='/')out+="~1";
   else out+=c;
  }
  return out;
 }
 void locate(const std::string& pointer,const Line& l){if(collect_locations_&&pointer!="#key")(*locations_)[pointer]=SourceLocation{path_,l.offset+l.indent,U32(l.number),U32(l.indent+1),l.offset+l.raw().size(),U32(l.number),U32(std::count_if(l.raw().begin(),l.raw().end(),[](unsigned char c){return (c&0xc0)!=0x80;})+1)};}
 JsonValue fail(const Line& l,std::string message,std::string code="yaml_syntax"){if(!error_){error_=sc_error(std::move(code),std::move(message));error_->path=path_;error_->source_line=U32(l.number);error_->source_column=U32(l.indent+1);error_->details=Object{{"byte_offset",double(l.offset+l.indent)}};}return {};}
 void skip(){while(more()&&cur().ignored())next();}
 JsonValue text(std::string s,const Line& l){if(s.size()>limits_.max_string_bytes||!valid_utf8(s))return fail(l,"Invalid or excessive string","limit_exceeded");return JsonValue(std::move(s));}
 std::string key(std::string_view s,const Line& l){if(s.empty()){fail(l,"Empty key");return "";}auto v=s[0]=='"'||s[0]=='\''?scalar(s,l,0,"#key"):text(std::string(s),l);auto p=std::get_if<std::string>(&v.data);if(!p||*p=="__proto__"||*p=="prototype"||*p=="constructor"||*p=="<<"){fail(l,"Invalid mapping key");return "";}return std::move(*p);}
 unsigned hex4(std::string_view s,std::size_t& i,const Line& l){unsigned cp=0;for(int n=0;n<4;n++){if(i>=s.size()){fail(l,"Incomplete Unicode escape");return 0;}char c=s[i++];unsigned digit=c>='0'&&c<='9'?unsigned(c-'0'):c>='a'&&c<='f'?unsigned(c-'a'+10):c>='A'&&c<='F'?unsigned(c-'A'+10):99;if(digit>15){fail(l,"Invalid Unicode escape");return 0;}cp=(cp<<4)|digit;}return cp;}
 JsonValue quoted(std::string_view s,const Line& l){if(s.size()<2||s.back()!=s.front())return fail(l,"Unclosed quoted string (multi-line plain and quoted scalars are not supported; use a | or > block string)");std::string out;for(std::size_t i=1;i+1<s.size();){char c=s[i++];if(s.front()=='\''){if(c=='\''){if(i+1>=s.size()||s[i++]!='\'')return fail(l,"Single quote must be doubled");}out.push_back(c);continue;}if(static_cast<unsigned char>(c)<32||c=='"')return fail(l,"Invalid double-quoted character");if(c!='\\'){out.push_back(c);continue;}if(i+1>=s.size())return fail(l,"Incomplete escape");char e=s[i++];switch(e){case '"':case '\\':case '/':out.push_back(e);break;case 'b':out.push_back('\b');break;case 'f':out.push_back('\f');break;case 'n':out.push_back('\n');break;case 'r':out.push_back('\r');break;case 't':out.push_back('\t');break;case 'u':{unsigned cp=hex4(s,i,l);if(cp>=0xd800&&cp<=0xdbff){if(i+2>s.size()||s.substr(i,2)!="\\u")return fail(l,"Unpaired surrogate");i+=2;unsigned low=hex4(s,i,l);if(low<0xdc00||low>0xdfff)return fail(l,"Unpaired surrogate");cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);}else if(cp>=0xdc00&&cp<=0xdfff)return fail(l,"Unpaired surrogate");append_utf8(out,cp);break;}default:return fail(l,"Unknown escape");}}return text(std::move(out),l);}
 JsonValue scalar(std::string_view s,const Line& l,std::size_t depth,const std::string& pointer=""){locate(pointer,l);if(depth>limits_.max_depth)return fail(l,"YAML depth exceeded","limit_exceeded");if(s.empty()||s=="null")return {};if(s=="true")return JsonValue(true);if(s=="false")return JsonValue(false);if(s[0]=='"'||s[0]=='\'')return quoted(s,l);
  if(s[0]=='['||s[0]=='{'){bool is_array=s[0]=='[';if(s.back()!=(is_array?']':'}'))return fail(l,"Unclosed flow collection");auto inside=trim(s.substr(1,s.size()-2));Array a;Object o;if(inside.empty())return is_array?JsonValue(a):JsonValue(o);std::vector<std::string_view> pieces;std::size_t start=0;char quote=0;int nesting=0;for(std::size_t i=0;i<inside.size();i++){char c=inside[i];if(quote){if(c=='\\'&&quote=='"'){i++;continue;}if(c==quote){if(quote=='\''&&i+1<inside.size()&&inside[i+1]=='\''){i++;continue;}quote=0;}continue;}if(c=='"'||c=='\'')quote=c;else if(c=='['||c=='{')nesting++;else if(c==']'||c=='}')nesting--;else if(c==','&&nesting==0){pieces.push_back(trim(inside.substr(start,i-start)));start=i+1;}if(nesting<0)return fail(l,"Unbalanced collection");}if(quote||nesting)return fail(l,"Unclosed collection");pieces.push_back(trim(inside.substr(start)));if(pieces.size()>(is_array?limits_.max_sequence_items:limits_.max_mapping_properties))return fail(l,"Collection limit exceeded","limit_exceeded");if(is_array)a.reserve(pieces.size());for(const auto& part:pieces){if(part.empty())return fail(l,"Empty flow entries and trailing commas forbidden");if(is_array)a.push_back(scalar(part,l,depth+1,pointer_child(pointer,std::to_string(a.size()))));else{auto c=colon(part,true);if(c==std::string::npos)return fail(l,"Expected colon");auto k=key(trim(part.substr(0,c)),l);if(o.count(k))return fail(l,"Duplicate key","duplicate_key");o.emplace(k,scalar(trim(part.substr(c+1)),l,depth+1,pointer_child(pointer,k)));}}return is_array?JsonValue(std::move(a)):JsonValue(std::move(o));}
  if(s[0]=='&'||s[0]=='*'||s[0]=='!'||s[0]=='|'||s[0]=='>'||s=="---"||s=="..."||s=="<<")return fail(l,"Unsupported YAML construct");
  bool date=s.size()>=10&&s[4]=='-'&&s[7]=='-';if(date)for(auto i:{0,1,2,3,5,6,8,9})if(!std::isdigit(static_cast<unsigned char>(s[std::size_t(i)])))date=false;std::size_t numeric_at=(s[0]=='-'||s[0]=='+')?1:0;bool numeric=!date&&numeric_at<s.size()&&(std::isdigit(static_cast<unsigned char>(s[numeric_at]))||s[numeric_at]=='.');
  if(numeric){std::size_t p=s[0]=='-'?1:0;if(p>=s.size())return fail(l,"Invalid decimal");if(s[p]=='0')p++;else if(s[p]>='1'&&s[p]<='9'){while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))p++;}else return fail(l,"Invalid decimal");if(p<s.size()&&s[p]=='.'){p++;auto begin=p;while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))p++;if(begin==p)return fail(l,"Invalid fraction");}if(p<s.size()&&(s[p]=='e'||s[p]=='E')){p++;if(p<s.size()&&(s[p]=='+'||s[p]=='-'))p++;auto begin=p;while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))p++;if(begin==p)return fail(l,"Invalid exponent");}if(p!=s.size())return fail(l,"Invalid decimal representation");double n=0;auto r=std::from_chars(s.data(),s.data()+s.size(),n);if(r.ec!=std::errc()||r.ptr!=s.data()+s.size()||!std::isfinite(n)||(std::floor(n)==n&&!safe_integer(n)))return fail(l,"Nonfinite or inexact number");return JsonValue(n);}
  std::string lower(s);for(auto& c:lower)c=char(std::tolower(static_cast<unsigned char>(c)));if(lower=="nan"||lower=="infinity"||lower=="+nan"||lower=="-nan"||lower=="+infinity"||lower=="-infinity"||lower==".nan"||lower==".inf"||lower=="-.inf"||lower=="+.inf")return fail(l,"Nonfinite number");return text(std::string(s),l);
 }
 JsonValue block_string(std::string_view marker,std::size_t parent,const Line& l,const std::string& pointer){
  bool valid=marker.size()<=3;std::size_t explicit_indent=0;char chomp=0;
  for(std::size_t i=1;i<marker.size()&&valid;i++){const char c=marker[i];if(c=='+'||c=='-'){if(chomp)valid=false;chomp=c;}else if(c>='1'&&c<='9'){if(explicit_indent)valid=false;explicit_indent=std::size_t(c-'0');}else valid=false;}
  if(!valid)return fail(l,"Invalid block indicator");
  std::vector<std::string> parts;std::optional<std::size_t> indent;if(explicit_indent)indent=parent+explicit_indent;
  bool has_content=false;std::size_t end_offset=0;U32 end_line=0,end_column=0;
  while(more()){const auto& nl=cur();if(nl.indent==nl.raw().size()){parts.push_back("");next();continue;}if(nl.indent<=parent)break;if(!indent)indent=nl.indent;if(nl.indent<*indent)break;parts.push_back(std::string(nl.raw().substr(*indent)));has_content=true;end_offset=nl.offset+nl.raw().size();end_line=U32(nl.number);end_column=U32(std::count_if(nl.raw().begin(),nl.raw().end(),[](unsigned char c){return (c&0xc0)!=0x80;})+1);next();}
  if(collect_locations_&&has_content&&pointer!="#key"){auto known=locations_->find(pointer);if(known!=locations_->end()){known->second.end_byte_offset=end_offset;known->second.end_line=end_line;known->second.end_column=end_column;}}
  return text(assemble_block_scalar(parts,marker[0]=='>',chomp),l);
 }
 JsonValue value(std::string_view rest,std::size_t parent,const Line& l,std::size_t depth,const std::string& pointer=""){locate(pointer,l);if(!rest.empty()){if(rest[0]=='|'||rest[0]=='>')return block_string(rest,parent,l,pointer);return scalar(rest,l,depth,pointer);}skip();return more()&&cur().indent>parent?block(cur().indent,depth,pointer):JsonValue();}
 /** Skips the block value of member `k` (whose line is consumed) and records it, when a stream asked for it. */
 bool defer_member(const std::string& k,std::size_t parent,std::size_t depth,Object& o){skip();if(!more()||cur().indent<=parent)return false;auto first=clean(cur().text());JsonValue placeholder;if(is_seq_text(first))placeholder=JsonValue(Array{});else if(colon(first)!=std::string::npos)placeholder=JsonValue(Object{});else return false;Deferred d{k,{pos_,number_,0,0,parent,depth}};while(more()&&(cur().indent>parent||cur().ignored()))next();d.mark.end=pos_;d.mark.end_line=number_;o.emplace(k,std::move(placeholder));deferred_->push_back(std::move(d));return true;}
 JsonValue mapping(std::size_t indent,std::size_t depth,std::optional<Line> first={},const std::string& pointer=""){if(first)locate(pointer,*first);else if(more())locate(pointer,cur());if(depth>limits_.max_depth)return fail(first?*first:cur(),"Depth limit exceeded","limit_exceeded");Object o;while(!error_){Line line;if(first){line=std::move(*first);first.reset();}else{skip();if(!more()||cur().indent<indent)break;if(cur().indent!=indent)return fail(cur(),cur().indent>indent?"Unexpected indentation (multi-line plain and quoted scalars are not supported; use a | or > block string)":"Unexpected indentation");line=cur();next();line.strip_comment();}if(o.size()>=limits_.max_mapping_properties)return fail(line,"Map limit exceeded","limit_exceeded");auto c=colon(line.text());if(c==std::string::npos)return fail(line,"Expected key: value");auto k=key(trim(line.text().substr(0,c)),line);if(o.count(k))return fail(line,"Duplicate key","duplicate_key");auto rest=trim(line.text().substr(c+1));if(deferred_&&depth==defer_depth_&&rest.empty()&&defer_->wants(k)&&defer_member(k,indent,depth+1,o))continue;o.emplace(k,value(rest,indent,line,depth+1,pointer_child(pointer,k)));}return JsonValue(std::move(o));}
 /** One item of the block sequence at `indent`, starting at the current line. */
 JsonValue item(std::size_t indent,std::size_t depth,const std::string& pointer){Line l=cur();l.strip_comment();if(l.indent!=indent||!is_seq_text(l.text()))return fail(l,l.indent>indent?"Misaligned sequence (multi-line plain and quoted scalars are not supported; use a | or > block string)":"Misaligned sequence");next();auto rest=trim(l.text().substr(1));if(colon(rest)!=std::string::npos){l.indent=indent+2;if(l.view.size()!=l.indent+rest.size())l.edit(std::string(l.indent,' ')+std::string(rest));return mapping(indent+2,depth+1,std::move(l),pointer);}return value(rest,indent,l,depth+1,pointer);}
 JsonValue block(std::size_t indent,std::size_t depth,const std::string& pointer=""){if(!more())return {};if(depth>limits_.max_depth)return fail(cur(),"Depth limit exceeded","limit_exceeded");locate(pointer,cur());if(!is_seq_text(clean(cur().text()))){auto line=cur();auto clean_text=clean(line.text());if(colon(clean_text)==std::string::npos){next();return scalar(clean_text,line,depth,pointer);}return mapping(indent,depth,{},pointer);}Array a;while(!error_){skip();if(!more()||cur().indent<indent)break;if(a.size()>=limits_.max_sequence_items){Line l=cur();l.strip_comment();if(l.indent!=indent||!is_seq_text(l.text()))return fail(l,l.indent>indent?"Misaligned sequence (multi-line plain and quoted scalars are not supported; use a | or > block string)":"Misaligned sequence");return fail(l,"Sequence limit exceeded","limit_exceeded");}auto v=item(indent,depth,pointer_child(pointer,std::to_string(a.size())));if(error_)break;a.push_back(std::move(v));}return JsonValue(std::move(a));}
 void defer(const DeferSpec* spec,std::size_t depth,std::vector<Deferred>* out){defer_=spec;defer_depth_=depth;deferred_=out;}
public:
 Reader(std::string_view text,const Limits& limits,std::string path,std::map<std::string,SourceLocation>* locations,bool collect_locations):limits_(limits),path_(std::move(path)),source_(text),locations_(locations),collect_locations_(collect_locations&&locations){if(source_.size()>=3&&source_.substr(0,3)=="\xef\xbb\xbf"){source_.remove_prefix(3);bom_=3;}
  // Tabs in indentation and bare carriage returns are reported before anything else, as for the whole text.
  for(seek(0,1);more();next()){const auto raw=cur().raw();if(raw.substr(0,cur().indent).find('\t')!=std::string_view::npos||raw.find('\r')!=std::string_view::npos){fail(cur(),"Tabs in indentation or bare CR");break;}}
  seek(0,1);}
 Result<JsonValue> read(){skip();JsonValue v=more()?block(cur().indent,0):JsonValue();skip();if(more())fail(cur(),"Trailing document");return error_?Result<JsonValue>::failure(*error_):Result<JsonValue>::success(std::move(v));}
 // Stream primitives (document_stream.hpp). Each returns false on any error; the caller then uses read().
 bool top(const DeferSpec& spec,JsonValue& out,std::vector<Deferred>& deferred){if(error_)return false;skip();if(!more())return false;defer(&spec,0,&deferred);out=block(cur().indent,0);defer(nullptr,0,nullptr);skip();return !error_&&!more();}
 bool resume(const StreamMark& m,const DeferSpec* spec,JsonValue& out,std::vector<Deferred>* deferred){if(error_)return false;seek(m.at,m.line);defer(spec,m.depth,deferred);out=block(cur().indent,m.depth);defer(nullptr,0,nullptr);skip();return !error_&&pos_==m.end;}
 bool begin_items(const StreamMark& m,ItemCursor& c){if(error_)return false;seek(m.at,m.line);c.indent=cur().indent;c.depth=m.depth;c.pos=pos_;c.line=number_;c.end=m.end;c.count=0;for(;more()&&pos_!=m.end;next())if(cur().indent==c.indent&&!cur().ignored())c.count++;return !error_&&pos_==m.end&&c.count<=limits_.max_sequence_items;}
 bool next_item(ItemCursor& c,const DeferSpec* spec,JsonValue& out,std::vector<Deferred>* deferred,StreamMark& self){if(error_)return false;seek(c.pos,c.line);skip();if(!more()||cur().indent!=c.indent)return false;self={pos_,number_,0,0,c.indent,c.depth};defer(spec,c.depth+1,deferred);out=item(c.indent,c.depth,"");defer(nullptr,0,nullptr);c.pos=pos_;c.line=number_;return !error_;}
 bool item_again(const StreamMark& self,JsonValue& out){if(error_)return false;seek(self.at,self.line);out=item(self.parent,self.depth,"");return !error_;}
 bool end_items(const ItemCursor& c){if(error_)return false;seek(c.pos,c.line);skip();return !error_&&pos_==c.end;}
};
/** DocumentStream over restricted YAML; every primitive is the whole-text reader's own code. */
class YamlStream final:public DocumentStream {
 Reader reader_;
public:
 YamlStream(std::string_view text,const Limits& limits,const std::string& path):reader_(text,limits,path,nullptr,false){}
 bool top(const DeferSpec& spec,StreamPiece& out)override{out.deferred.clear();out.self={};return reader_.top(spec,out.value,out.deferred);}
 bool mapping(const StreamMark& m,const DeferSpec& spec,StreamPiece& out)override{out.deferred.clear();out.self=m;return reader_.resume(m,&spec,out.value,&out.deferred)&&object(out.value);}
 bool full(const StreamMark& m,JsonValue& out)override{return m.end?reader_.resume(m,nullptr,out,nullptr):reader_.item_again(m,out);}
 bool begin_items(const StreamMark& m,ItemCursor& c)override{return reader_.begin_items(m,c);}
 bool next_item(ItemCursor& c,const DeferSpec& spec,StreamPiece& out)override{out.deferred.clear();return reader_.next_item(c,&spec,out.value,&out.deferred,out.self);}
 bool end_items(const ItemCursor& c)override{return reader_.end_items(c);}
};
} // private reader
bool DeferSpec::wants(const std::string& key)const{if(all)return true;for(auto k:keys)if(k&&key==k)return true;return false;}
const StreamMark* StreamPiece::find(const char* key)const{for(const auto& d:deferred)if(d.key==key)return &d.mark;return nullptr;}
std::unique_ptr<DocumentStream> yaml_stream(const Bytes& bytes,const Limits& limits,const std::string& path){if(!validate_limits(limits).ok||bytes.size()>limits.max_document_bytes)return nullptr;const std::string_view text(reinterpret_cast<const char*>(bytes.data()),bytes.size());if(!valid_utf8(text))return nullptr;return std::make_unique<YamlStream>(text,limits,path);}
Result<YamlDocument> read_yaml_document(const Bytes& bytes,const Limits& limits,const std::string& path,bool collect_locations){auto budget=validate_limits(limits);if(!budget.ok)return Result<YamlDocument>::failure(budget.error);if(bytes.size()>limits.max_document_bytes)return Result<YamlDocument>::failure(sc_error("limit_exceeded","Document byte limit exceeded"));const std::string_view text(reinterpret_cast<const char*>(bytes.data()),bytes.size());if(!valid_utf8(text)){auto error=sc_error("invalid_utf8","Document is not UTF-8");error.path=path;return Result<YamlDocument>::failure(error);}YamlDocument document;Reader reader(text,limits,path,&document.locations,collect_locations);auto parsed=reader.read();if(!parsed.ok)return Result<YamlDocument>::failure(parsed.error);document.value=std::move(parsed.value);return Result<YamlDocument>::success(std::move(document));}
} // detail
namespace smoothie_control {
Result<std::map<std::string,std::string>> resolve_screen_arguments(
    const ScreenDefinition& screen, const std::map<std::string,std::string>& arguments) {
 using Arguments = std::map<std::string,std::string>;
 Arguments resolved;
 for (const auto& [name, parameter] : screen.parameters)
  resolved.emplace(name, parameter.default_value);
 for (const auto& [name, value] : arguments) {
  const auto parameter = screen.parameters.find(name);
  if (parameter == screen.parameters.end() ||
      std::find(parameter->second.values.begin(), parameter->second.values.end(), value) == parameter->second.values.end())
   return Result<Arguments>::failure(sc_error("invalid_content", "Invalid argument for screen parameter " + name));
  resolved.at(name) = value;
 }
 return Result<Arguments>::success(std::move(resolved));
}

Result<ScreenParameterIdentity> identify_screen_parameters(
    const ScreenDefinition& screen, const std::map<std::string,std::string>& arguments) {
 auto resolved = resolve_screen_arguments(screen, arguments);
 if (!resolved.ok) return Result<ScreenParameterIdentity>::failure(resolved.error);
 // Length-prefixed UTF-8 fields preserve separators, slashes and embedded control bytes as data.
 const auto append_field = [](std::string& output, std::string_view field) {
  output += std::to_string(field.size());
  output += ':';
  output += field;
 };
 std::string tuple = "screen-arguments-v1:";
 std::string schema = "screen-parameter-schema-v1:";
 for (const auto& [name, parameter] : screen.parameters) {
  append_field(tuple, name);
  append_field(tuple, "string");
  append_field(tuple, resolved.value.at(name));
  append_field(schema, name);
  append_field(schema, "string");
  append_field(schema, parameter.default_value);
  append_field(schema, std::to_string(parameter.values.size()));
  for (const auto& value : parameter.values) append_field(schema, value);
 }
 const auto digest = [](const std::string& value) {
  return detail::sha256(reinterpret_cast<const std::uint8_t*>(value.data()), value.size());
 };
 auto tuple_sha256 = digest(tuple);
 return Result<ScreenParameterIdentity>::success({std::move(tuple), std::move(tuple_sha256), digest(schema)});
}

Result<ContentPath> normalize_content_path(const std::string& path){if(path.empty()||path.size()>1024||path.front()=='/'||!detail::valid_utf8(path))return Result<ContentPath>::failure(sc_error("invalid_path","Invalid root-relative path"));std::size_t start=0;for(std::size_t i=0;i<=path.size();i++){if(i<path.size()){unsigned c=static_cast<unsigned char>(path[i]);if(c<32||c==127||c=='\\'||c==':'||c=='?'||c=='#')return Result<ContentPath>::failure(sc_error("invalid_path","Forbidden path byte"));}if(i==path.size()||path[i]=='/'){auto segment=path.substr(start,i-start);if(segment.empty()||segment=="."||segment=="..")return Result<ContentPath>::failure(sc_error("invalid_path","Forbidden path segment"));start=i+1;}}return Result<ContentPath>::success(path);}
Result<JsonValue> read_restricted_yaml(const Bytes& bytes,const Limits& limits,const std::string& path){auto document=detail::read_yaml_document(bytes,limits,path,false);return document.ok?Result<JsonValue>::success(std::move(document.value.value)):Result<JsonValue>::failure(document.error);}
}
