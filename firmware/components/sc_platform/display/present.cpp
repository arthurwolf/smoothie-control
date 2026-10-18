#include "sc_platform/renderer.hpp"
#include "sc_platform/debug.hpp"
#include <cmath>
#include <esp_log.h>
namespace smoothie_control::platform {
Status Renderer::present(RenderFrame frame) {
    if (!surface_)
        return Status::failure("display_unavailable", "Renderer not initialized");
    if (frame.nodes.size() > 1024)
        return Status::failure("resource_limit", "Render node ceiling");
    for (const auto &n : frame.nodes) {
        for (double v :
             {n.bounds.x, n.bounds.y, n.bounds.width, n.bounds.height, n.clip.x, n.clip.y, n.clip.width, n.clip.height})
            if (!std::isfinite(v) || std::abs(v) > 32767)
                return Status::failure("render_geometry_invalid", n.id);
        if (n.draw.size() > 4096)
            return Status::failure("resource_limit", "Canvas draw ceiling");
        // Canvas geometry is untrusted numbers (plugin and package content): the painter casts them to int32
        // coordinates, so a NaN, infinity or huge value is refused here, like the canvas reference's draw_geometry.
        for (const auto &p : n.draw) {
            if (p.points.size() > 4096)
                return Status::failure("resource_limit", "Canvas point ceiling");
            for (double v : {p.x, p.y, p.width, p.height, p.radius, p.start_angle, p.end_angle, p.thickness, p.rx, p.ry})
                if (!std::isfinite(v) || std::abs(v) > 1e7)
                    return Status::failure("render_geometry_invalid", n.id);
            for (const auto &point : p.points)
                if (!std::isfinite(point.x) || !std::isfinite(point.y) || std::abs(point.x) > 1e7 || std::abs(point.y) > 1e7)
                    return Status::failure("render_geometry_invalid", n.id);
        }
    }
    if (editor_ && (editor_->screen != frame.screen_instance_id || editor_->plugin != frame.plugin_session_id))
        cancel_editor();
    if (editor_) {
        auto node = std::find_if(frame.nodes.begin(), frame.nodes.end(),
                                 [&](const auto &n) { return n.id == editor_->node_id; });
        if (node == frame.nodes.end() || !node->interaction.enabled ||
            node->kind != (editor_->numeric ? PrimitiveKind::number_input : PrimitiveKind::text_input))
            cancel_editor();
    }
    // Partial repaint (bounded refresh cost): the engine computes dirty_regions against its previous frame, so they are
    // only valid when this is the very next revision of the same screen as the frame this host painted last, nothing
    // else (recovery shell, dialog, editor, keyboard) is painted on top, and the set of resolved assets is unchanged.
    // Anything else repaints the whole surface. A scroll-more blip then costs one pill, not 360x360 pixels at 20 fps.
    const bool continues_painted_frame = !recovery_visible_ && !dialog_ && !editor_ && !keyboard_visible_ &&
        frame_.screen_instance_id && frame_.screen_instance_id == frame.screen_instance_id &&
        frame_.plugin_session_id == frame.plugin_session_id && frame.revision == frame_.revision + 1 &&
        frame_.viewport.width == frame.viewport.width && frame_.viewport.height == frame.viewport.height &&
        frame_.viewport.shape == frame.viewport.shape;
    const size_t previous_asset_count = frame_assets_.size();
    recovery_visible_ = false;
    recovery_choices_.clear();
    // The single UI owner calls present only between completed LVGL handler turns.
    frame_assets_.clear();
    for (const auto &n : frame.nodes)
        if (n.asset)
            if (auto asset = assets_.find(*n.asset))
                frame_assets_.push_back(std::move(asset));
    if (frame.theme_tokens)
        theme_tokens(*frame.theme_tokens);
    for (const auto &n : frame.nodes)
        for (const auto &p : n.draw)
            if (p.kind == DrawPrimitive::Kind::image)
                if (auto asset = assets_.find({package_revision_, p.asset}))
                    frame_assets_.push_back(std::move(asset));
    if(frame_.screen_instance_id!=frame.screen_instance_id)
        ESP_LOGI("sc_display","Present screen %lu: %u nodes",static_cast<unsigned long>(frame.screen_instance_id.value_or(0)),static_cast<unsigned>(frame.nodes.size()));
    const bool partial = continues_painted_frame && frame_assets_.size() == previous_asset_count;
    std::vector<lv_area_t> dirty;
    if (partial) {
        const double width = frame.viewport.width, height = frame.viewport.height;
        for (const auto &r : frame.dirty_regions) {
            // Two pixels cover the focus ring and anti-aliased edges; the repaint repaints every node under the area.
            // Full-width bands: a text run can start left of its measured box, and a title repainted from a narrow
            // area was observed on the device with its first letters missing. A band costs a few more pixels per
            // flush than the exact box but can never clip a glyph run at its left or right edge.
            const double x1 = 0, y1 = std::max(0.0, std::floor(r.y) - 2);
            const double x2 = width, y2 = std::min(height, std::ceil(r.y + r.height) + 2);
            if (!(r.width >= 0) || !(r.height >= 0) || x2 <= x1 || y2 <= y1)
                continue;
            if (x1 <= 0 && y1 <= 0 && x2 >= width && y2 >= height) {
                dirty.clear();
                dirty.push_back({0, 0, int32_t(width) - 1, int32_t(height) - 1});
                break;
            }
            dirty.push_back({int32_t(x1), int32_t(y1), int32_t(x2) - 1, int32_t(y2) - 1});
        }
    }
    frame_ = std::move(frame);
    debug_present();
    if (!partial)
        lv_obj_invalidate(surface_);
    else
        for (const auto &area : dirty)
            lv_obj_invalidate_area(surface_, &area);
    return {};
}
} // namespace smoothie_control::platform
