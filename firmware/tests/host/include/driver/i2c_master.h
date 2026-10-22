#pragma once
#include <esp_err.h>
#include <array>
#include <cstring>
using i2c_master_bus_handle_t=void*;using i2c_master_dev_handle_t=void*;
inline constexpr int I2C_ADDR_BIT_LEN_7=7;
struct i2c_device_config_t {int dev_addr_length;int device_address;int scl_speed_hz;};
namespace input_double {inline std::array<uint8_t,5> touch{};inline esp_err_t touch_error=ESP_OK,detach_error=ESP_OK,identity_error=ESP_OK,write_error=ESP_OK;inline unsigned identity_reads=0,touch_reads=0;inline bool fail_fast=false;inline uint32_t speed=0;inline uint8_t identity=0xb5;inline std::array<uint8_t,2> last_write{};}
inline esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t,const i2c_device_config_t* config,i2c_master_dev_handle_t* out){input_double::speed=config->scl_speed_hz;*out=reinterpret_cast<void*>(1);return ESP_OK;}
inline esp_err_t i2c_master_probe(i2c_master_bus_handle_t,uint16_t,int){return ESP_OK;}
inline esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t){return input_double::detach_error;}
inline esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t,const void* input,size_t size,void* out,size_t count,int){
 if(size==1&&*static_cast<const uint8_t*>(input)==0xa7&&count==1){++input_double::identity_reads;if(input_double::fail_fast&&input_double::speed==400000)return ESP_FAIL;*static_cast<uint8_t*>(out)=input_double::identity;return input_double::identity_error;}
 ++input_double::touch_reads;if(input_double::touch_error)return input_double::touch_error;if(count!=input_double::touch.size())return ESP_FAIL;std::memcpy(out,input_double::touch.data(),count);return ESP_OK;
}
inline esp_err_t i2c_master_transmit(i2c_master_dev_handle_t,const void* data,size_t count,int){if(count!=2)return ESP_FAIL;std::memcpy(input_double::last_write.data(),data,count);return input_double::write_error;}
inline esp_err_t i2c_master_receive(i2c_master_dev_handle_t,void*,size_t,int){return ESP_FAIL;}
