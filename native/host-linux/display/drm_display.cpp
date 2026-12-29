#include "drm_display.hpp"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <drm/drm_fourcc.h>
namespace smoothie_control::linux_host {
int pick_mode(const std::vector<DisplayMode>& modes) {
    int best = -1; std::uint64_t area = 0;
    for (std::size_t i = 0; i < modes.size(); ++i) {
        if (modes[i].preferred) return int(i);
        const std::uint64_t a = std::uint64_t(modes[i].width) * modes[i].height; if (a > area) { area = a; best = int(i); }
    }
    return best;
}
void rgb565_to_xrgb8888(const std::uint16_t* src, std::uint32_t* dst, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint32_t p = src[i], r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
        dst[i] = ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
    }
}
void blit_rect(const std::uint16_t* frame, std::size_t frame_stride, std::uint8_t* scanout, std::size_t stride_bytes, std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h) {
    for (std::uint32_t row = 0; row < h; ++row)
        rgb565_to_xrgb8888(frame + (y + row) * frame_stride + x, reinterpret_cast<std::uint32_t*>(scanout + (y + row) * stride_bytes) + x, w);
}
void blit_half_turn(const std::uint16_t* frame, std::uint32_t width, std::uint32_t height,
                    std::uint8_t* scanout, std::size_t stride_bytes, std::uint32_t x, std::uint32_t y,
                    std::uint32_t w, std::uint32_t h) {
    if (x >= width || y >= height || !w || !h) return;
    w = std::min(w, width - x);
    h = std::min(h, height - y);
    for (std::uint32_t row = 0; row < h; ++row) {
        const auto* src = frame + std::size_t(y + row) * width + x;
        auto* dst = reinterpret_cast<std::uint32_t*>(scanout + (height - 1 - y - row) * stride_bytes);
        for (std::uint32_t col = 0; col < w; ++col)
            rgb565_to_xrgb8888(src + col, dst + (width - 1 - x - col), 1);
    }
}

