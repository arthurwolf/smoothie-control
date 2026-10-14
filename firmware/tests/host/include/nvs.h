#pragma once
#include <cstdint>
#include <esp_err.h>
#include <map>
#include <string>
#include <vector>
#include <cstring>
using nvs_handle_t=uint32_t;
inline constexpr int NVS_READWRITE=1;
inline constexpr esp_err_t ESP_ERR_NVS_NOT_FOUND=0x1102;
namespace nvs_double {
inline std::map<std::string,std::vector<uint8_t>> records;
inline unsigned opens=0,closes=0,sets=0,commits=0;
inline esp_err_t initialization=ESP_OK,commit_error=ESP_OK;
inline std::string key(nvs_handle_t handle,const char* name){return std::to_string(handle)+":"+name;}
}
inline esp_err_t nvs_open(const char* name,int,nvs_handle_t* handle){++nvs_double::opens;*handle=std::string(name)=="sc_secrets"?2:1;return ESP_OK;}
inline void nvs_close(nvs_handle_t){++nvs_double::closes;}
inline esp_err_t nvs_get_blob(nvs_handle_t handle,const char* key,void* bytes,size_t* count){auto found=nvs_double::records.find(nvs_double::key(handle,key));if(found==nvs_double::records.end())return ESP_ERR_NVS_NOT_FOUND;if(!bytes){*count=found->second.size();return ESP_OK;}if(*count<found->second.size())return ESP_FAIL;std::memcpy(bytes,found->second.data(),found->second.size());*count=found->second.size();return ESP_OK;}
inline esp_err_t nvs_set_blob(nvs_handle_t handle,const char* key,const void* bytes,size_t count){++nvs_double::sets;auto p=static_cast<const uint8_t*>(bytes);nvs_double::records[nvs_double::key(handle,key)]={p,p+count};return ESP_OK;}
inline esp_err_t nvs_commit(nvs_handle_t){++nvs_double::commits;return nvs_double::commit_error;}
