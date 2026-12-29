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
 * False means keep the previous state. Only live points need valid coordinates.
 */
inline bool decode_axs15231b_report(const uint8_t report[8], uint8_t bytes[5], int x_extent, int y_extent) {
    if (report[0] != 0 && std::all_of(report + 1, report + 8, [&](uint8_t value) { return value == report[0]; })) {
        std::fill(bytes, bytes + 5, uint8_t(0));
        return true;
    }
    const uint8_t event = report[2] >> 6;
    const uint8_t count = report[1];
    // A partial filler can precede the idle packet. Its count byte is not
    // a second finger. Keep capture until a real lift or complete idle report.
    if (count > 0x0f)
        return false;
    // A missing event with a stale point is neither motion nor proof of lift.
    // Wait for a real report instead of dragging to stale coordinates or firing a tap.
    if (count == 1 && event != 1) {
        const int x = ((report[2] & 15) << 8) | report[3];
        const int y = ((report[4] & 15) << 8) | report[5];
        if (event == 3 || x >= x_extent || y >= y_extent)
            return false;
    }
    bytes[0] = count > 1 ? 2 : (event == 1 ? 0 : count);
    bytes[1] = report[2] & 0x0f;
    bytes[2] = report[3];
    bytes[3] = report[4] & 0x0f;
    bytes[4] = report[5];
    return true;
}

}  // namespace smoothie_control::platform
