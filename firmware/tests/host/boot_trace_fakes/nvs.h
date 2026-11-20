#pragma once
#include <cstring>
#include <map>
#include <string>
using esp_err_t=int;
using nvs_handle_t=int;
constexpr esp_err_t ESP_OK=0, ESP_FAIL=-1;
constexpr int NVS_READONLY=0, NVS_READWRITE=1;
namespace trace_nvs_double {
inline std::map<std::string,std::string> values;
inline bool fail_open=false,fail_set=false,fail_commit=false;
inline unsigned commits=0;
inline unsigned catalogue_sets=0;
}
inline esp_err_t nvs_open(const char*,int,nvs_handle_t* h){if(trace_nvs_double::fail_open)return ESP_FAIL;*h=1;return ESP_OK;}
inline void nvs_close(nvs_handle_t){}
inline esp_err_t nvs_get_str(nvs_handle_t,const char* key,char* out,size_t* size){
    auto i=trace_nvs_double::values.find(key);if(i==trace_nvs_double::values.end()||*size<=i->second.size())return ESP_FAIL;
    *size=i->second.size()+1;std::memcpy(out,i->second.c_str(),*size);return ESP_OK;
}
inline esp_err_t nvs_set_str(nvs_handle_t,const char* key,const char* value){
    if(std::strcmp(key,"cat_stage")==0)++trace_nvs_double::catalogue_sets;
    if(trace_nvs_double::fail_set)return ESP_FAIL;
    trace_nvs_double::values[key]=value;return ESP_OK;
}
inline esp_err_t nvs_commit(nvs_handle_t){++trace_nvs_double::commits;return trace_nvs_double::fail_commit?ESP_FAIL:ESP_OK;}
