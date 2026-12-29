#include <sdkconfig.h>
#include "sc_platform/storage.hpp"
#include <nvs_flash.h>
#include <mbedtls/sha256.h>
#include <algorithm>
#include <cstring>
#if CONFIG_SC_BOARD_EMULATED
// Emulation only: QEMU's flash reads corrupt the partition table, so no NVS partition is found. Settings live in RAM
// behind the same nvs_* calls. A copy is kept in a checksummed .noinit PSRAM image so they survive warm resets
// (esp_restart, e.g. after an interface choice, and a QEMU monitor system_reset) but not a new QEMU process.
#include <esp_attr.h>
#include <esp_log.h>
#include <esp_rom_crc.h>
#include "sc_platform/emulated_settings.hpp"
#include <mutex>
#include <string>
#include <vector>
namespace {
namespace warm = smoothie_control::platform::emulated_settings;
warm::Store emu_nvs_store;
std::mutex emu_nvs_mutex;
#if CONFIG_SPIRAM_ALLOW_NOINIT_SEG_EXTERNAL_MEMORY
EXT_RAM_NOINIT_ATTR warm::Image emu_nvs_image;

uint32_t image_crc(const uint8_t* data, uint32_t size) {
    return esp_rom_crc32_le(0, data, size);
}

void emu_nvs_save() {
    if (!warm::save(emu_nvs_image, emu_nvs_store, image_crc))
        ESP_LOGW("sc_emu_nvs", "settings do not fit the warm-reset copy; not kept");
}

void emu_nvs_load() {
    if (!warm::load(emu_nvs_image, emu_nvs_store, image_crc)) {
        ESP_LOGW("sc_emu_nvs", "warm-reset settings copy absent or invalid; starting empty");
        return;
    }
    ESP_LOGW("sc_emu_nvs", "restored %u settings keys after a warm reset",
             unsigned(emu_nvs_store[1].size() + emu_nvs_store[2].size()));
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
namespace {
using SettingsRecord = std::vector<uint8_t>;
constexpr size_t max_setting = 16384;

bool valid_key(const std::string& key) {
    return !key.empty() && key.size() <= 15 && key.find('\0') == std::string::npos;
}

// Keep the header attached until the caller needs to take ownership of the payload.
// This also lets a conditional update reuse the same storage for its readback.
Status load_record(nvs_handle_t handle, const std::string& key, SettingsRecord& record) {
    if (!valid_key(key))
        return Status::failure("settings_key_invalid", "NVS key length or character");
    size_t size = 0;
    const auto length_status = nvs_get_blob(handle, key.c_str(), nullptr, &size);
    if (length_status == ESP_ERR_NVS_NOT_FOUND)
        return Status::failure("settings_not_found", "No persisted settings record");
    auto status = idf_status(length_status, "settings length");
    if (!status.ok()) return status;
    if (size < sizeof(Header) || size > sizeof(Header) + max_setting)
        return Status::failure("settings_record_invalid", "Settings length");

    record.resize(size);
    status = idf_status(nvs_get_blob(handle, key.c_str(), record.data(), &size), "settings read");
    if (!status.ok()) return status;
    if (size != record.size())
        return Status::failure("settings_record_invalid", "Settings changed during read");
    Header header{};
    std::memcpy(&header, record.data(), sizeof(header));
    if (header.version > settings_version)
        return Status::failure("settings_future_version", "Preserving unsupported future record");
    if (header.version != settings_version || header.length != size - sizeof(Header))
        return Status::failure("settings_record_invalid", "Settings header");
    uint8_t digest[32];
    if (mbedtls_sha256(record.data() + sizeof(Header), header.length, digest, 0) != 0)
        return Status::failure("hash_failed", "Settings digest calculation");
    if (std::memcmp(digest, header.digest, sizeof(digest)) != 0)
        return Status::failure("settings_checksum_failed", "Settings digest");
    return {};
}

bool matches(const SettingsRecord& record, const SettingsRecord& value) {
    return record.size() == sizeof(Header) + value.size()
        && std::equal(value.begin(), value.end(), record.begin() + sizeof(Header));
}

Status store_record(nvs_handle_t handle, const std::string& key, const SettingsRecord& value,
                    const SettingsRecord* expected) {
    if (!valid_key(key) || value.size() > max_setting)
        return Status::failure("resource_limit", "Settings bound");
    SettingsRecord record;
    auto status = load_record(handle, key, record);
    // An unsupported, corrupt or unreadable record must survive even an unconditional save.
    if (!status.ok() && (expected || status.code != "settings_not_found")) return status;
    if (expected && !matches(record, *expected))
        return Status::failure("settings_conflict", "Settings value changed");

    if (!status.ok() || !matches(record, value)) {
        Header header{};
        header.version = settings_version;
        header.length = value.size();
        if (mbedtls_sha256(value.data(), value.size(), header.digest, 0) != 0)
            return Status::failure("hash_failed", "Settings digest calculation");
        record.resize(sizeof(Header) + value.size());
        std::memcpy(record.data(), &header, sizeof(header));
        std::copy(value.begin(), value.end(), record.begin() + sizeof(Header));
        status = idf_status(nvs_set_blob(handle, key.c_str(), record.data(), record.size()), "settings stage");
        if (!status.ok()) return status;
    }
    // A previous commit may have failed after staging the same bytes.
    status = idf_status(nvs_commit(handle), "settings commit");
    if (!status.ok()) return status;
    status = load_record(handle, key, record);
    if (!status.ok()) return status;
    return matches(record, value) ? Status{} : Status::failure("settings_readback_failed", "Committed value differs");
}
} // namespace

Status Settings::read(const std::string& key, SettingsRecord& out, bool secret) {
    SettingsRecord record;
    auto status = load_record(secret ? secrets_ : ordinary_, key, record);
    if (!status.ok()) return status;
    record.erase(record.begin(), record.begin() + sizeof(Header));
    out = std::move(record);
    return {};
}

Status Settings::write(const std::string& key, const SettingsRecord& value, bool secret) {
    return store_record(secret ? secrets_ : ordinary_, key, value, nullptr);
}

Status Settings::erase_if_equal(const std::string& key, const SettingsRecord& expected, bool secret) {
    const auto handle = secret ? secrets_ : ordinary_;
    SettingsRecord record;
    auto status = load_record(handle, key, record);
    if (!status.ok()) return status;
    if (!matches(record, expected))
        return Status::failure("settings_conflict", "Settings value changed");
    status = idf_status(nvs_erase_key(handle, key.c_str()), "settings erase");
    if (!status.ok()) return status;
    status = idf_status(nvs_commit(handle), "settings erase commit");
    if (!status.ok()) return status;
    status = load_record(handle, key, record);
    if (status.code == "settings_not_found") return {};
    return status.ok() ? Status::failure("settings_readback_failed", "Erased value remains") : status;
}

Status Settings::replace_if_equal(const std::string& key, const SettingsRecord& expected,
                                  const SettingsRecord& replacement, bool secret) {
    return store_record(secret ? secrets_ : ordinary_, key, replacement, &expected);
}
}
