#include "../display/drm_display.hpp"
#include "../input/evdev_input.hpp"
#include "../mbedtls/sha256.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "FAIL %s:%d %s\n", __func__, __LINE__, #c); std::_Exit(1); } } while (0)
static input_event ev(unsigned t, unsigned c, int v) { input_event e{}; e.type = std::uint16_t(t); e.code = std::uint16_t(c); e.value = v; return e; }
static void modes_and_pixels() {
    CHECK(pick_mode({}) == -1);
    CHECK(pick_mode({{800, 480, 60, false}, {1280, 720, 60, true}, {1920, 1080, 60, false}}) == 1);       // preferred wins
    CHECK(pick_mode({{800, 480, 60, false}, {1920, 1080, 30, false}}) == 1);                              // else largest
    std::uint16_t src[4] = {0x0000, 0xffff, 0xf800, 0x001f}; std::uint32_t dst[4];
    rgb565_to_xrgb8888(src, dst, 4); CHECK(dst[0] == 0 && dst[1] == 0xffffff && dst[2] == 0xff0000 && dst[3] == 0x0000ff);
    std::uint16_t frame[4 * 3] = {}; frame[1 * 4 + 2] = 0xf800; std::uint8_t scan[4 * 4 * 3 + 16] = {};     // 4x3 frame, pitch 16 bytes
    blit_rect(frame, 4, scan, 16, 1, 1, 2, 1); CHECK(reinterpret_cast<std::uint32_t*>(scan + 16)[2] == 0xff0000 && reinterpret_cast<std::uint32_t*>(scan)[0] == 0);
}
static void touch_translation() {
    TouchTranslator t({0, 4095}, {0, 4095}, 800, 480); std::vector<PointerEvent> out;
    t.feed(ev(EV_ABS, ABS_MT_SLOT, 0), out); t.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, 5), out); t.feed(ev(EV_ABS, ABS_MT_POSITION_X, 4095), out); t.feed(ev(EV_ABS, ABS_MT_POSITION_Y, 0), out);
    CHECK(out.empty()); t.feed(ev(EV_SYN, SYN_REPORT, 0), out);
    CHECK(out.size() == 1 && out[0].kind == PointerEvent::Kind::down && out[0].x == 799 && out[0].y == 0);
    t.feed(ev(EV_ABS, ABS_MT_POSITION_Y, 2048), out); t.feed(ev(EV_SYN, SYN_REPORT, 0), out);
    CHECK(out.size() == 2 && out[1].kind == PointerEvent::Kind::move && out[1].y == 239);
    t.feed(ev(EV_SYN, SYN_REPORT, 0), out); CHECK(out.size() == 2);                                         // no change, no event
    t.feed(ev(EV_ABS, ABS_MT_SLOT, 1), out); t.feed(ev(EV_ABS, ABS_MT_POSITION_X, 0), out); t.feed(ev(EV_SYN, SYN_REPORT, 0), out); CHECK(out.size() == 2); // second finger ignored
    t.feed(ev(EV_ABS, ABS_MT_SLOT, 0), out); t.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, -1), out); t.feed(ev(EV_SYN, SYN_REPORT, 0), out);
    CHECK(out.size() == 3 && out[2].kind == PointerEvent::Kind::up);
    TouchTranslator s({0, 100}, {0, 100}, 100, 100); std::vector<PointerEvent> o2;                          // single-touch with BTN_TOUCH
    s.feed(ev(EV_KEY, BTN_TOUCH, 1), o2); s.feed(ev(EV_ABS, ABS_X, 500), o2); s.feed(ev(EV_ABS, ABS_Y, -9), o2); s.feed(ev(EV_SYN, SYN_REPORT, 0), o2);
    CHECK(o2.size() == 1 && o2[0].x == 99 && o2[0].y == 0);                                                  // out-of-range clamps
}
static void absent_devices_fail_cleanly() {
    DrmDisplay d; CHECK(!d.open("/dev/dri/does-not-exist") && !d.error().empty());
    EvdevInput e; CHECK(!e.open("/dev/input/does-not-exist", 800, 480) && !e.error().empty()); std::vector<PointerEvent> out; e.poll(out); CHECK(out.empty());
}
static void sha256_vectors() {
    std::uint8_t d[32]; const char* abc = "abc"; CHECK(mbedtls_sha256(reinterpret_cast<const std::uint8_t*>(abc), 3, d, 0) == 0);
    CHECK(d[0] == 0xba && d[1] == 0x78 && d[2] == 0x16 && d[3] == 0xbf && d[30] == 0x15 && d[31] == 0xad);               // FIPS 180-4 "abc"
    std::uint8_t empty[32]; CHECK(mbedtls_sha256(nullptr, 0, empty, 0) == 0 && empty[0] == 0xe3 && empty[1] == 0xb0 && empty[31] == 0x55); // empty string
    mbedtls_sha256_context c; mbedtls_sha256_init(&c); mbedtls_sha256_starts(&c, 0); std::uint8_t big[1000]; for (int i = 0; i < 1000; ++i) big[i] = std::uint8_t(i);
    for (int i = 0; i < 1000; i += 7) mbedtls_sha256_update(&c, big + i, std::size_t(i + 7 <= 1000 ? 7 : 1000 - i));
    std::uint8_t s1[32], s2[32]; mbedtls_sha256_finish(&c, s1);
    mbedtls_sha256(big, 1000, s2, 0); CHECK(std::memcmp(s1, s2, 32) == 0);                                                  // chunking does not change the digest
}
int main() { sha256_vectors(); modes_and_pixels(); touch_translation(); absent_devices_fail_cleanly(); std::printf("Linux display/input: %d checks passed\n", checks); }
