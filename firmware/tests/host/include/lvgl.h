#pragma once
// Declaration-only drawing boundary. Input tests never run LVGL drawing/decoding.
#include <cstdint>
struct lv_image_decoder_dsc_t {};
struct lv_image_dsc_t {};
struct lv_display_t {};
struct lv_obj_t {};
struct lv_layer_t {};
struct lv_event_t {};
struct lv_font_t {int line_height=14;};
inline lv_font_t lv_font_montserrat_14;
inline void lv_obj_invalidate(lv_obj_t*){}
inline void lv_image_cache_drop(const void*){}
inline void lv_image_decoder_close(lv_image_decoder_dsc_t*){}
using lv_color_t=uint32_t;
inline lv_color_t lv_color_hex(uint32_t color){return color;}
inline constexpr int LV_OPA_COVER=255;
struct lv_area_t {int32_t x1,y1,x2,y2;};
struct lv_draw_rect_dsc_t {lv_color_t bg_color,border_color;int bg_opa,radius,border_width;};
struct lv_draw_label_dsc_t {const char* text;int text_local;const lv_font_t* font;lv_color_t color;};
void lv_draw_rect_dsc_init(lv_draw_rect_dsc_t*);
void lv_draw_label_dsc_init(lv_draw_label_dsc_t*);
void lv_draw_rect(lv_layer_t*,const lv_draw_rect_dsc_t*,const lv_area_t*);
void lv_draw_label(lv_layer_t*,const lv_draw_label_dsc_t*,const lv_area_t*);
