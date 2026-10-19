// Placement policy of the LVGL allocator hook: size ceiling, floor of internal RAM left free, and the off switch.
#include "sc_platform/memory_placement.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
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
constexpr size_t kMax = 25600, kFloor = 65536;

void small_blocks_go_internal_while_the_floor_holds() {
    CHECK(lvgl_allocation_is_internal(96, 200000, kMax, kFloor));
    CHECK(lvgl_allocation_is_internal(kMax, kFloor + kMax, kMax, kFloor));
}

void the_floor_is_kept_after_the_allocation() {
    CHECK(!lvgl_allocation_is_internal(kMax, kFloor + kMax - 1, kMax, kFloor));
    CHECK(!lvgl_allocation_is_internal(1, kFloor, kMax, kFloor));
    CHECK(lvgl_allocation_is_internal(1, kFloor + 1, kMax, kFloor));
    CHECK(!lvgl_allocation_is_internal(64, 0, kMax, kFloor));
    CHECK(!lvgl_allocation_is_internal(64, kFloor - 1, kMax, kFloor));
}

void blocks_above_the_ceiling_stay_in_the_default_heap() {
    CHECK(!lvgl_allocation_is_internal(kMax + 1, 4 * 1024 * 1024, kMax, kFloor));
}

void a_zero_ceiling_disables_the_preference() {
    CHECK(!lvgl_allocation_is_internal(1, 4 * 1024 * 1024, 0, kFloor));
    CHECK(!lvgl_allocation_is_internal(64, 4 * 1024 * 1024, 0, 0));
}

void zero_byte_requests_are_not_placed() {
    CHECK(!lvgl_allocation_is_internal(0, 4 * 1024 * 1024, kMax, kFloor));
}

void a_zero_floor_only_needs_the_block_to_fit() {
    CHECK(lvgl_allocation_is_internal(512, 512, kMax, 0));
    CHECK(!lvgl_allocation_is_internal(513, 512, kMax, 0));
}

void extreme_sizes_do_not_wrap() {
    constexpr size_t kBig = std::numeric_limits<size_t>::max();
    CHECK(!lvgl_allocation_is_internal(kBig, kBig, kBig, kFloor));
    CHECK(!lvgl_allocation_is_internal(64, kFloor, kMax, kBig));
}

void large_requests_are_measured_by_the_largest_block() {
    CHECK(kLvglContiguousProbeBytes == 1024);
    CHECK(kLvglContiguousProbeBytes < kMax);
}
}  // namespace

int main() {
    small_blocks_go_internal_while_the_floor_holds();
    the_floor_is_kept_after_the_allocation();
    blocks_above_the_ceiling_stay_in_the_default_heap();
    a_zero_ceiling_disables_the_preference();
    zero_byte_requests_are_not_placed();
    a_zero_floor_only_needs_the_block_to_fit();
    extreme_sizes_do_not_wrap();
    large_requests_are_measured_by_the_largest_block();
    std::cout << "memory_placement: " << checks << " checks passed\n";
}
