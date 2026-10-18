// Stage order, values and bounds of the screen-change timeline.
#include "sc_platform/screen_change_trace.hpp"
#include <cstdlib>
#include <iostream>
#include <vector>
#include <string>
using namespace smoothie_control;
using namespace smoothie_control::platform;

static unsigned checks = 0;
#define CHECK(condition)                                                                \
    do {                                                                                \
        ++checks;                                                                       \
        if (!(condition)) {                                                             \
            std::cerr << "FAIL " << __func__ << ":" << __LINE__ << " " #condition "\n"; \
            std::exit(1);                                                               \
        }                                                                               \
    } while (false)

namespace {

struct Recorded {
    std::string stage;
    uint64_t duration_us, request_id;
    bool operator==(const Recorded &o) const {
        return stage == o.stage && duration_us == o.duration_us && request_id == o.request_id;
    }
};

struct Rig {
    std::vector<Recorded> records;
    ScreenChangeTrace trace{[this](const char *stage, uint64_t duration_us, uint64_t id) {
        records.push_back({stage, duration_us, id});
    }};
};

RequestKey key_of(U32 request) { return RequestKey{3, request}; }

void a_complete_change_reports_every_stage_with_its_request_id() {
    Rig rig;
    rig.trace.requested(key_of(9), 1000);
    rig.trace.activated(key_of(9), 40000, 300000, 12);
    rig.trace.presented(12, 380000);
    rig.trace.lcd_sample(true, 390000);
    CHECK(rig.records.size() == 3);
    rig.trace.lcd_sample(false, 450000);
    const std::vector<Recorded> expected = {{"nav_storage_read", 40000, 9},
                                            {"nav_activate", 300000, 9},
                                            {"nav_present", 379000, 9},
                                            {"nav_lcd", 449000, 9}};
    CHECK(rig.records == expected);
    CHECK(rig.trace.tracked() == 0);
}

void a_missing_read_time_only_omits_the_storage_stage() {
    Rig rig;
    rig.trace.requested(key_of(1), 0);
    rig.trace.activated(key_of(1), std::nullopt, 50, 5);
    CHECK(rig.records.size() == 1 && rig.records[0].stage == "nav_activate");
}

void a_load_that_shows_nothing_ends_its_trace_at_activation() {
    Rig rig;
    rig.trace.requested(key_of(2), 0);
    rig.trace.activated(key_of(2), 10, 20, std::nullopt);
    CHECK(rig.trace.tracked() == 0);
    rig.trace.lcd_sample(false, 100);
    CHECK(rig.records.size() == 2);
}

void a_failed_read_is_forgotten() {
    Rig rig;
    rig.trace.requested(key_of(3), 0);
    rig.trace.failed(key_of(3));
    CHECK(rig.trace.tracked() == 0 && rig.records.empty());
}

void a_frame_of_another_screen_does_not_complete_the_change() {
    Rig rig;
    rig.trace.requested(key_of(4), 0);
    rig.trace.activated(key_of(4), 1, 1, 20);
    rig.trace.presented(21, 100);
    rig.trace.lcd_sample(false, 200);
    CHECK(rig.trace.tracked() == 1);
    for (const auto &record : rig.records)
        CHECK(record.stage != "nav_present" && record.stage != "nav_lcd");
}

void the_lcd_stage_waits_for_a_presented_frame() {
    Rig rig;
    rig.trace.requested(key_of(5), 0);
    rig.trace.activated(key_of(5), 1, 1, 30);
    rig.trace.lcd_sample(false, 50);
    CHECK(rig.trace.tracked() == 1);
}

void only_the_newest_changes_are_tracked() {
    Rig rig;
    for (U32 request = 1; request <= ScreenChangeTrace::capacity + 2; ++request)
        rig.trace.requested(key_of(request), request);
    CHECK(rig.trace.tracked() == ScreenChangeTrace::capacity);
    rig.trace.activated(key_of(1), 1, 1, 1); // the oldest was dropped
    CHECK(rig.records.empty());
}

void read_durations_are_handed_over_once_per_key() {
    ReadDurations durations;
    durations.post(key_of(7), 1234);
    CHECK(!durations.take(key_of(8)));
    CHECK(durations.take(key_of(7)) == std::optional<uint64_t>{1234});
    CHECK(!durations.take(key_of(7)));
}

void read_durations_are_bounded() {
    ReadDurations durations;
    for (U32 request = 1; request <= 20; ++request)
        durations.post(key_of(request), request);
    CHECK(!durations.take(key_of(1)));
    CHECK(durations.take(key_of(20)));
}

void an_attributed_change_reports_its_input_before_any_stage() {
    Rig rig;
    rig.trace.attribute_to_input(key_of(9), 4242);
    rig.trace.requested(key_of(9), 1000);
    rig.trace.activated(key_of(9), 40000, 300000, 12);
    const std::vector<Recorded> expected = {{"nav_origin", 9, 4242}, {"nav_storage_read", 40000, 9}, {"nav_activate", 300000, 9}};
    CHECK(rig.records == expected);
}

void an_unattributed_change_has_no_origin_record() {
    Rig rig;
    rig.trace.requested(key_of(1), 0);
    for (const auto &record : rig.records)
        CHECK(record.stage != "nav_origin");
    CHECK(rig.records.empty());
}

void an_attribution_applies_to_its_own_read_only_and_once() {
    Rig rig;
    rig.trace.attribute_to_input(key_of(5), 77);
    rig.trace.requested(key_of(6), 0);
    CHECK(rig.records.empty());
    rig.trace.requested(key_of(5), 0);
    CHECK(rig.records.size() == 1 && rig.records[0].request_id == 77);
    rig.trace.requested(key_of(5), 0);
    CHECK(rig.records.size() == 1);
}

void unused_attributions_are_bounded() {
    Rig rig;
    for (U32 request = 1; request <= ScreenChangeTrace::capacity + 2; ++request)
        rig.trace.attribute_to_input(key_of(request), 100 + request);
    rig.trace.requested(key_of(1), 0); // pushed out by newer attributions
    CHECK(rig.records.empty());
    rig.trace.requested(key_of(ScreenChangeTrace::capacity + 2), 0);
    CHECK(rig.records.size() == 1);
}

} // namespace

int main() {
    a_complete_change_reports_every_stage_with_its_request_id();
    a_missing_read_time_only_omits_the_storage_stage();
    a_load_that_shows_nothing_ends_its_trace_at_activation();
    a_failed_read_is_forgotten();
    a_frame_of_another_screen_does_not_complete_the_change();
    the_lcd_stage_waits_for_a_presented_frame();
    only_the_newest_changes_are_tracked();
    read_durations_are_handed_over_once_per_key();
    read_durations_are_bounded();
    an_attributed_change_reports_its_input_before_any_stage();
    an_unattributed_change_has_no_origin_record();
    an_attribution_applies_to_its_own_read_only_and_once();
    unused_attributions_are_bounded();
    std::cout << "screen change trace: " << checks << " checks passed\n";
    return 0;
}
