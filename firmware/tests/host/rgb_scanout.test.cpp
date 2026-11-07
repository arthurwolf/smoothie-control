// Scan-out arithmetic of the CrowPanel RGB panel: timing, stride and alignment invariants, dirty-rectangle growth and
// the interrupt-side counters (the same inline code the panel callbacks run).
#include "sc_platform/rgb_scanout.hpp"
#include <iostream>
using namespace smoothie_control::platform::rgb_scanout;
static unsigned checks = 0;
#define CHECK(condition) do { ++checks; if (!(condition)) { std::cerr << "FAIL " << __func__ << ":" << __LINE__ << " " #condition "\n"; std::_Exit(1); } } while (false)

static constexpr Timing old_timing{800, 480, 14000000, 8, 4, 8, 8, 4, 8};
static constexpr Timing new_timing{800, 480, 12000000, 40, 48, 40, 13, 3, 32};

static void blanking_and_periods() {
    CHECK(old_timing.line_clocks() == 820 && old_timing.frame_lines() == 500);
    CHECK(!blanking_in_common_window(old_timing)); // below the 862 / 510 minimum: the suspected flicker source
    CHECK(new_timing.line_clocks() == 928 && new_timing.frame_lines() == 528);
    CHECK(blanking_in_common_window(new_timing));
    CHECK(new_timing.frame_period_us() == 928ull * 528 * 1000000 / 12000000); // 40832 us, about 24.5 Hz
    CHECK(new_timing.bounce_period_us(20) > old_timing.bounce_period_us(20)); // more refill time per bounce buffer
    CHECK(Timing{}.frame_period_us() == 0 && Timing{}.bounce_period_us(20) == 0); // no divide by zero
}
static void stride_and_bounce_rows() {
    CHECK(stride_bytes(800, 2) == 1600 && stride_cache_aligned(800, 2)); // 25 cache lines per row
    CHECK(!stride_cache_aligned(801, 2));
    for (unsigned rows : {20u, 16u, 12u, 10u, 8u, 6u, 5u}) CHECK(bounce_rows_valid(480, rows));
    CHECK(!bounce_rows_valid(480, 7) && !bounce_rows_valid(480, 0) && !bounce_rows_valid(480, 481));
}
static void rect_union_and_growth() {
    const Rect a{10, 5, 40, 9}, b{100, 20, 130, 30}, none;
    const Rect u = rect_union(a, b);
    CHECK(rect_contains(u, a) && rect_contains(u, b) && u.x1 == 10 && u.y2 == 30 && u.x2 == 130);
    CHECK(rect_union(none, b).x1 == 100 && rect_union(a, none).x2 == 40);
    CHECK(rect_contains(a, none) && !rect_contains(none, a));
    // Growth: 2-byte pixels, 32 pixels per 64-byte line.
    const Rect g = align_to_cache_lines(a, 800, 2);
    CHECK(g.x1 == 0 && g.x2 == 63 && g.y1 == 5 && g.y2 == 9 && rect_contains(g, a));
    const Rect edge = align_to_cache_lines({790, 0, 799, 0}, 800, 2);
    CHECK(edge.x1 == 768 && edge.x2 == 799); // clamped to the frame
    CHECK(align_to_cache_lines(none, 800, 2).empty());
    for (int x1 = 0; x1 < 800; x1 += 7)
        for (int x2 = x1; x2 < 800; x2 += 13) {
            const Rect in{x1, 3, x2, 4}, out = align_to_cache_lines(in, 800, 2);
            CHECK(rect_contains(out, in) && out.x1 % 32 == 0 && (out.x2 + 1) % 32 == 0 && out.y1 == 3 && out.y2 == 4);
            CHECK(align_to_cache_lines(out, 800, 2).x1 == out.x1 && align_to_cache_lines(out, 800, 2).x2 == out.x2); // idempotent
        }
}
static void vsync_counters() {
    Counters c;
    c.nominal_us.store(40832);
    c.record_vsync(1000);
    CHECK(c.vsyncs == 1 && c.max_period_us == 0 && c.long_frames == 0); // first event has no period
    c.record_vsync(1000 + 40900);
    CHECK(c.max_period_us == 40900 && c.long_frames == 0);
    c.record_vsync(1000 + 40900 + 90000); // a frame lost to a masked interrupt or a restart
    CHECK(c.long_frames == 1 && c.max_period_us == 90000 && c.vsyncs == 3);
    Counters wrapped;
    wrapped.nominal_us.store(40832);
    wrapped.record_vsync(0xFFFFFF00u);
    wrapped.record_vsync(0xFFFFFF00u + 40000u); // 32-bit wrap of the microsecond clock
    CHECK(wrapped.max_period_us == 40000 && wrapped.long_frames == 0);
    Counters unconfigured; // no nominal period known: periods are measured, never flagged
    unconfigured.record_vsync(10); unconfigured.record_vsync(1000000);
    CHECK(unconfigured.max_period_us == 999990 && unconfigured.long_frames == 0);
}
static void flip_hand_off() {
    FlipTracker f;
    CHECK(!f.on_frame() && !f.pending()); // nothing requested: a frame event completes nothing
    f.requested();
    CHECK(f.pending());
    CHECK(f.on_frame() && !f.pending()); // the next frame event adopts the flip
    CHECK(!f.on_frame());
    f.requested();
    f.target.store(f.frames.load() + 1); // a completion that raced the request: waits one frame longer, never less
    CHECK(f.on_frame());
    f.requested();
    f.frames.store(f.frames.load() + 5); // frames counted before the target was stored are still >= target afterwards
    CHECK(f.on_frame());
    f.frames.store(0xFFFFFFFEu);
    f.requested();
    CHECK(f.on_frame() && !f.pending()); // target 0xFFFFFFFF
    f.requested();                       // frames == 0xFFFFFFFF: target would wrap to 0 (= none pending)
    CHECK(f.pending());
    CHECK(!f.on_frame() && f.pending()); // frame 0 is before target 1
    CHECK(f.on_frame() && !f.pending()); // frame 1 completes it: one frame late, never stuck
}
static void buffer_self_check() {
    static uint16_t fb[800 * 480];
    CHECK(sample_buffer(nullptr, 800, 480, 1600).blank());
    CHECK(sample_buffer(fb, 800, 480, 1000).blank()); // stride smaller than a row
    for (auto &v : fb) v = 0xFFFF;
    CHECK(sample_buffer(fb, 800, 480, 1600).blank() && sample_buffer(fb, 800, 480, 1600).first == 0xFFFF);
    for (unsigned y = 0; y < 480; ++y)
        for (unsigned x = 0; x < 800; ++x) fb[y * 800 + x] = x < 400 ? 0x0000 : 0xFFFF; // two colours: rendered
    const auto s = sample_buffer(fb, 800, 480, 1600);
    CHECK(!s.blank() && s.distinct == 2 && s.samples == 256);
    for (auto &v : fb) v = 0;
    fb[479 * 800 + 799] = 1; // the last sampled pixel is the bottom-right corner
    CHECK(!sample_buffer(fb, 800, 480, 1600).blank());
}
int main() {
    blanking_and_periods();
    stride_and_bounce_rows();
    rect_union_and_growth();
    vsync_counters();
    flip_hand_off();
    buffer_self_check();
    std::cout << "rgb_scanout: " << checks << " checks passed\n";
}
