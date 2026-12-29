#include "../display/drm_display.hpp"
#include "../input/evdev_input.hpp"
#include "../input/keyboard_input.hpp"
#include "../input/control_mapper.hpp"
#include "../src/pi_touch_choices.hpp"
#include "../mbedtls/sha256.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <fcntl.h>
#include <unistd.h>
namespace smoothie_control::linux_host {
struct EvdevInputTestAccess {
    static void attach(EvdevInput& input, int fd) {
        input.fd_ = fd;
        input.translator_ = new TouchTranslator({0, 100}, {0, 100}, 100, 100);
        input.translator_->seed_position(0, 0);
    }
    static void select(EvdevInput& input, TouchIdentity identity) { input.identity_ = std::move(identity); }
};
struct EvdevKeyboardsTestAccess {
    static void attach(EvdevKeyboards& keyboards, int fd) {
        keyboards.devices_.push_back({"fixture", fd, KeyTranslator{}});
    }
    static void enable_shortcuts(EvdevKeyboards& keyboards) {
        keyboards.devices_.front().shortcut_keys = true;
    }
};
}
using namespace smoothie_control;
using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "FAIL %s:%d %s\n", __func__, __LINE__, #c); std::_Exit(1); } } while (0)
static input_event ev(unsigned t, unsigned c, int v) { input_event e{}; e.type = std::uint16_t(t); e.code = std::uint16_t(c); e.value = v; return e; }
static void modes_and_pixels() {
    // Rotate a clipped strip into a framebuffer with two padding pixels per row.
    const std::uint16_t pixels[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0x0000, 0x07e0};
    std::uint32_t rotated[10] = {};
    auto* bytes = reinterpret_cast<std::uint8_t*>(rotated);
    blit_half_turn(pixels, 3, 2, bytes, 20, 1, 0, 9, 1);
    CHECK(rotated[5] == 0xff && rotated[6] == 0xff00 && rotated[7] == 0 && rotated[0] == 0);
    blit_half_turn(pixels, 3, 2, bytes, 20, 0, 0, 3, 2);
    CHECK(rotated[0] == 0xff00 && rotated[1] == 0 && rotated[2] == 0xffffff && rotated[7] == 0xff0000);
    CHECK(!rotated[3] && !rotated[4] && !rotated[8] && !rotated[9]);
    for (int x = 0; x < 3; ++x) for (int y = 0; y < 2; ++y) {
        const auto mapped = half_turn_pointer({PointerEvent::Kind::down, x, y}, 3, 2);
        CHECK(mapped.x == 2 - x && mapped.y == 1 - y);
        const auto original = half_turn_pointer(mapped, 3, 2);
        CHECK(original.x == x && original.y == y);
    }
    CHECK(half_turn_pointer({PointerEvent::Kind::up, 3, 0}, 3, 2).kind == PointerEvent::Kind::cancel);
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
    TouchTranslator mixed({0, 4095}, {0, 100}, 800, 100, ABS_MT_POSITION_X, ABS_Y);
    std::vector<PointerEvent> mixed_events;
    mixed.feed(ev(EV_KEY, BTN_TOUCH, 1), mixed_events);
    mixed.feed(ev(EV_ABS, ABS_MT_POSITION_X, 4095), mixed_events);
    mixed.feed(ev(EV_ABS, ABS_X, 1), mixed_events);
    mixed.feed(ev(EV_ABS, ABS_Y, 100), mixed_events);
    mixed.feed(ev(EV_ABS, ABS_MT_POSITION_Y, 1), mixed_events);
    mixed.feed(ev(EV_SYN, SYN_REPORT, 0), mixed_events);
    CHECK(mixed_events.size() == 1 && mixed_events[0].x == 799 && mixed_events[0].y == 99);
    const auto lo = std::numeric_limits<std::int32_t>::min();
    const auto hi = std::numeric_limits<std::int32_t>::max();
    TouchTranslator invalid_size({0, 100}, {0, 100}, lo, lo); std::vector<PointerEvent> invalid_events;
    invalid_size.feed(ev(EV_KEY, BTN_TOUCH, 1), invalid_events);
    invalid_size.feed(ev(EV_ABS, ABS_X, 10), invalid_events);
    invalid_size.feed(ev(EV_ABS, ABS_Y, 10), invalid_events);
    invalid_size.feed(ev(EV_SYN, SYN_REPORT, 0), invalid_events);
    CHECK(invalid_events.size() == 1 && invalid_events[0].x == 0 && invalid_events[0].y == 0);
    TouchTranslator wide({lo, hi}, {lo, hi}, 800, 480); std::vector<PointerEvent> wide_events;
    wide.feed(ev(EV_KEY, BTN_TOUCH, 1), wide_events);
    wide.feed(ev(EV_ABS, ABS_X, hi), wide_events); wide.feed(ev(EV_ABS, ABS_Y, 0), wide_events);
    wide.feed(ev(EV_SYN, SYN_REPORT, 0), wide_events);
    CHECK(wide_events.size() == 1 && wide_events[0].x == 799 && wide_events[0].y == 239);
    TouchTranslator s({0, 100}, {0, 100}, 100, 100); std::vector<PointerEvent> o2;                          // single-touch with BTN_TOUCH
    s.feed(ev(EV_KEY, BTN_TOUCH, 1), o2); s.feed(ev(EV_ABS, ABS_X, 500), o2); s.feed(ev(EV_ABS, ABS_Y, -9), o2); s.feed(ev(EV_SYN, SYN_REPORT, 0), o2);
    CHECK(o2.size() == 1 && o2[0].x == 99 && o2[0].y == 0);                                                  // out-of-range clamps
    s.feed(ev(EV_SYN, SYN_DROPPED, 0), o2);
    CHECK(o2.size() == 2 && o2.back().kind == PointerEvent::Kind::cancel);
    s.seed_position(50, 25);
    s.feed(ev(EV_KEY, BTN_TOUCH, 1), o2);
    s.feed(ev(EV_SYN, SYN_REPORT, 0), o2);
    s.feed(ev(EV_KEY, BTN_TOUCH, 1), o2);
    s.feed(ev(EV_SYN, SYN_REPORT, 0), o2);
    CHECK(o2.size() == 2 && s.awaiting_release());
    s.feed(ev(EV_KEY, BTN_TOUCH, 0), o2);
    s.feed(ev(EV_SYN, SYN_REPORT, 0), o2);
    CHECK(o2.size() == 2 && !s.awaiting_release());
    s.feed(ev(EV_KEY, BTN_TOUCH, 1), o2);
    s.feed(ev(EV_SYN, SYN_REPORT, 0), o2);
    CHECK(o2.size() == 3 && o2.back().kind == PointerEvent::Kind::down);
}
static void absent_devices_fail_cleanly() {
    DrmDisplay d; CHECK(!d.open("/dev/dri/does-not-exist") && !d.error().empty());
    EvdevInput e; CHECK(!e.open("/dev/input/does-not-exist", 800, 480) && !e.error().empty()); std::vector<PointerEvent> out; e.poll(out); CHECK(out.empty());
}
static void touch_identity_selection() {
    CHECK(touch_status_message(true, true, true, false, true, true, "Saved") == "Release the touchscreen, then touch again. Saved");
    CHECK(touch_status_message(true, true, false, false, true, true, "Saved") == "Touch and release the screen to establish its position. Saved");
    CHECK(touch_status_message(true, true, false, true, true, true, "Saved") == "The previous touch was ignored. Touch again. Saved");
    CHECK(touch_status_message(true, true, false, true, false, true, "Saved") == "Saved");
    CHECK(touch_status_message(false, true, false, false, false, false, "") == "Saved touchscreen not connected.");
    CHECK(touch_status_message(false, true, false, false, false, false, "Saved") == "Saved touchscreen not connected. Saved");
    CHECK(touch_status_message(true, false, false, true, false, false, "") == "This touchscreen has no stable identity to save.");
    const TouchIdentity selected{3, 10, 20, 1, "serial-a", "usb-port-1"};
    const TouchIdentity other{3, 10, 20, 1, "serial-b", "usb-port-1"};
    CHECK(unique_touch_identity(selected, {}) == -1);
    CHECK(unique_touch_identity(selected, {other, selected}) == 1);
    CHECK(unique_touch_identity(selected, {selected, selected}) == -2);
    CHECK(unique_touch_identity({3, 10, 20, 1, "", "usb-port-1"}, {{3, 10, 20, 1, "", "usb-port-1"}}) == -1);
    CHECK(unique_touch_identity(selected, {{3, 10, 21, 1, "serial-a", "usb-port-1"}}) == -1);
    CHECK(unique_touch_identity(selected, {{3, 10, 20, 1, "serial-a", "usb-port-2"}}) == -1);
    CHECK(unique_touch_identity({3, 10, 20, 1, "serial-a", ""}, {{3, 10, 20, 1, "serial-a", ""}}) == -1);
    const auto choices = display_touch_choices({{selected, "Panel"}, {other, "Panel"}});
    CHECK(choices.size() == 2 && choices[0].available && choices[1].available && choices[0].label != choices[1].label);
    const auto duplicate = display_touch_choices({{selected, "Panel"}, {selected, "Panel"}});
    CHECK(duplicate.size() == 2 && !duplicate[0].available && !duplicate[1].available);
    const auto clipped = display_touch_choices({{{3, 10, 20, 1, "first-123456789012", "usb-port-1"}, "Panel"},
                                                {{3, 10, 20, 1, "second-123456789012", "usb-port-1"}, "Panel"}});
    CHECK(clipped.size() == 2 && !clipped[0].available && !clipped[1].available);
    const auto missing = display_touch_choices({{{3, 10, 20, 1, "", "usb-port-1"}, "Panel"}});
    CHECK(missing.size() == 1 && !missing[0].available);
    const TouchChoiceOwner owner{3, 7, 42};
    CHECK(touch_choice_current(owner, 3, 7, 42));
    CHECK(!touch_choice_current(owner, 4, 7, 42));
    CHECK(!touch_choice_current(owner, 3, 8, 42));
    CHECK(!touch_choice_current(owner, 3, 7, 43));
    CHECK(!touch_choice_current(std::nullopt, 3, 7, 42));
    CHECK(!touch_choice_current(owner, 3, 7, std::nullopt));
    CHECK(!touch_choice_current(TouchChoiceOwner{3, 0, 42}, 3, 0, 42));
    CHECK(!touch_choice_current(TouchChoiceOwner{3, 7, 0}, 3, 7, 0));
    EvdevInput input;
    CHECK(!input.reconnect("/dev/input/does-not-exist", 800, 480));
    CHECK(!input.select_identity({3, 10, 20, 1, "", "usb-port-1"}));
    CHECK(input.select_identity(selected));
    CHECK(!input.reconnect("/dev/input/does-not-exist", 800, 480));
    char directory[] = "host-output/touch-identity-XXXXXX";
    CHECK(::mkdtemp(directory) != nullptr);
    const auto empty_scan = EvdevInput::discover(directory);
    CHECK(empty_scan.complete && empty_scan.devices.empty());
    CHECK(!EvdevInput::discover("/dev/input/does-not-exist").complete);
    const std::string alias = std::string(directory) + "/event0";
    CHECK(::symlink("/dev/null", alias.c_str()) == 0);
    CHECK(!input.reconnect(directory, 800, 480));
    const auto incomplete_scan = EvdevInput::discover(directory);
    CHECK(!incomplete_scan.complete && incomplete_scan.devices.empty());
    CHECK(::unlink(alias.c_str()) == 0 && ::rmdir(directory) == 0);
    int pipes[2]; CHECK(::pipe(pipes) == 0);
    EvdevInput candidate;
    EvdevInputTestAccess::attach(candidate, pipes[0]);
    EvdevInputTestAccess::select(candidate, other);
    CHECK(!input.adopt_reconnection(candidate) && candidate.is_open() && !input.is_open());
    EvdevInputTestAccess::select(candidate, selected);
    CHECK(input.adopt_reconnection(candidate) && input.is_open() && !candidate.is_open());
    CHECK(!input.select_identity(other));
    CHECK(!input.adopt_reconnection(candidate));
    CHECK(::close(pipes[1]) == 0);
    TouchTranslator reconnected({0, 100}, {0, 100}, 100, 100, ABS_X, ABS_Y, true);
    std::vector<PointerEvent> events;
    reconnected.seed_position(50, 30);
    reconnected.feed(ev(EV_KEY, BTN_TOUCH, 1), events);
    reconnected.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    reconnected.feed(ev(EV_KEY, BTN_TOUCH, 0), events);
    reconnected.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.empty() && reconnected.suppressed_contact() && !reconnected.awaiting_release());
    reconnected.feed(ev(EV_KEY, BTN_TOUCH, 1), events);
    reconnected.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.size() == 1 && events[0].kind == PointerEvent::Kind::down && events[0].x == 49 && events[0].y == 29 && !reconnected.suppressed_contact());
    TouchTranslator tablet({0, 100}, {0, 100}, 100, 100, ABS_X, ABS_Y, true);
    events.clear();
    tablet.seed_position(50, 20);
    tablet.feed(ev(EV_ABS, ABS_Y, 70), events);
    tablet.feed(ev(EV_KEY, BTN_LEFT, 1), events);
    tablet.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    tablet.feed(ev(EV_KEY, BTN_LEFT, 0), events);
    tablet.feed(ev(EV_ABS, ABS_X, 60), events);
    tablet.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.empty());
    tablet.feed(ev(EV_KEY, BTN_LEFT, 1), events);
    tablet.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.size() == 1 && events[0].kind == PointerEvent::Kind::down && events[0].x == 59 && events[0].y == 69);
    TouchTranslator multi({0, 100}, {0, 100}, 100, 100, ABS_MT_POSITION_X, ABS_MT_POSITION_Y, true);
    events.clear();
    multi.seed_position(30, 40);
    multi.feed(ev(EV_ABS, ABS_MT_SLOT, 1), events);
    multi.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, -1), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    multi.feed(ev(EV_ABS, ABS_MT_SLOT, 0), events);
    multi.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, 9), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.empty());
    multi.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, -1), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    multi.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, 10), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.size() == 1 && events[0].kind == PointerEvent::Kind::down);
    multi.feed(ev(EV_SYN, SYN_DROPPED, 0), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    multi.seed_position(30, 40);
    multi.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, 11), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.size() == 2 && events.back().kind == PointerEvent::Kind::cancel && multi.awaiting_release());
    multi.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, -1), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    multi.feed(ev(EV_ABS, ABS_MT_TRACKING_ID, 12), events);
    multi.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.size() == 3 && events.back().kind == PointerEvent::Kind::down);
    TouchTranslator unknown({0, 100}, {0, 100}, 100, 100, ABS_X, ABS_Y, true);
    events.clear();
    CHECK(!unknown.position_known() && unknown.awaiting_release());
    unknown.feed(ev(EV_KEY, BTN_TOUCH, 0), events);
    unknown.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(!unknown.position_known() && !unknown.awaiting_release());
    unknown.feed(ev(EV_ABS, ABS_Y, 80), events);
    unknown.feed(ev(EV_KEY, BTN_TOUCH, 1), events);
    unknown.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(!unknown.position_known() && unknown.awaiting_release());
    unknown.feed(ev(EV_ABS, ABS_X, 40), events);
    unknown.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.empty() && unknown.position_known() && unknown.awaiting_release() && unknown.suppressed_contact());
    unknown.feed(ev(EV_KEY, BTN_TOUCH, 0), events);
    unknown.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(!unknown.awaiting_release() && unknown.suppressed_contact());
    unknown.feed(ev(EV_KEY, BTN_TOUCH, 1), events);
    unknown.feed(ev(EV_SYN, SYN_REPORT, 0), events);
    CHECK(events.size() == 1 && events[0].kind == PointerEvent::Kind::down && events[0].x == 39 && events[0].y == 79 && !unknown.suppressed_contact());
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
static std::vector<HostKey> press(KeyTranslator& k, std::initializer_list<unsigned> codes) { std::vector<HostKey> out; for (unsigned c : codes) { k.feed(ev(EV_KEY, c, 1), out); k.feed(ev(EV_KEY, c, 0), out); } return out; }
static void keyboard_translation_and_mapping() {
    KeyTranslator us("us"); auto a = press(us, {KEY_A, KEY_ENTER, KEY_DELETE, KEY_UP, KEY_SPACE});
    CHECK(a.size() == 10 && a[0].text == "a" && a[2].name == "Enter" && a[4].name == "Delete" && a[6].name == "ArrowUp" && a[8].text == " ");
    std::vector<HostKey> out; us.feed(ev(EV_KEY, KEY_LEFTSHIFT, 1), out); us.feed(ev(EV_KEY, KEY_A, 1), out); us.feed(ev(EV_KEY, KEY_1, 1), out); CHECK(out.size() == 2 && out[0].text == "A" && out[1].text == "!");
    us.feed(ev(EV_KEY, KEY_LEFTSHIFT, 0), out); us.feed(ev(EV_KEY, KEY_LEFTCTRL, 1), out); us.feed(ev(EV_KEY, KEY_C, 1), out); CHECK(out.back().text.empty() && out.back().control);
    const auto before_drop = out.size();
    us.feed(ev(EV_SYN, SYN_DROPPED, 0), out);
    us.feed(ev(EV_KEY, KEY_ENTER, 1), out);
    us.feed(ev(EV_SYN, SYN_REPORT, 0), out);
    us.feed(ev(EV_KEY, KEY_ENTER, 2), out);
    CHECK(out.size() == before_drop);
    us.feed(ev(EV_KEY, KEY_A, 1), out);
    CHECK(out.size() == before_drop + 1 && out.back().text == "a" && !out.back().control);
    KeyTranslator fr("fr"); auto f = press(fr, {KEY_Q, KEY_A, KEY_2}); CHECK(f[0].text == "a" && f[2].text == "q" && f[4].text == "\xc3\xa9");
    KeyTranslator switching("us"); std::vector<HostKey> switched;
    switching.feed(ev(EV_KEY, KEY_LEFTSHIFT, 1), switched);
    CHECK(!switching.set_layout("invalid") && switching.layout() == "us");
    CHECK(switching.set_layout("fr") && switching.layout() == "fr");
    switching.feed(ev(EV_KEY, KEY_LEFTSHIFT, 0), switched);
    switching.feed(ev(EV_KEY, KEY_Q, 2), switched);
    CHECK(switched.empty());
    switching.feed(ev(EV_KEY, KEY_Q, 1), switched);
    CHECK(switched.size() == 1 && switched.back().text == "a");
    CHECK(switching.set_layout("us"));
    switching.feed(ev(EV_KEY, KEY_A, 1), switched);
    switching.feed(ev(EV_KEY, KEY_Q, 0), switched);
    CHECK(switched.size() == 2 && switched.back().text == "a");
    switching.feed(ev(EV_KEY, KEY_Q, 1), switched);
    CHECK(switched.size() == 3 && switched.back().text == "q");
    switching.feed(ev(EV_SYN, SYN_DROPPED, 0), switched);
    CHECK(switching.set_layout("fr"));
    switching.feed(ev(EV_KEY, KEY_ENTER, 1), switched);
    switching.feed(ev(EV_SYN, SYN_REPORT, 0), switched);
    CHECK(switched.size() == 3);
    switching.feed(ev(EV_KEY, KEY_Q, 1), switched);
    CHECK(switched.size() == 4 && switched.back().text == "a");
    FocusInfo none, text{FocusInfo::Kind::text, "name"}, number{FocusInfo::Kind::number, "n"};
    HostKey k; k.name = "ArrowLeft"; auto m = map_key(k, none, 5, 480); CHECK(m.inputs.size() == 1 && m.inputs[0].kind == InputEvent::Kind::focus_move && m.inputs[0].direction == InputEvent::Direction::left);
    k.name = "Enter"; m = map_key(k, none, 5, 480); CHECK(m.inputs.size() == 1 && m.inputs[0].kind == InputEvent::Kind::activate);
    k.name = "Delete"; m = map_key(k, text, 5, 480); CHECK(m.inputs.size() == 1 && m.inputs[0].kind == InputEvent::Kind::back);
    k.name = "Home"; m = map_key(k, none, 5, 480); CHECK(m.inputs.empty() && m.gesture && m.gesture->kind == GestureAction::Kind::home);
    k.name = "Backspace"; m = map_key(k, none, 5, 480); CHECK(m.inputs[0].kind == InputEvent::Kind::back);
    m = map_key(k, text, 5, 480); CHECK(m.inputs[0].kind == InputEvent::Kind::key && m.inputs[0].key == "Backspace");
    k.name = "x"; k.text = "x"; m = map_key(k, text, 5, 480); CHECK(m.inputs.size() == 1 && m.inputs[0].kind == InputEvent::Kind::text && m.inputs[0].text == "x");
    m = map_key(k, number, 5, 480); CHECK(m.inputs.empty()); k.name = k.text = "7"; m = map_key(k, number, 5, 480); CHECK(m.inputs.size() == 1);
    m = map_key(k, none, 5, 480); CHECK(m.inputs.empty());
    k.name = " "; k.text = " "; m = map_key(k, none, 5, 480); CHECK(m.inputs[0].kind == InputEvent::Kind::activate);
    const FocusInfo modal{FocusInfo::Kind::modal_entry, {}};
    k.name = k.text = "e"; m = map_key(k, modal, 5, 480);
    CHECK(m.inputs.size() == 1 && m.inputs[0].kind == InputEvent::Kind::text && m.inputs[0].text == "e");
    k.name = "Enter"; k.text.clear(); m = map_key(k, modal, 5, 480);
    CHECK(m.inputs.size() == 1 && m.inputs[0].kind == InputEvent::Kind::key && m.inputs[0].key == "Enter");
    k.repeat = true; CHECK(map_key(k, modal, 5, 480).inputs.empty());
    k.name = "Enter"; k.repeat = true; m = map_key(k, none, 5, 480); CHECK(m.inputs.empty());
}
static void wheel_and_secondary() {
    TouchTranslator t({0, 4095}, {0, 4095}, 800, 480); std::vector<PointerEvent> out;
    t.seed_position(0, 0);
    t.feed(ev(EV_REL, REL_WHEEL, 2), out); CHECK(out.size() == 1 && out[0].kind == PointerEvent::Kind::wheel && out[0].wheel_y == 2);
    t.feed(ev(EV_KEY, BTN_GEAR_DOWN, 1), out); CHECK(out.size() == 2 && out[1].wheel_y == -1);
    t.feed(ev(EV_KEY, BTN_RIGHT, 1), out); CHECK(out.size() == 3 && out[2].kind == PointerEvent::Kind::secondary);
}
static void touch_axis_pairs() {
    TouchAxes axes{}; const AxisRange missing{}, mt{10, 100}, st{0, 1000};
    CHECK(select_touch_axes(mt, mt, st, st, axes) && axes.x_code == ABS_MT_POSITION_X && axes.y_code == ABS_MT_POSITION_Y && axes.x.min == 10);
    CHECK(select_touch_axes(mt, missing, st, st, axes) && axes.x_code == ABS_X && axes.y_code == ABS_Y && axes.x.max == 1000);
    CHECK(!select_touch_axes(mt, missing, missing, st, axes));
    CHECK(!select_touch_axes(missing, mt, st, missing, axes));
}
static void touch_disconnect_discards_buffered_input() {
    int pipes[2]; CHECK(pipe2(pipes, O_NONBLOCK | O_CLOEXEC) == 0);
    EvdevInput input; EvdevInputTestAccess::attach(input, pipes[0]);
    const input_event events[] = {ev(EV_KEY, BTN_TOUCH, 1), ev(EV_SYN, SYN_REPORT, 0),
                                  ev(EV_KEY, BTN_TOUCH, 0), ev(EV_SYN, SYN_REPORT, 0)};
    CHECK(write(pipes[1], events, sizeof events) == static_cast<ssize_t>(sizeof events));
    CHECK(close(pipes[1]) == 0);
    std::vector<PointerEvent> result{{PointerEvent::Kind::wheel, 0, 0, 0, 1}};
    input.poll(result);
    CHECK(!input.is_open() && result.size() == 2 && result[0].kind == PointerEvent::Kind::wheel && result[1].kind == PointerEvent::Kind::cancel);
    int held_pipes[2]; CHECK(pipe2(held_pipes, O_NONBLOCK | O_CLOEXEC) == 0);
    EvdevInput held; EvdevInputTestAccess::attach(held, held_pipes[0]);
    const input_event press[] = {ev(EV_KEY, BTN_TOUCH, 1), ev(EV_SYN, SYN_REPORT, 0)};
    CHECK(write(held_pipes[1], press, sizeof press) == static_cast<ssize_t>(sizeof press));
    result.clear(); held.poll(result);
    CHECK(held.is_open() && result.size() == 1 && result[0].kind == PointerEvent::Kind::down);
    CHECK(close(held_pipes[1]) == 0);
    result.clear(); held.poll(result);
    CHECK(!held.is_open() && result.size() == 1 && result[0].kind == PointerEvent::Kind::cancel);
    int lost_pipes[2]; CHECK(pipe2(lost_pipes, O_NONBLOCK | O_CLOEXEC) == 0);
    EvdevInput lost; EvdevInputTestAccess::attach(lost, lost_pipes[0]);
    const input_event interrupted[] = {ev(EV_KEY, BTN_TOUCH, 1), ev(EV_SYN, SYN_REPORT, 0),
        ev(EV_SYN, SYN_DROPPED, 0), ev(EV_SYN, SYN_REPORT, 0), ev(EV_KEY, BTN_TOUCH, 0), ev(EV_SYN, SYN_REPORT, 0)};
    CHECK(write(lost_pipes[1], interrupted, sizeof interrupted) == static_cast<ssize_t>(sizeof interrupted));
    result.clear(); lost.poll(result);
    CHECK(!lost.is_open() && result.size() == 1 && result[0].kind == PointerEvent::Kind::cancel);
    CHECK(close(lost_pipes[1]) == 0);
}
static void physical_input_timestamps() {
    using namespace std::chrono;
    const auto now = steady_clock::time_point{seconds(10)};
    auto event = ev(EV_KEY, KEY_ENTER, 1);
    CHECK(!input_stamp(event, true, now));
    event.input_event_sec = 9;
    event.input_event_usec = 500000;
    CHECK(!input_stamp(event, false, now));
    CHECK(input_stamp(event, true, now) == now - milliseconds(500));
    event.input_event_usec = 1000000;
    CHECK(!input_stamp(event, true, now));
    event.input_event_usec = 1;
    event.input_event_sec = 10;
    CHECK(!input_stamp(event, true, now));
    event.input_event_sec = -1;
    CHECK(!input_stamp(event, true, now));
    event.input_event_sec = 9;
    event.input_event_usec = -1;
    CHECK(!input_stamp(event, true, now));
}

