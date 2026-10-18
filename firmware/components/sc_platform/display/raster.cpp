#include "sc_platform/renderer.hpp"
namespace smoothie_control::platform {
void AssetCache::Entry::use_decoded_image() {
    image=source;
    if(!decoded.decoded)return;
    const auto* buffer=decoded.decoded;
    image.header=buffer->header;
    // ALLOCATED says the descriptor itself is an lv_draw_buf_t with allocator
    // handlers. This is an lv_image_dsc_t borrowing decoder-owned pixels;
    // retaining that flag makes LVGL cast it to the wrong structure.
    image.header.flags&=~LV_IMAGE_FLAGS_ALLOCATED;
    image.data=buffer->data;
    image.data_size=buffer->data_size;
}
}
