#pragma once
#include <nvs.h>
namespace smoothie_control::platform {
struct DebugMaintenance { bool active=false; bool valid=false; };
// Absence means the normal default. Other read failures cannot prove normal mode.
inline DebugMaintenance read_debug_maintenance(){
    nvs_handle_t handle=0;
    const auto opened=nvs_open("sc_debug",NVS_READONLY,&handle);
    if(opened==ESP_ERR_NVS_NOT_FOUND)return {false,true};
    if(opened!=ESP_OK)return {};
    uint8_t value=0;
    const auto read=nvs_get_u8(handle,"maintenance",&value);
    nvs_close(handle);
    if(read==ESP_ERR_NVS_NOT_FOUND)return {false,true};
    if(read!=ESP_OK||value>1)return {};
    return {value==1,true};
}
}
