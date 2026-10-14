#pragma once
#include <esp_err.h>
#include <esp_app_format.h>
#include <vector>
#include <cstring>
#include <cstdint>
using esp_ota_handle_t=unsigned;
struct esp_partition_t {uint32_t address;uint32_t size;};
enum esp_ota_img_states_t {ESP_OTA_IMG_NEW,ESP_OTA_IMG_PENDING_VERIFY,ESP_OTA_IMG_VALID};
// Deliberate SDK boundary double: no host device or flash is ever opened.
namespace ota_double {
inline esp_partition_t running{0x10000,8192},inactive{0x20000,8192};
inline std::vector<uint8_t> flash;
inline unsigned begins=0,writes=0,ends=0,aborts=0,selections=0,confirmations=0;
inline bool handle=false,invalid=false;
inline esp_ota_img_states_t boot=ESP_OTA_IMG_VALID;
inline esp_err_t begin_error=ESP_OK,write_error=ESP_OK,end_error=ESP_OK,read_error=ESP_OK,select_error=ESP_OK,confirm_error=ESP_OK;
inline void reset(){flash.clear();begins=writes=ends=aborts=selections=confirmations=0;handle=invalid=false;boot=ESP_OTA_IMG_VALID;begin_error=write_error=end_error=read_error=select_error=confirm_error=ESP_OK;}
}
inline const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*){return &ota_double::inactive;}
inline const esp_partition_t* esp_ota_get_running_partition(){return &ota_double::running;}
inline esp_err_t esp_ota_begin(const esp_partition_t*,size_t,esp_ota_handle_t* handle){++ota_double::begins;if(ota_double::begin_error)return ota_double::begin_error;ota_double::flash.clear();ota_double::handle=true;*handle=1;return ESP_OK;}
inline esp_err_t esp_ota_write(esp_ota_handle_t,const void* bytes,size_t count){++ota_double::writes;if(ota_double::write_error)return ota_double::write_error;auto p=static_cast<const uint8_t*>(bytes);ota_double::flash.insert(ota_double::flash.end(),p,p+count);return ESP_OK;}
inline esp_err_t esp_ota_end(esp_ota_handle_t){++ota_double::ends;ota_double::handle=false;return ota_double::end_error;}
inline esp_err_t esp_ota_abort(esp_ota_handle_t){++ota_double::aborts;ota_double::handle=false;return ESP_OK;}
inline esp_err_t esp_ota_get_partition_description(const esp_partition_t*,esp_app_desc_t* out){*out={};std::strcpy(out->project_name,"test-only");std::strcpy(out->version,"1");return ESP_OK;}
inline esp_err_t esp_partition_read(const esp_partition_t*,size_t offset,void* out,size_t count){if(ota_double::read_error)return ota_double::read_error;if(offset+count>ota_double::flash.size())return ESP_FAIL;std::memcpy(out,ota_double::flash.data()+offset,count);return ESP_OK;}
inline esp_err_t esp_ota_set_boot_partition(const esp_partition_t*){++ota_double::selections;return ota_double::select_error;}
inline esp_err_t esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t* out){*out=ota_double::boot;return ESP_OK;}
inline const esp_partition_t* esp_ota_get_last_invalid_partition(){return ota_double::invalid?&ota_double::inactive:nullptr;}
inline esp_err_t esp_ota_mark_app_valid_cancel_rollback(){++ota_double::confirmations;return ota_double::confirm_error;}
