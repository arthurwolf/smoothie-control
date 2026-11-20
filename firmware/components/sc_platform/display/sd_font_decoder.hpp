#pragma once

#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

namespace smoothie_control::platform::sd_fonts {
// Input must first pass valid_generated_font. Own all LVGL data in one checked
// allocation so an incomplete face can never be published or partially freed.
struct DecodedFace {
    lv_font_t font{};
    lv_font_fmt_txt_dsc_t descriptor{};
    lv_font_fmt_txt_cmap_t cmaps[2]{};
    lv_font_fmt_txt_kern_classes_t kerning{};
};

inline DecodedFace *decode_generated_font(const uint8_t *p) {
    const auto u16 = [p](size_t n) { return unsigned(p[n]) | unsigned(p[n + 1]) << 8; };
    const auto u32 = [p](size_t n) { return size_t(p[n]) | size_t(p[n + 1]) << 8 | size_t(p[n + 2]) << 16 | size_t(p[n + 3]) << 24; };
    const size_t cmap = 48, loca = cmap + u32(cmap), glyf = loca + u32(loca), kern = glyf + u32(glyf);
    const size_t count = u32(loca + 8), entries = u16(cmap + 40);
    const size_t bitmap_bytes = u32(glyf) - 8 - count * 6;
    const size_t kern_bytes = count * 2 + size_t(p[kern + 14]) * p[kern + 15];
    // DecodedFace and every preceding region have alignment sufficient for
    // the following LVGL glyph and uint16_t arrays.
    const size_t total = sizeof(DecodedFace) + count * sizeof(lv_font_fmt_txt_glyph_dsc_t) +
                         entries * 4 + bitmap_bytes + kern_bytes;
    void *memory = lv_malloc(total);
    if (!memory) return nullptr;
    auto *face = new (memory) DecodedFace{};
    auto *cursor = reinterpret_cast<uint8_t *>(face + 1);
    auto *glyphs = reinterpret_cast<lv_font_fmt_txt_glyph_dsc_t *>(cursor);
    cursor += count * sizeof(*glyphs);
    auto *unicode = reinterpret_cast<uint16_t *>(cursor);
    auto *ids = unicode + entries;
    cursor += entries * 4;
    auto *bitmap = cursor;
    cursor += bitmap_bytes;
    auto *kern_data = cursor;
    std::memcpy(kern_data, p + kern + 16, kern_bytes);
    const size_t sparse = cmap + u32(cmap + 28);
    for (size_t i = 0; i < entries; ++i) {
        unicode[i] = uint16_t(u16(sparse + 2 * i));
        ids[i] = uint16_t(u16(sparse + 2 * entries + 2 * i));
    }
    size_t bitmap_offset = 0;
    for (size_t i = 0; i < count; ++i) {
        const size_t start = u32(loca + 12 + 4 * i);
        const size_t end = i + 1 < count ? u32(loca + 16 + 4 * i) : u32(glyf);
        const auto *source = p + glyf + start;
        glyphs[i] = {};
        glyphs[i].bitmap_index = bitmap_offset;
        if (i) {
            glyphs[i].adv_w = unsigned(source[0]) * 256 + source[1];
            glyphs[i].ofs_x = int8_t(source[2]);
            glyphs[i].ofs_y = int8_t(source[3]);
            glyphs[i].box_w = source[4];
            glyphs[i].box_h = source[5];
            const size_t length = end - start - 6;
            std::memcpy(bitmap + bitmap_offset, source + 6, length);
            bitmap_offset += length;
        }
    }
    for (size_t i = 0; i < 2; ++i) {
        const size_t at = cmap + 12 + i * 16;
        auto &map = face->cmaps[i];
        map.range_start = u32(at + 4); map.range_length = u16(at + 8); map.glyph_id_start = u16(at + 10);
        map.type = i ? LV_FONT_FMT_TXT_CMAP_SPARSE_FULL : LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY;
        if (i) { map.unicode_list = unicode; map.glyph_id_ofs_list = ids; map.list_length = entries; }
    }
    face->kerning.left_class_mapping = kern_data;
    face->kerning.right_class_mapping = kern_data + count;
    face->kerning.class_pair_values = reinterpret_cast<const int8_t *>(kern_data + count * 2);
    face->kerning.left_class_cnt = p[kern + 14]; face->kerning.right_class_cnt = p[kern + 15];
    face->descriptor.glyph_bitmap = bitmap; face->descriptor.glyph_dsc = glyphs;
    face->descriptor.cmaps = face->cmaps; face->descriptor.cmap_num = 2; face->descriptor.bpp = 4;
    face->descriptor.kern_dsc = &face->kerning; face->descriptor.kern_classes = 1;
    face->descriptor.kern_scale = u16(32);
    face->font.get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt;
    face->font.get_glyph_bitmap = lv_font_get_bitmap_fmt_txt;
    const int16_t descent = int16_t(u16(18));
    face->font.line_height = int(u16(16)) - descent; face->font.base_line = -descent;
    face->font.underline_position = int8_t(u16(44)); face->font.underline_thickness = int8_t(u16(46));
    face->font.dsc = &face->descriptor;
    return face;
}
inline void destroy_decoded_font(DecodedFace *face) {
    if (face) { face->~DecodedFace(); lv_free(face); }
}
} // namespace smoothie_control::platform::sd_fonts
