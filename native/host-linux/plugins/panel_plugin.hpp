#pragma once
#include <smoothie_control/core.hpp>
#include "../src/screen_source_manifest.hpp"
#include <memory>

namespace smoothie_control::linux_host {

// Only the bundled, digest-pinned scene fixture is admitted. No machine, file,
// navigation, sound or state effects can cross this boundary.
class PanelPlugin {
public:
    struct Update {
        std::optional<PluginScene> scene;
        std::optional<Result<JsonValue>> finished;
    };
    PanelPlugin() = default;
#ifdef SC_PI_PLUGIN_TEST
    explicit PanelPlugin(std::string path) : helper_path_(std::move(path)) {}
    static bool idle_for_test() noexcept;
#endif
    ~PanelPlugin();
    PanelPlugin(const PanelPlugin&) = delete;
    PanelPlugin& operator=(const PanelPlugin&) = delete;
    bool start(const std::string& root, const ScreenSourceManifest& sources, const RuntimeSnapshot& screen,
               U32 runtime, const CorePluginRequest& request);
    bool active() const { return bool(state_); }
    bool owns(RequestKey key) const { return state_ && key == request_; }
    bool current(U32 runtime, const RuntimeSnapshot& snapshot) const;
    void input(const CorePluginInput& input);
    std::optional<Update> take();
    void accepted(const RuntimeSnapshot& screen, RequestKey key, Result<JsonValue> result);
    void cancel();
    RequestKey request() const { return request_; }
    U32 scope() const { return scope_; }
private:
    struct State;
    const std::string helper_path_ = "/usr/libexec/smoothie-plugin-guest";
    std::shared_ptr<State> state_;
    U32 runtime_ = 0, owner_ = 0, scope_ = 0;
    RequestKey request_{};
    bool showing_ = false;
};

} // namespace smoothie_control::linux_host
