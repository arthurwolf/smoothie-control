// SD interface metadata (interface.yaml): the folder's title and description shown by the interface
// selector. Package admission (package.yaml) is separate and stays authoritative.
#include <smoothie_control/core.hpp>
#include <smoothie_control/interface_settings.hpp>
namespace smoothie_control {
namespace {
Result<InterfaceMetadata> invalid(const char* message){return Result<InterfaceMetadata>::failure(sc_error("interface_metadata_invalid",message));}
bool valid_folder(const std::string& folder){
    if(folder.empty()||folder.size()>48||folder[0]<'a'||folder[0]>'z')return false;
    for(char c:folder)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    return true;
}
/** Decode one UTF-8 code point; false on malformed input (the YAML reader already rejects it). */
bool next_code_point(const std::string& text,std::size_t& at,unsigned long& out){
    const auto byte=[&](std::size_t i){return static_cast<unsigned char>(text[i]);};
    const unsigned char lead=byte(at);
    const int extra=lead<0x80?0:(lead>>5)==6?1:(lead>>4)==14?2:(lead>>3)==30?3:-1;
    if(extra<0||at+std::size_t(extra)>=text.size())return false;
    out=extra==0?lead:extra==1?(lead&0x1F):extra==2?(lead&0x0F):(lead&0x07);
    for(int k=1;k<=extra;k++)out=(out<<6)|(byte(at+std::size_t(k))&0x3F);
    at+=std::size_t(extra)+1;
    return true;
}
/** ECMAScript String.prototype.trim whitespace (WhiteSpace and LineTerminator). */
bool js_whitespace(unsigned long c){
    return c==0x09||c==0x0A||c==0x0B||c==0x0C||c==0x0D||c==0x20||c==0xA0||c==0x1680||(c>=0x2000&&c<=0x200A)||c==0x2028||c==0x2029||c==0x202F||c==0x205F||c==0x3000||c==0xFEFF;
}
/** Nonblank after trimming, at most `max` UTF-8 bytes, no C0 controls or DEL. */
bool valid_text(const JsonValue* value,std::size_t max){
    const auto* text=value?std::get_if<std::string>(&value->data):nullptr;
    if(!text||text->size()>max)return false;
    bool visible=false;
    for(std::size_t at=0;at<text->size();){
        unsigned long c=0;
        if(!next_code_point(*text,at,c))return false;
        if(c<0x20||c==0x7F)return false;
        if(!js_whitespace(c))visible=true;
    }
    return visible;
}
}
Result<InterfaceMetadata> decode_interface_metadata(const Bytes& bytes,const std::string& folder,const Limits& limits){
    if(bytes.size()>4096||!valid_folder(folder))return invalid("Invalid interface folder or metadata size");
    auto decoded=read_restricted_yaml(bytes,limits,"interface.yaml");
    if(!decoded.ok)return Result<InterfaceMetadata>::failure(decoded.error);
    const auto* object=std::get_if<JsonValue::Object>(&decoded.value.data);
    if(!object)return invalid("Interface metadata must be a mapping");
    const auto field=[&](const char* key)->const JsonValue*{auto found=object->find(key);return found==object->end()?nullptr:&found->second;};
    const auto* version=field("schema_version");const auto* id=field("id");
    bool known=true;for(const auto& [key,value]:*object)if(key!="schema_version"&&key!="id"&&key!="title"&&key!="description")known=false;
    const auto* version_text=version?std::get_if<std::string>(&version->data):nullptr;const auto* id_text=id?std::get_if<std::string>(&id->data):nullptr;
    if(!version_text||*version_text!="0.1"||!id_text||*id_text!=folder||!valid_text(field("title"),80)||!valid_text(field("description"),240)||!known)
        return invalid("Interface metadata requires matching id, title and description");
    InterfaceMetadata out;out.id=folder;out.title=std::get<std::string>(field("title")->data);out.description=std::get<std::string>(field("description")->data);
    return Result<InterfaceMetadata>::success(std::move(out));
}
}