static void keyboard_removal_discards_shared_batch() {
    for (bool removed_first : {false, true}) {
        int keep[2], gone[2];
        CHECK(pipe2(keep, O_NONBLOCK | O_CLOEXEC) == 0);
        CHECK(pipe2(gone, O_NONBLOCK | O_CLOEXEC) == 0);
        EvdevKeyboards keyboards;
        EvdevKeyboardsTestAccess::attach(keyboards, removed_first ? gone[0] : keep[0]);
        EvdevKeyboardsTestAccess::attach(keyboards, removed_first ? keep[0] : gone[0]);
        const input_event presses[] = {ev(EV_KEY, KEY_F2, 1), ev(EV_KEY, KEY_ENTER, 1)};
        CHECK(write(keep[1], presses, sizeof presses) == static_cast<ssize_t>(sizeof presses));
        CHECK(close(gone[1]) == 0);
        std::vector<HostKey> keys;
        CHECK(keyboards.poll(keys) && keys.empty() && keyboards.count() == 1);
        const input_event stale[] = {ev(EV_KEY, KEY_ENTER, 2), ev(EV_KEY, KEY_F2, 0), ev(EV_KEY, KEY_ENTER, 0)};
        CHECK(write(keep[1], stale, sizeof stale) == static_cast<ssize_t>(sizeof stale));
        CHECK(!keyboards.poll(keys) && keys.empty());
        CHECK(write(keep[1], presses, sizeof presses) == static_cast<ssize_t>(sizeof presses));
        CHECK(!keyboards.poll(keys) && keys.size() == 2 && keys[0].name == "F2" && keys[1].name == "Enter");
        CHECK(close(keep[1]) == 0);
    }
}

