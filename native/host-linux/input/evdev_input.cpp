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
void TouchTranslator::feed(const input_event& ev, std::vector<PointerEvent>& out) {
    if (ev.type == EV_ABS) {
        if (ev.code == ABS_MT_SLOT) slot_ = ev.value;
        else if (slot_ != 0) return;                                  // first finger only
        else if (ev.code == ABS_X || ev.code == ABS_MT_POSITION_X) { x_ = scale(ev.value, rx_, w_); moved_ = true; }
        else if (ev.code == ABS_Y || ev.code == ABS_MT_POSITION_Y) { y_ = scale(ev.value, ry_, h_); moved_ = true; }
        else if (ev.code == ABS_MT_TRACKING_ID) down_ = ev.value >= 0;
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
    input_absinfo ax{}, ay{};
    if (ioctl(fd_, EVIOCGABS(ABS_MT_POSITION_X), &ax) != 0 && ioctl(fd_, EVIOCGABS(ABS_X), &ax) != 0) { error_ = "device has no absolute X axis (not a touchscreen)"; close(); return false; }
    if (ioctl(fd_, EVIOCGABS(ABS_MT_POSITION_Y), &ay) != 0 && ioctl(fd_, EVIOCGABS(ABS_Y), &ay) != 0) { error_ = "device has no absolute Y axis"; close(); return false; }
    translator_ = new TouchTranslator({ax.minimum, ax.maximum}, {ay.minimum, ay.maximum}, width, height); return true;
}
void EvdevInput::poll(std::vector<PointerEvent>& out) {
    if (fd_ < 0 || !translator_) return;
    input_event ev[64]; ssize_t n;
    while ((n = ::read(fd_, ev, sizeof ev)) > 0) for (std::size_t i = 0; i < std::size_t(n) / sizeof(input_event); ++i) translator_->feed(ev[i], out);
}
void EvdevInput::close() { if (fd_ >= 0) { ::close(fd_); fd_ = -1; } delete translator_; translator_ = nullptr; }
}
