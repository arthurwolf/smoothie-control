#include "sc_platform/update_trust.hpp"
#include "sc_platform/storage.hpp"
#include <mbedtls/pk.h>
#include <cstring>
namespace smoothie_control::platform {
namespace {
bool atom(const std::string& value,size_t max){return !value.empty()&&value.size()<=max&&value.find_first_of("\r\n") == std::string::npos&&value.find('\0')==std::string::npos;}
std::string descriptor_text(const char* bytes,size_t capacity){auto length=strnlen(bytes,capacity);return length<capacity?std::string(bytes,length):std::string{};}
}
Status SignedFirmwareTrust::approve(FirmwareApproval approval,const BoardProfile& board){
    approval_.reset();
    if(!board.complete||approval.board_profile!=board.id||!atom(approval.project_name,31)||!atom(approval.version,31)||approval.image_digest.size()!=64||!approval.image_bytes||approval.image_bytes>7*1024*1024||approval.settings_version!=1||approval.content_contract_version!=1)
        return {"firmware_incompatible","Signed approval must match this board, image and supported settings/content contracts"};
    for(char c:approval.image_digest)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return {"firmware_digest_invalid","Expected lowercase SHA-256"};
    if(publisher_public_key_.empty()||publisher_public_key_.size()>8192||approval.signature.empty()||approval.signature.size()>1024)return {"firmware_trust_unavailable","Provisioned publisher key and bounded detached signature required"};
    // This exact UTF-8 transcript is signed; no YAML/JSON canonicalization or
    // delimiter ambiguity can change compatibility fields after verification.
    const auto transcript=std::string("smoothie-control-firmware-v1\n")+approval.board_profile+"\n"+approval.project_name+"\n"+approval.version+"\n"+approval.image_digest+"\n"+std::to_string(approval.image_bytes)+"\n1\n1\n";
    uint8_t digest[32];if(mbedtls_sha256(reinterpret_cast<const unsigned char*>(transcript.data()),transcript.size(),digest,0)!=0)return {"firmware_signature_failed","Signature transcript digest"};
    mbedtls_pk_context key;mbedtls_pk_init(&key);
    int result=mbedtls_pk_parse_public_key(&key,reinterpret_cast<const unsigned char*>(publisher_public_key_.c_str()),publisher_public_key_.size()+1);
    if(result==0)result=mbedtls_pk_verify(&key,MBEDTLS_MD_SHA256,digest,sizeof(digest),approval.signature.data(),approval.signature.size());
    mbedtls_pk_free(&key);
    if(result!=0)return {"firmware_signature_failed","Publisher signature did not verify against provisioned key"};
    approval_=std::move(approval);return {};
}
Status SignedFirmwareTrust::verify(const esp_partition_t* partition,const std::string& digest,uint64_t image_bytes,const esp_app_desc_t& descriptor){
    if(!approval_||!partition||approval_->image_bytes!=image_bytes||approval_->image_bytes>partition->size||digest!=approval_->image_digest||
       descriptor_text(descriptor.project_name,sizeof(descriptor.project_name))!=approval_->project_name||
       descriptor_text(descriptor.version,sizeof(descriptor.version))!=approval_->version)
        return {"firmware_incompatible","Staged image differs from authenticated approval"};
    // FirmwareUpdate checked the exact streamed byte count before invoking us.
    // SDK esp_ota_end performs ESP image/chip/secure-boot checks separately.
    return {};
}
}
