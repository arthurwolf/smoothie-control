// evdev touch/pointer input. TouchTranslator is pure (unit-tested); EvdevInput reads /dev/input/event* non-blocking.
#pragma once
#include <cstdint>
#include "evdev_clock.hpp"
#include <memory>
#include <optional>
#include <string>
#include <vector>
namespace smoothie_control::linux_host {
/// `wheel`: x/y is the pointer position, wheel_x/wheel_y the detents (positive = up/right, as evdev REL_WHEEL/REL_HWHEEL; a QEMU tablet
/// reports its wheel as BTN_GEAR_UP/BTN_GEAR_DOWN). `secondary`: right button pressed at x/y (context menu).
struct PointerEvent { enum class Kind { down, move, up, cancel, wheel, secondary } kind = Kind::move; std::int32_t x = 0, y = 0, wheel_x = 0, wheel_y = 0; InputStamp observed_at = {}; };
inline PointerEvent half_turn_pointer(PointerEvent event, int width, int height) {
    if (event.kind == PointerEvent::Kind::cancel) return event;
    if (event.x < 0 || event.y < 0 || event.x >= width || event.y >= height) {
        event.kind = PointerEvent::Kind::cancel;
        return event;
    }
    event.x = width - 1 - event.x;
    event.y = height - 1 - event.y;
    return event;
}
struct AxisRange { std::int32_t min = 0, max = 0; };
struct TouchAxes { AxisRange x, y; int x_code, y_code; };
struct TouchIdentity { std::uint16_t bus = 0, vendor = 0, product = 0, version = 0; std::string unique, physical; };
struct TouchCandidate { TouchIdentity identity; std::string name; };
/// A failed or incomplete scan must not be used to select a device.
struct TouchCandidates { bool complete = false; std::vector<TouchCandidate> devices; };
/// A missing identity or absent device returns -1; multiple matches return -2.
int unique_touch_identity(const TouchIdentity& selected, const std::vector<TouchIdentity>& candidates);
/// Prefer a complete multitouch pair, then a complete single-touch pair.
/// Never combine axes from different event families.
bool select_touch_axes(AxisRange mt_x, AxisRange mt_y, AxisRange st_x, AxisRange st_y, TouchAxes& out);
/// Maps raw evdev events (single-touch ABS_X/Y or multitouch slot 0 ABS_MT_POSITION_X/Y, BTN_TOUCH or tracking id) to
/// pixel pointer events. A report is emitted on EV_SYN/SYN_REPORT. Raw ranges are scaled to the display size.
/// When axis codes are selected, coordinates from the other axis family are ignored.
class TouchTranslator {
    AxisRange rx_, ry_; std::int32_t w_, h_; int x_code_, y_code_; std::int32_t x_ = 0, y_ = 0, slot_ = 0; bool down_ = false, was_down_ = false, moved_ = false;
    bool discard_report_ = false, await_release_ = false, release_seen_ = false, x_known_ = false, y_known_ = false;
    bool accepted_down_ = false, blocked_contact_ = false, suppressed_notice_ = false;
    std::int32_t scale(std::int32_t v, AxisRange r, std::int32_t size) const;
public:
    TouchTranslator(AxisRange x, AxisRange y, std::int32_t width, std::int32_t height, int x_code = -1, int y_code = -1, bool await_release = false)
        : rx_(x), ry_(y), w_(width), h_(height), x_code_(x_code), y_code_(y_code), await_release_(await_release) {}
    void feed(const input_event& ev, std::vector<PointerEvent>& out);
    void cancel(std::vector<PointerEvent>& out);
    /// Seed both axes from a current kernel snapshot, not an earlier gesture.
    void seed_position(std::int32_t x, std::int32_t y);
    bool awaiting_release() const { return await_release_ || blocked_contact_; }
    bool position_known() const { return x_known_ && y_known_; }
    bool suppressed_contact() const { return suppressed_notice_; }
};
class EvdevInput {
    friend struct EvdevInputTestAccess;
    bool monotonic_ = false;
    int fd_ = -1; TouchTranslator* translator_ = nullptr; std::string error_, name_;
    std::optional<TouchIdentity> identity_;
public:
    EvdevInput() = default; ~EvdevInput() { close(); }
    EvdevInput(const EvdevInput&) = delete; EvdevInput& operator=(const EvdevInput&) = delete;
    /// Opens the device, reads its ABS ranges (EVIOCGABS) and builds the translator for a width x height display.
    bool open(const std::string& device, std::int32_t width, std::int32_t height);
    /// Reopen only an unambiguous device with the original stable evdev identity.
    bool reconnect(const std::string& root, std::int32_t width, std::int32_t height);
    std::optional<TouchIdentity> reconnect_identity() const { return identity_; }
    bool select_identity(TouchIdentity identity);
    /// Discover touchscreen identities without relying on event-node numbering.
    static TouchCandidates discover(const std::string& root);
    static std::unique_ptr<EvdevInput> find_reconnection(TouchIdentity identity, const std::string& root,
                                                         std::int32_t width, std::int32_t height);
    bool adopt_reconnection(EvdevInput& candidate);
    /// Non-blocking: appends the pointer events of everything currently readable.
    void poll(std::vector<PointerEvent>& out);
    void close();
    bool is_open() const { return fd_ >= 0; }
    const std::string& name() const { return name_; }
    bool awaiting_release() const { return translator_ && translator_->awaiting_release(); }
    bool position_known() const { return translator_ && translator_->position_known(); }
    bool suppressed_contact() const { return translator_ && translator_->suppressed_contact(); }
    const std::string& error() const { return error_; }
};
}
