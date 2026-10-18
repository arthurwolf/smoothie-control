#pragma once
#include <esp_lcd_panel_io.h>
using esp_lcd_panel_handle_t=void*;
inline esp_err_t esp_lcd_panel_reset(esp_lcd_panel_handle_t){return ESP_OK;}
inline esp_err_t esp_lcd_panel_init(esp_lcd_panel_handle_t){return ESP_OK;}
inline esp_err_t esp_lcd_panel_disp_on_off(esp_lcd_panel_handle_t,bool){return ESP_OK;}
inline esp_err_t esp_lcd_panel_del(esp_lcd_panel_handle_t){++panel_double::panel_deletes;return panel_double::delete_panel_error;}
inline esp_err_t esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t,int,int,int,int,const void*){++panel_double::draws;if(panel_double::immediate_completion&&!panel_double::draw_error)panel_double::complete();return panel_double::draw_error;}
