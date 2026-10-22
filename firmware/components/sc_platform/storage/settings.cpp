#include <sdkconfig.h>
#include "sc_platform/storage.hpp"
#include <nvs_flash.h>
#include <cstring>
#if CONFIG_SC_BOARD_EMULATED
// Emulation only: QEMU's flash reads corrupt the partition table, so no NVS partition is found. Settings live in RAM for
// the emulated session (they do not survive a reboot) behind the same nvs_* calls.
#include <map>
#include <string>
#include <vector>
namespace {
std::map<std::string,std::vector<uint8_t>> emu_nvs_store[3];
esp_err_t emu_nvs_flash_init(){return ESP_OK;}
esp_err_t emu_nvs_open(const char* ns,nvs_open_mode_t,nvs_handle_t* h){*h=std::string(ns)=="sc_secrets"?2:1;return ESP_OK;}
void emu_nvs_close(nvs_handle_t){}
esp_err_t emu_nvs_commit(nvs_handle_t){return ESP_OK;}
esp_err_t emu_nvs_get_blob(nvs_handle_t h,const char* key,void* out,size_t* size){
    auto it=emu_nvs_store[h].find(key);if(it==emu_nvs_store[h].end())return ESP_ERR_NVS_NOT_FOUND;
    if(!out){*size=it->second.size();return ESP_OK;}
    if(*size<it->second.size())return ESP_ERR_NVS_INVALID_LENGTH;
    std::memcpy(out,it->second.data(),it->second.size());*size=it->second.size();return ESP_OK;}
esp_err_t emu_nvs_set_blob(nvs_handle_t h,const char* key,const void* data,size_t size){
    emu_nvs_store[h][key].assign(static_cast<const uint8_t*>(data),static_cast<const uint8_t*>(data)+size);return ESP_OK;}
}
#define nvs_flash_init emu_nvs_flash_init
#define nvs_open emu_nvs_open
#define nvs_close emu_nvs_close
#define nvs_commit emu_nvs_commit
#define nvs_get_blob emu_nvs_get_blob
#define nvs_set_blob emu_nvs_set_blob
#endif
namespace smoothie_control::platform {
namespace {
constexpr uint32_t settings_version=1;
struct Header { uint32_t version, length; uint8_t digest[32]; };
}
Settings::~Settings(){shutdown();}
void Settings::shutdown(){if(ordinary_){nvs_close(ordinary_);ordinary_=0;}if(secrets_){nvs_close(secrets_);secrets_=0;}}
Status Settings::initialize(){
    auto s=idf_status(nvs_flash_init(),"NVS initialization");
    // No nvs_flash_erase fallback: future versions and credentials survive.
    if(!s.ok())return s;
    s=idf_status(nvs_open("sc_settings",NVS_READWRITE,&ordinary_),"settings namespace");
    if(!s.ok())return s;
    return idf_status(nvs_open("sc_secrets",NVS_READWRITE,&secrets_),"credential namespace");
}
Status Settings::read(const std::string& key,std::vector<uint8_t>& out,bool secret){
    if(key.empty()||key.size()>15)return Status::failure("settings_key_invalid","NVS key length");
    nvs_handle_t h=secret?secrets_:ordinary_;size_t size=0;
    const auto length_status=nvs_get_blob(h,key.c_str(),nullptr,&size);
    if(length_status==ESP_ERR_NVS_NOT_FOUND)return Status::failure("settings_not_found","No persisted settings record");
    auto s=idf_status(length_status,"settings length");if(!s.ok())return s;
    if(size<sizeof(Header)||size>sizeof(Header)+16384)return Status::failure("settings_record_invalid","Settings length");
    std::vector<uint8_t> encoded(size);
    s=idf_status(nvs_get_blob(h,key.c_str(),encoded.data(),&size),"settings read");if(!s.ok())return s;
    Header header{};std::memcpy(&header,encoded.data(),sizeof(header));
    if(header.version>settings_version)return Status::failure("settings_future_version","Preserving unsupported future record");
    if(header.version!=settings_version||header.length!=size-sizeof(Header))return Status::failure("settings_record_invalid","Settings header");
    const auto digest=sha256_hex(encoded.data()+sizeof(Header),header.length);
    static const char hex[]="0123456789abcdef";std::string stored;
    for(auto b:header.digest){stored+=hex[b>>4];stored+=hex[b&15];}
    if(digest!=stored)return Status::failure("settings_checksum_failed","Settings digest");
    out.assign(encoded.begin()+sizeof(Header),encoded.end());return {};
}
Status Settings::write(const std::string& key,const std::vector<uint8_t>& value,bool secret){
    if(key.empty()||key.size()>15||value.size()>16384)return Status::failure("resource_limit","Settings bound");
    std::vector<uint8_t> existing;auto old=read(key,existing,secret);
    // Unknown, oversized, corrupt or unreadable existing records are evidence,
    // not permission to overwrite an unsupported future format.
    if(!old.ok()&&old.code!="settings_not_found")return old;
    Header header{};header.version=settings_version;header.length=value.size();
    auto digest=sha256_hex(value.data(),value.size());
    if(digest.size()!=64)return Status::failure("hash_failed","Settings digest calculation");
    auto nibble=[](char c)->uint8_t{return c<='9'?c-'0':c-'a'+10;};
    for(size_t i=0;i<32;++i)header.digest[i]=(nibble(digest[i*2])<<4)|nibble(digest[i*2+1]);
    std::vector<uint8_t> encoded(sizeof(Header)+value.size());std::memcpy(encoded.data(),&header,sizeof(header));
    std::copy(value.begin(),value.end(),encoded.begin()+sizeof(Header));
    const auto h=secret?secrets_:ordinary_;
    auto s=idf_status(nvs_set_blob(h,key.c_str(),encoded.data(),encoded.size()),"settings stage");if(!s.ok())return s;
    s=idf_status(nvs_commit(h),"settings commit");if(!s.ok())return s;
    std::vector<uint8_t> verify;s=read(key,verify,secret);if(!s.ok())return s;
    return verify==value?Status{}:Status::failure("settings_readback_failed","Committed value differs");
}
}
