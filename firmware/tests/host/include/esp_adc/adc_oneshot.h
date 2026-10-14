#pragma once
#include <esp_err.h>
#include <array>
using adc_oneshot_unit_handle_t=void*;using adc_unit_t=int;using adc_channel_t=int;
inline constexpr int ADC_UNIT_1=1,ADC_ATTEN_DB_12=12,ADC_BITWIDTH_DEFAULT=12;
struct adc_oneshot_unit_init_cfg_t {int unit_id;};
struct adc_oneshot_chan_cfg_t {int atten;int bitwidth;};
namespace input_double {inline std::array<int,49> analog{};inline esp_err_t adc_error=ESP_OK;}
inline esp_err_t adc_oneshot_io_to_channel(int pin,adc_unit_t* unit,adc_channel_t* channel){*unit=pin<=10?1:2;*channel=pin;return ESP_OK;}
inline esp_err_t adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t*,adc_oneshot_unit_handle_t* out){*out=reinterpret_cast<void*>(1);return ESP_OK;}
inline esp_err_t adc_oneshot_config_channel(adc_oneshot_unit_handle_t,adc_channel_t,const adc_oneshot_chan_cfg_t*){return ESP_OK;}
inline esp_err_t adc_oneshot_read(adc_oneshot_unit_handle_t,adc_channel_t channel,int* out){*out=input_double::analog.at(channel);return input_double::adc_error;}
inline esp_err_t adc_oneshot_del_unit(adc_oneshot_unit_handle_t){return ESP_OK;}
