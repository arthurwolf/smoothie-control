// AXS15231B touch report decoding: the lift flag must read as zero fingers (tap-on-release regression).
#include "sc_platform/axs15231b_report.hpp"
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
int main() {
    uint8_t out[5];
    const uint8_t down[8] = {0, 1, 0x01, 0x20, 0x00, 0x30, 0, 0};
    decode_axs15231b_report(down, out);
    CHECK(out[0] == 1 && out[1] == 1 && out[2] == 0x20 && out[4] == 0x30);
    const uint8_t contact[8] = {0, 1, 0x81, 0x20, 0x00, 0x30, 0, 0};
    decode_axs15231b_report(contact, out);
    CHECK(out[0] == 1 && out[1] == 1);
    const uint8_t lift[8] = {0, 1, 0x41, 0x20, 0x00, 0x30, 0, 0};
    decode_axs15231b_report(lift, out);
    CHECK(out[0] == 0);
    const uint8_t idle[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    decode_axs15231b_report(idle, out);
    CHECK(out[0] == 0);
    const uint8_t filler[8] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    decode_axs15231b_report(filler, out);
    CHECK(out[0] == 0 && out[1] == 0 && out[4] == 0);
    std::cout << "axs15231b_report: " << checks << " checks passed\n";
}
