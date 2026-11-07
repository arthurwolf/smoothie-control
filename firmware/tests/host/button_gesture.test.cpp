// Pure button timing rules and the interrupt edge queue, tested without the
// Inputs poller so each rule is checked on its own.
#include "sc_platform/button_edge_statistics.hpp"
#include "sc_platform/button_edges.hpp"
#include "sc_platform/button_gesture.hpp"
#include "sc_platform/button_log.hpp"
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

void edge_statistics_report_a_quiet_line_as_silent() {
    EdgeStatistics stats;
    const auto snap = stats.snapshot();
    CHECK(snap.edges == 0 && snap.gaps_under_25ms == 0 && snap.min_gap_us == 0xffffffffu);
}

void edge_statistics_separate_a_press_from_chatter() {
    EdgeStatistics press;  // a clean press: one fall, 120 ms later one rise
    press.record(1000, false);
    press.record(121000, true);
    auto snap = press.snapshot();
    CHECK(snap.edges == 2 && snap.falling == 1 && snap.rising == 1);
    CHECK(snap.gaps_under_25ms == 0 && snap.min_gap_us == 120000);
    CHECK(snap.recent_gap_us[0] == 120000 && snap.recent_level[0]);

    EdgeStatistics noisy;  // a floating pin: edges 200 us apart
    uint32_t at = 5000;
    for (unsigned i = 0; i < 10; ++i, at += 200)
        noisy.record(at, i % 2);
    snap = noisy.snapshot();
    CHECK(snap.edges == 10 && snap.gaps_under_1ms == 9 && snap.gaps_under_5ms == 9 && snap.gaps_under_25ms == 9);
    CHECK(snap.min_gap_us == 200 && snap.last_edge_us == 5000 + 9 * 200);
    CHECK(snap.recent_gap_us[3] == 200);  // ring keeps only the newest four
}

void edge_statistics_survive_clock_wrap() {
    EdgeStatistics stats;
    stats.record(0xfffffff0u, false);
    stats.record(0x10u, true);  // 32 us later across the 32-bit wrap
    CHECK(stats.snapshot().min_gap_us == 32);
}

void edge_capture_counts_edges_and_drops_per_pin() {
    ButtonEdgeCapture capture;
    CHECK(capture.attach(14).ok());
    for (unsigned i = 0; i < ButtonEdgeCapture::capacity + 5; ++i) {
        set_edge_time(2000 + i);
        input_double::edge(14, i % 2);
    }
    CHECK(capture.statistics(14).edges == ButtonEdgeCapture::capacity + 5);
    CHECK(capture.dropped_edges() == 5);
    CHECK(capture.statistics(15).edges == 0 && capture.statistics(-1).edges == 0);
    CHECK(capture.detach().ok());
}

void level_debouncer_reports_a_level_only_after_it_is_stable() {
    ButtonLevelDebouncer debouncer(15);
    CHECK(!debouncer.observe(true, 0));   // the first sample only seeds
    CHECK(!debouncer.observe(false, 100)); // candidate low since 100
    CHECK(!debouncer.observe(false, 114)); // 14 ms: not yet
    const auto press = debouncer.observe(false, 115);
    CHECK(press && !press->level && press->since_ms == 100); // reports the time the level first appeared
    CHECK(!debouncer.observe(false, 200)); // reported once only
}

void level_debouncer_ignores_a_bounce_shorter_than_the_interval() {
    ButtonLevelDebouncer debouncer(15);
    debouncer.observe(true, 0);
    CHECK(!debouncer.observe(false, 10));
    CHECK(!debouncer.observe(true, 12)); // the sub-millisecond-to-10 ms glitch is gone
    CHECK(!debouncer.observe(true, 100));
    CHECK(debouncer.reported());
    CHECK(!debouncer.observe(false, 110));
    CHECK(!debouncer.observe(true, 118)); // still a bounce
    CHECK(!debouncer.observe(false, 120));
    const auto settled = debouncer.observe(false, 135);
    CHECK(settled && settled->since_ms == 120);
}

void event_log_keeps_the_newest_entries_in_order() {
    ButtonEventLog log;
    CHECK(log.format_recent() == "log_total=0 log=");
    log.record('i', 0, false, 1000);
    log.record('a', -1, true, 1300, 7);
    CHECK(log.format_recent() == "log_total=2 log=1,1000,i,0,0,0;2,1300,a,-1,1,7");
    for (unsigned i = 0; i < 40; ++i) log.record('e', 16, true, 2000 + i, i);
    CHECK(log.total() == 42);
    const auto text = log.format_recent(3);
    CHECK(text == "log_total=42 log=40,2037,e,16,1,37;41,2038,e,16,1,38;42,2039,e,16,1,39");
}

void level_poller_injects_a_missed_edge_and_stays_quiet_when_the_interrupt_agrees() {
    ButtonEdgeCapture capture;
    host_time_us = 1000 * 1000;
    input_double::levels.at(5) = 1;
    CHECK(capture.attach(5).ok());
    CHECK(capture.start_level_poller().ok());
    const auto settle = [] { std::this_thread::sleep_for(std::chrono::milliseconds(60)); };
    settle(); // the poller seeds with the released level
    // A press whose interrupt never arrived (cache off, lost): the level alone must reach the queue.
    input_double::levels.at(5) = 0;
    host_time_us = 1100 * 1000;
    settle();
    host_time_us = 1130 * 1000;
    settle();
    ButtonEdge edge;
    CHECK(capture.pop(edge));
    CHECK(edge.pin == 5 && !edge.level && edge.source == 'p' && edge.at == 1100);
    CHECK(capture.poller_corrections() == 1);
    // A release the interrupt reported normally: the poller agrees and adds nothing.
    host_time_us = 1200 * 1000;
    input_double::edge(5, 1);
    host_time_us = 1260 * 1000;
    settle();
    CHECK(capture.pop(edge) && edge.source == 'i' && edge.level);
    CHECK(!capture.pop(edge));
    CHECK(capture.poller_corrections() == 1);
    CHECK(capture.detach().ok());
    executor_double::join();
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
    edge_statistics_report_a_quiet_line_as_silent();
    edge_statistics_separate_a_press_from_chatter();
    edge_statistics_survive_clock_wrap();
    edge_capture_counts_edges_and_drops_per_pin();
    level_debouncer_reports_a_level_only_after_it_is_stable();
    level_debouncer_ignores_a_bounce_shorter_than_the_interval();
    event_log_keeps_the_newest_entries_in_order();
    level_poller_injects_a_missed_edge_and_stays_quiet_when_the_interrupt_agrees();
    std::cout << "{\"type\":\"result\",\"suite\":\"firmware_button_gesture\",\"checks\":" << checks
              << ",\"status\":\"passed\"}\n";
}