bool DrmDisplay::open(const std::string& device) {
    close();
    fd_ = ::open(device.c_str(), O_RDWR | O_CLOEXEC);
    if (fd_ < 0) { error_ = "open " + device + ": " + std::strerror(errno); return false; }
    if (ioctl(fd_, DRM_IOCTL_SET_MASTER, 0) != 0) { error_ = std::string("DRM master unavailable (another compositor running?): ") + std::strerror(errno); close(); return false; }
    drm_mode_card_res res{};                                   // two-call pattern: counts first, then arrays
    if (ioctl(fd_, DRM_IOCTL_MODE_GETRESOURCES, &res) != 0) { error_ = "GETRESOURCES failed"; close(); return false; }
    std::vector<std::uint32_t> connectors(res.count_connectors), crtcs(res.count_crtcs), encoders(res.count_encoders), fbs(res.count_fbs);
    res.connector_id_ptr = reinterpret_cast<std::uintptr_t>(connectors.data()); res.crtc_id_ptr = reinterpret_cast<std::uintptr_t>(crtcs.data());
    res.encoder_id_ptr = reinterpret_cast<std::uintptr_t>(encoders.data()); res.fb_id_ptr = reinterpret_cast<std::uintptr_t>(fbs.data());
    if (ioctl(fd_, DRM_IOCTL_MODE_GETRESOURCES, &res) != 0) { error_ = "GETRESOURCES (arrays) failed"; close(); return false; }
    for (std::uint32_t id : connectors) {
        drm_mode_get_connector c{}; c.connector_id = id;
        if (ioctl(fd_, DRM_IOCTL_MODE_GETCONNECTOR, &c) != 0 || c.connection != 1 || c.count_modes == 0) continue; // 1 = connected
        std::vector<drm_mode_modeinfo> modes(c.count_modes); std::vector<std::uint32_t> encs(c.count_encoders);
        c.modes_ptr = reinterpret_cast<std::uintptr_t>(modes.data()); c.encoders_ptr = reinterpret_cast<std::uintptr_t>(encs.data()); c.count_props = 0; c.props_ptr = 0; c.prop_values_ptr = 0;
        if (ioctl(fd_, DRM_IOCTL_MODE_GETCONNECTOR, &c) != 0) continue;
        std::vector<DisplayMode> list; for (auto& m : modes) list.push_back({m.hdisplay, m.vdisplay, m.vrefresh, (m.type & DRM_MODE_TYPE_PREFERRED) != 0});
        const int pick = pick_mode(list); if (pick < 0) continue;
        std::uint32_t crtc = 0;
        if (c.encoder_id) { drm_mode_get_encoder e{}; e.encoder_id = c.encoder_id; if (ioctl(fd_, DRM_IOCTL_MODE_GETENCODER, &e) == 0) crtc = e.crtc_id; }
        if (!crtc && !crtcs.empty()) crtc = crtcs[0];
        if (!crtc) continue;
        drm_mode_create_dumb d{}; d.width = modes[std::size_t(pick)].hdisplay; d.height = modes[std::size_t(pick)].vdisplay; d.bpp = 32;
        if (ioctl(fd_, DRM_IOCTL_MODE_CREATE_DUMB, &d) != 0) { error_ = "CREATE_DUMB failed"; close(); return false; }
        handle_ = d.handle; pitch_ = d.pitch; size_ = std::size_t(d.size); width_ = d.width; height_ = d.height;
        drm_mode_fb_cmd2 fb{}; fb.width = width_; fb.height = height_; fb.pixel_format = DRM_FORMAT_XRGB8888; fb.handles[0] = handle_; fb.pitches[0] = pitch_;
        if (ioctl(fd_, DRM_IOCTL_MODE_ADDFB2, &fb) != 0) { error_ = "ADDFB2 failed"; close(); return false; }
        fb_ = fb.fb_id;
        drm_mode_map_dumb m{}; m.handle = handle_;
        if (ioctl(fd_, DRM_IOCTL_MODE_MAP_DUMB, &m) != 0) { error_ = "MAP_DUMB failed"; close(); return false; }
        void* p = mmap(nullptr, size_, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, off_t(m.offset));
        if (p == MAP_FAILED) { error_ = "mmap failed"; close(); return false; }
        map_ = static_cast<std::uint8_t*>(p); std::memset(map_, 0, size_);
        drm_mode_crtc set{}; set.crtc_id = crtc; set.fb_id = fb_; set.set_connectors_ptr = reinterpret_cast<std::uintptr_t>(&id); set.count_connectors = 1; set.mode = modes[std::size_t(pick)]; set.mode_valid = 1;
        if (ioctl(fd_, DRM_IOCTL_MODE_SETCRTC, &set) != 0) { error_ = std::string("SETCRTC failed: ") + std::strerror(errno); close(); return false; }
        crtc_ = crtc; connector_ = id; return true;
    }
    error_ = "no connected connector with a mode"; close(); return false;
}
void DrmDisplay::blank() {
    if (!map_) return;
    std::memset(map_, 0, size_);
    notify(0, 0, width_, height_);
}
void DrmDisplay::present(const std::uint16_t* frame, std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h) {
    if (!map_ || x >= width_ || y >= height_ || !w || !h) return;
    w = std::min(w, width_ - x);
    h = std::min(h, height_ - y);
    if (half_turn_) {
        blit_half_turn(frame, width_, height_, map_, pitch_, x, y, w, h);
        notify(width_ - x - w, height_ - y - h, w, h);
    } else {
        blit_rect(frame, width_, map_, pitch_, x, y, w, h);
        notify(x, y, w, h);
    }
}
void DrmDisplay::notify(std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h) {
    // Drivers that copy the buffer to the screen on request (virtio-gpu under QEMU, USB and SPI panels) need this; others return ENOSYS.
    drm_clip_rect clip{std::uint16_t(x), std::uint16_t(y), std::uint16_t(std::min<std::uint32_t>(x + w, width_)), std::uint16_t(std::min<std::uint32_t>(y + h, height_))};
    drm_mode_fb_dirty_cmd dirty{}; dirty.fb_id = fb_; dirty.num_clips = 1; dirty.clips_ptr = reinterpret_cast<std::uintptr_t>(&clip);
    ioctl(fd_, DRM_IOCTL_MODE_DIRTYFB, &dirty);
}
void DrmDisplay::close() {
    if (map_) { munmap(map_, size_); map_ = nullptr; }
    if (fd_ >= 0) {
        if (fb_) { std::uint32_t id = fb_; ioctl(fd_, DRM_IOCTL_MODE_RMFB, &id); }
        if (handle_) { drm_mode_destroy_dumb d{}; d.handle = handle_; ioctl(fd_, DRM_IOCTL_MODE_DESTROY_DUMB, &d); }
        ioctl(fd_, DRM_IOCTL_DROP_MASTER, 0); ::close(fd_); fd_ = -1;
    }
    crtc_ = connector_ = fb_ = handle_ = width_ = height_ = pitch_ = 0; size_ = 0;
}
}
