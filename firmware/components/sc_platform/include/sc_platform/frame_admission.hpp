#pragma once
#include <smoothie_control/contracts.hpp>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
// Size and geometry admission of a frame. The painter casts node and canvas numbers to int32 coordinates, so a NaN,
// infinity or huge value is refused before it can reach it. This runs once where the frame is produced
// (Application::frame); present() runs again for the same frame whenever an asset arrives and only keeps the O(1)
// node ceiling. No LVGL or platform types, so the host tests exercise every refusal.
namespace smoothie_control::platform::frame_admission {
inline constexpr std::size_t node_ceiling = 1024, draw_ceiling = 4096, point_ceiling = 4096;
inline constexpr double node_limit = 32767, canvas_limit = 1e7;
struct Refusal {
    std::string code, message;
};
// Identify the core's complete alarm layer for ownerless frame admission.
inline bool alarm_overlay(const RenderFrame &frame) {
    static constexpr const char *ids[] = {"~alarm.backdrop", "~alarm.panel", "~alarm.title", "~alarm.reason", "~alarm.unlock", "~alarm.home"};
    constexpr std::size_t count = sizeof(ids) / sizeof(ids[0]);
    if (frame.nodes.size() == count) {
        bool match = true;
        for (std::size_t i = 0; i < count; ++i) match = match && frame.nodes[i].id == ids[i];
        if (match) return true;
    }
    if (frame.nodes.size() < 4 || frame.nodes.size() > 10 || frame.nodes[0].id != "~home.backdrop" ||
        frame.nodes[1].id != "~home.panel" || frame.nodes[2].id != "~home.title" || frame.nodes.back().id != "~home.cancel") return false;
    constexpr std::string_view prefix = "~home.axis.";
    constexpr std::string_view axes = "XYZABC";
    unsigned seen = 0;
    for (std::size_t i = 3; i + 1 < frame.nodes.size(); ++i) {
        const std::string_view id = frame.nodes[i].id;
        if (id.size() != prefix.size() + 1 || id.substr(0, prefix.size()) != prefix) return false;
        const auto axis = axes.find(id.back());
        if (axis == axes.npos || (seen & (1u << axis))) return false;
        seen |= 1u << axis;
    }
    return true;
}
// Core frames belong to a content screen; native recovery and chooser shells
// have no core owner and must not be replaced by pre-start invalidations.
inline bool current_screen_owner(const RenderFrame &frame, const RuntimeSnapshot &snapshot) {
    return (frame.screen_instance_id.has_value() && frame.screen_instance_id == snapshot.screen_instance_id) ||
           (!frame.screen_instance_id && !snapshot.screen_instance_id && alarm_overlay(frame));
}
inline std::optional<Refusal> node_count(const RenderFrame &frame) {
    if (frame.nodes.size() > node_ceiling)
        return Refusal{"resource_limit", "Render node ceiling"};
    return std::nullopt;
}
inline std::optional<Refusal> refusal(const RenderFrame &frame) {
    if (auto refused = node_count(frame))
        return refused;
    for (const auto &n : frame.nodes) {
        for (double v :
             {n.bounds.x, n.bounds.y, n.bounds.width, n.bounds.height, n.clip.x, n.clip.y, n.clip.width, n.clip.height})
            if (!std::isfinite(v) || std::abs(v) > node_limit)
                return Refusal{"render_geometry_invalid", n.id};
        if (n.draw.size() > draw_ceiling)
            return Refusal{"resource_limit", "Canvas draw ceiling"};
        // Canvas geometry is untrusted numbers (plugin and package content), like the canvas reference's draw_geometry.
        for (const auto &p : n.draw) {
            if (p.points.size() > point_ceiling)
                return Refusal{"resource_limit", "Canvas point ceiling"};
            for (double v : {p.x, p.y, p.width, p.height, p.radius, p.start_angle, p.end_angle, p.thickness, p.rx, p.ry})
                if (!std::isfinite(v) || std::abs(v) > canvas_limit)
                    return Refusal{"render_geometry_invalid", n.id};
            for (const auto &point : p.points)
                if (!std::isfinite(point.x) || !std::isfinite(point.y) || std::abs(point.x) > canvas_limit ||
                    std::abs(point.y) > canvas_limit)
                    return Refusal{"render_geometry_invalid", n.id};
        }
    }
    return std::nullopt;
}
} // namespace smoothie_control::platform::frame_admission
