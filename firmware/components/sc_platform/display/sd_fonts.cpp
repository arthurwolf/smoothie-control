#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/sd_fonts.hpp"
#include "sc_platform/sd_font_descriptor.hpp"
#include "sc_platform/sd_font_validation.hpp"
#include "sc_platform/debug.hpp"
#include "symbol_fonts.generated.hpp"
#include "sd_font_decoder.hpp"
#include <atomic>
#include <sys/stat.h>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#endif

namespace smoothie_control::platform::sd_fonts {
namespace {
constexpr size_t kMaximumFontBytes = 256 * 1024;
std::mutex guard;
std::atomic<bool> ready{false};
// Written once before the release of ready; never changed while faces exist.
uint64_t loaded_generation = 0;
const lv_font_t *faces[kSizes.size()]{};

// Both font sources use LVGL's bitmap descriptors. Reuse the bitmap and
// disable pair kerning so the same column always starts at the same pixel.
bool fixed_glyph(const lv_font_t *font, lv_font_glyph_dsc_t *glyph, uint32_t code, uint32_t) {
    if (!lv_font_get_glyph_dsc_fmt_txt(font, glyph, code, 0)) return false;
    if (glyph->adv_w) {
        const int pitch = (font->line_height * 3 + 2) / 5;
        glyph->ofs_x = (pitch - int(glyph->box_w)) / 2;
        glyph->adv_w = pitch;
    }
    return true;
}
lv_font_t fixed_face(const lv_font_t &base) {
    auto copy = base;
    copy.get_glyph_dsc = fixed_glyph;
    return copy;
}
lv_font_t fixed_faces[kSizes.size()]{};

struct CompiledFace {
    int size;
    lv_font_fmt_txt_cmap_t cmap{};
    lv_font_fmt_txt_dsc_t descriptor{};
    lv_font_t symbols{}, font{}, fixed_symbols{}, fixed{};

