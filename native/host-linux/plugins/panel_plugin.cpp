#include "panel_plugin.hpp"
#include "guest_process.hpp"
#include "../src/pi_screen_check.hpp"
#include <condition_variable>
#include <thread>
#include <atomic>
#include <mutex>

namespace smoothie_control::linux_host {
namespace {
std::atomic_bool worker_active{false};
constexpr char package_root[] = "data/screens/src/plugin-hello/";
constexpr char interface_name[] = "sd:plugin-hello";

constexpr RequestKey loading{2, 1}, starting{2, 2};
using Clock = std::chrono::steady_clock;
using Outcome = Result<JsonValue>;

Outcome error(const char* code) {
    return Outcome::failure(sc_error(code, "Plugin stopped. Return to the interface and try again."));
}
}

#ifdef SC_PI_PLUGIN_TEST
bool PanelPlugin::idle_for_test() noexcept { return !worker_active.load(); }
#endif

struct PanelPlugin::State {
    std::string helper;
    std::mutex mutex;
    std::condition_variable ready;
    bool stopped = false;
    bool overflow = false;
    std::deque<PluginInput> inputs;
    std::optional<PluginHostResponse> response;
    std::optional<Update> output;
    std::optional<RequestKey> awaiting;
    std::uint64_t visible_revision = 0;
    std::uint64_t proposed_revision = 0;
    U32 scope = 0;
    std::string root, package_hash, module_hash, home_hash;
    Clock::time_point created = Clock::now();

    void finish(Outcome result) {
        std::lock_guard<std::mutex> guard(mutex);
        if (!stopped) output = Update{{}, std::move(result)};
        stopped = true;
    }

    bool running() {
        std::lock_guard<std::mutex> guard(mutex);
        return !stopped && !overflow;
    }

    std::optional<Bytes> load() {
        PiRecordDirectory directory(root);
        const std::string base = package_root;
        auto metadata = checked_screen_source(directory.fd(), base + "package.yaml", package_hash, 65536);
        if (!metadata || !checked_screen_source(directory.fd(), base + "home.yaml", home_hash, 65536)) return {};
        auto parsed = decode_package_metadata(*metadata, Limits{});
        if (!parsed.ok || parsed.value.package_id != "hello" || parsed.value.entry_screen != "home.yaml" ||
            parsed.value.plugins.size() != 1) return {};
        const auto& declaration = parsed.value.plugins.front();
        if (declaration.id != "hello" || declaration.wasm_path != "plugins/hello.wasm" ||
            declaration.permissions != std::vector<std::string>{"scene"} || !declaration.limits.empty()) return {};
        return checked_screen_source(directory.fd(), base + declaration.wasm_path, module_hash, guest::limit);
    }

    bool present(SceneChanged scene) {
        if (scene.session_id != 1 || !scene.key || !scene.scene_revision ||
            scene.screen.id != "hello" || scene.key->session_id != 1) return false;
        std::lock_guard<std::mutex> guard(mutex);
        if (stopped || awaiting || output || *scene.scene_revision <= visible_revision) return false;
        // Recreate only the pinned demo's text. No guest action, binding,
        // frame, asset or expression is installed in the operator runtime.
        const auto& children = scene.screen.root.children;
        if (children.size() != 1 || children[0].kind != PrimitiveKind::text ||
            !children[0].text || children[0].text->size() > 160) return false;
        ScreenDefinition panel;
        panel.id = "hello";
        panel.root.id = "plugin-panel";
        panel.root.layout.gap = 8;
        NodeDefinition label;
        label.id = "plugin-message";
        label.kind = PrimitiveKind::text;
        label.text = children[0].text;
        label.layout.grow = 1;
        panel.root.children.push_back(std::move(label));
        NodeDefinition back;
        back.id = "plugin-back";
        back.kind = PrimitiveKind::button;
        back.layout.min_height = 48;
        back.text = "Back";
        back.events["activate"].push_back(Action{});
        panel.root.children.push_back(std::move(back));
        awaiting = scene.key;
        proposed_revision = *scene.scene_revision;
        // Worker-local request numbers restart with each interpreter. Make
        // the acknowledgement identity unique across re-entry as well.
        const RequestKey callback{scope, scene.key->request_id};
        output = Update{PluginScene{scope, std::move(panel), callback, proposed_revision}, {}};
        ready.notify_one();
        return true;
    }

