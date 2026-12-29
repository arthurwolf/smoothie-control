#include "alarm_overlay.hpp"
#include "sc_platform/renderer.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/frame_admission.hpp"
#include <cmath>
namespace smoothie_control::platform {
bool Renderer::alarm_overlay_visible() const { return frame_ && platform::alarm_overlay_visible(*frame_); }
Status Renderer::present(std::shared_ptr<const RenderFrame> frame) {
    // Stage and invalidate here, but keep LVGL's actual refresh inside tick().
    // Application callbacks can present while scheduler events are still being
    // drained; rendering inline would observe a partially drained event batch.
    return stage_frame(std::move(frame));
}
Status Renderer::stage_frame(std::shared_ptr<const RenderFrame> shared) {
    if (!shared) return Status::failure("invalid_frame", "Frame is absent");
    const auto &frame = *shared;
    if (!surface_)
        return Status::failure("display_unavailable", "Renderer not initialized");
    // Geometry and canvas limits are admitted once where the frame is produced (frame_admission.hpp); this runs again
    // for the same frame when its assets arrive, so it keeps only the constant-time ceiling.
    if (const auto refused = frame_admission::node_count(frame))
        return Status::failure(refused->code, refused->message);
    if (editor_ && !platform::alarm_overlay_visible(frame) && (editor_->screen != frame.screen_instance_id || editor_->plugin != frame.plugin_session_id))
        cancel_editor();
    if (editor_ && !platform::alarm_overlay_visible(frame)) {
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
    const bool continues_painted_frame = frame_ && !recovery_visible_ && !dialog_ && !entry_ &&
        frame_->screen_instance_id && frame_->screen_instance_id == frame.screen_instance_id &&
        frame_->plugin_session_id == frame.plugin_session_id && frame.revision == frame_->revision + 1 &&
        frame_->viewport.width == frame.viewport.width && frame_->viewport.height == frame.viewport.height &&
        frame_->viewport.shape == frame.viewport.shape;
    const bool arrival = frame_ && shared == frame_ && !recovery_visible_ && !dialog_ && !entry_;
    std::vector<std::shared_ptr<AssetCache::Entry>> resolved;
    const bool preserve_recovery = recovery_visible_ && (platform::alarm_overlay_visible(frame) || alarm_overlay_visible());
    if (!preserve_recovery) {
        recovery_visible_ = false;
        recovery_choices_.clear();
        recovery_back_ = {};
        recovery_list_.reset();
    }
    // Most telemetry frames use exactly the same images. Build replacement
    // pins only after the first changed object. Keep the old pins through
    // planning so no image is released while its previous plan is in use.
    size_t matched = 0;
    auto pin = [&](std::shared_ptr<AssetCache::Entry> image) {
        if (!image) return;
        if (resolved.empty()) {
            if (matched < frame_assets_.size() && frame_assets_[matched] == image) {
                ++matched;
                return;
            }
            resolved.reserve(std::max(frame_assets_.size(), matched + 1));
            resolved.insert(resolved.end(), frame_assets_.begin(), frame_assets_.begin() + matched);
        }
        resolved.push_back(std::move(image));
    };
    if (frame.theme_tokens) theme_tokens(*frame.theme_tokens);
    for (const auto& node : frame.nodes) {
        if (node.asset) pin(assets_.find(*node.asset));
        for (const auto& draw : node.draw)
            if (draw.kind == DrawPrimitive::Kind::image) pin(assets_.find(interface_id_, draw.asset));
    }
    const bool same_assets = resolved.empty() && matched == frame_assets_.size();
    if (!same_assets && resolved.empty() && matched)
        resolved.assign(frame_assets_.begin(), frame_assets_.begin() + matched);
    const bool current = frame_ && plan_current();
    // A changed set of pinned assets can introduce scaled icons. Use the
    // same draw strips as a fresh screen, even for a late asset arrival.
    // Normal telemetry updates with unchanged assets still use dirty bands.
    const bool partial = current && same_assets && (continues_painted_frame || arrival);
    // A previous submission may still be awaiting its first refresh. Its invalidated
    // area will paint the latest frame, so it also needs the latest plans.
    const bool reuse = frame_ && partial && !refresh_requested_ && same_assets && frame.theme_tokens == frame_->theme_tokens;
    std::vector<Rect> arrivals;
    if (arrival && partial) {
        for (const auto &n : frame.nodes) {
            if (n.asset || std::any_of(n.draw.begin(), n.draw.end(), [](const auto &p) {
                    return p.kind == DrawPrimitive::Kind::image;
                })) arrivals.push_back(n.clip);
        }
    }
    const auto &damage = arrival ? arrivals : frame.dirty_regions;
    std::vector<dirty_bands::Box> ink;
#ifdef CONFIG_SC_DISPLAY_FULL_WIDTH_BANDS
    constexpr bool full_width = true;
#else
    constexpr bool full_width = false;
#endif
    const bool skip = reuse && damage.empty() && frame.nodes.size() == frame_->nodes.size();
    const bool sequential = board_.profile().panel == PanelKind::axs15231b;
    const bool regional = partial && !sequential && !skip && !damage.empty();
    const bool single = regional && damage.size() == 1;
    const bool need_ink = regional && !full_width;
    dirty_bands::Band band;
    if (single)
        band = dirty_bands::Band(damage.front(), frame.viewport.width, frame.viewport.height, full_width);
    auto collect_ink = [&] {
        if (single) {
            for (const auto &p : plan_) band.include(p.ink);
        } else {
            for (const auto &p : plan_) if (!p.ink.empty()) ink.push_back(p.ink);
        }
    };
    if (need_ink) {
        if (!single)
            ink.reserve(std::count_if(plan_.begin(), plan_.end(), [](const auto &p) { return !p.ink.empty(); }) * 2);
        collect_ink();
    }
    auto previous = std::move(frame_);
    frame_ = std::move(shared);
    if (!same_assets) frame_assets_.swap(resolved);
    if (!skip) plan_frame(reuse ? previous.get() : nullptr);
    if (need_ink) collect_ink();
    // Once per presented frame, not once per repaint strip (the diagnostics ring holds 64 entries).
    for (const auto &n : frame_->nodes)
        if (n.interaction.disabled_reason)
            diagnostics_.record("disabled_node", {"disabled", *n.interaction.disabled_reason});
    debug_present();
#if CONFIG_SC_BOARD_WS_349_BAR
    unchanged_rows_ = 0;
#endif
    if (!partial) {
        lv_obj_invalidate(surface_);
        refresh_requested_ = true;
    } else if (!skip && sequential) {
        const auto &panel = board_.profile();
        int top = 0;
        const auto b = dirty_bands::axs15231b_prefix(damage, panel.width, panel.height, &top);
        if (!b.empty()) {
            // Start a complete sequential transfer. LVGL still divides it
            // into strips that fit the draw buffer.
            lv_obj_invalidate(surface_);
            refresh_requested_ = true;
#if CONFIG_SC_BOARD_WS_349_BAR
            if (reuse && continues_painted_frame && !editor_) unchanged_rows_ = top;
#endif
        }
    } else if (regional) {
        auto invalidate = [&](dirty_bands::Box b) {
            if (b.empty()) return;
            const lv_area_t area{b.x1, b.y1, b.x2, b.y2};
            lv_obj_invalidate_area(surface_, &area);
            refresh_requested_ = true;
        };
        if (single) invalidate(band.area());
        else for (const auto &b : dirty_bands::bands(damage, frame.viewport.width, frame.viewport.height, ink, full_width))
            invalidate(b);
    }
    return {};
}
} // namespace smoothie_control::platform
