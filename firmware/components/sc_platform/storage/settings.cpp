#include <sdkconfig.h>
#include "sc_platform/storage.hpp"
#include <nvs_flash.h>
#include <cstring>
#if CONFIG_SC_BOARD_EMULATED
// Emulation only: QEMU's flash reads corrupt the partition table, so no NVS partition is found. Settings live in RAM
// behind the same nvs_* calls. A copy is kept in a checksummed .noinit PSRAM image so they survive warm resets
// (esp_restart, e.g. after an interface choice, and a QEMU monitor system_reset) but not a new QEMU process.
#include <esp_attr.h>
#include <esp_log.h>
#include <esp_rom_crc.h>
#include <map>
#include <mutex>
#include <string>
#include <vector>
namespace {
std::map<std::string,std::vector<uint8_t>> emu_nvs_store[3];
std::mutex emu_nvs_mutex;
#if CONFIG_SPIRAM_ALLOW_NOINIT_SEG_EXTERNAL_MEMORY
struct EmuNvsImage { uint32_t magic, length, crc; uint8_t data[64*1024]; };
EXT_RAM_NOINIT_ATTR EmuNvsImage emu_nvs_image;
constexpr uint32_t emu_nvs_magic=0x53434e31; // "SCN1"
// Record: u8 handle, u8 key length, key, u32 value length, value.
void emu_nvs_save(){
    std::vector<uint8_t> out;
    for(uint8_t h=0;h<3;++h)for(const auto& [key,value]:emu_nvs_store[h]){
        out.push_back(h);out.push_back(uint8_t(key.size()));out.insert(out.end(),key.begin(),key.end());
        const uint32_t n=value.size();out.insert(out.end(),reinterpret_cast<const uint8_t*>(&n),reinterpret_cast<const uint8_t*>(&n)+4);
        out.insert(out.end(),value.begin(),value.end());
    }
    emu_nvs_image.magic=0;
    if(out.size()>sizeof(emu_nvs_image.data)){ESP_LOGW("sc_emu_nvs","settings image %u bytes exceeds the warm-reset copy; not kept",unsigned(out.size()));return;}
    std::memcpy(emu_nvs_image.data,out.data(),out.size());
    emu_nvs_image.length=out.size();emu_nvs_image.crc=esp_rom_crc32_le(0,emu_nvs_image.data,out.size());emu_nvs_image.magic=emu_nvs_magic;
}
void emu_nvs_load(){
    const auto& im=emu_nvs_image;
    if(im.magic!=emu_nvs_magic||im.length>sizeof(im.data)||esp_rom_crc32_le(0,im.data,im.length)!=im.crc){ESP_LOGW("sc_emu_nvs","warm-reset settings copy absent; starting empty");return;}
    size_t at=0,keys=0;
    while(at+2<=im.length){
        const uint8_t h=im.data[at],klen=im.data[at+1];at+=2;
        if(h>2||at+klen+4>im.length)break;
        std::string key(reinterpret_cast<const char*>(im.data+at),klen);at+=klen;
        uint32_t n;std::memcpy(&n,im.data+at,4);at+=4;
        if(at+n>im.length)break;
        emu_nvs_store[h][key].assign(im.data+at,im.data+at+n);at+=n;++keys;
    }
    ESP_LOGW("sc_emu_nvs","restored %u settings keys after a warm reset",unsigned(keys));
}
#else
void emu_nvs_save(){}
void emu_nvs_load(){ESP_LOGW("sc_emu_nvs","settings are volatile (no PSRAM .noinit segment)");}
#endif
esp_err_t emu_nvs_flash_init(){std::lock_guard<std::mutex> lock(emu_nvs_mutex);static bool loaded=false;if(!loaded){loaded=true;emu_nvs_load();}return ESP_OK;}
esp_err_t emu_nvs_open(const char* ns,nvs_open_mode_t,nvs_handle_t* h){*h=std::string(ns)=="sc_secrets"?2:1;return ESP_OK;}
void emu_nvs_close(nvs_handle_t){}
esp_err_t emu_nvs_commit(nvs_handle_t){return ESP_OK;}
esp_err_t emu_nvs_get_blob(nvs_handle_t h,const char* key,void* out,size_t* size){
    std::lock_guard<std::mutex> lock(emu_nvs_mutex);
    auto it=emu_nvs_store[h].find(key);if(it==emu_nvs_store[h].end())return ESP_ERR_NVS_NOT_FOUND;
    if(!out){*size=it->second.size();return ESP_OK;}
    if(*size<it->second.size())return ESP_ERR_NVS_INVALID_LENGTH;
    std::memcpy(out,it->second.data(),it->second.size());*size=it->second.size();return ESP_OK;}
esp_err_t emu_nvs_set_blob(nvs_handle_t h,const char* key,const void* data,size_t size){
    std::lock_guard<std::mutex> lock(emu_nvs_mutex);
    emu_nvs_store[h][key].assign(static_cast<const uint8_t*>(data),static_cast<const uint8_t*>(data)+size);emu_nvs_save();return ESP_OK;}
esp_err_t emu_nvs_erase_key(nvs_handle_t h,const char* key){
    std::lock_guard<std::mutex> lock(emu_nvs_mutex);
    if(!emu_nvs_store[h].erase(key))return ESP_ERR_NVS_NOT_FOUND;
    emu_nvs_save();
    return ESP_OK;}
}
#define nvs_flash_init emu_nvs_flash_init
#define nvs_open emu_nvs_open
#define nvs_close emu_nvs_close
#define nvs_commit emu_nvs_commit
#define nvs_get_blob emu_nvs_get_blob
#define nvs_set_blob emu_nvs_set_blob
#define nvs_erase_key emu_nvs_erase_key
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
Status Settings::erase_if_equal(const std::string& key,const std::vector<uint8_t>& expected,bool secret){
    std::vector<uint8_t> current;auto s=read(key,current,secret);if(!s.ok())return s;
    if(current!=expected)return Status::failure("settings_conflict","Settings value changed");
    const auto h=secret?secrets_:ordinary_;
    s=idf_status(nvs_erase_key(h,key.c_str()),"settings erase");if(!s.ok())return s;
    s=idf_status(nvs_commit(h),"settings erase commit");if(!s.ok())return s;
    s=read(key,current,secret);
    if(s.code=="settings_not_found")return {};
    return s.ok()?Status::failure("settings_readback_failed","Erased value remains"):s;
}
Status Settings::replace_if_equal(const std::string& key,const std::vector<uint8_t>& expected,
                                  const std::vector<uint8_t>& replacement,bool secret){
    std::vector<uint8_t> current;auto s=read(key,current,secret);if(!s.ok())return s;
    if(current!=expected)return Status::failure("settings_conflict","Settings value changed");
    return write(key,replacement,secret);
}
}
