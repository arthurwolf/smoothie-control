#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/sd_fonts.hpp"
#include "sc_platform/sd_font_validation.hpp"
#include "sc_platform/debug.hpp"
#include "symbol_fonts.generated.hpp"
#include "sd_font_decoder.hpp"
#include <atomic>
#include <cmath>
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
constexpr int kSizes[] = {12, 14, 16, 18, 20, 22, 24, 28, 32};
constexpr size_t kMaximumFontBytes = 256 * 1024;
std::mutex guard;
std::atomic<bool> ready{false};
// Written once before the release of ready; never changed while faces exist.
uint64_t loaded_generation = 0;
const lv_font_t *faces[sizeof(kSizes) / sizeof(kSizes[0])]{};

struct CompiledFace {
    int size;
    lv_font_fmt_txt_cmap_t cmap{};
    lv_font_fmt_txt_dsc_t descriptor{};
    lv_font_t symbols{}, font{};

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
    }
    CompiledFace(const CompiledFace &) = delete;
    CompiledFace &operator=(const CompiledFace &) = delete;
};

const CompiledFace *compiled_face(double size) {
#define SC_COMPILED_FACE(size) {size, &lv_font_montserrat_##size, symbol_fonts::bitmap_##size, symbol_fonts::glyphs_##size}
    static const CompiledFace builtin[] = {
        SC_COMPILED_FACE(14),
#if LV_FONT_MONTSERRAT_12
        SC_COMPILED_FACE(12),
#endif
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
    const CompiledFace *best = &builtin[0];
    for (const auto &candidate : builtin)
        if (std::abs(candidate.size - size) < std::abs(best->size - size)) best = &candidate;
    return best;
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
    DecodedFace *staged[sizeof(kSizes) / sizeof(kSizes[0])]{};
    auto discard = [&] { for (auto *font : staged) destroy_decoded_font(font); };
    for (size_t index = 0; index < sizeof(kSizes) / sizeof(kSizes[0]); ++index) {
        const std::string path = std::string(root) + "/data/fonts/montserrat-" + std::to_string(kSizes[index]) + ".bin";
        std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(path.c_str(), "rb"), fclose);
        if (!file) { discard(); return Status::failure("data_missing", "Missing " + path.substr(std::string(root).size() + 1)); }
        fseek(file.get(), 0, SEEK_END);
        const long size = ftell(file.get());
        fseek(file.get(), 0, SEEK_SET);
        if (size <= 0 || size_t(size) > kMaximumFontBytes) { discard(); return Status::failure("data_missing", "Invalid font " + path.substr(std::string(root).size() + 1)); }
        Buffer buffer;
#if defined(ESP_PLATFORM)
        buffer.data = heap_caps_malloc(size_t(size), kBulkCaps);
#else
        buffer.data = std::malloc(size_t(size));
#endif
        if (!buffer.data || fread(buffer.data, 1, size_t(size), file.get()) != size_t(size)) { discard(); return Status::failure("data_missing", "Unreadable font " + path.substr(std::string(root).size() + 1)); }
        if (!valid_generated_font(static_cast<const uint8_t*>(buffer.data), size_t(size), unsigned(kSizes[index]))) {
            discard(); return Status::failure("data_missing", "Invalid font " + path.substr(std::string(root).size() + 1));
        }
        debug_stage("font_decode_begin");
        staged[index] = decode_generated_font(static_cast<const uint8_t *>(buffer.data));
        debug_stage("font_decode_end");
        if (!staged[index]) { discard(); return Status::failure("data_missing", "Invalid font " + path.substr(std::string(root).size() + 1)); }
        // Older SD fonts can still use the built-in UI symbols.
        staged[index]->font.fallback = &compiled_face(kSizes[index])->symbols;
    }
    for (size_t index = 0; index < sizeof(kSizes) / sizeof(kSizes[0]); ++index) faces[index] = &staged[index]->font;
    loaded_generation = generation;
    ready.store(true, std::memory_order_release);
    return {};
}

const lv_font_t *face(double size) {
    if (!loaded()) return &compiled_face(size)->font;
    size_t best = 0;
    for (size_t index = 1; index < sizeof(kSizes) / sizeof(kSizes[0]); ++index)
        if (std::abs(kSizes[index] - size) < std::abs(kSizes[best] - size)) best = index;
    return faces[best];
}
} // namespace smoothie_control::platform::sd_fonts
