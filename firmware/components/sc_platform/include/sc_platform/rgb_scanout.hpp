#pragma once
// Pure scan-out arithmetic and counters for the parallel RGB panel (Elecrow CrowPanel Advance 5.0). No ESP-IDF
// dependency, so the host tests exercise the same code the interrupt callbacks run.
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace smoothie_control::platform::rgb_scanout {

// ESP32-S3 data cache line. Partial-line writes to PSRAM force a read-modify-write of the whole line.
constexpr unsigned cache_line_bytes = 64;

struct Timing {
    unsigned h_res = 0, v_res = 0, pclk_hz = 0;
    unsigned hfp = 0, hsw = 0, hbp = 0;
    unsigned vfp = 0, vsw = 0, vbp = 0;
    constexpr unsigned line_clocks() const { return h_res + hfp + hsw + hbp; }
    constexpr unsigned frame_lines() const { return v_res + vfp + vsw + vbp; }
    constexpr uint64_t frame_period_us() const {
        return pclk_hz ? uint64_t(line_clocks()) * frame_lines() * 1000000ull / pclk_hz : 0;
    }
    /// Time one bounce buffer of `rows` lines is on screen before the refill interrupt must have replaced it.
    constexpr uint64_t bounce_period_us(unsigned rows) const {
        return pclk_hz ? uint64_t(line_clocks()) * rows * 1000000ull / pclk_hz : 0;
    }
};

/// Blanking window of 800x480 data-enable panels of the ST7262 class (862..1200 clocks per line, 510..650 lines per
/// frame). The panel controller of the purchased unit is not confirmed; the window is the common datasheet range and a
/// timing outside it is a hypothesis for flicker, not a proven fault.
constexpr bool blanking_in_common_window(const Timing &t) {
    return t.line_clocks() >= 862 && t.line_clocks() <= 1200 && t.frame_lines() >= 510 && t.frame_lines() <= 650;
}

constexpr size_t stride_bytes(unsigned width, unsigned bytes_per_pixel) { return size_t(width) * bytes_per_pixel; }
constexpr bool stride_cache_aligned(unsigned width, unsigned bytes_per_pixel) {
    return stride_bytes(width, bytes_per_pixel) % cache_line_bytes == 0;
}
/// A bounce buffer of `rows` full lines must tile the frame exactly (the driver's end-of-frame count relies on it).
constexpr bool bounce_rows_valid(unsigned height, unsigned rows) { return rows >= 1 && rows <= height && height % rows == 0; }

struct Rect {
    int x1 = 0, y1 = 0, x2 = -1, y2 = -1; // inclusive, as lv_area_t
    constexpr bool empty() const { return x2 < x1 || y2 < y1; }
};
constexpr Rect rect_union(const Rect &a, const Rect &b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    return {a.x1 < b.x1 ? a.x1 : b.x1, a.y1 < b.y1 ? a.y1 : b.y1, a.x2 > b.x2 ? a.x2 : b.x2, a.y2 > b.y2 ? a.y2 : b.y2};
}
constexpr bool rect_contains(const Rect &outer, const Rect &inner) {
    return inner.empty() || (!outer.empty() && outer.x1 <= inner.x1 && outer.y1 <= inner.y1 && outer.x2 >= inner.x2 && outer.y2 >= inner.y2);
}
/// Grows `r` horizontally so every row it touches starts and ends on a cache line of the framebuffer (clamped to the
/// frame). Vertical extent is unchanged. The result always contains `r`.
constexpr Rect align_to_cache_lines(Rect r, unsigned width, unsigned bytes_per_pixel) {
    if (r.empty() || bytes_per_pixel == 0 || cache_line_bytes % bytes_per_pixel != 0) return r;
    const int px = int(cache_line_bytes / bytes_per_pixel);
    int x1 = r.x1 - (r.x1 % px), x2 = r.x2 - (r.x2 % px) + px - 1;
    if (x1 < 0) x1 = 0;
    if (x2 > int(width) - 1) x2 = int(width) - 1;
    return {x1, r.y1, x2, r.y2};
}

/// Frame counters written by the panel interrupt callbacks (internal RAM, lock-free). `record_vsync` flags a frame
/// period well over the nominal one: the display was restarted or the interrupt was held off (flash cache disabled,
/// critical section).
struct Counters {
    std::atomic<uint32_t> vsyncs{0};        // vertical sync events
    std::atomic<uint32_t> frames{0};        // frames whose last bounce chunk was queued (frame-buffer-complete events)
    std::atomic<uint32_t> long_frames{0};   // vsync intervals longer than 1.5 nominal periods
    std::atomic<uint32_t> max_period_us{0}; // longest vsync interval seen
    std::atomic<uint32_t> last_vsync_us{0};
    std::atomic<uint32_t> nominal_us{0};

    __attribute__((always_inline)) inline void record_vsync(uint32_t now_us) {
        const uint32_t previous = last_vsync_us.load(std::memory_order_relaxed);
        last_vsync_us.store(now_us, std::memory_order_relaxed);
        vsyncs.fetch_add(1, std::memory_order_relaxed);
        if (!previous) return;
        const uint32_t period = now_us - previous;
        if (period > max_period_us.load(std::memory_order_relaxed)) max_period_us.store(period, std::memory_order_relaxed);
        const uint32_t nominal = nominal_us.load(std::memory_order_relaxed);
        if (nominal && period > nominal + nominal / 2) long_frames.fetch_add(1, std::memory_order_relaxed);
    }
    void reset_peaks() {
        max_period_us.store(0);
    }
};

/// Hand-off between "the render task asked the panel to show the other framebuffer" and "the scan-out adopted it".
/// The driver adopts a new framebuffer when it queues the first chunk of the next frame (the frame-buffer-complete
/// event); LVGL may draw into the old one only afterwards. The target is read after the request, so a completion that
/// raced the request makes the wait one frame longer, never shorter.
struct FlipTracker {
    std::atomic<uint32_t> frames{0};  // frame-buffer-complete events seen
    std::atomic<uint32_t> target{0};  // frame count at which the pending flip is adopted; 0 = none pending

    /// Render task, after the panel call that requested the flip.
    void requested() {
        uint32_t t = frames.load(std::memory_order_acquire) + 1;
        if (t == 0) t = 1; // 0 means "none pending"; a wrapped counter completes one frame late instead
        target.store(t, std::memory_order_release);
    }
    /// Interrupt: one frame-buffer-complete event. True when it completes the pending flip.
    __attribute__((always_inline)) inline bool on_frame() {
        const uint32_t n = frames.fetch_add(1, std::memory_order_acq_rel) + 1;
        const uint32_t t = target.load(std::memory_order_acquire);
        if (t && int32_t(n - t) >= 0) {
            uint32_t expected = t;
            return target.compare_exchange_strong(expected, 0, std::memory_order_acq_rel);
        }
        return false;
    }
    bool pending() const { return target.load(std::memory_order_acquire) != 0; }
};

/// Self-check of the framebuffer handed to the panel DMA: samples a coarse grid of RGB565 pixels and reports how many
/// distinct values it holds. A rendered screen has several; a buffer that is still uniform (all black, all white or the
/// memset value) after the first render was never drawn into, so the panel cannot be showing the interface.
struct BufferSample {
    unsigned samples = 0;
    unsigned distinct = 0;  // distinct pixel values among the samples, saturating at 8
    uint16_t first = 0;
    bool blank() const { return samples == 0 || distinct <= 1; }
};
inline BufferSample sample_buffer(const uint16_t *pixels, unsigned width, unsigned height, unsigned stride_bytes) {
    BufferSample r;
    if (!pixels || width == 0 || height == 0 || stride_bytes < width * 2u) return r;
    uint16_t seen[8];
    for (unsigned gy = 0; gy < 16; ++gy) {
        const uint16_t *row = reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(pixels) +
                                                                  size_t((height - 1) * gy / 15) * stride_bytes);
        for (unsigned gx = 0; gx < 16; ++gx) {
            const uint16_t v = row[(width - 1) * gx / 15];
            if (r.samples++ == 0) r.first = v;
            bool known = false;
            for (unsigned i = 0; i < r.distinct; ++i) known = known || seen[i] == v;
            if (!known && r.distinct < 8) seen[r.distinct++] = v;
        }
    }
    return r;
}

} // namespace smoothie_control::platform::rgb_scanout
