#include "sc_platform/renderer.hpp"
namespace smoothie_control::platform {
namespace {
// lv_color_to_u16: the truncation LVGL's own blend applies, so an opaque pixel keeps the value it blended before.
uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue) {
    return uint16_t(((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3));
}
} // namespace
// The panel is RGB565. A decoded PNG (ARGB8888) or JPEG (RGB888) is blended through a per-pixel conversion on every
// repaint of every strip it touches; converting once here gives LVGL the formats its blend reads directly
// (RGB565A8: an RGB565 plane followed by an A8 plane) and shrinks the retained raster by a quarter to a third.
// Opaque unscaled pixels come out identical to blending the original; anti-aliased, scaled or translucent pixels can
// differ in the lowest colour bits. The alpha plane is copied exactly, so a recoloured icon is unchanged.
bool AssetCache::Entry::compact() {
    const auto *buffer = decoded.decoded;
    if (!buffer || packed)
        return false;
    const auto format = buffer->header.cf;
    const bool alpha = format == LV_COLOR_FORMAT_ARGB8888;
    uint32_t step = 0; // bytes per source pixel: blue, green, red (, alpha)
    if (alpha || format == LV_COLOR_FORMAT_XRGB8888)
        step = 4;
    else if (format == LV_COLOR_FORMAT_RGB888)
        step = 3;
    else
        return false;
    const uint32_t width = buffer->header.w, height = buffer->header.h;
    bool translucent = false;
    if (alpha) {
        for (uint32_t y = 0; y < height && !translucent; ++y) {
            const auto *row = buffer->data + size_t(y) * buffer->header.stride;
            for (uint32_t x = 0; x < width; ++x)
                if (row[4 * x + 3] != 255) { translucent = true; break; }
        }
    }
    auto *target = lv_draw_buf_create(width, height, translucent ? LV_COLOR_FORMAT_RGB565A8 : LV_COLOR_FORMAT_RGB565, 0);
    if (!target)
        return false;
    const uint32_t stride = target->header.stride;
    for (uint32_t y = 0; y < height; ++y) {
        const uint8_t *in = buffer->data + size_t(y) * buffer->header.stride;
        auto *out = reinterpret_cast<uint16_t *>(target->data + size_t(y) * stride);
        // The A8 plane follows the colour plane; its rows are half as wide in bytes as the colour rows.
        uint8_t *mask = translucent ? target->data + size_t(stride) * height + size_t(stride / 2) * y : nullptr;
        for (uint32_t x = 0; x < width; ++x, in += step) {
            out[x] = rgb565(in[2], in[1], in[0]);
            if (mask)
                mask[x] = in[3];
        }
    }
    lv_image_decoder_close(&decoded);
    decoded = {};
    opened = false;
    packed = target;
    return true;
}
void AssetCache::Entry::use_decoded_image() {
    image=source;
    const auto* buffer=packed?packed:decoded.decoded;
    if(!buffer)return;
    image.header=buffer->header;
    // ALLOCATED says the descriptor itself is an lv_draw_buf_t with allocator
    // handlers. This is an lv_image_dsc_t borrowing decoder-owned pixels;
    // retaining that flag makes LVGL cast it to the wrong structure.
    image.header.flags&=~LV_IMAGE_FLAGS_ALLOCATED;
    image.data=buffer->data;
    image.data_size=buffer->data_size;
}
}