    CompiledFace(int pixels, const lv_font_t *base, const uint8_t *bitmap,
                 const lv_font_fmt_txt_glyph_dsc_t *glyphs) : size(pixels) {
        cmap.range_start = 0xB0;
        cmap.range_length = symbol_fonts::unicode[sizeof(symbol_fonts::unicode) / sizeof(symbol_fonts::unicode[0]) - 1] + 1;
        cmap.glyph_id_start = 1;
        cmap.unicode_list = symbol_fonts::unicode;
        cmap.list_length = sizeof(symbol_fonts::unicode) / sizeof(symbol_fonts::unicode[0]);
        cmap.type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY;
        descriptor.glyph_bitmap = bitmap;
        descriptor.glyph_dsc = glyphs;
        descriptor.cmaps = &cmap;
        descriptor.cmap_num = 1;
        descriptor.bpp = 4;
        symbols = *base;
        symbols.get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt;
        symbols.get_glyph_bitmap = lv_font_get_bitmap_fmt_txt;
        symbols.release_glyph = nullptr;
        symbols.dsc = &descriptor;
        symbols.fallback = nullptr;
        font = *base;
        font.fallback = &symbols;
        fixed_symbols = fixed_face(symbols);
        fixed = fixed_face(font);
        fixed.fallback = &fixed_symbols;
    }
    CompiledFace(const CompiledFace &) = delete;
    CompiledFace &operator=(const CompiledFace &) = delete;
};

const CompiledFace *compiled_face(double size) {
#define SC_COMPILED_FACE(size) {size, &lv_font_montserrat_##size, symbol_fonts::bitmap_##size, symbol_fonts::glyphs_##size}
    static const CompiledFace builtin[] = {
#if LV_FONT_MONTSERRAT_12
        SC_COMPILED_FACE(12),
#endif
        SC_COMPILED_FACE(14),
#if LV_FONT_MONTSERRAT_16
        SC_COMPILED_FACE(16),
#endif
#if LV_FONT_MONTSERRAT_18
        SC_COMPILED_FACE(18),
#endif
#if LV_FONT_MONTSERRAT_20
        SC_COMPILED_FACE(20),
#endif
#if LV_FONT_MONTSERRAT_22
        SC_COMPILED_FACE(22),
#endif
#if LV_FONT_MONTSERRAT_24
        SC_COMPILED_FACE(24),
#endif
#if LV_FONT_MONTSERRAT_28
        SC_COMPILED_FACE(28),
#endif
#if LV_FONT_MONTSERRAT_32
        SC_COMPILED_FACE(32),
#endif
    };
#undef SC_COMPILED_FACE
    constexpr size_t count = sizeof(builtin) / sizeof(builtin[0]);
    const size_t preferred = builtin[0].size == 14 ? 0 : 1;
    return &builtin[closest_face(size, count, [](size_t i) { return builtin[i].size; }, preferred)];
}

struct Buffer {
    void *data = nullptr;
    ~Buffer() { if (data) heap_caps_free(data); }
};
} // namespace

const lv_font_t *fallback() { return &compiled_face(14)->font; }
bool loaded() { return ready.load(std::memory_order_acquire); }
bool loaded_for(uint64_t generation) { return loaded() && loaded_generation == generation; }

Status load(const char *root, uint64_t generation) {
    std::lock_guard<std::mutex> lock(guard);
    if (ready.load(std::memory_order_relaxed))
        return loaded_generation == generation ? Status{} : Status::failure(
            "font_restart_required", "SD mount changed after fonts were loaded; restart the application");
    DecodedFace *staged[kSizes.size()]{};
    // Keep ownership through path allocation and decoder failure. Only
    // publish after the whole family is usable.
    ScopeExit release([&] { for (auto *font : staged) destroy_decoded_font(font); });
    const auto prefix = std::string(root) + "/data/fonts/montserrat-";
    for (size_t i = 0; i < kSizes.size(); ++i) {
        const auto path = prefix + std::to_string(kSizes[i]) + ".bin";
        const auto failure = [&](const char* reason) {
            return Status::failure("data_missing", reason + path.substr(std::char_traits<char>::length(root) + 1));
        };
        std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(path.c_str(), "rb"), fclose);
        if (!file) return failure("Missing ");
        struct stat st{};
        if (::fstat(fileno(file.get()), &st) != 0 || !S_ISREG(st.st_mode) ||
            st.st_size <= 0 || uint64_t(st.st_size) > kMaximumFontBytes)
            return failure("Invalid font ");
        const auto size = size_t(st.st_size);
        Buffer buffer;
#if defined(ESP_PLATFORM)
        buffer.data = heap_caps_malloc(size, kBulkCaps);
#else
        buffer.data = std::malloc(size);
#endif
        if (!buffer.data || fread(buffer.data, 1, size, file.get()) != size ||
            fgetc(file.get()) != EOF || ferror(file.get())) return failure("Unreadable font ");
        file.reset();
        const auto* bytes = static_cast<const uint8_t*>(buffer.data);
        if (!valid_generated_font(bytes, size, kSizes[i])) return failure("Invalid font ");
        debug_stage("font_decode_begin");
        staged[i] = decode_generated_font(bytes);
        debug_stage("font_decode_end");
        if (!staged[i]) return failure("Invalid font ");
    }
    for (size_t i = 0; i < kSizes.size(); ++i) {
        // Older SD fonts can still use the built-in UI symbols.
        const auto* compiled = compiled_face(kSizes[i]);
        staged[i]->font.fallback = &compiled->symbols;
        faces[i] = &staged[i]->font;
        fixed_faces[i] = fixed_face(*faces[i]);
        fixed_faces[i].fallback = &compiled->fixed_symbols;
        staged[i] = nullptr;
    }
    loaded_generation = generation;
    ready.store(true, std::memory_order_release);
    return {};
}

const lv_font_t *face(double size, bool mono) {
    if (!loaded()) return mono ? &compiled_face(size)->fixed : &compiled_face(size)->font;
    const auto best = closest_face(size, kSizes.size(), [](size_t i) { return kSizes[i]; });
    return mono ? &fixed_faces[best] : faces[best];
}
} // namespace smoothie_control::platform::sd_fonts
