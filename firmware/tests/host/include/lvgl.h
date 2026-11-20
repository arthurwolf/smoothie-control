#pragma once
// Declaration-only drawing boundary. Input tests never run LVGL drawing/decoding.
#include <cstdint>
#include <cstddef>
#include <vector>
struct lv_image_decoder_dsc_t {};
struct lv_image_dsc_t {};
struct lv_draw_buf_t {};
inline void lv_draw_buf_destroy(lv_draw_buf_t*){}
struct lv_area_t;
struct lv_display_t {void* user_data=nullptr;void(*flush)(lv_display_t*,const lv_area_t*,uint8_t*)=nullptr;void(*wait)(lv_display_t*)=nullptr;};
struct lv_obj_t {};
struct lv_layer_t {};
struct lv_event_t {void* user_data=nullptr;};
struct lv_font_t {int line_height=14;};
inline lv_font_t lv_font_montserrat_14;
inline void lv_obj_invalidate(lv_obj_t*);
inline void lv_obj_invalidate_area(const lv_obj_t*,const lv_area_t*);
inline void lv_image_cache_drop(const void*){}
inline void lv_image_decoder_close(lv_image_decoder_dsc_t*){}
using lv_color_t=uint32_t;
inline lv_color_t lv_color_hex(uint32_t color){return color;}
using lv_opa_t=uint8_t;
inline constexpr int LV_OPA_COVER=255;
struct lv_area_t {int32_t x1,y1,x2,y2;};
struct lv_draw_rect_dsc_t {lv_color_t bg_color,border_color;int bg_opa,radius,border_width;};
using lv_text_align_t=int;
struct lv_draw_label_dsc_t {const char* text;int text_local;const lv_font_t* font;lv_color_t color;lv_text_align_t align=0;};
inline constexpr int LV_TEXT_ALIGN_LEFT=1,LV_TEXT_ALIGN_CENTER=2,LV_TEXT_ALIGN_RIGHT=3;
// One-shot timer double: the entry screen arms a reveal timer; tests never run it.
struct lv_timer_t {void(*callback)(lv_timer_t*)=nullptr;void* user_data=nullptr;int repeat_count=-1;};
inline lv_timer_t* lv_timer_create(void(*callback)(lv_timer_t*),uint32_t,void* user_data){auto* t=new lv_timer_t;t->callback=callback;t->user_data=user_data;return t;}
inline void lv_timer_delete(lv_timer_t* t){delete t;}
inline void lv_timer_set_repeat_count(lv_timer_t* t,int count){t->repeat_count=count;}
inline void* lv_timer_get_user_data(lv_timer_t* t){return t->user_data;}
void lv_draw_rect_dsc_init(lv_draw_rect_dsc_t*);
void lv_draw_label_dsc_init(lv_draw_label_dsc_t*);
void lv_draw_rect(lv_layer_t*,const lv_draw_rect_dsc_t*,const lv_area_t*);
void lv_draw_label(lv_layer_t*,const lv_draw_label_dsc_t*,const lv_area_t*);
namespace display_double {
inline lv_display_t display;
inline lv_obj_t surface;
inline unsigned ready=0,display_deletes=0,deinitializations=0,timer_calls=0,refreshes=0;
inline size_t buffer_bytes=0;
inline uint32_t refresh_period=33;
// Refresh-request listener of the display (LV_EVENT_REFR_REQUEST); request_refresh() plays an invalidation.
inline void(*refresh_listener)(lv_event_t*)=nullptr;
inline void* refresh_context=nullptr;
inline bool fail_display=false,fail_surface=false;
// Invalidation record of the repaint boundary: whole-surface calls and the exact partial areas.
inline unsigned full_invalidations=0;
inline std::vector<lv_area_t> area_invalidations;
inline void reset(){display={};ready=display_deletes=deinitializations=timer_calls=refreshes=0;buffer_bytes=0;refresh_period=33;refresh_listener=nullptr;refresh_context=nullptr;fail_display=fail_surface=false;full_invalidations=0;area_invalidations.clear();}
}
inline void lv_obj_invalidate(lv_obj_t*){++display_double::full_invalidations;}
inline void lv_obj_invalidate_area(const lv_obj_t*,const lv_area_t* area){display_double::area_invalidations.push_back(*area);}
inline constexpr int LV_COLOR_FORMAT_RGB565=1,LV_DISPLAY_RENDER_MODE_PARTIAL=1,LV_DISPLAY_RENDER_MODE_DIRECT=2,LV_OBJ_FLAG_SCROLLABLE=1,LV_OBJ_FLAG_CLICKABLE=2,LV_EVENT_DRAW_MAIN=1,LV_EVENT_REFR_REQUEST=2;
inline void lv_init(){}
inline void lv_deinit(){++display_double::deinitializations;}
inline void lv_tick_set_cb(uint32_t(*)()){}
inline void lv_image_cache_resize(size_t,bool){}
inline lv_display_t* lv_display_create(int,int){return display_double::fail_display?nullptr:&display_double::display;}
inline void lv_display_set_user_data(lv_display_t* display,void* value){display->user_data=value;}
inline void* lv_display_get_user_data(lv_display_t* display){return display->user_data;}
/// Host double: every flush is the final chunk of its frame (panel.cpp reports it to the debug trace).
inline bool lv_display_flush_is_last(lv_display_t*){return true;}
inline void lv_display_set_color_format(lv_display_t*,int){}
inline void lv_display_set_buffers(lv_display_t*,void*,void*,size_t bytes,int){display_double::buffer_bytes=bytes;}
inline void lv_display_set_flush_cb(lv_display_t* display,void(*callback)(lv_display_t*,const lv_area_t*,uint8_t*)){display->flush=callback;}
inline void lv_display_set_flush_wait_cb(lv_display_t* display,void(*callback)(lv_display_t*)){display->wait=callback;}
inline void lv_display_flush_ready(lv_display_t*){++display_double::ready;}
inline void lv_display_delete(lv_display_t*){++display_double::display_deletes;}
inline lv_obj_t* lv_display_get_screen_active(lv_display_t*){return &display_double::surface;}
inline lv_obj_t* lv_obj_create(lv_obj_t*){return display_double::fail_surface?nullptr:&display_double::surface;}
inline void lv_obj_remove_style_all(lv_obj_t*){}
inline void lv_obj_set_size(lv_obj_t*,int,int){}
inline void lv_obj_remove_flag(lv_obj_t*,int){}
inline lv_color_t lv_color_black(){return 0;}
inline void lv_obj_set_style_bg_color(lv_obj_t*,lv_color_t,int){}
inline void lv_obj_add_event_cb(lv_obj_t*,void(*)(lv_event_t*),int,void*){}
inline int32_t lv_area_get_width(const lv_area_t* area){return area->x2-area->x1+1;}
inline int32_t lv_area_get_height(const lv_area_t* area){return area->y2-area->y1+1;}
inline void lv_draw_sw_rgb565_swap(void* pixels,size_t count){auto* bytes=static_cast<uint8_t*>(pixels);for(size_t i=0;i<count;++i){auto byte=bytes[i*2];bytes[i*2]=bytes[i*2+1];bytes[i*2+1]=byte;}}
inline void lv_timer_handler(){++display_double::timer_calls;}
inline void lv_refr_now(lv_display_t*){++display_double::refreshes;}
inline void lv_display_add_event_cb(lv_display_t*,void(*callback)(lv_event_t*),int,void* context){display_double::refresh_listener=callback;display_double::refresh_context=context;}
inline void* lv_event_get_user_data(lv_event_t* event){return event->user_data;}
inline lv_timer_t* lv_display_get_refr_timer(lv_display_t*){static lv_timer_t timer;return &timer;}
inline void lv_timer_set_period(lv_timer_t*,uint32_t period){display_double::refresh_period=period;}
namespace display_double {inline void request_refresh(){lv_event_t event;event.user_data=refresh_context;refresh_listener(&event);}}
