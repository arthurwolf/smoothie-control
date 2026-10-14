#pragma once
#include <esp_err.h>
#include <array>
#include <cstring>
using i2c_master_bus_handle_t=void*;using i2c_master_dev_handle_t=void*;
inline constexpr int I2C_ADDR_BIT_LEN_7=7;
struct i2c_device_config_t {int dev_addr_length;int device_address;int scl_speed_hz;};
namespace input_double {inline std::array<uint8_t,5> touch{};inline esp_err_t touch_error=ESP_OK,detach_error=ESP_OK;}
inline esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t,const i2c_device_config_t*,i2c_master_dev_handle_t* out){*out=reinterpret_cast<void*>(1);return ESP_OK;}
inline esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t){return input_double::detach_error;}
inline esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t,const void*,size_t,void* out,size_t count,int){if(input_double::touch_error)return input_double::touch_error;if(count!=input_double::touch.size())return ESP_FAIL;std::memcpy(out,input_double::touch.data(),count);return ESP_OK;}
