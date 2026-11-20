#pragma once
#include <esp_err.h>
#include <cstring>
using esp_lcd_panel_io_handle_t=void*;
struct esp_lcd_panel_io_event_data_t {};
using esp_lcd_spi_bus_handle_t=int;
struct esp_lcd_panel_io_spi_config_t {int cs_gpio_num;bool(*on_color_trans_done)(esp_lcd_panel_io_handle_t,esp_lcd_panel_io_event_data_t*,void*);void* user_ctx;int pclk_hz=0,trans_queue_depth=0;int dc_gpio_num=0,spi_mode=0,lcd_cmd_bits=0,lcd_param_bits=0;struct {unsigned quad_mode=0;} flags{};};
namespace panel_double {
inline esp_lcd_panel_io_spi_config_t config{};
inline esp_err_t io_error=ESP_OK,delete_io_error=ESP_OK,draw_error=ESP_OK,delete_panel_error=ESP_OK;
inline unsigned draws=0,io_deletes=0,panel_deletes=0;
inline size_t selected_init_count=0;
inline bool immediate_completion=false;
inline uint8_t identity[4]={0,2,0x7f,0x7f};
inline void complete(){if(config.on_color_trans_done)config.on_color_trans_done(reinterpret_cast<void*>(1),nullptr,config.user_ctx);}
inline void reset(){config={};io_error=delete_io_error=draw_error=delete_panel_error=ESP_OK;draws=io_deletes=panel_deletes=0;immediate_completion=false;selected_init_count=0;identity[0]=0;identity[1]=2;identity[2]=identity[3]=0x7f;}
}
inline esp_err_t esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t,const esp_lcd_panel_io_spi_config_t* config,esp_lcd_panel_io_handle_t* out){panel_double::config=*config;if(panel_double::io_error)return panel_double::io_error;*out=reinterpret_cast<void*>(1);return ESP_OK;}
inline esp_err_t esp_lcd_panel_io_del(esp_lcd_panel_io_handle_t){++panel_double::io_deletes;return panel_double::delete_io_error;}
inline esp_err_t esp_lcd_panel_io_rx_param(esp_lcd_panel_io_handle_t,int,void* out,size_t bytes){std::memcpy(out,panel_double::identity,bytes);return ESP_OK;}
