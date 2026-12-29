#include "evdev_input.hpp"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <unistd.h>
namespace smoothie_control::linux_host {
int unique_touch_identity(const TouchIdentity& selected, const std::vector<TouchIdentity>& candidates) {
    if (selected.unique.empty() || selected.physical.empty()) return -1;
    int match = -1;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        const auto& c = candidates[i];
        if (c.bus != selected.bus || c.vendor != selected.vendor || c.product != selected.product ||
            c.version != selected.version || c.unique != selected.unique || c.physical != selected.physical) continue;
        if (match >= 0) return -2;
        match = int(i);
    }
    return match;
}
static bool touch_identity(int fd, TouchIdentity& identity) {
    input_id id{}; char unique[256]{}, physical[256]{};
    if (ioctl(fd, EVIOCGID, &id) < 0) return false;
    const int size = ioctl(fd, EVIOCGUNIQ(sizeof unique), unique);
    if (size < 0 || size >= int(sizeof unique) - 1) return false;
    const int physical_size = ioctl(fd, EVIOCGPHYS(sizeof physical), physical);
    if (physical_size < 0 || physical_size >= int(sizeof physical) - 1) return false;
    const auto length = strnlen(unique, sizeof unique);
    const auto physical_length = strnlen(physical, sizeof physical);
    if (length == sizeof unique || physical_length == sizeof physical) return false;
    identity = {id.bustype, id.vendor, id.product, id.version, std::string(unique, length), std::string(physical, physical_length)};
    return true;
}
static std::string touch_name(int fd) {
    char name[128]{};
    if (ioctl(fd, EVIOCGNAME(sizeof name), name) < 0) return "Touchscreen";
    return std::string(name, strnlen(name, sizeof name));
}
static bool touch_axes(int fd, TouchAxes& axes, bool* fault = nullptr) {
    auto axis = [&](int code) {
        input_absinfo a{};
        if (ioctl(fd, EVIOCGABS(code), &a) != 0) {
            if (fault && errno != EINVAL && errno != ENOTTY) *fault = true;
            return AxisRange{};
        }
        return AxisRange{a.minimum, a.maximum};
    };
    return select_touch_axes(axis(ABS_MT_POSITION_X), axis(ABS_MT_POSITION_Y), axis(ABS_X), axis(ABS_Y), axes);
}
static bool touch_position(int fd, const TouchAxes& axes, std::int32_t& x, std::int32_t& y) {
    if (axes.x_code == ABS_MT_POSITION_X && axes.y_code == ABS_MT_POSITION_Y) {
        std::int32_t xs[] = {ABS_MT_POSITION_X, 0}, ys[] = {ABS_MT_POSITION_Y, 0};
        if (ioctl(fd, EVIOCGMTSLOTS(sizeof xs), xs) < 0 || ioctl(fd, EVIOCGMTSLOTS(sizeof ys), ys) < 0) return false;
        x = xs[1]; y = ys[1]; return true;
    }
    input_absinfo xs{}, ys{};
    if (ioctl(fd, EVIOCGABS(axes.x_code), &xs) < 0 || ioctl(fd, EVIOCGABS(axes.y_code), &ys) < 0) return false;
    x = xs.value; y = ys.value; return true;
}
namespace {
struct OpenTouchCandidate { int fd; TouchIdentity identity; std::string name; };

// Keep descriptors open through matching, so a recycled event number cannot
// redirect a selection to a different device between discovery and use.
bool scan_touch_devices(const std::string& root, std::vector<OpenTouchCandidate>& candidates) {
    DIR* dir = ::opendir(root.c_str());
    if (!dir) return false;
    bool complete = true; unsigned scanned = 0;
    errno = 0;
    while (const dirent* entry = ::readdir(dir)) {
        if (std::strncmp(entry->d_name, "event", 5) != 0 || !entry->d_name[5]) continue;
        const char* number = entry->d_name + 5;
        while (*number >= '0' && *number <= '9') ++number;
        if (*number) continue;
        if (++scanned > 256) { complete = false; break; }
        const std::string path = root + "/" + entry->d_name;
        const int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
        struct stat st{};
        if (fd < 0 || fstat(fd, &st) != 0 || !S_ISCHR(st.st_mode)) {
            if (fd >= 0) ::close(fd);
            complete = false; break;
        }
        TouchAxes axes{}; bool axis_fault = false;
        const bool usable = touch_axes(fd, axes, &axis_fault);
        if (axis_fault) { ::close(fd); complete = false; break; }
        if (!usable) { ::close(fd); errno = 0; continue; }
        TouchIdentity identity;
        if (!touch_identity(fd, identity)) { ::close(fd); complete = false; break; }
        candidates.push_back({fd, std::move(identity), touch_name(fd)});
        errno = 0;
    }
    if (errno) complete = false;
    ::closedir(dir);
    return complete;
}
void close_touch_devices(const std::vector<OpenTouchCandidate>& candidates) {
    for (const auto& candidate : candidates) if (candidate.fd >= 0) ::close(candidate.fd);
}
}
bool select_touch_axes(AxisRange mt_x, AxisRange mt_y, AxisRange st_x, AxisRange st_y, TouchAxes& out) {
    auto usable = [](AxisRange range) { return range.max > range.min; };
    if (usable(mt_x) && usable(mt_y)) {
        out = {mt_x, mt_y, ABS_MT_POSITION_X, ABS_MT_POSITION_Y};
        return true;
    }
    if (usable(st_x) && usable(st_y)) {
        out = {st_x, st_y, ABS_X, ABS_Y};
        return true;
    }
    return false;
}
std::int32_t TouchTranslator::scale(std::int32_t v, AxisRange r, std::int32_t size) const {
    if (size <= 0) return 0;
    if (r.max <= r.min) return std::clamp(v, 0, size - 1);
    const auto offset = std::int64_t(std::clamp(v, r.min, r.max)) - std::int64_t(r.min);
    const auto span = std::int64_t(r.max) - std::int64_t(r.min);
    return std::int32_t(offset * (size - 1) / span);
}
void TouchTranslator::cancel(std::vector<PointerEvent>& out) {
    out.push_back({PointerEvent::Kind::cancel, x_, y_});
    down_ = was_down_ = moved_ = accepted_down_ = blocked_contact_ = false;
    slot_ = 0;
}
void TouchTranslator::seed_position(std::int32_t x, std::int32_t y) {
    x_ = scale(x, rx_, w_); y_ = scale(y, ry_, h_); x_known_ = y_known_ = true;
}
void TouchTranslator::feed(const input_event& ev, std::vector<PointerEvent>& out) {
    if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
        if (!discard_report_) cancel(out);
        discard_report_ = true;
        // The current contact is unknown after a dropped report. Do not treat
        // another down as a fresh gesture until a release has been observed.
        await_release_ = true; release_seen_ = false;
        x_known_ = y_known_ = false;
        return;
    }
    if (discard_report_) {
        if (ev.type == EV_SYN && ev.code == SYN_REPORT) discard_report_ = false;
        return;
    }
    if (await_release_) {
        if (ev.type == EV_ABS && ev.code == ABS_MT_SLOT) slot_ = ev.value;
        else if (ev.type == EV_ABS && slot_ == 0 && (ev.code == ABS_X || ev.code == ABS_MT_POSITION_X) && (x_code_ < 0 || ev.code == x_code_)) { x_ = scale(ev.value, rx_, w_); x_known_ = true; }
        else if (ev.type == EV_ABS && slot_ == 0 && (ev.code == ABS_Y || ev.code == ABS_MT_POSITION_Y) && (y_code_ < 0 || ev.code == y_code_)) { y_ = scale(ev.value, ry_, h_); y_known_ = true; }
        if ((ev.type == EV_KEY && (ev.code == BTN_TOUCH || ev.code == BTN_LEFT) && ev.value == 0) ||
            (ev.type == EV_ABS && ev.code == ABS_MT_TRACKING_ID && slot_ == 0 && ev.value < 0)) {
            release_seen_ = true;
        }
        if ((ev.type == EV_KEY && (ev.code == BTN_TOUCH || ev.code == BTN_LEFT) && ev.value == 1) ||
            (ev.type == EV_ABS && ev.code == ABS_MT_TRACKING_ID && slot_ == 0 && ev.value >= 0))
            suppressed_notice_ = true;
        if (ev.type == EV_SYN && ev.code == SYN_REPORT && release_seen_) { await_release_ = false; release_seen_ = false; }
        return;
    }
    if (ev.type == EV_ABS) {
        if (ev.code == ABS_MT_SLOT) slot_ = ev.value;
        else if (slot_ != 0) return;                                  // first finger only
        else if ((ev.code == ABS_X || ev.code == ABS_MT_POSITION_X) && (x_code_ < 0 || ev.code == x_code_)) { x_ = scale(ev.value, rx_, w_); x_known_ = moved_ = true; }
        else if ((ev.code == ABS_Y || ev.code == ABS_MT_POSITION_Y) && (y_code_ < 0 || ev.code == y_code_)) { y_ = scale(ev.value, ry_, h_); y_known_ = moved_ = true; }
        else if (ev.code == ABS_MT_TRACKING_ID) down_ = ev.value >= 0;
    } else if (ev.type == EV_REL && (ev.code == REL_WHEEL || ev.code == REL_HWHEEL) && ev.value != 0 && x_known_ && y_known_) {
        PointerEvent wheel{PointerEvent::Kind::wheel, x_, y_, 0, 0};
        (ev.code == REL_WHEEL ? wheel.wheel_y : wheel.wheel_x) = std::clamp(ev.value, -16, 16); out.push_back(wheel);
    } else if (ev.type == EV_KEY && (ev.code == BTN_GEAR_UP || ev.code == BTN_GEAR_DOWN)) {
        if (ev.value == 1 && x_known_ && y_known_) out.push_back({PointerEvent::Kind::wheel, x_, y_, 0, ev.code == BTN_GEAR_UP ? 1 : -1});
    } else if (ev.type == EV_KEY && ev.code == BTN_RIGHT) {
        if (ev.value == 1 && x_known_ && y_known_) out.push_back({PointerEvent::Kind::secondary, x_, y_, 0, 0});
    } else if (ev.type == EV_KEY && (ev.code == BTN_TOUCH || ev.code == BTN_LEFT)) down_ = ev.value != 0;
    else if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
        if (down_ && !was_down_) {
            blocked_contact_ = !x_known_ || !y_known_;
            suppressed_notice_ = blocked_contact_;
            if (!blocked_contact_) { accepted_down_ = true; out.push_back({PointerEvent::Kind::down, x_, y_}); }
        } else if (down_ && moved_ && accepted_down_ && !blocked_contact_) out.push_back({PointerEvent::Kind::move, x_, y_});
        else if (!down_ && was_down_) {
            if (accepted_down_) out.push_back({PointerEvent::Kind::up, x_, y_});
            accepted_down_ = blocked_contact_ = false;
        }
        was_down_ = down_; moved_ = false;
    }
}
bool EvdevInput::open(const std::string& device, std::int32_t width, std::int32_t height) {
    close(); identity_.reset(); fd_ = ::open(device.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd_ < 0) { error_ = "open " + device + ": " + std::strerror(errno); return false; }
    monotonic_ = use_monotonic_events(fd_);
    // EVIOCGABS succeeds with an all-zero range for an axis the device lacks, so a usable range (max > min) decides.
    TouchAxes axes{};
    if (!touch_axes(fd_, axes)) {
        error_ = "device has no complete absolute X/Y axis pair"; close(); return false;
    }
    TouchIdentity identity;
    if (touch_identity(fd_, identity) && !identity.unique.empty() && !identity.physical.empty()) identity_ = std::move(identity);
    name_ = touch_name(fd_);
    translator_ = new TouchTranslator(axes.x, axes.y, width, height, axes.x_code, axes.y_code);
    std::int32_t x{}, y{}; if (touch_position(fd_, axes, x, y)) translator_->seed_position(x, y);
    return true;
}
bool EvdevInput::reconnect(const std::string& root, std::int32_t width, std::int32_t height) {
    if (fd_ >= 0 || !identity_) return false;
    std::vector<OpenTouchCandidate> candidates;
    const bool complete = scan_touch_devices(root, candidates);
    std::vector<TouchIdentity> identities;
    for (const auto& candidate : candidates) identities.push_back(candidate.identity);
    const int selected = complete ? unique_touch_identity(*identity_, identities) : -1;
    TouchAxes axes{}; bool axis_fault = false;
    if (selected >= 0 && touch_axes(candidates[std::size_t(selected)].fd, axes, &axis_fault) && !axis_fault) {
        fd_ = candidates[std::size_t(selected)].fd;
        candidates[std::size_t(selected)].fd = -1;
        monotonic_ = use_monotonic_events(fd_);
        name_ = std::move(candidates[std::size_t(selected)].name);
        // A contact may already be held when a device reappears. Require a release first.
        translator_ = new TouchTranslator(axes.x, axes.y, width, height, axes.x_code, axes.y_code, true);
        std::int32_t x{}, y{}; if (touch_position(fd_, axes, x, y)) translator_->seed_position(x, y);
    }
    close_touch_devices(candidates);
    return fd_ >= 0;
}
TouchCandidates EvdevInput::discover(const std::string& root) {
    std::vector<OpenTouchCandidate> opened;
    const bool complete = scan_touch_devices(root, opened);
    TouchCandidates result; result.complete = complete;
    if (complete) for (const auto& candidate : opened)
        result.devices.push_back({candidate.identity, candidate.name});
    close_touch_devices(opened);
    return result;
}
std::unique_ptr<EvdevInput> EvdevInput::find_reconnection(TouchIdentity identity, const std::string& root,
                                                         std::int32_t width, std::int32_t height) {
    auto candidate = std::make_unique<EvdevInput>();
    candidate->identity_ = std::move(identity);
    return candidate->reconnect(root, width, height) ? std::move(candidate) : nullptr;
}
bool EvdevInput::select_identity(TouchIdentity identity) {
    if (fd_ >= 0 || unique_touch_identity(identity, {identity}) != 0) return false;
    identity_ = std::move(identity);
    return true;
}
bool EvdevInput::adopt_reconnection(EvdevInput& candidate) {
    if (fd_ >= 0 || !identity_ || candidate.fd_ < 0 || !candidate.identity_ ||
        unique_touch_identity(*identity_, {*candidate.identity_}) != 0) return false;
    monotonic_ = candidate.monotonic_;
    fd_ = candidate.fd_; candidate.fd_ = -1;
    translator_ = candidate.translator_; candidate.translator_ = nullptr;
    name_ = std::move(candidate.name_);
    return true;
}
void EvdevInput::poll(std::vector<PointerEvent>& out) {
    if (fd_ < 0 || !translator_) return;
    const auto first_new_event = out.size();
    input_event ev[64];
    for (unsigned batch = 0; batch < 8; ++batch) {
        const auto count = ::read(fd_, ev, sizeof ev);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
        if (count <= 0 || count % sizeof(input_event) != 0) {
            error_ = count < 0 ? std::strerror(errno) : "Touch device ended or returned an incomplete event";
            // Do not deliver a release or other buffered input from a retired device.
            out.resize(first_new_event);
            translator_->cancel(out);
            close();
            return;
        }
        for (std::size_t i = 0; i < std::size_t(count) / sizeof(input_event); ++i) {
            if (ev[i].type == EV_SYN && ev[i].code == SYN_DROPPED) {
                // Discard the retired queue and obtain fresh axis state on reopen.
                out.resize(first_new_event); translator_->cancel(out); close(); return;
            }
            const auto before = out.size();
            translator_->feed(ev[i], out);
            if (out.size() != before) out.back().observed_at = input_stamp(ev[i], monotonic_);
        }
    }
}
void EvdevInput::close() { if (fd_ >= 0) { ::close(fd_); fd_ = -1; } delete translator_; translator_ = nullptr; name_.clear(); }
}
