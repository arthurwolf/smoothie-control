#pragma once

#include <smoothie_control/core.hpp>
#include <deque>
#include <memory>

namespace smoothie_control::linux_host {

// Keep the old runtime and the saved interface until the replacement has
// produced a frame. A trial can read content and prepare pixels. Never
// replay startup writes, machine commands or other actions at publication.
struct InterfaceTrial {
    std::unique_ptr<Runtime> runtime;
    ThemeTokens theme;
    std::vector<CoreEffect> effects;
};

template<class Reader>
std::optional<InterfaceTrial> prepare_interface(const RuntimeConfig& config, const CoreStart& start,
                                                std::uint64_t& now, Reader read,
                                                const MachineSnapshot* machine = nullptr) {
    auto created = create_runtime(config);
    if (!created.ok) return {};
    InterfaceTrial trial{std::move(created.value), config.theme, {}};
    std::deque<CoreEffect> pending;
    auto dispatch = [&](CoreEvent event) {
        auto result = trial.runtime->dispatch(event);
        if (!result.ok || result.value.size() > config.limits.max_pending_effects ||
            pending.size() > config.limits.max_pending_effects - result.value.size()) return false;
        for (auto& effect : result.value) pending.push_back(std::move(effect));
        return true;
    };
    if (machine && !dispatch({++now, CoreMachineSnapshot{*machine}})) return {};
    if (!dispatch({++now, start})) return {};
    std::size_t reads = 0;
    bool rendered = false;
    while (!pending.empty()) {
        auto effect = std::move(pending.front());
        pending.pop_front();
        if (const auto* request = std::get_if<ReadContent>(&effect)) {
            Bytes bytes;
            if (++reads > config.limits.max_navigation_depth + config.limits.max_theme_depth ||
                request->interface_id != start.interface_id || !read(request->path, bytes) ||
                bytes.size() > request->max_bytes ||
                !dispatch({++now, ContentLoaded{request->key, request->path, std::move(bytes)}}))
                return {};
            continue;
        }
        if (const auto* render = std::get_if<Render>(&effect))
            rendered = !render->frame().nodes.empty();
        // An on_enter action must not inherit the operator's earlier click
        // on the interface chooser. Reject the entire trial before saving it.
        if (!std::holds_alternative<Render>(effect) && !std::holds_alternative<Diagnostic>(effect) &&
            !std::holds_alternative<RequestCompleted>(effect)) return {};
        if (trial.effects.size() >= config.limits.max_pending_effects) return {};
        trial.effects.push_back(std::move(effect));
    }
    const auto state = trial.runtime->get_snapshot();
    if (!rendered || state.interface_id != start.interface_id || !state.screen_id ||
        state.screen_id == "system_capability_placeholder" ||
        state.lifecycle == ScreenLifecycle::failed || state.last_error) return {};
    return trial;
}

} // namespace smoothie_control::linux_host