static void keyboard_sync_loss_retires_input() {
    int pipes[2]; CHECK(pipe2(pipes, O_NONBLOCK | O_CLOEXEC) == 0);
    EvdevKeyboards keyboards; EvdevKeyboardsTestAccess::attach(keyboards, pipes[0]);
    CHECK(!keyboards.supports_shortcuts());
    EvdevKeyboardsTestAccess::enable_shortcuts(keyboards);
    CHECK(keyboards.supports_shortcuts());
    {
        EvdevKeyboardsTestAccess::attach(keyboards, -1);
        CHECK(!keyboards.supports_shortcuts());
        std::vector<HostKey> disconnected;
        CHECK(keyboards.poll(disconnected) && keyboards.supports_shortcuts());
    }
    const input_event interrupted[] = {ev(EV_KEY, KEY_ENTER, 1), ev(EV_KEY, KEY_ENTER, 0),
        ev(EV_SYN, SYN_DROPPED, 0), ev(EV_SYN, SYN_REPORT, 0), ev(EV_KEY, KEY_ENTER, 1)};
    CHECK(write(pipes[1], interrupted, sizeof interrupted) == static_cast<ssize_t>(sizeof interrupted));
    std::vector<HostKey> result(1); result[0].name = "other device";
    CHECK(keyboards.poll(result) && keyboards.count() == 1 && result.size() == 1 && result[0].name == "other device");
    const input_event old_edges[] = {ev(EV_KEY, KEY_B, 1), ev(EV_KEY, KEY_ENTER, 2), ev(EV_KEY, KEY_ENTER, 0)};
    CHECK(write(pipes[1], old_edges, sizeof old_edges) == static_cast<ssize_t>(sizeof old_edges));
    result.clear(); CHECK(!keyboards.poll(result) && result.size() == 1 && result[0].name == "b");
    result.clear();
    const input_event fresh = ev(EV_KEY, KEY_ENTER, 1);
    CHECK(write(pipes[1], &fresh, sizeof fresh) == static_cast<ssize_t>(sizeof fresh));
    CHECK(!keyboards.poll(result) && result.size() == 1 && result[0].name == "Enter" && result[0].pressed);
    const input_event dropped = ev(EV_SYN, SYN_DROPPED, 0);
    CHECK(write(pipes[1], &dropped, sizeof dropped) == static_cast<ssize_t>(sizeof dropped));
    result.clear(); CHECK(keyboards.poll(result) && result.empty());
    const input_event recovery[] = {ev(EV_KEY, KEY_ENTER, 1), ev(EV_SYN, SYN_REPORT, 0), ev(EV_KEY, KEY_ENTER, 2)};
    CHECK(write(pipes[1], recovery, sizeof recovery) == static_cast<ssize_t>(sizeof recovery));
    CHECK(!keyboards.poll(result) && result.empty());
    CHECK(write(pipes[1], &fresh, sizeof fresh) == static_cast<ssize_t>(sizeof fresh));
    CHECK(!keyboards.poll(result) && result.size() == 1 && result[0].name == "Enter");
    CHECK(close(pipes[1]) == 0);
    result.clear(); CHECK(keyboards.poll(result) && keyboards.count() == 0 && result.empty());
}
int main() { physical_input_timestamps(); keyboard_removal_discards_shared_batch(); keyboard_translation_and_mapping(); keyboard_sync_loss_retires_input(); wheel_and_secondary(); touch_axis_pairs(); touch_disconnect_discards_buffered_input(); sha256_vectors(); modes_and_pixels(); touch_translation(); absent_devices_fail_cleanly(); touch_identity_selection(); std::printf("Linux display/input: %d checks passed\n", checks); }
