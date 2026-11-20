#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
namespace font_decoder_test { inline bool fail_allocation = false; inline unsigned live = 0; }
inline void *lv_malloc(size_t n) { if (font_decoder_test::fail_allocation) return nullptr; void *p=std::malloc(n); if(p) ++font_decoder_test::live; return p; }
inline void lv_free(void *p) { if(p) --font_decoder_test::live; std::free(p); }
struct lv_font_fmt_txt_glyph_dsc_t { size_t bitmap_index; unsigned adv_w; int ofs_x,ofs_y; unsigned box_w,box_h; };
struct lv_font_fmt_txt_cmap_t { size_t range_start,range_length,glyph_id_start; int type; const uint16_t *unicode_list,*glyph_id_ofs_list; size_t list_length; };
struct lv_font_fmt_txt_kern_classes_t { const uint8_t *left_class_mapping,*right_class_mapping; const int8_t *class_pair_values; unsigned left_class_cnt,right_class_cnt; };
struct lv_font_fmt_txt_dsc_t { const uint8_t *glyph_bitmap; const lv_font_fmt_txt_glyph_dsc_t *glyph_dsc; const lv_font_fmt_txt_cmap_t *cmaps; unsigned cmap_num,bpp; const void *kern_dsc; unsigned kern_classes,kern_scale; };
inline void lv_font_get_glyph_dsc_fmt_txt() {}
inline void lv_font_get_bitmap_fmt_txt() {}
struct lv_font_t { void (*get_glyph_dsc)(); void (*get_glyph_bitmap)(); int line_height,base_line,underline_position,underline_thickness; void *dsc; };
inline constexpr int LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY=0,LV_FONT_FMT_TXT_CMAP_SPARSE_FULL=1;
