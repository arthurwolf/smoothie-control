// evdev touch/pointer input. TouchTranslator is pure (unit-tested); EvdevInput reads /dev/input/event* non-blocking.
#pragma once
#include <cstdint>
#include <linux/input.h>
#include <string>
#include <vector>
namespace smoothie_control::linux_host {
/// `wheel`: x/y is the pointer position, wheel_x/wheel_y the detents (positive = up/right, as evdev REL_WHEEL/REL_HWHEEL; a QEMU tablet
/// reports its wheel as BTN_GEAR_UP/BTN_GEAR_DOWN). `secondary`: right button pressed at x/y (context menu).
struct PointerEvent { enum class Kind { down, move, up, cancel, wheel, secondary } kind = Kind::move; std::int32_t x = 0, y = 0, wheel_x = 0, wheel_y = 0; };
struct AxisRange { std::int32_t min = 0, max = 0; };
/// Maps raw evdev events (single-touch ABS_X/Y or multitouch slot 0 ABS_MT_POSITION_X/Y, BTN_TOUCH or tracking id) to
/// pixel pointer events. A report is emitted on EV_SYN/SYN_REPORT. Raw ranges are scaled to the display size.
class TouchTranslator {
    AxisRange rx_, ry_; std::int32_t w_, h_; std::int32_t x_ = 0, y_ = 0, slot_ = 0; bool down_ = false, was_down_ = false, moved_ = false;
    bool discard_report_ = false;
    std::int32_t scale(std::int32_t v, AxisRange r, std::int32_t size) const;
public:
    TouchTranslator(AxisRange x, AxisRange y, std::int32_t width, std::int32_t height) : rx_(x), ry_(y), w_(width), h_(height) {}
    void feed(const input_event& ev, std::vector<PointerEvent>& out);
    void cancel(std::vector<PointerEvent>& out);
};
class EvdevInput {
    int fd_ = -1; TouchTranslator* translator_ = nullptr; std::string error_;
public:
    EvdevInput() = default; ~EvdevInput() { close(); }
    EvdevInput(const EvdevInput&) = delete; EvdevInput& operator=(const EvdevInput&) = delete;
    /// Opens the device, reads its ABS ranges (EVIOCGABS) and builds the translator for a width x height display.
    bool open(const std::string& device, std::int32_t width, std::int32_t height);
    /// Non-blocking: appends the pointer events of everything currently readable.
    void poll(std::vector<PointerEvent>& out);
    void close();
    const std::string& error() const { return error_; }
};
}
