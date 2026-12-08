#include "sc_platform/renderer.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/frame_admission.hpp"
#include <cmath>
namespace smoothie_control::platform {
Status Renderer::present(RenderFrame frame) {
    // Stage and invalidate here, but keep LVGL's actual refresh inside tick().
    // Application callbacks can present while scheduler events are still being
    // drained; rendering inline would observe a partially drained event batch.
    return stage_frame(std::move(frame));
}
Status Renderer::stage_frame(RenderFrame frame) {
    if (!surface_)
        return Status::failure("display_unavailable", "Renderer not initialized");
    // Geometry and canvas limits are admitted once where the frame is produced (frame_admission.hpp); this runs again
    // for the same frame when its assets arrive, so it keeps only the constant-time ceiling.
    if (frame.nodes.size() > frame_admission::node_ceiling)
        return Status::failure("resource_limit", "Render node ceiling");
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
    const bool continues_painted_frame = !recovery_visible_ && !dialog_ && !entry_ &&
        frame_.screen_instance_id && frame_.screen_instance_id == frame.screen_instance_id &&
        frame_.plugin_session_id == frame.plugin_session_id && frame.revision == frame_.revision + 1 &&
        frame_.viewport.width == frame.viewport.width && frame_.viewport.height == frame.viewport.height &&
        frame_.viewport.shape == frame.viewport.shape;
    const size_t previous_asset_count = frame_assets_.size();
    recovery_visible_ = false;
    recovery_choices_.clear();
    recovery_back_ = {};
    recovery_list_.reset();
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
                if (auto asset = assets_.find({interface_id_, p.asset}))
                    frame_assets_.push_back(std::move(asset));
    const bool partial = continues_painted_frame && frame_assets_.size() == previous_asset_count;
    // The text of both frames is needed for the bands: a run that overhangs its node must be repainted whole, and
    // cleared where the frame being left drew it.
    auto previous = std::move(plan_);
    frame_ = std::move(frame);
    plan_frame();
    std::vector<lv_area_t> dirty;
    if (partial) {
        // Two pixels cover the focus ring and anti-aliased edges; the repaint repaints every node under the area.
        // CONFIG_SC_DISPLAY_FULL_WIDTH_BANDS keeps the earlier full-width bands: a title repainted from a narrow area
        // was once observed on the device with its first letters missing, and the cause is not established.
#ifdef CONFIG_SC_DISPLAY_FULL_WIDTH_BANDS
        constexpr bool full_width = true;
#else
        constexpr bool full_width = false;
#endif
        std::vector<dirty_bands::Box> ink;
        for (const auto *plans : {&previous, &plan_})
            for (const auto &p : *plans)
                if (!p.ink.empty())
                    ink.push_back(p.ink);
        for (const auto &b : dirty_bands::bands(frame_.dirty_regions, frame_.viewport.width, frame_.viewport.height, ink,
                                                full_width))
            dirty.push_back({b.x1, b.y1, b.x2, b.y2});
    }
    // Once per presented frame, not once per repaint strip (the diagnostics ring holds 64 entries).
    for (const auto &n : frame_.nodes)
        if (n.interaction.disabled_reason)
            diagnostics_.record("disabled_node", {"disabled", *n.interaction.disabled_reason});
    debug_present();
    if (!partial) {
        lv_obj_invalidate(surface_);
        refresh_requested_ = true;
    } else {
        for (const auto &area : dirty)
            lv_obj_invalidate_area(surface_, &area);
        if (!dirty.empty())
            refresh_requested_ = true;
    }
    return {};
}
} // namespace smoothie_control::platform
