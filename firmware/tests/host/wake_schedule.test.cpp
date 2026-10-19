// Sleep bound of the scheduler task between turns: earliest registered deadline, clamped to the idle cap and the floor.
#include "sc_platform/wake_schedule.hpp"
#include <cstdlib>
#include <iostream>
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

void nothing_registered_sleeps_for_the_idle_cap() {
    WakeDeadlines deadlines;
    CHECK(!deadlines.earliest());
    CHECK(deadlines.sleep_ms(1000) == WakeDeadlines::idle_cap_ms);
    deadlines.add(std::nullopt);
    CHECK(!deadlines.earliest() && deadlines.sleep_ms(1000) == WakeDeadlines::idle_cap_ms);
}

void the_earliest_deadline_wins() {
    WakeDeadlines deadlines;
    deadlines.add(1200);
    deadlines.add(1003);
    deadlines.add(std::nullopt);
    deadlines.add(1500);
    CHECK(deadlines.earliest() == 1003);
    CHECK(deadlines.sleep_ms(1000) == 3);
}

void the_sleep_is_clamped_to_the_floor_and_the_cap() {
    WakeDeadlines far;
    far.add(5000);
    CHECK(far.sleep_ms(1000) == WakeDeadlines::idle_cap_ms);
    WakeDeadlines due;
    due.add(1000);
    CHECK(due.sleep_ms(1000) == WakeDeadlines::floor_ms);  // due now: still lets the IDLE task run
    WakeDeadlines past;
    past.add(10);
    CHECK(past.sleep_ms(1000000) == WakeDeadlines::floor_ms);  // a deadline long past never wraps into a long sleep
    WakeDeadlines next_tick;
    next_tick.add(1001);
    CHECK(next_tick.sleep_ms(1000) == WakeDeadlines::floor_ms);
}

}  // namespace

int main() {
    nothing_registered_sleeps_for_the_idle_cap();
    the_earliest_deadline_wins();
    the_sleep_is_clamped_to_the_floor_and_the_cap();
    std::cout << "wake_schedule: " << checks << " checks passed\n";
}