    void execute() {
        auto module = load();
        if (!module || !running()) return finish(error("plugin_integrity"));
        PluginConfig config;
        config.capability_policy["scene"] = true;
        auto made = create_plugin_service(config);
        if (!made.ok) return finish(Outcome::failure(made.error));
        auto engine = std::make_shared<guest::Process>(helper);
        auto* owner = plugins::owned_service(*made.value);
        if (!owner || !plugins::bind_engine(*owner, engine).ok) return finish(error("plugin_binding"));
        auto& service = *made.value;
        const auto time = [&] {
            return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-created).count());
        };
        if (time() >= 5000) return finish(error("plugin_load_expired"));
        PluginLoad load;
        load.plugin_id = "hello";
        load.asset = {interface_name, "plugins/hello.wasm"};
        load.permissions = {"scene"};
        load.byte_length = module->size();
        load.package_id = "hello";
        auto pending = service.dispatch({time(), PluginRequestEvent{loading, std::move(load)}});
        if (!pending.ok || pending.value.size() != 1) return finish(error("plugin_loading"));
        auto read = std::get_if<ReadPluginAsset>(&pending.value.front());
        if (!read || !(read->key == loading) || read->asset.interface_id != interface_name ||
            read->asset.path != "plugins/hello.wasm" || module->size() > read->max_bytes)
            return finish(error("plugin_asset"));
        PluginAssetCompletion completion;
        completion.key = loading;
        completion.package_id = "hello";
        completion.integrity_verified = completion.trusted = true;
        completion.result = Result<Bytes>::success(std::move(*module));
        pending = complete_plugin_asset(service, completion, time());
        bool started = false;
        U32 serial = 3;
        while (running()) {
            if (!pending.ok) return finish(Outcome::failure(pending.error));
            bool launch = false;
            for (auto& effect : pending.value) {
                if (auto* done = std::get_if<RequestCompleted>(&effect)) {
                    if (!done->result.ok || done->key == starting) return finish(std::move(done->result));
                    if (done->key == loading && !started) launch = true;
                } else if (auto* scene = std::get_if<SceneChanged>(&effect)) {
                    if (!present(std::move(*scene))) return finish(error("plugin_scene_rejected"));
                } else if (!std::holds_alternative<RetireScope>(effect)) {
                    return finish(error("plugin_effect_denied"));
                }
            }
            if (launch) {
                PluginCapabilitySnapshot grants;
                grants.declared = grants.host = grants.user = grants.machine = {"scene"};
                grants.revision = 1;
                if (!set_plugin_capabilities(service, 1, grants).ok) return finish(error("plugin_grants"));
                started = true;
                pending = service.dispatch({time(), PluginRequestEvent{starting,
                    PluginStart{"hello", "main", JsonValue::Object{}}}});
                continue;
            }
            pending.value.clear();
            if (auto event = engine->take()) {
                event->now_ms = time();
                pending = service.dispatch(*event);
                continue;
            }
            if (engine->busy()) { engine->pump(); continue; }
            std::unique_lock<std::mutex> lock(mutex);
            if (!ready.wait_for(lock, std::chrono::milliseconds(250), [&] {
                    return stopped || overflow || response || (!awaiting && !inputs.empty());
                })) {
                lock.unlock();
                if (!engine->alive()) return finish(error("plugin_child_exit"));
                continue;
            }
            if (stopped || overflow) break;
            PluginRequest request;
            if (response) {
                if (response->result.ok) visible_revision = proposed_revision;
                request = std::move(*response);
                response.reset();
                awaiting.reset();
            } else {
                request = std::move(inputs.front());
                inputs.pop_front();
                if (std::get<PluginInput>(request).scene_revision != visible_revision) continue;
            }
            lock.unlock();
            if (!serial) return finish(error("plugin_request_limit"));
            pending = service.dispatch({time(), PluginRequestEvent{{2, serial++}, std::move(request)}});
        }
        service.dispose();
        engine->dispose();
        finish(error("plugin_canceled"));
    }
};

PanelPlugin::~PanelPlugin() { cancel(); }

