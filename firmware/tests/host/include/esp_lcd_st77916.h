#pragma once
#include <esp_lcd_panel_ops.h>
#define ST77916_PANEL_IO_QSPI_CONFIG(cs,callback,context) {cs,callback,context}
inline constexpr int LCD_RGB_ELEMENT_ORDER_RGB=0;
struct st77916_lcd_init_cmd_t {int cmd;const void* data;size_t data_bytes;unsigned delay_ms;};
struct st77916_vendor_config_t {struct {unsigned use_qspi_interface=0;} flags;const st77916_lcd_init_cmd_t* init_cmds=nullptr;size_t init_cmds_size=0;};
struct esp_lcd_panel_dev_config_t {int reset_gpio_num,rgb_ele_order,bits_per_pixel;void* vendor_config;struct {unsigned reset_active_high=0;} flags;};
inline esp_err_t esp_lcd_new_panel_st77916(esp_lcd_panel_io_handle_t,const esp_lcd_panel_dev_config_t* config,esp_lcd_panel_handle_t* out){panel_double::selected_init_count=static_cast<st77916_vendor_config_t*>(config->vendor_config)->init_cmds_size;*out=reinterpret_cast<void*>(2);return ESP_OK;}
