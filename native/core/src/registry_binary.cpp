#include "registry_binary.hpp"
#include "components.hpp"
#include "varint.hpp"
namespace smoothie_control {
namespace {
constexpr std::size_t kHeaderBytes=32,kIndexEntryBytes=12;
constexpr std::uint16_t kVersion=1;
constexpr int kMaxDepth=96;
constexpr std::int64_t kMaxExactInteger=std::int64_t(1)<<53;
enum Tag:std::uint8_t {tag_null=0,tag_false=1,tag_true=2,tag_integer=3,tag_float64=4,tag_string=5,tag_array=6,tag_object=7};

/** Strict UTF-8 (no overlongs, surrogates or code points above U+10FFFF), the only text JSON can produce. */
bool valid_utf8(std::string_view text){
 const auto* p=reinterpret_cast<const unsigned char*>(text.data());const auto* end=p+text.size();
 while(p<end){
  const unsigned char c=*p++;if(c<0x80)continue;
  int more=0;std::uint32_t cp=0;
  if(c>=0xC2&&c<=0xDF){more=1;cp=c&0x1F;}else if(c>=0xE0&&c<=0xEF){more=2;cp=c&0x0F;}else if(c>=0xF0&&c<=0xF4){more=3;cp=c&0x07;}else return false;
  if(end-p<more)return false;
  for(int k=0;k<more;k++){if((p[k]&0xC0)!=0x80)return false;cp=(cp<<6)|(p[k]&0x3F);}
  p+=more;
  if((more==2&&(cp<0x800||(cp>=0xD800&&cp<=0xDFFF)))||(more==3&&(cp<0x10000||cp>0x10FFFF)))return false;
 }
 return true;}

/** Heap estimate of a string's characters (short strings live inside std::string). */
std::size_t string_cost(const std::string& text){return text.size()>15?text.size()+1:0;}

/** Decodes one record. Every read is bounded by the record; counts are capped by the bytes left, so a corrupt count cannot allocate more than the record could describe. */
struct RecordReader {
 const std::uint8_t* cursor;const std::uint8_t* end;
 /** String table: `ends[i]` (u32, validated non-decreasing and in bounds at construction), then the bytes at `text`. */
 const std::uint8_t* ends;const std::uint8_t* text;std::size_t string_count;
 std::size_t cost=0;
 bool string(std::string& out){
  std::uint64_t id=0;if(!detail::read_varint(cursor,end,id)||id>=string_count)return false;
  const std::size_t stop=detail::read_u32_le(ends+4*id),start=id?detail::read_u32_le(ends+4*(id-1)):0;
  const std::string_view text_view(reinterpret_cast<const char*>(text+start),stop-start);if(!valid_utf8(text_view))return false;
  out.assign(text_view.data(),text_view.size());cost+=string_cost(out);return true;}
 bool value(JsonValue& out,int depth){
  if(depth>kMaxDepth||cursor>=end)return false;
  const std::uint8_t tag=*cursor++;
  switch(tag){
   case tag_null:out=JsonValue(nullptr);return true;
   case tag_false:out=JsonValue(false);return true;
   case tag_true:out=JsonValue(true);return true;
   case tag_integer:{
    std::uint64_t raw=0;if(!detail::read_varint(cursor,end,raw))return false;
    const std::int64_t integer=detail::zigzag_decode(raw);if(integer>kMaxExactInteger||integer< -kMaxExactInteger)return false;
    out=JsonValue(double(integer));return true;}
   case tag_float64:{
    if(end-cursor<8)return false;
    std::uint64_t bits=0;for(int k=7;k>=0;k--)bits=(bits<<8)|cursor[k];cursor+=8;
    double number=0;std::memcpy(&number,&bits,sizeof number);if(!std::isfinite(number))return false;
    out=JsonValue(number);return true;}
   case tag_string:{std::string text;if(!string(text))return false;out=JsonValue(std::move(text));return true;}
   case tag_array:{
    std::uint64_t count=0;if(!detail::read_varint(cursor,end,count)||count>std::uint64_t(end-cursor))return false;
    // The count is at most the bytes left (every element takes one byte or more), but a reservation of that many
    // elements at each of kMaxDepth levels would still multiply a corrupt record's size; grow as elements decode.
    JsonValue::Array items;items.reserve(detail::bounded_reserve(count));cost+=std::size_t(count)*sizeof(JsonValue);
    for(std::uint64_t k=0;k<count;k++){items.emplace_back();if(!value(items.back(),depth+1))return false;}
    out=JsonValue(std::move(items));return true;}
   case tag_object:{
    std::uint64_t count=0;if(!detail::read_varint(cursor,end,count)||count>std::uint64_t(end-cursor))return false;
    JsonValue::Object members;
    for(std::uint64_t k=0;k<count;k++){
     std::string key;if(!string(key))return false;
     // Keys must arrive in std::map order without duplicates; anything else is corruption.
     if(!members.empty()&&!(members.rbegin()->first<key))return false;
     auto at=members.emplace_hint(members.end(),std::move(key),JsonValue());
     cost+=sizeof(*at)+4*sizeof(void*);
     if(!value(at->second,depth+1))return false;
    }
    out=JsonValue(std::move(members));return true;}
   default:return false;
  }
 }
};
}

BinaryComponentRegistry::BinaryComponentRegistry(const std::uint8_t* bytes,std::size_t size,RegistryCacheLimits limits):bytes_(bytes),size_(size),limits_(limits){valid_=bytes_&&validate_layout();if(!valid_)kind_count_=0;}

bool BinaryComponentRegistry::validate_layout(){
 using detail::read_u32_le;
 if(size_<kHeaderBytes||std::memcmp(bytes_,"SCRG",4)!=0)return false;
 if(std::uint16_t(bytes_[4]|bytes_[5]<<8)!=kVersion||bytes_[6]!=0||bytes_[7]!=0)return false;
 const std::uint64_t kinds=read_u32_le(bytes_+8),strings=read_u32_le(bytes_+12),string_table=read_u32_le(bytes_+16),kind_index=read_u32_le(bytes_+20),records=read_u32_le(bytes_+24),total=read_u32_le(bytes_+28);
 if(total!=size_||string_table!=kHeaderBytes)return false;
 const std::uint64_t string_bytes=string_table+4*strings;if(string_bytes>size_)return false;
 // String ends must be non-decreasing and the strings must end exactly where the kind index starts.
 std::uint64_t previous=0;
 for(std::uint64_t k=0;k<strings;k++){const std::uint64_t end=read_u32_le(bytes_+string_table+4*k);if(end<previous||string_bytes+end>size_)return false;previous=end;}
 if(string_bytes+previous!=kind_index||kind_index+kIndexEntryBytes*kinds!=records||records>size_)return false;
 // Kind names strictly increasing (binary search relies on it); records contiguous, non-empty, in index order, filling the rest.
 std::uint64_t expected=0;
 for(std::uint64_t k=0;k<kinds;k++){
  const std::uint8_t* entry=bytes_+kind_index+kIndexEntryBytes*k;
  const std::uint64_t name=read_u32_le(entry),offset=read_u32_le(entry+4),length=read_u32_le(entry+8);
  if(name>=strings||offset!=expected||length==0||records+offset+length>size_)return false;
  expected=offset+length;
 }
 if(records+expected!=size_)return false;
 kind_count_=std::size_t(kinds);string_count_=std::size_t(strings);string_table_=std::size_t(string_table);string_bytes_=std::size_t(string_bytes);kind_index_=std::size_t(kind_index);records_=std::size_t(records);
 for(std::size_t k=1;k<kind_count_;k++){
  if(!(string_at(detail::read_u32_le(bytes_+kind_index_+kIndexEntryBytes*(k-1)))<string_at(detail::read_u32_le(bytes_+kind_index_+kIndexEntryBytes*k))))return false;
 }
 return true;}

std::string_view BinaryComponentRegistry::string_at(std::size_t id) const{
 const std::size_t end=detail::read_u32_le(bytes_+string_table_+4*id),start=id?detail::read_u32_le(bytes_+string_table_+4*(id-1)):0;
 return {reinterpret_cast<const char*>(bytes_+string_bytes_+start),end-start};}

std::size_t BinaryComponentRegistry::find_index(std::string_view kind) const{
 std::size_t low=0,high=kind_count_;
 while(low<high){
  const std::size_t middle=low+(high-low)/2;const auto name=string_at(detail::read_u32_le(bytes_+kind_index_+kIndexEntryBytes*middle));
  if(name==kind)return middle;
  if(name<kind)low=middle+1;else high=middle;
 }
 return kind_count_;}

bool BinaryComponentRegistry::contains(std::string_view kind) const{return valid_&&find_index(kind)<kind_count_;}

bool BinaryComponentRegistry::decode_record(std::size_t index,JsonValue& out,std::size_t& cost) const{
 const std::uint8_t* entry=bytes_+kind_index_+kIndexEntryBytes*index;
 const std::uint8_t* begin=bytes_+records_+detail::read_u32_le(entry+4);
 RecordReader reader{begin,begin+detail::read_u32_le(entry+8),bytes_+string_table_,bytes_+string_bytes_,string_count_,0};
 if(!reader.value(out,0)||reader.cursor!=reader.end)return false;
 cost=reader.cost+sizeof(JsonValue)+4*sizeof(void*);
 return true;}

ComponentLookup BinaryComponentRegistry::lookup(std::string_view kind) const{
 if(!valid_)return {};
 const std::size_t index=find_index(kind);if(index>=kind_count_)return {};
 std::lock_guard<std::mutex> lock(mutex_);
 for(auto& entry:cache_)if(entry.index==index){entry.last_use=++clock_;return {entry.definition,{}};}
 const std::string name(kind);
 JsonValue value;std::size_t cost=0;
 decodes_++;
 if(!decode_record(index,value,cost))return {nullptr,name+": the binary registry record is corrupt"};
 if(auto problem=detail::component_definition_problem(name,value))return {nullptr,std::move(*problem)};
 auto definition=std::make_shared<const ComponentDefinition>(std::move(value));
 remember(index,definition,cost);
 return {definition,{}};}

void BinaryComponentRegistry::remember(std::size_t index,const std::shared_ptr<const ComponentDefinition>& definition,std::size_t cost) const{
 if(limits_.max_kinds==0||cost>limits_.max_retained_bytes)return;
 // Evict least recently used kinds until the new one fits. Callers keep their own shared_ptr, so eviction is always safe.
 while(!cache_.empty()&&(cache_.size()+1>limits_.max_kinds||retained_+cost>limits_.max_retained_bytes)){
  auto oldest=std::min_element(cache_.begin(),cache_.end(),[](const CacheEntry& a,const CacheEntry& b){return a.last_use<b.last_use;});
  retained_-=oldest->cost;cache_.erase(oldest);
 }
 cache_.push_back({index,definition,cost,++clock_});retained_+=cost;}

std::size_t BinaryComponentRegistry::decode_count() const{std::lock_guard<std::mutex> lock(mutex_);return decodes_;}
std::size_t BinaryComponentRegistry::retained_bytes() const{std::lock_guard<std::mutex> lock(mutex_);return retained_;}
}
