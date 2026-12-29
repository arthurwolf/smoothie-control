// DRM/KMS output through kernel dumb buffers (no libdrm, no GPU driver, works on Raspberry Pi vc4/v3d and on x86 KMS).
// The LVGL renderer produces RGB565; this converts to XRGB8888 in the scanout buffer and sets the CRTC.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace smoothie_control::linux_host {
struct DisplayMode { std::uint32_t width = 0, height = 0, refresh_hz = 0; bool preferred = false; };
/// Index of the mode to use: the first flagged preferred, else the largest area, -1 when empty.
int pick_mode(const std::vector<DisplayMode>& modes);
/// RGB565 to XRGB8888 with exact channel replication (0x1f -> 0xff).
void rgb565_to_xrgb8888(const std::uint16_t* src, std::uint32_t* dst, std::size_t count);
/// Copies a rectangle of a packed RGB565 frame (stride in pixels) into a mapped XRGB8888 buffer (stride in bytes).
void blit_rect(const std::uint16_t* frame, std::size_t frame_stride, std::uint8_t* scanout, std::size_t scanout_stride_bytes,
               std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h);
void blit_half_turn(const std::uint16_t* frame, std::uint32_t width, std::uint32_t height,
                    std::uint8_t* scanout, std::size_t stride_bytes, std::uint32_t x, std::uint32_t y,
                    std::uint32_t w, std::uint32_t h);

class DrmDisplay {
    bool half_turn_ = false;
    void notify(std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h);
    int fd_ = -1; std::uint32_t crtc_ = 0, connector_ = 0, fb_ = 0, handle_ = 0, width_ = 0, height_ = 0, pitch_ = 0; std::size_t size_ = 0;
    std::uint8_t* map_ = nullptr; std::string error_;
public:
    DrmDisplay() = default; ~DrmDisplay() { close(); }
    DrmDisplay(const DrmDisplay&) = delete; DrmDisplay& operator=(const DrmDisplay&) = delete;
    /// Opens `device` (e.g. /dev/dri/card0), takes DRM master, picks the first connected connector and its preferred mode.
    bool open(const std::string& device);
    /// Paints a rectangle of an RGB565 frame whose width is width() (stride in pixels).
    void present(const std::uint16_t* frame, std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h);
    void blank();
    void half_turn(bool enabled) { half_turn_ = enabled; }
    void close();
    std::uint32_t width() const { return width_; } std::uint32_t height() const { return height_; }
    const std::string& error() const { return error_; }
};
}
