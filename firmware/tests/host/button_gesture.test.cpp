// Pure button timing rules and the interrupt edge queue, tested without the
// Inputs poller so each rule is checked on its own.
#include "sc_platform/button_edges.hpp"
#include "sc_platform/button_gesture.hpp"
#include <iostream>
#include <vector>
using namespace smoothie_control::platform;

static unsigned checks = 0;
#define CHECK(condition)                                                           \
    do {                                                                           \
        ++checks;                                                                  \
        if (!(condition)) {                                                        \
            std::cerr << "FAIL " << __func__ << ":" << __LINE__ << " " #condition "\n"; \
            std::exit(1);                                                          \
        }                                                                          \
    } while (false)

namespace {

void set_edge_time(uint64_t ms) { host_time_us = ms * 1000; }

void hold_thresholds_match_the_documented_gestures() {
    // BOOT: tap is next, 0.6-1.5 s is activate, 1.5 s or more is back.
    CHECK(classify_button_hold(0, false) == ButtonGesture::focus_next);
    CHECK(classify_button_hold(599, false) == ButtonGesture::focus_next);
    CHECK(classify_button_hold(600, false) == ButtonGesture::activate);
    CHECK(classify_button_hold(1499, false) == ButtonGesture::activate);
    CHECK(classify_button_hold(1500, false) == ButtonGesture::back);
    CHECK(classify_button_hold(60000, false) == ButtonGesture::back);
    // PWR always activates, and back from 1.5 s.
    CHECK(classify_button_hold(0, true) == ButtonGesture::activate);
    CHECK(classify_button_hold(599, true) == ButtonGesture::activate);
    CHECK(classify_button_hold(1499, true) == ButtonGesture::activate);
    CHECK(classify_button_hold(1500, true) == ButtonGesture::back);
}

void debouncer_seeds_without_reporting_a_press() {
    ButtonDebouncer line;
    CHECK(!line.seeded());
    const auto first = line.observe(true, 100, 25);  // held at boot
    CHECK(first.seeded_now && !first.raw_changed && !first.settled);
    CHECK(line.seeded() && line.raw() && line.stable());
    const auto later = line.observe(true, 5000, 25);
    CHECK(!later.seeded_now && !later.raw_changed && !later.settled);
    line.rebaseline();
    CHECK(!line.seeded());
    CHECK(line.observe(false, 6000, 25).seeded_now);
    CHECK(!line.raw() && !line.stable());
}

void debouncer_absorbs_bounces_and_settles_at_the_interval() {
    ButtonDebouncer line;
    line.observe(false, 0, 25);
    CHECK(line.observe(true, 100, 25).raw_changed);
    CHECK(!line.observe(true, 124, 25).settled);   // 24 ms
    CHECK(line.observe(true, 125, 25).settled);    // exactly 25 ms
    CHECK(line.stable() && line.changed_at() == 100);

    // A 5 ms bounce never becomes the stable level.
    ButtonDebouncer bouncy;
    bouncy.observe(false, 0, 25);
    bouncy.observe(true, 200, 25);
    bouncy.observe(false, 205, 25);
    CHECK(!bouncy.observe(false, 400, 25).settled);
    CHECK(!bouncy.stable());
}

void immediate_release_settles_at_the_edge_and_absorbs_the_bounce_after_it() {
    ButtonDebouncer line;
    line.observe(false, 0, 25, true);
    CHECK(!line.observe(true, 100, 25, true).settled);  // a press still needs the full interval
    CHECK(line.observe(true, 125, 25, true).settled && line.stable());
    const auto release = line.observe(false, 400, 25, true);
    CHECK(release.raw_changed && release.settled && !line.stable() && line.changed_at() == 400);
    // Contact bounce after the release is a press that never lasts the interval.
    CHECK(line.observe(true, 403, 25, true).raw_changed);
    CHECK(!line.observe(true, 420, 25, true).settled);
    CHECK(!line.observe(false, 424, 25, true).settled && !line.stable());
    // A real second press needs the full interval again.
    line.observe(true, 600, 25, true);
    CHECK(!line.observe(true, 624, 25, true).settled);
    CHECK(line.observe(true, 625, 25, true).settled && line.changed_at() == 600);

    // Without the flag a release waits for the interval as before.
    ButtonDebouncer slow;
    slow.observe(true, 0, 25);
    CHECK(!slow.observe(false, 100, 25).settled);
    CHECK(slow.observe(false, 125, 25).settled && slow.changed_at() == 100);
}

void debouncer_result_does_not_depend_on_observation_cadence() {
    // The same timestamped edges, observed with and without extra samples in
    // between, settle at the same press edge. This is what keeps a late poll
    // from shifting a gesture's measured duration.
    ButtonDebouncer dense;
    ButtonDebouncer sparse;
    dense.observe(false, 0, 25);
    sparse.observe(false, 0, 25);
    for (uint64_t at = 10; at <= 90; at += 10)
        dense.observe(false, at, 25);
    dense.observe(true, 100, 25);
    sparse.observe(true, 100, 25);
    for (uint64_t at = 110; at <= 240; at += 10)
        dense.observe(true, at, 25);
    sparse.observe(true, 250, 25);
    CHECK(dense.stable() && sparse.stable());
    CHECK(dense.changed_at() == 100 && sparse.changed_at() == 100);
}

void debouncer_never_wraps_when_time_goes_backwards() {
    ButtonDebouncer line;
    line.observe(false, 1000, 25);
    line.observe(true, 2000, 25);
    CHECK(!line.observe(true, 1500, 25).settled);
    CHECK(!line.stable());
}

void edge_capture_keeps_order_and_edge_times() {
    ButtonEdgeCapture capture;
    CHECK(capture.attach(12).ok());
    CHECK(capture.pending() == 0);
    set_edge_time(1020);
    input_double::edge(12, 0);
    set_edge_time(1100);
    input_double::edge(12, 1);
    CHECK(capture.pending() == 2);
    ButtonEdge edge;
    CHECK(capture.pop(edge));
    CHECK(edge.pin == 12 && edge.at == 1020 && !edge.level);
    CHECK(capture.pop(edge));
    CHECK(edge.pin == 12 && edge.at == 1100 && edge.level);
    CHECK(!capture.pop(edge));
    CHECK(!capture.take_overflow());
    CHECK(capture.detach().ok());
    CHECK(input_double::handlers[12] == nullptr);
    CHECK(!input_double::isr_service);
}

void edge_capture_overflow_is_bounded_and_reported_once() {
    ButtonEdgeCapture capture;
    CHECK(capture.attach(12).ok());
    set_edge_time(2000);
    for (unsigned i = 0; i < ButtonEdgeCapture::capacity; ++i)
        input_double::edge(12, i % 2);
    CHECK(capture.pending() == ButtonEdgeCapture::capacity);
    CHECK(!capture.take_overflow());
    input_double::edge(12, 1);
    input_double::edge(12, 0);  // further edges stay dropped, queue stays bounded
    CHECK(capture.pending() == ButtonEdgeCapture::capacity);
    CHECK(capture.take_overflow());
    CHECK(capture.pending() == 0);  // order is untrustworthy after a loss
    CHECK(!capture.take_overflow());
    input_double::edge(12, 1);
    CHECK(capture.pending() == 1);  // capture resumes
    capture.discard();
    CHECK(capture.pending() == 0);
    CHECK(capture.detach().ok());
}

void edge_capture_rejects_bad_pins_and_detaches_idempotently() {
    ButtonEdgeCapture capture;
    CHECK(capture.attach(-1).code == "input_pin_invalid");
    CHECK(capture.attach(ButtonEdgeCapture::highest_pin + 1).code == "input_pin_invalid");
    CHECK(capture.detach().ok());  // nothing attached
    CHECK(capture.attach(13).ok());
    CHECK(capture.detach().ok());
    CHECK(capture.detach().ok());
    CHECK(capture.attach(13).ok());  // reusable after teardown
    CHECK(capture.detach().ok());
}

}  // namespace

int main() {
    hold_thresholds_match_the_documented_gestures();
    debouncer_seeds_without_reporting_a_press();
    debouncer_absorbs_bounces_and_settles_at_the_interval();
    immediate_release_settles_at_the_edge_and_absorbs_the_bounce_after_it();
    debouncer_result_does_not_depend_on_observation_cadence();
    debouncer_never_wraps_when_time_goes_backwards();
    edge_capture_keeps_order_and_edge_times();
    edge_capture_overflow_is_bounded_and_reported_once();
    edge_capture_rejects_bad_pins_and_detaches_idempotently();
    std::cout << "{\"type\":\"result\",\"suite\":\"firmware_button_gesture\",\"checks\":" << checks
              << ",\"status\":\"passed\"}\n";
}
