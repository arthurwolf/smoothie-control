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

using gpio_isr_t=void(*)(void*);
inline constexpr int GPIO_INTR_NEGEDGE=2,GPIO_INTR_ANYEDGE=3;
namespace input_double {
inline std::array<gpio_isr_t,49> handlers{};
inline std::array<void*,49> contexts{};
inline bool isr_service=false;
inline void edge(int pin,int level){levels.at(pin)=level;if(handlers.at(pin))handlers.at(pin)(contexts.at(pin));}
}
inline esp_err_t gpio_install_isr_service(int){if(input_double::isr_service)return ESP_ERR_INVALID_STATE;input_double::isr_service=true;return ESP_OK;}
inline void gpio_uninstall_isr_service(){input_double::isr_service=false;}
inline esp_err_t gpio_set_intr_type(gpio_num_t,int){return ESP_OK;}
inline esp_err_t gpio_intr_disable(gpio_num_t){return ESP_OK;}
inline esp_err_t gpio_isr_handler_add(gpio_num_t p,gpio_isr_t cb,void* c){input_double::handlers.at(p)=cb;input_double::contexts.at(p)=c;return ESP_OK;}
inline esp_err_t gpio_isr_handler_remove(gpio_num_t p){input_double::handlers.at(p)=nullptr;input_double::contexts.at(p)=nullptr;return ESP_OK;}
