#include "internal.hpp"

namespace smoothie_control {
namespace {
std::string quoted(const std::string& value){
 static constexpr char hex[]="0123456789abcdef";std::string out="\"";
 for(const unsigned char c:value){switch(c){case '"':out+="\\\"";break;case '\\':out+="\\\\";break;case '\b':out+="\\b";break;case '\f':out+="\\f";break;case '\n':out+="\\n";break;case '\r':out+="\\r";break;case '\t':out+="\\t";break;default:if(c<0x20){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}else out+=char(c);}}
 out+='"';return out;
}
}

Result<Bytes> encode_manifest(const PackageManifest& manifest,const Limits& limits){
 std::string yaml="schema_version: "+quoted(manifest.schema_version)+"\npackage_id: "+quoted(manifest.package_id)+"\npackage_version: "+quoted(manifest.package_version)+"\nentry_screen: "+quoted(manifest.entry_screen)+"\nfiles:\n";
 for(const auto& file:manifest.files)yaml+="  - path: "+quoted(file.path)+"\n    byte_length: "+std::to_string(file.byte_length)+"\n    sha256: "+quoted(file.sha256)+"\n    media_type: "+quoted(file.media_type)+"\n";
 if(manifest.theme)yaml+="theme: "+quoted(*manifest.theme)+"\n";
 if(!manifest.required_capabilities.empty()){yaml+="required_capabilities:\n";for(const auto& capability:manifest.required_capabilities)yaml+="  - "+quoted(capability)+"\n";}
 if(!manifest.plugins.empty()){
  yaml+="plugins:\n";
  for(const auto& plugin:manifest.plugins){yaml+="  - id: "+quoted(plugin.id)+"\n    wasm_path: "+quoted(plugin.wasm_path)+"\n    permissions:";if(plugin.permissions.empty())yaml+=" []\n";else{yaml+='\n';for(const auto& permission:plugin.permissions)yaml+="      - "+quoted(permission)+"\n";}if(!plugin.limits.empty()){yaml+="    limits:\n";for(const auto& limit:plugin.limits)yaml+="      "+limit.first+": "+detail::js_number_text(limit.second)+"\n";}}
 }
 if(yaml.size()>limits.max_document_bytes)return Result<Bytes>::failure(sc_error("limit_exceeded","Encoded package manifest exceeds document limit"));
 Bytes bytes(yaml.begin(),yaml.end());auto checked=decode_manifest(bytes,limits);return checked.ok?Result<Bytes>::success(std::move(bytes)):Result<Bytes>::failure(checked.error);
}
}
