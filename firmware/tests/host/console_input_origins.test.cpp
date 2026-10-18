// Pairing of console request ids with the platform inputs the scheduler dispatches.
#include "sc_platform/console_input_origins.hpp"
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

void ids_come_back_in_queue_order() {
    ConsoleInputOrigins origins;
    origins.queued(11);
    origins.queued(12);
    CHECK(origins.dispatched() == std::optional<uint64_t>{11});
    CHECK(origins.dispatched() == std::optional<uint64_t>{12});
    CHECK(!origins.dispatched());
}

void an_input_without_a_console_request_keeps_the_alignment() {
    ConsoleInputOrigins origins;
    origins.queued(0); // for example the synthesized pointer cancel
    origins.queued(21);
    CHECK(!origins.dispatched());
    CHECK(origins.dispatched() == std::optional<uint64_t>{21});
}

void an_empty_list_attributes_nothing() {
    ConsoleInputOrigins origins;
    CHECK(!origins.dispatched());
    CHECK(origins.outstanding() == 0);
}

void the_list_is_bounded_and_drops_the_oldest() {
    ConsoleInputOrigins origins;
    for (uint64_t id = 1; id <= ConsoleInputOrigins::capacity + 1; ++id)
        origins.queued(id);
    CHECK(origins.outstanding() == ConsoleInputOrigins::capacity);
    CHECK(origins.dispatched() == std::optional<uint64_t>{2});
}

} // namespace

int main() {
    ids_come_back_in_queue_order();
    an_input_without_a_console_request_keeps_the_alignment();
    an_empty_list_attributes_nothing();
    the_list_is_bounded_and_drops_the_oldest();
    std::cout << "console input origins: " << checks << " checks passed\n";
    return 0;
}
