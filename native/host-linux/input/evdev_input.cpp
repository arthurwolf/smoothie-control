#include "evdev_input.hpp"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
namespace smoothie_control::linux_host {
std::int32_t TouchTranslator::scale(std::int32_t v, AxisRange r, std::int32_t size) const {
    if (r.max <= r.min || size <= 0) return std::clamp(v, 0, std::max(size - 1, 0));
    const std::int64_t n = std::int64_t(std::clamp(v, r.min, r.max) - r.min) * (size - 1) / (r.max - r.min); return std::int32_t(n);
}
void TouchTranslator::cancel(std::vector<PointerEvent>& out) {
    out.push_back({PointerEvent::Kind::cancel, x_, y_});
    down_ = was_down_ = moved_ = false;
    slot_ = 0;
}
void TouchTranslator::feed(const input_event& ev, std::vector<PointerEvent>& out) {
    if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
        if (!discard_report_) cancel(out);
        discard_report_ = true;
        return;
    }
    if (discard_report_) {
        if (ev.type == EV_SYN && ev.code == SYN_REPORT) discard_report_ = false;
        return;
    }
    if (ev.type == EV_ABS) {
        if (ev.code == ABS_MT_SLOT) slot_ = ev.value;
        else if (slot_ != 0) return;                                  // first finger only
        else if (ev.code == ABS_X || ev.code == ABS_MT_POSITION_X) { x_ = scale(ev.value, rx_, w_); moved_ = true; }
        else if (ev.code == ABS_Y || ev.code == ABS_MT_POSITION_Y) { y_ = scale(ev.value, ry_, h_); moved_ = true; }
        else if (ev.code == ABS_MT_TRACKING_ID) down_ = ev.value >= 0;
    } else if (ev.type == EV_REL && (ev.code == REL_WHEEL || ev.code == REL_HWHEEL) && ev.value != 0) {
        PointerEvent wheel{PointerEvent::Kind::wheel, x_, y_, 0, 0};
        (ev.code == REL_WHEEL ? wheel.wheel_y : wheel.wheel_x) = std::clamp(ev.value, -16, 16); out.push_back(wheel);
    } else if (ev.type == EV_KEY && (ev.code == BTN_GEAR_UP || ev.code == BTN_GEAR_DOWN)) {
        if (ev.value == 1) out.push_back({PointerEvent::Kind::wheel, x_, y_, 0, ev.code == BTN_GEAR_UP ? 1 : -1});
    } else if (ev.type == EV_KEY && ev.code == BTN_RIGHT) {
        if (ev.value == 1) out.push_back({PointerEvent::Kind::secondary, x_, y_, 0, 0});
    } else if (ev.type == EV_KEY && (ev.code == BTN_TOUCH || ev.code == BTN_LEFT)) down_ = ev.value != 0;
    else if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
        if (down_ && !was_down_) out.push_back({PointerEvent::Kind::down, x_, y_});
        else if (down_ && moved_) out.push_back({PointerEvent::Kind::move, x_, y_});
        else if (!down_ && was_down_) out.push_back({PointerEvent::Kind::up, x_, y_});
        was_down_ = down_; moved_ = false;
    }
}
bool EvdevInput::open(const std::string& device, std::int32_t width, std::int32_t height) {
    close(); fd_ = ::open(device.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd_ < 0) { error_ = "open " + device + ": " + std::strerror(errno); return false; }
    // EVIOCGABS succeeds with an all-zero range for an axis the device lacks, so a usable range (max > min) decides.
    auto axis = [&](int mt, int st, input_absinfo& out) {
        input_absinfo a{};
        if (ioctl(fd_, EVIOCGABS(mt), &a) == 0 && a.maximum > a.minimum) { out = a; return true; }
        if (ioctl(fd_, EVIOCGABS(st), &a) == 0 && a.maximum > a.minimum) { out = a; return true; }
        return false;
    };
    input_absinfo ax{}, ay{};
    if (!axis(ABS_MT_POSITION_X, ABS_X, ax)) { error_ = "device has no absolute X axis (not a touchscreen)"; close(); return false; }
    if (!axis(ABS_MT_POSITION_Y, ABS_Y, ay)) { error_ = "device has no absolute Y axis"; close(); return false; }
    translator_ = new TouchTranslator({ax.minimum, ax.maximum}, {ay.minimum, ay.maximum}, width, height); return true;
}
void EvdevInput::poll(std::vector<PointerEvent>& out) {
    if (fd_ < 0 || !translator_) return;
    input_event ev[64];
    for (unsigned batch = 0; batch < 8; ++batch) {
        const auto count = ::read(fd_, ev, sizeof ev);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
        if (count <= 0 || count % sizeof(input_event) != 0) {
            error_ = count < 0 ? std::strerror(errno) : "Touch device ended or returned an incomplete event";
            translator_->cancel(out);
            close();
            return;
        }
        for (std::size_t i = 0; i < std::size_t(count) / sizeof(input_event); ++i) translator_->feed(ev[i], out);
    }
}
void EvdevInput::close() { if (fd_ >= 0) { ::close(fd_); fd_ = -1; } delete translator_; translator_ = nullptr; }
}
