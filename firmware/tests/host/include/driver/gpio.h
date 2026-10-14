#pragma once
#include <esp_err.h>
#include <array>
#include <cstdint>
using gpio_num_t=int;
inline constexpr int GPIO_MODE_INPUT=1,GPIO_PULLUP_ENABLE=1,GPIO_PULLUP_DISABLE=0,GPIO_PULLDOWN_ENABLE=1,GPIO_PULLDOWN_DISABLE=0;
struct gpio_config_t {uint64_t pin_bit_mask;int mode;int pull_up_en;int pull_down_en;};
namespace input_double {inline std::array<int,49> levels{};inline esp_err_t gpio_error=ESP_OK,reset_error=ESP_OK;inline unsigned resets=0;}
inline bool GPIO_IS_VALID_GPIO(int pin){return pin>=0&&pin<=48&&(pin<22||pin>25);}
inline esp_err_t gpio_config(const gpio_config_t*){return input_double::gpio_error;}
inline int gpio_get_level(gpio_num_t pin){return input_double::levels.at(pin);}
inline esp_err_t gpio_reset_pin(gpio_num_t){++input_double::resets;return input_double::reset_error;}
