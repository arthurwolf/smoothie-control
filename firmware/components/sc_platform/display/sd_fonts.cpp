#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/sd_fonts.hpp"
#include "sc_platform/debug.hpp"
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
lv_font_t *faces[sizeof(kSizes) / sizeof(kSizes[0])]{};

struct Buffer {
    void *data = nullptr;
    ~Buffer() { if (data) heap_caps_free(data); }
};
} // namespace

const lv_font_t *fallback() { return &lv_font_montserrat_14; }
bool loaded() { return ready.load(std::memory_order_acquire); }

Status load(const char *root) {
    std::lock_guard<std::mutex> lock(guard);
    if (ready.load(std::memory_order_relaxed))
        return {};
    lv_font_t *staged[sizeof(kSizes) / sizeof(kSizes[0])]{};
    auto discard = [&] { for (auto *font : staged) if (font) lv_binfont_destroy(font); };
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
        debug_stage("font_decode_begin");
        staged[index] = lv_binfont_create_from_buffer(buffer.data, uint32_t(size));
        debug_stage("font_decode_end");
        if (!staged[index]) { discard(); return Status::failure("data_missing", "Invalid font " + path.substr(std::string(root).size() + 1)); }
    }
    for (size_t index = 0; index < sizeof(kSizes) / sizeof(kSizes[0]); ++index) faces[index] = staged[index];
    ready.store(true, std::memory_order_release);
    return {};
}

const lv_font_t *face(double size) {
    if (!loaded()) {
        // Compiled faces need no filesystem or mutable decoder state. Targets
        // with only the recovery face enabled retain their small flash budget.
        struct Face { int size; const lv_font_t* font; };
        static const Face builtin[] = {
            {14, &lv_font_montserrat_14},
#if LV_FONT_MONTSERRAT_12
            {12, &lv_font_montserrat_12},
#endif
#if LV_FONT_MONTSERRAT_16
            {16, &lv_font_montserrat_16},
#endif
#if LV_FONT_MONTSERRAT_18
            {18, &lv_font_montserrat_18},
#endif
#if LV_FONT_MONTSERRAT_20
            {20, &lv_font_montserrat_20},
#endif
#if LV_FONT_MONTSERRAT_22
            {22, &lv_font_montserrat_22},
#endif
#if LV_FONT_MONTSERRAT_24
            {24, &lv_font_montserrat_24},
#endif
#if LV_FONT_MONTSERRAT_28
            {28, &lv_font_montserrat_28},
#endif
#if LV_FONT_MONTSERRAT_32
            {32, &lv_font_montserrat_32},
#endif
        };
        const Face* best = &builtin[0];
        for (const auto& candidate : builtin)
            if (std::abs(candidate.size-size) < std::abs(best->size-size)) best=&candidate;
        return best->font;
    }
    size_t best = 0;
    for (size_t index = 1; index < sizeof(kSizes) / sizeof(kSizes[0]); ++index)
        if (std::abs(kSizes[index] - size) < std::abs(kSizes[best] - size)) best = index;
    return faces[best];
}
} // namespace smoothie_control::platform::sd_fonts
