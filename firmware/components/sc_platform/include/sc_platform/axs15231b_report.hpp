#pragma once
// Pure decoding of the AXS15231B 8-byte touch report so the lift flag can be host-tested.
#include <algorithm>
#include <cstddef>
#include <cstdint>
namespace smoothie_control::platform {

/**
 * Repacks a raw report into the CST816 layout poll() decodes: byte 0 finger count, bytes 1..2 X, bytes 3..4 Y.
 * Bits 7..6 of the X high byte are the event flag (0 down, 1 lift, 2 contact, 3 none). After the finger leaves the
 * controller keeps reporting the last point with the lift flag; that must read as zero fingers, otherwise the release
 * arrives late and a tap is classed as a long press that never activates. A repeated filler byte means idle.
 */
inline void decode_axs15231b_report(const uint8_t report[8], uint8_t bytes[5]) {
    if (report[0] != 0 && std::all_of(report + 1, report + 8, [&](uint8_t value) { return value == report[0]; })) {
        std::fill(bytes, bytes + 5, uint8_t(0));
        return;
    }
    const uint8_t event = report[2] >> 6;
    bytes[0] = event == 1 ? 0 : report[1] & 0x0f;
    bytes[1] = report[2] & 0x0f;
    bytes[2] = report[3];
    bytes[3] = report[4] & 0x0f;
    bytes[4] = report[5];
}

}  // namespace smoothie_control::platform
