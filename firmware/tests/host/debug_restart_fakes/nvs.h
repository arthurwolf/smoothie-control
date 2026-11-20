#pragma once
#include "../include/nvs.h"
inline esp_err_t nvs_set_u8(nvs_handle_t handle,const char* key,uint8_t value){return nvs_set_blob(handle,key,&value,1);}
