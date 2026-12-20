#pragma once
#include "sc_platform/frame_admission.hpp"
namespace smoothie_control::platform {
inline bool alarm_overlay_visible(const RenderFrame &frame) {
    return frame_admission::alarm_overlay(frame);
}
}