bool PanelPlugin::start(const std::string& root, const ScreenSourceManifest& sources,
                        const RuntimeSnapshot& screen, U32 runtime, const CorePluginRequest& request) {
    const auto* start = std::get_if<PluginStart>(&request.request);
    if (state_ || !start || start->plugin_id != "hello" || start->entry != "main" ||
        screen.shutdown || screen.session_id != request.key.session_id || !screen.screen_instance_id ||
        screen.interface_id != interface_name || screen.screen_path != "home.yaml" ||
        screen.screen_id != "home" || !screen.screen_source_sha256 || scope_ == 0x7fffffffu) return false;
    if (start->payload) {
        const auto* payload = std::get_if<JsonValue::Object>(&start->payload->data);
        if (!payload || !payload->empty()) return false;
    }
    const std::string base = package_root;
    const auto package = sources.entries().find(base + "package.yaml");
    if (package == sources.entries().end() ||
        !sources.matches(base + "home.yaml", *screen.screen_source_sha256) ||
        !sources.matches(base + "plugins/hello.wasm", guest::reference_digest)) return false;

    auto state = std::make_shared<State>();
    state->helper = helper_path_;
    state->root = root;
    state->package_hash = package->second;
    state->home_hash = *screen.screen_source_sha256;
    state->module_hash = guest::reference_digest;
    state->scope = scope_ ? scope_ + 1 : 0x40000001u;
    // A canceled read can still be blocked in the kernel. Do not accumulate
    // blocked threads or let one outlive any referenced display resources.
    if (worker_active.exchange(true)) return false;
    try {
        std::thread([state] {
            try { state->execute(); }
            catch (...) { state->finish(error("plugin_worker")); }
            worker_active.store(false);
        }).detach();
    } catch (...) {
        worker_active.store(false);
        return false;
    }
    runtime_ = runtime;
    scope_ = state->scope;
    owner_ = *screen.screen_instance_id;
    request_ = request.key;
    showing_ = false;
    state_ = std::move(state);
    return true;
}

bool PanelPlugin::current(U32 runtime, const RuntimeSnapshot& screen) const {
    return state_ && !screen.shutdown && runtime == runtime_ && screen.session_id == request_.session_id &&
           screen.interface_id == interface_name && screen.screen_instance_id == owner_ &&
           screen.screen_id == (showing_ ? "hello" : "home");
}

void PanelPlugin::input(const CorePluginInput& input) {
    if (!state_ || !showing_ || input.plugin_session_id != scope_) return;
    // Navigation belongs to the host. A redraw during a touch would invalidate
    // capture before release. Only forward discrete, non-navigation input.
    using K = InputEvent::Kind;
    if (input.event.kind != K::focus_next && input.event.kind != K::focus_previous &&
        input.event.kind != K::adjust && input.event.kind != K::activate) return;
    std::lock_guard<std::mutex> guard(state_->mutex);
    if (state_->stopped || state_->overflow || input.scene_revision != state_->proposed_revision) return;
    if (state_->inputs.size() >= 16) state_->overflow = true;
    else {
        // Do not leak keyboard text or control IDs into the guest. The
        // reference guest only needs the discrete event and adjustment.
        InputEvent event;
        event.kind = input.event.kind;
        if (event.kind == K::adjust) event.delta = input.event.delta;
        state_->inputs.push_back(PluginInput{1, std::move(event), input.scene_revision});
    }
    state_->ready.notify_one();
}

std::optional<PanelPlugin::Update> PanelPlugin::take() {
    if (!state_) return {};
    std::lock_guard<std::mutex> guard(state_->mutex);
    if (!showing_ && Clock::now() - state_->created >= std::chrono::seconds(5))
        return Update{{}, error("plugin_load_expired")};
    if (state_->overflow) return Update{{}, error("plugin_input_overflow")};
    return std::exchange(state_->output, std::nullopt);
}

void PanelPlugin::accepted(const RuntimeSnapshot& screen, RequestKey key, Outcome result) {
    if (!state_) return;
    std::lock_guard<std::mutex> guard(state_->mutex);
    if (key.session_id != scope_ || state_->stopped || state_->response || !state_->awaiting ||
        state_->awaiting->request_id != key.request_id || screen.shutdown ||
        screen.session_id != request_.session_id || screen.interface_id != interface_name) return;
    if (result.ok && (screen.screen_id != "hello" || !screen.screen_instance_id ||
                      (showing_ && screen.screen_instance_id != owner_))) return;
    if (result.ok && screen.screen_instance_id) {
        showing_ = true;
        owner_ = *screen.screen_instance_id;
    }
    PluginHostResponse response;
    response.key = *state_->awaiting;
    response.result = std::move(result);
    state_->response = std::move(response);
    state_->ready.notify_one();
}

void PanelPlugin::cancel() {
    auto state = std::move(state_);
    if (!state) return;
    std::lock_guard<std::mutex> guard(state->mutex);
    state->stopped = true;
    state->ready.notify_one();
}

} // namespace smoothie_control::linux_host
