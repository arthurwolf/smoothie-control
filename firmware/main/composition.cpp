#include "sc_platform/bulk_memory.hpp"
#include "composition.hpp"
#include "sc_platform/interface_recovery_order.hpp"
#include "sc_platform/screen_edit.hpp"
#include "sc_platform/sd_fonts.hpp"
#include "sc_platform/validation_worker_budget.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/recovery_boot.hpp"
#include "sc_platform/frame_admission.hpp"
#include "sc_platform/gesture_preferences.hpp"
#if CONFIG_SC_USB_COMPOSITE
#include "sc_platform/usb_storage.hpp"
#endif
#include "accounting.hpp"
#include "sdkconfig.h"
#include "sc_platform/builtin_demo.hpp"
#include "sc_platform/demo_validation.hpp"
#include <esp_app_desc.h>
#include <esp_system.h>
#include <cstring>
#include <esp_heap_caps.h>
#include <esp_log.h>
// The C6 has no PSRAM and about 350 KiB of heap, and its Wasm and audio engines are off: worker stacks are heap-allocated, so they are sized down there.
#if defined(CONFIG_IDF_TARGET_ESP32C6)
#define SC_STACK(full, small) (small)

#else
#define SC_STACK(full, small) (full)
#endif
namespace smoothie_control::platform {
// Placeholder until the real documentation page exists.
constexpr const char *kSdDataDocumentationUrl = "https://example.com/smoothie-control/docs/sd-card-data";
#if defined(CONFIG_SC_S3_USB_LOCAL_ONLY) && CONFIG_SC_S3_USB_LOCAL_ONLY
constexpr bool kS3UsbLocalOnly=true;
#else
constexpr bool kS3UsbLocalOnly=false;
#endif
#if CONFIG_SC_DEBUG_TRACE
// Optional debug-only native-core hook: keeps platform tracing out of its API.
extern "C" void sc_runtime_profile_stage(const char* stage,std::uint64_t duration) {
    debug_record(stage,duration);
}
#endif
namespace {
Bytes executable_identity() {
    const auto* description=esp_app_get_description();
    return Bytes(description->app_elf_sha256,description->app_elf_sha256+32);
}
bool running_ota_valid() {
#if CONFIG_SC_BOARD_EMULATED
    return false;
#else
    const auto* running=esp_ota_get_running_partition();
    esp_ota_img_states_t state{};
    return running && esp_ota_get_state_partition(running,&state)==ESP_OK &&
           state==ESP_OTA_IMG_VALID;
#endif
}
}

namespace {
ScError canonical(const Status &s) {
    return sc_error(s.code, s.message);
}
void trace_asset_failure(const std::string& path, const std::string& code, uint64_t revision) {
    // Correlate with the pinned manifest offline without copying content paths,
    // error messages or payloads into the bounded console ring. FNV-1a is an
    // identifier only, not an integrity check; storage still verifies SHA-256.
    const auto fingerprint=[](const std::string& value) {
        uint64_t hash=14695981039346656037ULL;
        for(const unsigned char byte:value){hash^=byte;hash*=1099511628211ULL;}
        return hash;
    };
    debug_record("asset_failed", 0, revision);
    debug_record("asset_path_hash", 0, fingerprint(path));
    // A cached failure has no new error result. Do not invent a cause for it.
    if(!code.empty())debug_record("asset_code_hash", 0, fingerprint(code));
}
Result<JsonValue> json_result(const Status &s) {
    return s.ok() ? Result<JsonValue>::success(JsonValue{}) : Result<JsonValue>::failure(canonical(s));
}
OperationId operation_id(RequestKey key) {
    return {key.session_id, key.request_id};
}
template <class... T> struct Visitor : T... {
    using T::operator()...;
};
template <class... T> Visitor(T...) -> Visitor<T...>;
JsonValue observation(const Measurement &value) {
    const char *validity = value.validity == Measurement::Validity::known   ? "known"
                           : value.validity == Measurement::Validity::stale ? "stale"
                                                                            : "unknown";
    return JsonValue::Object{{"value", value.value ? JsonValue{*value.value} : JsonValue{}},
                             {"unit", value.unit},
                             {"observed_at", double(value.observed_at)},
                             {"validity", validity}};
}
JsonValue observations(const std::map<std::string, Measurement> &values) {
    JsonValue::Object out;
    for (const auto &item : values)
        out.emplace(item.first, observation(item.second));
    return out;
}
JsonValue strings(const std::map<std::string, std::string> &values) {
    JsonValue::Object out;
    for (const auto &item : values)
        out.emplace(item.first, item.second);
    return out;
}
JsonValue machine_subscription(const MachineSnapshot &snapshot) {
    const char *connection = "disconnected";
    switch (snapshot.connection_state) {
    case MachineSnapshot::ConnectionState::disconnected:
        break;
    case MachineSnapshot::ConnectionState::connecting:
        connection = "connecting";
        break;
    case MachineSnapshot::ConnectionState::connected:
        connection = "connected";
        break;
    case MachineSnapshot::ConnectionState::closing:
        connection = "closing";
        break;
    case MachineSnapshot::ConnectionState::error:
        connection = "error";
        break;
    }
    JsonValue::Object capabilities;
    for (const auto &item : snapshot.capabilities)
        capabilities.emplace(item.first, item.second);
    JsonValue::Object job{{"state", snapshot.job.state}};
    if (snapshot.job.path)
        job.emplace("path", *snapshot.job.path);
    if (snapshot.job.progress)
        job.emplace("progress", observation(*snapshot.job.progress));
    JsonValue::Array alarms;
    for (const auto &alarm : snapshot.alarms)
        alarms.emplace_back(JsonValue::Object{{"code", alarm.code}, {"message", alarm.message}});
    // Same JSON event shape as the browser host; unknown/stale values and units
    // remain data from Task 05, never inferred from connection or UI state.
    JsonValue::Object result{{"kind", "machine_snapshot"},
                             {"session_id", double(snapshot.session_id)},
                             {"connection_state", connection},
                             {"machine_state", snapshot.machine_state},
                             {"interface_profile", interface_profile_json(snapshot.interface_profile)},
                             {"timestamp", double(snapshot.timestamp)},
                             {"capabilities", std::move(capabilities)},
                             {"axes", observations(snapshot.axes)},
                             {"machine_axes", observations(snapshot.machine_axes)},
                             {"work_axes", observations(snapshot.work_axes)},
                             {"homed", strings(snapshot.homed)},
                             {"endstops", strings(snapshot.endstops)},
                             {"outputs", observations(snapshot.outputs)},
                             {"temperatures", observations(snapshot.temperatures)},
                             {"job", std::move(job)},
                             {"alarms", std::move(alarms)}};
    if(snapshot.job_listing)result["job_listing"]=job_listing_json(*snapshot.job_listing);
    return result;
}

} // namespace
Application::Application()
    : board_(selected_profile()), store_(board_), assets_(store_, CONFIG_SC_ASSET_BYTES),
      renderer_(board_, assets_, diagnostics_), power_(board_),
      inputs_(board_,
              [this](InputEvent input) {
                  if (power_.input(input))
                      return true;
                  return enqueue(CoreEvent{now_ms(), CoreInput{std::move(input)}}, false);
              }),
      audio_(board_, store_, audio_worker_), firmware_(board_, diagnostics_),
      // Large variant slots belong in PSRAM; this mutex-protected mailbox is
      // task-only, never accessed by an ISR or while the flash cache is off.
      incoming_(CONFIG_SC_EVENT_CAPACITY, CONFIG_SC_EVENT_CAPACITY / 2, platform::kHasBulkMemory ? 4 * 1024 * 1024 : 256 * 1024, event_bytes,
                platform::kBulkCaps) {}
Application::~Application() {
    retain_until_detached([this] {
        shutdown();
        return disposed_ ? Status{} : Status{"cleanup_pending", "retained"};
    });
}
size_t Application::event_bytes(const Event &value) {
    using namespace accounting;
    size_t bytes = 2048;
    std::visit(
        Visitor{
            [&](const EditorInput &e) { bytes = sum(bytes, input(e.input)); },
            [&](const CoreEvent &e) {
                std::visit(
                    Visitor{[&](const ContentLoaded &p) { bytes = sum(bytes, p.bytes.capacity() + text(p.path)); },
                            [&](const PluginScene &p) { bytes = sum(bytes, screen(p.screen)); },
                            [&](const CoreMachineSnapshot &p) { bytes = sum(bytes, snapshot(p.snapshot)); },
                            [&](const CorePluginAction &p) { bytes = sum(bytes, action(p.action)); },
                            [&](const HostRootChanged &p) { bytes = sum(bytes, json(p.value)); },
                            [&](const CorePluginStateRequest &p) {
                                if (p.value)
                                    bytes = sum(bytes, json(*p.value));
                            },
                            [&](const ThemeChanged &p) { bytes = sum(bytes, theme(p.tokens)); },
                            [&](const CoreInput &p) { bytes = sum(bytes, input(p.event)); },
                            [&](const CoreGesture &p) {
                                bytes=sum(bytes,json(encode_gesture_action(p.action)));
                                if(p.favorites)for(const auto& entry:p.favorites->entries)bytes=sum(bytes,entry.id.size()+entry.label.size()+128+json(encode_gesture_action(entry.action)));
                                if(p.configuration)for(const auto& button:p.configuration->bindings){
                                    bytes=sum(bytes,128);
                                    for(const auto& binding:button.second)bytes=sum(bytes,128+json(encode_gesture_action(binding.second)));
                                }
                            },
                            [&](const CoreMachineCompleted &p) { bytes = sum(bytes, result(p.result)); },
                            [&](const PluginFinished &p) { bytes = sum(bytes, result(p.result)); },
                            [&](const SoundCompleted &p) { bytes = sum(bytes, result(p.result)); },
                            [&](const DialogResult &p) { bytes = sum(bytes, json(p.result)); }, [&](const auto &) {}},
                    e.data);
            },
            [&](const MachineEvent &e) {
                std::visit(Visitor{[&](const TransportData &p) { bytes = sum(bytes, p.bytes.capacity()); },
                                   [&](const TransportResponseEvent &p) {
                                       bytes = sum(bytes, p.response.body.capacity());
                                       for (auto &h : p.response.headers)
                                           bytes = sum(bytes, 96 + text(h.first) + text(h.second));
                                   },
                                   [&](const MachineRequestEvent &p) { bytes = sum(bytes, intent(p.request.intent)); },
                                   [&](const auto &) {}},
                           e.data);
            },
            [&](const PluginEvent &e) {
                std::visit(Visitor{[&](const PluginGuestRequest &p) { bytes = sum(bytes, json(p.request.payload)); },
                                   [&](const PluginExecutionFinished &p) { bytes = sum(bytes, result(p.result)); },
                                   [&](const PluginRequestEvent &p) {
                                       std::visit(Visitor{[&](const PluginHostResponse &r) {
                                                              bytes = sum(bytes, result(r.result));
                                                              if (r.bytes)
                                                                  bytes = sum(bytes, r.bytes->capacity());
                                                          },
                                                          [&](const PluginStart &r) {
                                                              if (r.payload)
                                                                  bytes = sum(bytes, json(*r.payload));
                                                          },
                                                          [&](const PluginInput &r) {
                                                              std::visit(Visitor{[&](const JsonValue &j) {
                                                                                     bytes = sum(bytes, json(j));
                                                                                 },
                                                                                 [&](const InputEvent &i) {
                                                                                     bytes = sum(bytes, input(i));
                                                                                 }},
                                                                         r.event);
                                                          },
                                                          [&](const PluginLoad &r) {
                                                              for (auto &x : r.permissions)
                                                                  bytes = sum(bytes, text(x));
                                                          },
                                                          [&](const auto &) {}},
                                                  p.request);
                                   },
                                   [&](const auto &) {}},
                           e.data);
            },
            [&](const PackageEvent &e) {
                std::visit(Visitor{[&](const FileInspected &p) {
                                       if (p.document_bytes)
                                           bytes = sum(bytes, p.document_bytes->capacity());
                                   },
                                   [&](const PackageBegin &p) { bytes = sum(bytes, p.manifest_bytes.capacity()); },
                                   [&](const PackageRecover &p) { bytes = sum(bytes, p.manifest_bytes.capacity()); },
                                   [&](const auto &) {}},
                           e.data);
            },
            [&](const PluginAssetReady &e) { bytes = sum(bytes, e.completion.result.value.capacity()); },
            [&](const AssetReady &e) { bytes = sum(bytes, e.bytes.capacity()); },
            [&](const ImportFinished &e) { bytes = sum(bytes, e.result.value.manifest_bytes.capacity()); },
            [&](const AdminFinished &e) { bytes = sum(bytes, result(e.result.result)); },
            [&](const RecoveryListReady &) { bytes = sum(bytes, 1024); },
            [&](const RecoveryReady &e) { bytes = sum(bytes, sum(e.bytes.capacity(), manifest(e.manifest.value))); },
            [&](const ScreenEditReady &e) { if(e.completed.result.ok)bytes=sum(bytes,e.completed.result.value.bytes.capacity());if(e.manifest)bytes=sum(bytes,manifest(*e.manifest)); },
            [&](const ActivationReady &e) {
                bytes = sum(bytes, text(e.entry_screen_id));
                bytes = sum(bytes, theme(e.theme));
                for (auto &f : e.completed.result.value.files)
                    bytes = sum(bytes, 128 + text(f.path) + text(f.sha256) + text(f.media_type));
            }},
        value);
    return bytes;
}
size_t Application::effect_bytes(const Effect &value) {
    size_t bytes = 2048;
    std::visit(
        [&](const auto &service) {
            std::visit(
                Visitor{
                    [&](const Render &e) { bytes = accounting::sum(bytes, accounting::frame(e.frame)); },
                    [&](const SceneChanged &e) { bytes = accounting::sum(bytes, accounting::screen(e.screen)); },
                    [&](const SnapshotChanged &e) { bytes = accounting::sum(bytes, accounting::snapshot(e.snapshot)); },
                    [&](const WriteBytes &e) { bytes = accounting::sum(bytes, e.bytes.capacity()); },
                    [&](const WebsocketSend &e) { bytes = accounting::sum(bytes, e.bytes.capacity()); },
                    [&](const HttpRequest &e) { bytes = accounting::sum(bytes, e.body.capacity()); },
                    [&](const RequestCompleted &e) { bytes = accounting::sum(bytes, accounting::result(e.result)); },
                    [&](const MachineRequestCompleted &e) {
                        bytes = accounting::sum(bytes, accounting::result(e.result));
                    },
                    [&](const ExecuteGuest &e) {
                        bytes = accounting::sum(bytes, accounting::json(e.payload));
                        if (e.module_bytes)
                            bytes = accounting::sum(bytes, e.module_bytes->capacity());
                    },
                    [&](const auto &) {}},
                service);
        },
        value);
    return bytes;
}

namespace {
// The core keeps its 20 ms Tick because request timeouts and screen change triggers are evaluated on it and the
// snapshot does not report them; an idle Tick returns before touching the model. A timer or animation frame that falls
// due earlier gets its exact instant. The other services' ticks only check second-scale timeouts and telemetry staleness.
constexpr uint64_t core_tick_ms = 20, deadline_tick_floor_ms = 5, housekeeping_tick_ms = 100;
}
uint64_t Application::core_tick_due_at() const {
    const uint64_t cadence = last_core_tick_ + core_tick_ms;
    // The floor keeps a deadline that is already past from spinning the scheduler.
    if (!last_snapshot_.next_deadline_ms)
        return cadence;
    return std::min(cadence, std::max(*last_snapshot_.next_deadline_ms, last_core_tick_ + deadline_tick_floor_ms));
}
void Application::wait_for_work() {
    const auto now = now_ms();
    WakeDeadlines deadlines;
    // Queued work, a flush in flight or shutdown means the next turn is the next step of that work, not a wait.
    if (stopping_ || disposed_ || !events_.empty() || !effects_.empty() || frozen_remaining_ || incoming_.size() ||
        !pending_storage_.empty() || renderer_.busy() || queue_failed_.load())
        deadlines.add(now);
    else {
        inputs_.register_deadlines(now, deadlines);
        deadlines.add(core_tick_due_at());
        deadlines.add(last_tick_ + housekeeping_tick_ms);
    }
    // Interrupts and other tasks notify scheduler_task_ (enqueue, button/touch edges, flush completion). The cap in
    // WakeDeadlines covers the sources polled without a wake; at least one tick lets the IDLE task run.
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(deadlines.sleep_ms(now)));
}
bool Application::enqueue(Event e, bool terminal) {
    if (auto core = std::get_if<CoreEvent>(&e))
        if (auto input = std::get_if<CoreInput>(&core->data))
            if (!input->event.timestamp)
                input->event.timestamp = now_ms();
    const bool foreign_task = xTaskGetCurrentTaskHandle() != scheduler_task_;
    // Producers retain their terminal value while waiting. The scheduler
    // keeps draining during shutdown; no callback is discarded on pressure.
    const bool queued = foreign_task && terminal ? incoming_.push_wait(std::move(e)) : incoming_.push(std::move(e), terminal);
    // The scheduler may be asleep in wait_for_work(); a failed push must wake it too, to observe queue_failed_.
    if (foreign_task && scheduler_task_)
        xTaskNotifyGive(scheduler_task_);
    if (queued)
        return true;
    queue_failed_.store(true);
    return false;
}
RequestKey Application::key() {
    if (!next_request_) {
        diagnostic(sc_error("request_id_exhausted", "Host request IDs cannot wrap"), "scheduler");
        return {};
    }
    return {host_session_, next_request_++};
}
void Application::diagnostic(const ScError &error, const char *operation) {
    diagnostics_.record(operation, {error.code, error.message});
    // Messages contain framework codes, not URLs, credentials or payload bytes.
    ESP_LOGW("sc_platform", "%s: %s", operation, error.code.c_str());
}
BootHealth Application::boot_health() const {
    // Full mode is intentionally identical to the original six checks.
    BootHealth health{configuration_valid_ && hardware_ready_,
                      turns_ > 1,
                      store_.state() == StorageState::ready,
                      hardware_ready_,
                      services_ready_ && !stopping_,
                      recovery_readable_};
    if(kS3UsbLocalOnly){
        health.mode=BootHealthMode::s3_usb_local_only;
        health.local_settings=configuration_valid_;
        health.usb_recovery=debug_recovery_usable(sdk_image_valid_at_boot_);
        health.rescue_metadata=recovery_metadata_valid();
    }
    return health;
}
Status Application::initialize() try {
    debug_stage("application_initialize");
    if (!incoming_.ready())
        return {"resource_limit", "Application fixed mailbox allocation"};
    scheduler_task_ = xTaskGetCurrentTaskHandle();
    // Flush completion and input interrupts wake the scheduler out of wait_for_work() instead of waiting for a poll.
    renderer_.wake_on_flush(scheduler_task_);
    inputs_.wake_on(scheduler_task_);
    auto settings = settings_.initialize();
    if (!settings.ok())
        diagnostic(canonical(settings), "settings");
#if defined(CONFIG_SC_S3_USB_LOCAL_ONLY) && CONFIG_SC_S3_USB_LOCAL_ONLY
    auto configuration = load_local_host_configuration(settings_, settings, configuration_source_);
#else
    auto configuration = load_host_configuration(settings_);
    if (configuration.ok && settings.ok())
        configuration_source_ = HostConfigurationSource::persisted;
#endif
    if (configuration.ok && settings.ok()) {
        configuration_ = std::move(configuration.value);
        configuration_valid_ = true;
    } else if (!configuration.ok)
        diagnostic(configuration.error, "host_configuration");
    inputs_.calibration(configuration_.touch);
    debug_stage("workers_start");
    auto s = storage_worker_.start("sc_storage",
#if CONFIG_SC_BOARD_EMULATED
                              // QEMU emulation only: the recursive content validator needs ~64 KiB+ on the demo; the stack lives in PSRAM (see Executor::start) because internal RAM cannot hold it.
                              131072,
#elif CONFIG_SC_BOARD_WS_349_BAR
                              // Deferred package validation runs here instead of on the input scheduler; see
                              // validation_worker_budget.hpp for the stack size and headroom rationale.
                              kValidationWorkerStackBytes,
#else
                              SC_STACK(32768, 16384),
#endif
                              3);
    if (!s.ok())
        return s;
    s = transport_worker_.start("sc_transport", 8192, 5);
    if (!s.ok())
        return s;
    s = audio_worker_.start("sc_audio", SC_STACK(6144, 3072), 3);
    if (!s.ok())
        return s;
    s = plugin_worker_.start("sc_guest", SC_STACK(12288, 4096), 2);
    if (!s.ok())
        return s;
    s = update_worker_.start("sc_update", SC_STACK(8192, 4096), 2);
    if (!s.ok())
        return s;
    s = network_worker_.start("sc_net", SC_STACK(8192, 4096), 2);
    if (!s.ok())
        return s;
    online_ = std::make_unique<OnlineServices>(
        network_, [](const std::string &url) { return http_get(url); },
        [this](std::function<void()> job) {
            return network_worker_.submit(std::make_shared<Operation>(operation_id(key()), now_ms() + 60000), std::move(job));
        });
    debug_stage("board_initialize");
    s = board_.initialize(
#if CONFIG_SC_PROFILE_CONFIRMED
        true
#else
        false
#endif
    );
    hardware_ready_ = s.ok();
    if (!s.ok()) {
        diagnostic(canonical(s), "board");
        // Board errors contain only local driver operation/error names.
        ESP_LOGW("sc_board", "%s", s.message.c_str());
    }
    if (hardware_ready_) {
        debug_stage("display_initialize");
        auto display = renderer_.initialize(CONFIG_SC_DISPLAY_LINES);
        if (!display.ok()) {
            diagnostic(canonical(display), "display");
            hardware_ready_ = false;
        }
        auto power = power_.initialize(configuration_.power);
        if (!power.ok())
            diagnostic(canonical(power), "power");
        auto touch = inputs_.initialize_touch();
        if (!touch.ok())
            diagnostic(canonical(touch), "touch");
        if(board_.profile().navigation_button>=0) {
            const auto navigation=inputs_.initialize_onboard_navigation();
            if(!navigation.ok())diagnostic(canonical(navigation),"onboard_navigation");
        }
        for (const auto &button : configuration_.buttons) {
            auto status = inputs_.add_button(button);
            if (!status.ok())
                diagnostic(canonical(status), "button");
        }
        if (configuration_.encoder) {
            auto status = inputs_.add_encoder(*configuration_.encoder);
            if (!status.ok())
                diagnostic(canonical(status), "encoder");
        }
        if (configuration_.joystick) {
            auto status = inputs_.add_joystick(*configuration_.joystick);
            if (!status.ok())
                diagnostic(canonical(status), "joystick");
        }
        audio_.preferences(configuration_.sound_enabled, configuration_.sound_volume);
#if CONFIG_SC_BOARD_EMULATED
        // Emulation-only self-test: exercises the virtual Wi-Fi station and the virtual PCM sink once at boot so a run's
        // log shows them working. Not part of any hardware build.
        (void)network_.reconfigure("QEMU-Virtual-AP", "");
        (void)audio_.play(RequestKey{0xE0, 1}, std::nullopt, Tone{440.0, 100.0}, std::nullopt, [](Result<JsonValue>) {});
#endif
        debug_stage("sd_mount");
        auto mounted = store_.mount();
        if (!mounted.ok())
            diagnostic(canonical(mounted), "sd_mount");
    }
#if CONFIG_SC_USB_COMPOSITE
    debug_stage("usb_storage_initialize");
    if(hardware_ready_){renderer_.recovery("Preparing USB storage.",{});renderer_.tick();}
    if(hardware_ready_){const auto mounted=usb_storage_initialize(store_);if(!mounted.ok())diagnostic(canonical(mounted),"usb_storage");}
    debug_stage("usb_storage_ready");
    if(hardware_ready_){renderer_.recovery("Starting USB connection.",{});renderer_.tick();}
#endif
    debug_stage("debug_start");
    debug_start(board_.profile().width,board_.profile().height,[this](InputEvent input){
        if(stopping_||debug_maintenance_mode())return false;
        if(power_.input(input))return true;
        // Optional debug input pressure must not trip the fatal event-overflow latch.
        const bool queued=incoming_.push(Event{CoreEvent{now_ms(),CoreInput{std::move(input)}}},false);
        if(queued)input_origins_.queued(debug_input_request_id());
        return queued;
    },[this](const std::string& name,bool pressed,bool cancel){
        if(cancel){inputs_.cancel_injected_buttons();return true;}
        if(stopping_||debug_maintenance_mode())return false;
        return inputs_.inject_button(name,pressed,now_ms());
    });
    debug_stage("debug_ready");
#if CONFIG_SC_BOARD_WS_349_BAR
    debug_record("nav_boot_backlight", board_.backlight_on_us(), uint64_t(esp_timer_get_time())); // backlight-on time, now (both us since boot)
#endif
    auto boot_status = firmware_.boot_state();
    if (!boot_status.ok())
        diagnostic(canonical(boot_status), "firmware_boot_state");
    sdk_image_valid_at_boot_=boot_status.ok() && running_ota_valid();
    Limits limits;
    limits.max_asset_bytes = CONFIG_SC_ASSET_BYTES;
    limits.max_package_bytes = CONFIG_SC_PACKAGE_BYTES;
    limits.max_pending_effects = 64;
    limits.max_nodes = 1024;
    limits.max_package_files = 512;
    limits.max_draw_primitives = 256;
    // Scroll-more blips request min(20, this) fps (controls-and-indicators-v0.1 section 5); the core default is 10.
    limits.max_animation_fps = 20;
    importer_ = std::make_unique<ContentImport>(store_, limits);
    RuntimeConfig runtime_config;
    runtime_config.registry = &generated_component_registry();
    runtime_config.limits = limits;
    // Bounded by the board's PSRAM: the defaults of the core keep six decoded screens (about 1 MiB each here).
    runtime_config.definition_cache.max_entries = CONFIG_SC_DEFINITION_CACHE_ENTRIES;
    runtime_config.definition_cache.max_source_bytes = CONFIG_SC_DEFINITION_CACHE_SOURCE_BYTES;
    runtime_config.definition_cache.max_compiled_bytes = CONFIG_SC_DEFINITION_CACHE_COMPILED_BYTES;
    // The engine draws the key hints for the physical controls that are actually attached; hosts only translate input.
    // Without working board hardware there are no physical controls and the scheme stays none (touch only).
    control_scheme_ = hardware_ready_ ? inputs_.derive_controls() : ControlScheme::none;
    inputs_.controls(control_scheme_);
    const auto restored_favorites=GesturePreferences(settings_).read_favorites(favorite_configuration_);
    if(!restored_favorites.ok())diagnostic(sc_error(restored_favorites.code,restored_favorites.message),"favorites_restore");
    else {
        favorite_editor_=std::make_unique<FavoritePreferenceEditor>();
        favorite_save_=std::make_unique<FavoritePreferenceSave>(favorite_configuration_);
        if(!favorite_configuration_.entries.empty())favorite_editor_->select(favorite_configuration_,favorite_configuration_.entries.front().id);
        favorite_settings_status_="Saved";
    }
    if(control_scheme_!=ControlScheme::none){
        GestureConfiguration preferences;
        const auto restored=GesturePreferences(settings_).read(control_scheme_,preferences,inputs_.has_back_button());
        if(!restored.ok())diagnostic(sc_error(restored.code,restored.message),"gesture_preferences");
        else {
            const auto configured=apply_gesture_preferences(preferences);
            if(configured.ok()){
                gesture_editor_=std::make_unique<GesturePreferenceEditor>(inputs_.has_back_button(),inputs_.gesture_buttons());
                gesture_save_=std::make_unique<GesturePreferenceSave>(preferences);
                gesture_settings_status_="Saved";
            }
            else diagnostic(sc_error(configured.code,configured.message),"gesture_preferences");
        }
    }

    // The text entry screen derives grid (2D) or scan (wheel/buttons) mode from the attached controls.
    renderer_.entry_controls(control_scheme_, hardware_ready_);
    runtime_config.controls = control_scheme_;
    ESP_LOGI("sc_input", "Control scheme: %s", control_scheme_ == ControlScheme::encoder ? "encoder"
             : control_scheme_ == ControlScheme::cross ? "cross" : control_scheme_ == ControlScheme::two_button ? "two_button" : "none");
    runtime_config.measurement_port = &renderer_;
    runtime_config.viewport.width = board_.profile().width;
    runtime_config.viewport.height = board_.profile().height;
    runtime_config.viewport.shape = board_.profile().round_panel ? Viewport::Shape::round : Viewport::Shape::rect;
    // The exact-chord round layout needs the full 360 px circle; the old 53 px insets only emulated the inscribed safe square.
    runtime_config.viewport.safe_insets = {0, 0, 0, 0};
    runtime_config.viewport.density = configuration_.density;
    runtime_config.capabilities = {
        {"display", hardware_ready_},
        {"input_back", inputs_.has_back_button()},
        {"touch", hardware_ready_},
        {"audio", hardware_ready_ && board_.profile().audio == Presence::present},
        {"storage", store_.state() == StorageState::ready || store_.state() == StorageState::read_only}};
    // Token-only recovery defaults, not a product screen or navigation hierarchy.
    runtime_config.theme.id = "platform_recovery";
    runtime_config.theme.colors = {{"background", "#101419"}, {"surface", "#15191f"}, {"foreground", "#e9eef4"},
                                   {"accent", "#69adff"},     {"error", "#ff8594"},   {"disabled", "#8a939e"}};
    runtime_config.theme.text["body"] = {14, 400, 1.25};
    runtime_config.theme.focus = {"#69adff", 2};
    if(const auto* theme=builtin_default_theme()) {
        Bytes document(theme->data,theme->data+theme->bytes);
#if CONFIG_SC_USB_COMPOSITE
        Bytes flash_document;
        if(usb_storage_flash_read("themes/material-dark.yaml",262144,flash_document).ok()){
            auto flash_theme=decode_theme(flash_document,limits,"themes/material-dark.yaml");
            if(flash_theme.ok)document=std::move(flash_document);
        }
#endif
        debug_stage("theme_decode_begin");
        auto decoded=decode_theme(document,limits,theme->path);
        debug_stage("theme_decode_end");
        if(!decoded.ok)return {decoded.error.code,decoded.error.message};
        runtime_config.theme=std::move(decoded.value);
    }
    base_theme_ = runtime_config.theme;
    active_theme_id_ = base_theme_.id;
    active_viewport_ = runtime_config.viewport;
    debug_stage("runtime_create");
    runtime_configuration_=runtime_config;
    debug_stage("runtime_config_copied");
    auto core = create_runtime(runtime_config);
    debug_stage("runtime_created");
    if (!core.ok)
        return {core.error.code, core.error.message};
    runtime_ = std::move(core.value);
    MachineConfig machine_config;
    machine_config.authorization_port = &authorization_;
    machine_config.profile.id = "unconfigured";
    machine_config.profile.firmware_generation = MachineProfile::Generation::unknown;
    machine_config.limits.max_receive_bytes = CONFIG_SC_IO_BYTES;
    machine_config.limits.max_write_bytes = std::min<size_t>(CONFIG_SC_IO_BYTES, 65536);
    machine_config.limits.max_queue_depth = 16;
    machine_config.limits.max_effects = 64;
    if (configuration_valid_ && !kS3UsbLocalOnly)
        machine_config.profile = configuration_.machine;
    // Host-owned read-only discovery; downloaded hints never extend mutation grants.
    if (machine_config.profile.firmware_generation != MachineProfile::Generation::unknown)
        machine_config.profile.capabilities["query.machine_config"] = true;
    debug_stage("machine_create");
    auto machine = create_machine_service(machine_config);
    if (!machine.ok) {
        diagnostic(machine.error, "configured_machine_rejected");
        configuration_valid_ = false;
        machine_config.profile = MachineProfile{};
        machine_config.profile.id = "unconfigured";
        machine = create_machine_service(machine_config);
    }
    if (!machine.ok)
        return {machine.error.code, machine.error.message};
    machine_ = std::move(machine.value);
#if CONFIG_SC_MACHINE_ENABLED
    machine_permitted_ = !kS3UsbLocalOnly && hardware_ready_ &&
                         configuration_valid_ && configuration_.allow_machine &&
                         firmware_.state() != FirmwareState::pending_boot_confirmation;
#endif
    authorization_.configure(machine_permitted_, configuration_.allow_mutations, configuration_.allow_console);
    transport_ = std::make_unique<Transport>(
        board_, network_, transport_worker_, [this](MachineEvent e) { return enqueue(std::move(e)); },
        machine_config.limits, configuration_.serial_electrically_confirmed);
    PluginConfig plugin_config;
    plugin_config.engine_options.allow_untrusted = false;
    plugin_config.engine_options.hard_interrupt_available = false;
    plugin_config.limits = PluginLimits{};
    const bool plugin_machine_allowed=!kS3UsbLocalOnly && configuration_.allow_machine;
    plugin_config.capability_policy = {
        {"scene", true},
        {"navigation", true},
        {"dialogs", true},
        {"state", true},
        {"assets", true},
        {"sound", configuration_.sound_enabled},
        {"machine.observe", plugin_machine_allowed},
        {"machine.connection", plugin_machine_allowed},
        {"machine.movement", plugin_machine_allowed && configuration_.allow_mutations},
        {"machine.homing", plugin_machine_allowed && configuration_.allow_mutations},
        {"machine.output", plugin_machine_allowed && configuration_.allow_mutations},
        {"machine.job", plugin_machine_allowed && configuration_.allow_mutations},
        {"machine.console", plugin_machine_allowed && configuration_.allow_console}};
    debug_stage("plugins_create");
    auto plugins = create_plugin_service(plugin_config);
    if (!plugins.ok)
        return {plugins.error.code, plugins.error.message};
    plugins_ = std::move(plugins.value);
    // PSRAM arena is not a DMA buffer and remains owned until engine.dispose succeeds.
    if (platform::kHasBulkMemory) // No PSRAM (ESP32-C6): the guest engine stays off.
        engine_arena_.reset(static_cast<uint8_t *>(heap_caps_malloc(512 * 1024, platform::kBulkCaps)));
    if (engine_arena_) {
        WamrOptions options;
        options.runtime_arena = engine_arena_.get();
        options.runtime_arena_bytes = 512 * 1024;
        options.allow_cooperative_trusted = configuration_valid_ && configuration_.allow_cooperative_trusted_plugins;
        options.now_ms = []() { return now_ms(); };
        options.enqueue = [this](PluginEvent e) { enqueue(std::move(e)); };
        auto engine = bind_wamr_engine(*plugins_, options);
        if (engine.ok)
            engine_ = std::move(engine.value);
        else
            diagnostic(engine.error, "plugin_engine");
    } else
        diagnostic(sc_error("resource_limit", platform::kHasBulkMemory ? "No PSRAM for guest arena" : "Plugin engine disabled on a board without PSRAM"), "plugin_engine");
    PackageConfig package_config;
    package_config.registry = runtime_config.registry;
    package_config.limits = limits;
    // The full adaptive demo takes several seconds per YAML document on this
    // target. Bound total package admission separately from interactive work.
    package_config.limits.request_timeout_ms = 180000;
    package_timeout_ms_ = package_config.limits.request_timeout_ms;
    for (const auto &capability : runtime_config.capabilities)
        if (capability.second)
            package_config.available_capabilities.push_back(capability.first);
    debug_stage("packages_create");
    auto packages = create_package_coordinator(package_config);
    if (!packages.ok)
        return {packages.error.code, packages.error.message};
    packages_ = std::move(packages.value);
    if (const auto background = start_background_content(package_config); !background.ok())
        diagnostic(sc_error(background.code, background.message), "background_content");
    debug_stage("services_ready");
    services_ready_ = true;
    std::string ssid, password;
    Bytes station;
    auto station_status = settings_.read("wifi_station", station, true);
    if (station_status.ok() && !station.empty() && station[0] > 0 && station[0] <= 32 &&
        station.size() >= size_t(station[0]) + 1 && station.size() <= size_t(station[0]) + 65) {
        ssid.assign(station.begin() + 1, station.begin() + 1 + station[0]);
        password.assign(station.begin() + 1 + station[0], station.end());
        if (ssid.find('\0') != std::string::npos || password.find('\0') != std::string::npos) {
            ssid.clear();
            password.clear();
            diagnostic(sc_error("network_configuration_invalid", "Station record contains NUL"), "network");
        }
    }
    // Loads config.yaml, applies it and schedules the Wi-Fi start on the network worker; the NVS record is only
    // the bootstrap when config.yaml names no network.
    settings_boot(ssid, password);
    debug_button_status([this] {
        return "reset_reason=" + std::to_string(int(esp_reset_reason())) + " uptime_us=" + std::to_string(esp_timer_get_time()) +
               " backlight_on_us=" + std::to_string(board_.backlight_on_us()) + " " +
               inputs_.button_diagnostics();
    });
    debug_status_providers([this] { return network_debug_json(network_.status()); },
                           [this] {
                               std::string line;
                               for (const auto &entry : host_settings_.dump())
                                   line += (line.empty() ? "" : " ") + entry;
                               line += settings_available_ ? " available=1" : " available=0";
                               // Last recorded diagnostics (storage, display, settings) so a headless console can see why
                               // e.g. the SD mount failed; printable ASCII only, bounded to fit one reply.
                               const auto entries = diagnostics_.snapshot();
                               for (size_t i = entries.size() > 4 ? entries.size() - 4 : 0; i < entries.size(); ++i) {
                                   std::string text = entries[i].operation + ":" + entries[i].code + ":" + entries[i].detail;
                                   for (auto &c : text)
                                       if (c < 33 || c > 126) c = '_';
                                   line += " diag=" + text.substr(0, 70);
                               }
                               return line;
                           },
                           [this] {
                               const auto health=boot_health();
                               std::string line=std::string("boot_mode=")+
                                   (kS3UsbLocalOnly?"s3_usb_local_only":"full")+
                                   " trial_health="+std::to_string(boot_health_ready(health))+
                                   " sdk_valid="+std::to_string(running_ota_valid())+
                                   " machine_allowed="+std::to_string(machine_permitted_)+
                                   " configuration_source="+
                                   (configuration_source_==HostConfigurationSource::builtin_local
                                        ? "builtin_local"
                                        : configuration_source_==HostConfigurationSource::persisted
                                              ? "persisted" : "unavailable");
                               line+=" "+format_boot_health(health);
                               return line;
                           });
    if(debug_maintenance_mode())renderer_.recovery("USB storage maintenance. Eject host drives before leaving maintenance.",{});
    else begin_recovery();
    debug_stage("application_ready");
    return s;
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
void Application::dispatch_core(CoreEvent e, bool from_editor, std::optional<U32> screen, std::optional<U32> plugin) {
    if (!runtime_)
        return;
    runtime_context_.observe(e);
    runtime_context_.configure(runtime_configuration_);
    std::optional<uint64_t> input_origin; // console request id of the injected input being dispatched
    if (auto *input = std::get_if<CoreInput>(&e.data)) {
        if(input->event.kind==InputEvent::Kind::activate || input->event.kind==InputEvent::Kind::back ||
           input->event.kind==InputEvent::Kind::focus_next || input->event.kind==InputEvent::Kind::pointer_down ||
           input->event.kind==InputEvent::Kind::pointer_up)
            ESP_LOGI("sc_input","Core input kind %u source %u",unsigned(input->event.kind),unsigned(input->event.source));
        const auto current = runtime_->get_snapshot();
        // Screen instance IDs are globally unique in the core. Plugin ownership
        // is carried by the committed render frame, not RuntimeSnapshot.
        const auto visible = renderer_.visible_owner();
        if (from_editor) {
            if (current.screen_instance_id != screen || visible.first != screen || visible.second != plugin)
                return;
        } else {
            debug_record("input_dispatch",now_ms()>=input->event.timestamp?(now_ms()-input->event.timestamp)*1000:0,uint64_t(input->event.kind));
            if (input->event.source == InputEvent::Source::platform)
                input_origin = input_origins_.dispatched();
            if (renderer_.dialog_input(input->event))
                return;
            if (!renderer_.input_owner(current.screen_instance_id, visible.second))
                return;
            const auto owner = renderer_.visible_owner();
            if (renderer_.content_input(input->event, [this, owner](InputEvent input) {
                    event(EditorInput{std::move(input), owner.first, owner.second});
                }))
                return;
            if (input->event.kind==InputEvent::Kind::back && current.stack_depth<=1 && current.screen_id && current.screen_id==interface_entry_screen_ && !recovery_key_) {
                interface_chooser();
                return;
            }
        }
    }
    // Only documents the core asked for while loading a screen can be themes; screens are not decoded twice.
    if (auto loaded = std::get_if<ContentLoaded>(&e.data); loaded && theme_reads_.consume(loaded->key)) {
        auto theme = decode_theme(loaded->bytes, Limits{}, loaded->path);
        if (theme.ok)
            renderer_.theme_tokens(theme.value);
    }
    if(std::holds_alternative<CoreStart>(e.data))interface_entry_screen_.reset();
    e.now_ms = now_ms();
    const auto dispatch_started_us = esp_timer_get_time();
    if(interface_trial_ && std::holds_alternative<CoreInput>(e.data))return;
    auto result = runtime_->dispatch(e);
    if(interface_trial_ && interface_trial_->previous && !result.ok){interface_trial_fail(result.error);return;}
    lifetime_dirty_ = true;
    note_content_dispatched(e, result, dispatch_started_us);
    if (input_origin && result.ok)
        attribute_reads_to_input(result.value, *input_origin);
    if (!result.ok) {
        std::optional<RequestKey> completion;
        std::visit(Visitor{[&](const CoreNavigate &p) { completion = p.key; },
                           [&](const CorePluginAction &p) { completion = p.key; },
                           [&](const CorePluginStateRequest &p) { completion = p.key; },
                           [&](const PluginScene &p) { completion = p.key; }, [&](const auto &) {}},
                   e.data);
        if (completion)
            route(CoreEffect{RequestCompleted{*completion, Result<JsonValue>::failure(result.error)}});
    }
    // Bind the modal from this exact synchronous action transaction.
    // Dialog IDs are author-controlled and cannot correlate requests.
    if (result.ok)
        if (auto action = std::get_if<CorePluginAction>(&e.data)) {
            auto link = plugin_dialogs_.find(action->key);
            if (link != plugin_dialogs_.end())
                for (const auto &effect : result.value)
                    if (auto modal = std::get_if<PlatformDialog>(&effect))
                        link->second.modal_key = modal->key;
        }
    const bool started=result.ok&&std::holds_alternative<CoreStart>(e.data);
    add_effects(std::move(result), "core_dispatch");
    // Help and favorites may be opened by touch before any physical special
    // press. Seed their metadata for each new runtime session without acting.
    if(started)add_effects(runtime_->dispatch(CoreEvent{now_ms(),
        CoreGesture{GestureAction{},gesture_configuration_,favorite_configuration_}}),"gesture_metadata");
}
void Application::dispatch(Event value) {
    std::visit(
        Visitor{[this](CoreEvent e) { dispatch_core(std::move(e)); },
                [this](EditorInput e) {
                    dispatch_core(CoreEvent{now_ms(), CoreInput{std::move(e.input)}}, true, e.screen, e.plugin);
                },
                [this](MachineEvent e) {
                    if (machine_) {
                        e.now_ms = now_ms();
                        auto result = machine_->dispatch(e);
                        if (!result.ok)
                            if (auto request = std::get_if<MachineRequestEvent>(&e.data))
                                machine_done({request->request.key, Result<JsonValue>::failure(result.error),
                                              DeliveryState::not_sent});
                        add_effects(std::move(result), "machine_dispatch");
                    }
                },
                [this](PluginEvent e) {
                    if (plugins_) {
                        if (auto request = std::get_if<PluginRequestEvent>(&e.data))
                            if (std::holds_alternative<PluginHostResponse>(request->request))
                                sounds_.erase(request->key);
                        e.now_ms = now_ms();
                        auto result = plugins_->dispatch(e);
                        if (!result.ok)
                            if (auto request = std::get_if<PluginRequestEvent>(&e.data)) {
                                if (!std::holds_alternative<PluginHostResponse>(request->request))
                                    plugin_completed({request->key, Result<JsonValue>::failure(result.error)});
                            }
                        add_effects(std::move(result), "plugin_dispatch");
                    }
                },
                [this](PackageEvent e) {
                    if (packages_) {
                        e.now_ms = now_ms();
                        if (std::holds_alternative<Tick>(e.data))
                            for (const auto &publication : publications_) {
                                auto deadline = candidate_deadlines_.find(publication.first);
                                if (publication.second->committing())
                                    return;
                                // Cancel and commit race through the same atomic phase before
                                // the canonical timeout can retire a pending publication.
                                if (deadline != candidate_deadlines_.end() && e.now_ms >= deadline->second &&
                                    !publication.second->cancel())
                                    return;
                            }
                        if (auto published = std::get_if<PublicationResult>(&e.data)) {
                            if (published->result.ok)
                                committed_publication_ = published->key;
                            else if (published->result.error.code == "publication_outcome_unknown")
                                uncertain_publication_ = published->key;
                            publications_.erase(published->key);
                        }
                        const auto* inspected=std::get_if<FileInspected>(&e.data);
                        if(inspected){
                            ESP_LOGI("sc_content","Validating %s; free heap %u; main stack minimum %u",inspected->path.c_str(),static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_8BIT)),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
                            if(recovery_key_){renderer_.recovery("Checking content: "+inspected->path,{});renderer_.tick();}
                        }
                        auto result = packages_->dispatch(e);
                        if(inspected)ESP_LOGI("sc_content","Validated %s",inspected->path.c_str());
                        std::optional<RequestKey> begun;
                        std::visit(Visitor{[&](const PackageBegin &p) { begun = p.key; },
                                           [&](const PackageRecover &p) { begun = p.key; }, [&](const auto &) {}},
                                   e.data);
                        if (begun) {
                            if (result.ok)
                                candidate_deadlines_[*begun] = e.now_ms + package_timeout_ms_;
                            else
                                activated({*begun, Result<ActivationPlan>::failure(result.error)});
                        }
                        add_effects(std::move(result), "package_dispatch");
                    }
                },
                [this](PluginAssetReady e) {
                    if (plugins_)
                        add_effects(complete_plugin_asset(*plugins_, e.completion, now_ms()),
                                    "plugin_asset_completion");
                },
                [this](AssetReady ready) {
                    const auto read_identity = ready.reference.package_revision + "\n" + ready.reference.path;
                    const auto outstanding = asset_read_frames_.find(read_identity);
                    if (outstanding != asset_read_frames_.end()) {
                        ready.frame_revision = outstanding->second;
                        asset_read_frames_.erase(outstanding);
                    }
                    if(interface_trial_ && interface_trial_->previous && interface_trial_->frame &&
                       interface_trial_->selection.revision==ready.reference.package_revision &&
                       interface_trial_->frame->revision==ready.frame_revision &&
                       interface_trial_->pending_assets.count(ready.reference.path)){
                        if(!ready.status.ok()){interface_trial_fail(canonical(ready.status));return;}
                        std::shared_ptr<AssetCache::Entry> asset;
                        const auto decoded=assets_.ingest(ready.reference,ready.digest,std::move(ready.bytes),asset);
                        if(!decoded.ok()){interface_trial_fail(canonical(decoded));return;}
                        interface_trial_->prepared_assets.push_back(std::move(asset));
                        interface_trial_->pending_assets.erase(ready.reference.path);
                        if(interface_trial_->pending_assets.empty()){
                            auto home=std::move(*interface_trial_->frame);
                            interface_trial_->frame.reset();
                            frame(std::move(home));
                        }
                        return;
                    }
                    if (!pending_frame_ || pending_frame_->revision != ready.frame_revision || !runtime_ ||
                        runtime_->get_snapshot().package_revision !=
                            std::optional<std::string>{ready.reference.package_revision})
                        return;
                    const auto identity = ready.reference.package_revision + "\n" + ready.reference.path;
                    bool asset_available = false;
                    if (ready.status.ok()) {
                        std::shared_ptr<AssetCache::Entry> asset;
                        auto s = assets_.ingest(ready.reference, ready.digest, std::move(ready.bytes), asset);
                        asset_available = s.ok() && static_cast<bool>(asset);
                        if (!s.ok()) {
                            failed_assets_.insert(identity);
                            trace_asset_failure(ready.reference.path, s.code, ready.frame_revision);
#if CONFIG_SC_BOARD_EMULATED
                            ESP_LOGW("sc_assets", "decode rejected: %s (%s); bulk largest=%u", s.code.c_str(),
                                     s.message.c_str(), unsigned(heap_caps_get_largest_free_block(kBulkCaps)));
#endif
                            diagnostic(canonical(s), "asset_decode");
                        }
                    } else {
                        failed_assets_.insert(identity);
                        trace_asset_failure(ready.reference.path, ready.status.code, ready.frame_revision);
#if CONFIG_SC_BOARD_EMULATED
                        ESP_LOGW("sc_assets", "read rejected: %s (%s)", ready.status.code.c_str(), ready.status.message.c_str());
#endif
                        diagnostic(canonical(ready.status), "asset_read");
                    }
                    if (pending_asset_count_)
                        --pending_asset_count_;
                    // Repaint the still-current frame after each asset admission so its
                    // icons appear progressively instead of all staying as placeholders
                    // until the slowest storage read finishes.
                    if (asset_available && !interface_chooser_visible_ && pending_frame_) {
                        const auto presented = renderer_.present(*pending_frame_);
                        if (!presented.ok()) debug_record("frame_failed", 0, ready.frame_revision);
                    }
                    if (!pending_asset_count_) {
                        if (!interface_chooser_visible_) {
                            debug_record("frame_scene", pending_frame_->screen_instance_id.value_or(0), pending_frame_->revision);
                            debug_record("frame_assets", 0, pending_frame_->revision);
                        }
                        pending_frame_.reset();
                        event(CoreEvent{now_ms(), MeasurementsChanged{++measure_generation_}});
                    }
                },
                [this](AdminFinished e) {
                    pending_admin_operations_.erase(e.result.key);
                    if (e.sink)
                        e.sink(std::move(e.result));
                },
                [this](RecoveryListReady e) {
                    // LV_OS_NONE requires font creation and rendering on the same
                    // scheduler thread; the storage worker only discovers data.
                    if (e.status.ok() && !e.records.empty() && (store_.state() == StorageState::ready || store_.state() == StorageState::read_only)) {
                        debug_stage("sd_fonts_load");
                        const auto fonts = sd_fonts::load("/sd");
                        debug_stage("sd_fonts_ready");
                        if (!fonts.ok()) {
                            e.status = {"content_selection_missing", fonts.message};
                            e.records.clear();
                        }
                    }
                    interface_catalogue_=std::move(e.interfaces);
                    settings_publish_pending_=true;
                    recovery_readable_ = e.status.ok() || e.status.code == "content_selection_missing";
                    if (!e.status.ok()) {
                        diagnostic(canonical(e.status), "content_recovery");
                        const bool missing_content=e.status.code=="content_selection_missing";
                        recovery_shell(std::string(missing_content
                            ? "SD card is mounted, but interface data or required fonts are missing or invalid.\n"
                            : "SD content recovery failed.\n")+e.status.message+"\n"+kSdDataDocumentationUrl);
                        return;
                    }
                    debug_stage("interface_recovery_begin");
                    recovery_candidates_ = std::move(e.records);
                    recover_next();
                },
                [this](RecoveryReady e) {
                    debug_stage("recovery_ready");
                    if (stopping_ || !recovery_key_ || !(*recovery_key_ == e.key))
                        return;
                    if (!e.manifest.ok) {
                        diagnostic(e.manifest.error, "content_recovery");
                        adoption_ready({{e.key,Result<ActivationPlan>::failure(e.manifest.error)},
                                        {e.manifest.error.code,e.manifest.error.message},{}});
                        return;
                    }
                    if (manifests_.size() >= 32 && !manifests_.count(e.record.revision)) {
                        const auto error=sc_error("resource_limit", "Retained revision manifests");
                        diagnostic(error, "content_recovery");
                        adoption_ready({{e.key,Result<ActivationPlan>::failure(error)},{error.code,error.message},{}});
                        return;
                    }
                    manifests_[e.record.revision] = std::move(e.manifest.value);
                    if(e.cached && e.record.revision==builtin_revision()) {
                        ESP_LOGI("sc_content","Using exact-firmware internal demo validation cache");
                        activated({e.key,Result<ActivationPlan>::success(recovered_plan(e.record))});
                    } else if(defer_recovered_validation(e.key,e.record,e.bytes)) {
                        activated({e.key,Result<ActivationPlan>::success(recovered_plan(e.record))});
                    } else {
                        event(PackageEvent{now_ms(), PackageRecover{e.key, e.record.revision, std::move(e.bytes), true}});
                    }
                },
                [this](ActivationReady e) { adoption_ready(std::move(e)); },
                [this](ScreenEditReady e) {
                    if(e.completed.result.ok&&e.manifest){const auto& revision=e.completed.result.value.revision;if(manifests_.size()>=32&&!manifests_.count(revision)){e.completed.result=Result<ScreenEditCommit>::failure(sc_error("resource_limit","Retained revision manifests"));}else manifests_[revision]=std::move(*e.manifest);}
                    dispatch_core(CoreEvent{now_ms(),std::move(e.completed)});
                },
                [this](ImportFinished e) {
                    pending_admin_operations_.erase(e.key);
                    if (stopping_) {
                        if (e.sink)
                            e.sink({e.key, "content_activation",
                                    Result<JsonValue>::failure(sc_error(
                                        "cancelled", "Application shutting down; candidate remains unselected"))});
                        return;
                    }
                    if (!e.result.ok) {
                        interface_selections_.erase(e.key);
                        diagnostic(e.result.error, "content_import");
                        if (e.sink)
                            e.sink({e.key, "content_activation", Result<JsonValue>::failure(e.result.error)});
                        return;
                    }
                    if (manifests_.size() >= 32 && !manifests_.count(e.result.value.revision)) {
                        interface_selections_.erase(e.key);
                        if (e.sink)
                            e.sink({e.key, "content_activation",
                                    Result<JsonValue>::failure(sc_error(
                                        "resource_limit", "Retained revision manifest ceiling; candidate preserved"))});
                        auto op = std::make_shared<Operation>(operation_id(e.key), now_ms() + 1000);
                        update_worker_.submit(op, [this, key = e.key] { importer_->abort(key); });
                        return;
                    }
                    admin_activations_[e.key] = std::move(e.sink);
                    candidates_[e.key] = e.result.value.revision;
                    auto manifest = decode_manifest(e.result.value.manifest_bytes, Limits{});
                    if (manifest.ok)
                        manifests_[e.result.value.revision] = std::move(manifest.value);
                    event(PackageEvent{now_ms(), std::move(e.result.value)});
                }},
        std::move(value));
}
void Application::route(CoreEffect effect) {
    if(interface_trial_ && interface_trial_->previous && !std::holds_alternative<ReadContent>(effect) && !std::holds_alternative<Render>(effect) && !std::holds_alternative<smoothie_control::Diagnostic>(effect) && !std::holds_alternative<ScreenEdit>(effect))return;

    std::visit(
        Visitor{
            [this](ReadContent e) {
                std::optional<FileRecord> record;
                auto inventory = manifests_.find(e.package_revision);
                if (inventory != manifests_.end())
                    for (const auto &file : inventory->second.files)
                        if (file.path == e.path)
                            record = file;
                if (!record) {
                    event(CoreEvent{now_ms(),
                                    ContentFailed{e.key, sc_error("asset_inventory_missing",
                                                                  "Content path is not declared in pinned package")}});
                    return;
                }
                if (reject_failed_revision_read(e) || serve_prefetched_read(e, *record))
                    return;
                note_read_requested(e);
                if (background_)
                    background_->make_room_for_user_read();
                auto op = std::make_shared<Operation>(operation_id(e.key), now_ms() + 30000);
                if (!storage_work(op, [this, e, op, record = *record] {
                        FileInfo info;
                        const auto read_started_us = esp_timer_get_time();
                        auto s = store_.inspect(e.package_revision, e.path, e.max_bytes, true, info, op.get());
                        read_durations_.post(e.key, uint64_t(esp_timer_get_time() - read_started_us));
                        if (s.ok() && (info.bytes != record.byte_length || info.sha256 != record.sha256))
                            s = {"content_digest_mismatch", "Pinned content changed after activation"};
                        if (op->finish_once()) {
                            if (s.ok())
                                enqueue(CoreEvent{now_ms(), ContentLoaded{e.key, e.path, std::move(info.document)}});
                            else
                                enqueue(CoreEvent{now_ms(), ContentFailed{e.key, canonical(s)}});
                        }
                    }))
                    event(CoreEvent{now_ms(), ContentFailed{e.key, sc_error("resource_limit", "Storage queue full")}});
            },
            [this](ScreenEdit e) {
                auto fail=[this,key=e.key](ScError error){enqueue(ScreenEditReady{CoreScreenEditCompleted{key,Result<ScreenEditCommit>::failure(std::move(error))},{}});};
                if(interface_trial_){fail(sc_error("navigation_busy","Screen customization is unavailable during interface activation"));return;}
                const auto revision="edit-"+std::to_string(e.key.session_id)+"-"+std::to_string(e.key.request_id)+"-"+std::to_string(now_ms());
                const auto limits=runtime_configuration_.limits;
                const auto registry=runtime_configuration_.registry;
                auto op=std::make_shared<Operation>(operation_id(e.key),now_ms()+30000);
                if(!storage_work(op,[this,e,op,revision,limits,registry,fail]() mutable {
                    auto result=apply_screen_edit_transaction(store_,e.base_revision,e.path,e.customization,revision,limits,registry, *op);
                    if(!result.ok){if(op->finish_once())enqueue(ScreenEditReady{CoreScreenEditCompleted{e.key,Result<ScreenEditCommit>::failure(std::move(result.error))},{}});return;}
                    if(op->finish_once())enqueue(ScreenEditReady{CoreScreenEditCompleted{e.key,Result<ScreenEditCommit>::success(std::move(result.value.commit))},std::move(result.value.manifest)});
                },[this,e,fail]{fail(sc_error("resource_limit","Screen edit storage queue allocation failed"));}))fail(sc_error("resource_limit","Screen edit storage queue is full"));
            },
            [this](Render e) { frame(std::move(e.frame)); },
            [this](SettingWrite e) { settings_write(e); },
            [this](MachineRequestEffect e) { machine_request(Service::core, e.key, e.intent, {}, &e.origin); },
            [this](CorePluginRequest e) { plugin_start(e); },
            [this](SoundRequest e) {
                auto status = audio_.play(
                    e.key, e.asset ? std::optional<AssetReference>{{e.package_revision, *e.asset}} : std::nullopt,
                    e.tone, e.asset ? file_record({e.package_revision, *e.asset}) : std::nullopt,
                    [this, key = e.key](Result<JsonValue> result) {
                        enqueue(CoreEvent{now_ms(), SoundCompleted{key, std::move(result)}});
                    });
                if (!status.ok())
                    event(CoreEvent{now_ms(), SoundCompleted{e.key, json_result(status)}});
            },
            [this](PlatformDialog e) {
                auto status = renderer_.show_dialog(e.dialog, [this, key = e.key](std::string id, JsonValue result) {
                    if (platform_dialog_key_ && *platform_dialog_key_ == key)
                        platform_dialog_key_.reset();
                    enqueue(CoreEvent{now_ms(), DialogResult{key, std::move(id), std::move(result)}});
                });
                if (!status.ok())
                    event(CoreEvent{now_ms(), DialogFailed{e.key, e.dialog.id, canonical(status)}});
                else
                    platform_dialog_key_ = e.key;
            },
            [this](Cancel e) { cancel(e.key); },
            [this](RequestCompleted e) {
                auto link = core_links_.find(e.key);
                if (link == core_links_.end()) {
                    auto admin = admin_core_.find(e.key);
                    if (admin != admin_core_.end()) {
                        auto callback = std::move(admin->second);
                        admin_core_.erase(admin);
                        if (callback)
                            callback({e.key, "navigate", std::move(e.result)});
                    }
                    return;
                }
                auto dialog = plugin_dialogs_.find(e.key);
                if (dialog != plugin_dialogs_.end() && e.result.ok && dialog->second.modal_key) {
                    auto retained = link->second;
                    retained.child_key = *dialog->second.modal_key;
                    core_links_.erase(link);
                    core_links_[retained.child_key] = std::move(retained);
                    plugin_dialogs_.erase(dialog);
                    return;
                }
                if (dialog != plugin_dialogs_.end())
                    plugin_dialogs_.erase(dialog);
                host_response(link->second.parent_key, std::move(e.result));
                core_links_.erase(link);
            },
            [this](CorePluginInput e) {
                event(PluginEvent{
                    now_ms(), PluginRequestEvent{key(), PluginInput{e.plugin_session_id, e.event, e.scene_revision}}});
            },
            [this](smoothie_control::Diagnostic e) { if(interface_trial_ && interface_trial_->previous)interface_trial_fail(e.error);else diagnostic(e.error, "core"); }},
        std::move(effect));
}
void Application::route(MachineEffect effect) {
    std::visit(
        Visitor{
            [this](OpenTransport e) {
                if (stopping_) {
                    event(MachineEvent{
                        now_ms(), TransportError{e.key, sc_error("cancelled", "Shutdown before transport admission"),
                                                 DeliveryState::not_sent}});
                    return;
                }
                if (transport_)
                    transport_->open(e);
            },
            [this](WriteBytes e) {
                if (stopping_) {
                    event(MachineEvent{
                        now_ms(), TransportError{e.key, sc_error("cancelled", "Shutdown before transport admission"),
                                                 DeliveryState::not_sent}});
                    return;
                }
                if (transport_)
                    transport_->write(e);
            },
            [this](HttpRequest e) {
                if (stopping_) {
                    event(MachineEvent{
                        now_ms(), TransportError{e.key, sc_error("cancelled", "Shutdown before transport admission"),
                                                 DeliveryState::not_sent}});
                    return;
                }
                if (transport_)
                    transport_->http(e);
            },
            [this](WebsocketSend e) {
                if (stopping_) {
                    event(MachineEvent{
                        now_ms(), TransportError{e.key, sc_error("cancelled", "Shutdown before transport admission"),
                                                 DeliveryState::not_sent}});
                    return;
                }
                if (transport_)
                    transport_->websocket_send(e);
            },
            [this](CloseTransport e) {
                if (transport_)
                    transport_->close(e);
            },
            [this](MachineRequestCompleted e) { machine_done(e); },
            [this](SnapshotChanged e) {
                event(CoreEvent{now_ms(), CoreMachineSnapshot{e.snapshot}});
                // A snapshot is telemetry, never completion of an unrelated action.
                for (const auto &scope : plugin_scopes_) {
                    auto grant = plugin_grants_.find(scope.first);
                    if (scope.second.retired || grant == plugin_grants_.end() ||
                        std::find(grant->second.begin(), grant->second.end(), "machine.observe") == grant->second.end())
                        continue;
                    PluginInput input;
                    input.session_id = scope.first;
                    input.event = machine_subscription(e.snapshot);
                    event(PluginEvent{now_ms(), PluginRequestEvent{key(), std::move(input)}});
                }
            },
            [this](smoothie_control::Diagnostic e) { diagnostic(e.error, "machine"); }},
        std::move(effect));
}
void Application::machine_request(Service parent, RequestKey parent_key, const MachineIntent &intent,
                                  std::optional<uint32_t> plugin_session, const Origin *source_origin) {
    Origin origin;
    if (parent == Service::core) {
        auto snapshot = runtime_->get_snapshot();
        if (snapshot.session_id != parent_key.session_id || snapshot.shutdown ||
            (source_origin &&
             (source_origin->service != Origin::Service::core || source_origin->session_id != snapshot.session_id ||
              source_origin->screen_instance_id != snapshot.screen_instance_id))) {
            event(CoreEvent{now_ms(), CoreMachineCompleted{parent_key,
                                                           Result<JsonValue>::failure(
                                                               sc_error("retired_session", "Action owner retired")),
                                                           DeliveryState::not_sent}});
            return;
        }
        origin.service = Origin::Service::core;
        origin.session_id = snapshot.session_id;
        origin.screen_instance_id = snapshot.screen_instance_id;
        if (source_origin)
            origin.node_id = source_origin->node_id;
    } else {
        auto scope = plugin_session ? plugin_scopes_.find(*plugin_session) : plugin_scopes_.end();
        if (scope == plugin_scopes_.end() || scope->second.retired) {
            host_response(parent_key, Result<JsonValue>::failure(sc_error("retired_session", "Plugin owner retired")),
                          DeliveryState::not_sent);
            return;
        }
        origin.service = Origin::Service::plugin;
        origin.session_id = scope->first;
        origin.plugin_id = scope->second.plugin_id;
    }
    auto grant = authorization_.mint(origin, intent, now_ms());
    if (!grant.ok) {
        if (parent == Service::core)
            event(CoreEvent{now_ms(), CoreMachineCompleted{parent_key, Result<JsonValue>::failure(grant.error),
                                                           DeliveryState::not_sent}});
        else
            host_response(parent_key, Result<JsonValue>::failure(grant.error), DeliveryState::not_sent);
        return;
    }
    if (machine_links_.size() + retired_outcomes_.size() >= 32) {
        authorization_.revoke(grant.value);
        auto failure = Result<JsonValue>::failure(sc_error("resource_limit", "Machine correlation table"));
        if (parent == Service::core)
            event(CoreEvent{now_ms(), CoreMachineCompleted{parent_key, failure, DeliveryState::not_sent}});
        else
            host_response(parent_key, failure, DeliveryState::not_sent);
        return;
    }
    auto child = key();
    machine_links_[child] = {parent, parent_key, child, origin, grant.value, false};
    event(MachineEvent{now_ms(), MachineRequestEvent{{child, intent, origin, grant.value}}});
}
void Application::machine_done(const MachineRequestCompleted &completed) {
    auto i = machine_links_.find(completed.key);
    if (i == machine_links_.end()) {
        diagnostic(sc_error("stale_completion", "Unmatched machine completion"), "machine_completion");
        return;
    }
    auto link = std::move(i->second);
    machine_links_.erase(i);
    authorization_.revoke(link.grant);
    if (link.retired) {
        retired_outcomes_.push_back({link.parent_key, completed});
        diagnostic(sc_error("retired_owner_machine_result",
                            "Exact machine result/delivery retained in bounded host outcome journal"),
                   "machine_completion");
        return;
    }
    if (link.parent == Service::core)
        event(CoreEvent{now_ms(), CoreMachineCompleted{link.parent_key, completed.result, completed.delivery_state}});
    else
        host_response(link.parent_key, completed.result, completed.delivery_state);
}
void Application::host_response(RequestKey request, Result<JsonValue> result, std::optional<DeliveryState> delivery) {
    PluginHostResponse response;
    response.key = request;
    response.result = std::move(result);
    response.delivery_state = delivery;
    event(PluginEvent{now_ms(), PluginRequestEvent{request, std::move(response)}});
}
void Application::plugin_start(const CorePluginRequest &effect) {
    if (auto start = std::get_if<PluginStart>(&effect.request)) {
        const auto snapshot = runtime_->get_snapshot();
        if (!snapshot.package_revision) {
            event(CoreEvent{now_ms(),
                            PluginFinished{effect.key, Result<JsonValue>::failure(sc_error(
                                                           "package_unavailable", "Plugin has no pinned package"))}});
            return;
        }
        const auto revision = *snapshot.package_revision;
        auto inventory = manifests_.find(revision);
        if (inventory == manifests_.end()) {
            event(CoreEvent{
                now_ms(), PluginFinished{effect.key, Result<JsonValue>::failure(
                                                         sc_error("package_unavailable", "Plugin manifest missing"))}});
            return;
        }
        auto declaration = std::find_if(inventory->second.plugins.begin(), inventory->second.plugins.end(),
                                        [&](const auto &p) { return p.id == start->plugin_id; });
        if (declaration == inventory->second.plugins.end()) {
            event(CoreEvent{now_ms(),
                            PluginFinished{effect.key, Result<JsonValue>::failure(sc_error(
                                                           "plugin_undeclared", "Plugin is not in active manifest"))}});
            return;
        }
        auto record = plugin_records_.find(revision + "\n" + start->plugin_id);
        if (record != plugin_records_.end() && record->second.loaded && !record->second.retired) {
            pending_core_plugins_.insert(effect.key);
            event(PluginEvent{now_ms(), PluginRequestEvent{effect.key, effect.request}});
            return;
        }
        if (record != plugin_records_.end() && record->second.pending_start) {
            event(CoreEvent{now_ms(), PluginFinished{effect.key, Result<JsonValue>::failure(sc_error(
                                                                     "plugin_busy", "Module is already loading"))}});
            return;
        }
        auto file = std::find_if(inventory->second.files.begin(), inventory->second.files.end(),
                                 [&](const auto &f) { return f.path == declaration->wasm_path; });
        if (file == inventory->second.files.end()) {
            event(CoreEvent{
                now_ms(), PluginFinished{effect.key, Result<JsonValue>::failure(sc_error("asset_inventory_missing",
                                                                                         "Plugin module inventory"))}});
            return;
        }
        if (plugin_scopes_.size() >= 64 || plugin_records_.size() >= 64 || load_starts_.size() >= 16) {
            event(CoreEvent{
                now_ms(),
                PluginFinished{effect.key,
                               Result<JsonValue>::failure(sc_error(
                                   "resource_limit",
                                   "Retained plugin scope/module ownership ceiling; orderly restart required"))}});
            return;
        }
        auto child = key();
        PluginLoad load;
        load.plugin_id = start->plugin_id;
        load.asset = {revision, declaration->wasm_path};
        load.permissions = declaration->permissions;
        load.manifest_digest = file->sha256;
        load.byte_length = file->byte_length;
        load.package_id = inventory->second.package_id;
        load.declared_limits = declaration->limits;
        load.trusted = trusted_plugin(inventory->second.package_id, start->plugin_id, file->sha256);
        load.delivery_mode = "push";
        load_starts_[child] = effect;
        PluginRecord pending;
        pending.revision = revision;
        pending.plugin_id = start->plugin_id;
        pending.pending_start = effect;
        plugin_records_[revision + "\n" + start->plugin_id] = std::move(pending);
        event(PluginEvent{now_ms(), PluginRequestEvent{child, std::move(load)}});
        return;
    }
    if (auto input = std::get_if<PluginInput>(&effect.request)) {
        if (auto json = std::get_if<JsonValue>(&input->event))
            if (auto object = std::get_if<JsonValue::Object>(&json->data)) {
                auto kind = object->find("kind");
                if (kind != object->end())
                    if (auto text = std::get_if<std::string>(&kind->second.data))
                        if (*text == "retire") {
                            auto scope = plugin_scopes_.find(input->session_id);
                            if (scope != plugin_scopes_.end())
                                event(PluginEvent{now_ms(),
                                                  PluginRequestEvent{key(), PluginStop{scope->second.plugin_id}}});
                            return;
                        }
            }
    }
    pending_core_plugins_.insert(effect.key);
    event(PluginEvent{now_ms(), PluginRequestEvent{effect.key, effect.request}});
}
void Application::plugin_completed(const RequestCompleted &completed) {
    auto loading = load_starts_.find(completed.key);
    if (loading != load_starts_.end()) {
        auto start = loading->second;
        load_starts_.erase(loading);
        auto intent = std::get_if<PluginStart>(&start.request);
        uint32_t session = 0;
        if (completed.result.ok)
            if (auto object = std::get_if<JsonValue::Object>(&completed.result.value.data)) {
                auto value = object->find("session_id");
                if (value != object->end())
                    if (auto number = std::get_if<double>(&value->second.data))
                        if (*number > 0 && *number <= UINT32_MAX)
                            session = uint32_t(*number);
            }
        if (!completed.result.ok || !intent || !session) {
            if (intent) {
                for (auto i = plugin_records_.begin(); i != plugin_records_.end();) {
                    if (i->second.plugin_id == intent->plugin_id && !i->second.loaded)
                        i = plugin_records_.erase(i);
                    else
                        ++i;
                }
            }
            event(CoreEvent{now_ms(), PluginFinished{start.key, completed.result.ok
                                                                    ? Result<JsonValue>::failure(sc_error(
                                                                          "plugin_session_invalid",
                                                                          "Load completion omitted native session"))
                                                                    : completed.result}});
            return;
        }
        for (auto &item : plugin_records_)
            if (item.second.plugin_id == intent->plugin_id && item.second.pending_start) {
                item.second.loaded = true;
                item.second.session = session;
                item.second.pending_start.reset();
                plugin_scopes_[session] = item.second;
                // Package adoption holds its revision pin until all guest engines
                // have retired at shutdown; a guest cannot outlive its SD revision.
                if (!revision_pins_.count(item.second.revision)) {
                    event(CoreEvent{
                        now_ms(),
                        PluginFinished{start.key, Result<JsonValue>::failure(sc_error(
                                                      "package_unpinned", "Plugin revision lacks an adoption pin"))}});
                    return;
                }
                PluginCapabilitySnapshot capability;
                capability.active = true;
                capability.revision = 1;
                auto manifest = manifests_.find(item.second.revision);
                if (manifest != manifests_.end())
                    for (const auto &declaration : manifest->second.plugins)
                        if (declaration.id == item.second.plugin_id)
                            capability.declared = declaration.permissions;
                const auto allowed = [this](const std::string &permission) {
                    if (permission == "scene" || permission == "navigation" || permission == "dialogs" ||
                        permission == "state" || permission == "assets")
                        return true;
                    if (permission == "sound")
                        return configuration_.sound_enabled;
                    if (permission == "machine.observe" || permission == "machine.connection")
                        return machine_permitted_;
                    if (permission == "machine.console")
                        return machine_permitted_ && configuration_.allow_console;
                    if (permission.rfind("machine.", 0) == 0)
                        return machine_permitted_ && configuration_.allow_mutations;
                    return false;
                };
                for (const auto &permission : capability.declared)
                    if (allowed(permission)) {
                        capability.host.push_back(permission);
                        capability.user.push_back(permission);
                        capability.machine.push_back(permission);
                    }
                plugin_grants_[session] = capability.host;
                auto granted = set_plugin_capabilities(*plugins_, session, capability);
                auto context = set_plugin_context(*plugins_, session, {"en", active_theme_id_, active_viewport_});
                if (!granted.ok || !context.ok) {
                    auto error = granted.ok ? context.error : granted.error;
                    diagnostic(error, "plugin_context_admission");
                    event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginStop{item.second.plugin_id}}});
                    event(CoreEvent{now_ms(), PluginFinished{start.key, Result<JsonValue>::failure(error)}});
                    return;
                }
                break;
            }
        pending_core_plugins_.insert(start.key);
        event(PluginEvent{now_ms(), PluginRequestEvent{start.key, start.request}});
        return;
    }
    if (pending_core_plugins_.erase(completed.key))
        event(CoreEvent{now_ms(), PluginFinished{completed.key, completed.result}});
}
bool Application::trusted_plugin(const std::string &package, const std::string &plugin,
                                 const std::string &digest) const {
    if (!configuration_valid_ || !configuration_.allow_cooperative_trusted_plugins)
        return false;
    auto record = configuration_.trusted_plugins.find(package + "/" + plugin);
    return record != configuration_.trusted_plugins.end() && record->second == digest;
}
void Application::read_plugin(const ReadPluginAsset &effect) {
    const bool loading = load_starts_.count(effect.key) != 0;
    const auto manifest = manifests_.find(effect.asset.package_revision);
    std::optional<FileRecord> file;
    std::string package_id;
    if (manifest != manifests_.end()) {
        package_id = manifest->second.package_id;
        for (const auto &candidate : manifest->second.files)
            if (candidate.path == effect.asset.path)
                file = candidate;
    }
    if (!file) {
        auto failure =
            Result<Bytes>::failure(sc_error("asset_inventory_missing", "Plugin asset absent from pinned inventory"));
        if (loading)
            event(PluginAssetReady{
                {effect.key, std::move(failure), false, false, package_id, PluginAssetCompletion::Delivery::push}});
        else {
            PluginHostResponse response;
            response.key = effect.key;
            response.result = Result<JsonValue>::failure(failure.error);
            event(PluginEvent{now_ms(), PluginRequestEvent{effect.key, std::move(response)}});
        }
        return;
    }
    bool trusted = false;
    if (loading) {
        auto start = load_starts_.find(effect.key);
        if (start != load_starts_.end())
            if (auto intent = std::get_if<PluginStart>(&start->second.request))
                trusted = trusted_plugin(package_id, intent->plugin_id, file->sha256);
    }
    auto op = std::make_shared<Operation>(operation_id(effect.key), now_ms() + 30000);
    const auto record = *file;
    if (!storage_work(op, [this, effect, record, package_id, loading, trusted, op] {
            FileInfo inspected;
            auto s = op->cancelled() ? Status::failure("cancelled", "Plugin asset read cancelled")
                                     : store_.inspect(effect.asset.package_revision, effect.asset.path,
                                                      loading ? effect.max_bytes : CONFIG_SC_ASSET_BYTES, true,
                                                      inspected, op.get());
            if (s.ok() && (record.sha256 != inspected.sha256 || record.byte_length != inspected.bytes))
                s = Status::failure("asset_digest_mismatch", "Plugin asset inventory mismatch");
            if (loading) {
                PluginAssetCompletion completion;
                completion.key = effect.key;
                completion.integrity_verified = s.ok();
                completion.trusted = trusted;
                completion.package_id = package_id;
                completion.result = s.ok() ? Result<Bytes>::success(std::move(inspected.document))
                                           : Result<Bytes>::failure(canonical(s));
                if (op->finish_once())
                    enqueue(PluginAssetReady{std::move(completion)});
            } else {
                PluginHostResponse response;
                response.key = effect.key;
                response.integrity_verified = s.ok();
                response.trusted = false;
                response.package_id = package_id;
                const auto offset = effect.offset.value_or(0);
                if (s.ok() && offset > inspected.document.size())
                    s = Status::failure("asset_offset_invalid", "Guest asset offset");
                if (s.ok()) {
                    const auto count = std::min(effect.max_bytes, inspected.document.size() - offset);
                    response.bytes =
                        Bytes(inspected.document.begin() + offset, inspected.document.begin() + offset + count);
                    response.result =
                        Result<JsonValue>::success(JsonValue::Object{{"byte_length", double(inspected.bytes)},
                                                                     {"offset", double(offset)},
                                                                     {"sha256", record.sha256}});
                } else
                    response.result = Result<JsonValue>::failure(canonical(s));
                if (op->finish_once())
                    enqueue(PluginEvent{now_ms(), PluginRequestEvent{effect.key, std::move(response)}});
            }
        })) {
        if (loading)
            event(PluginAssetReady{{effect.key,
                                    Result<Bytes>::failure(sc_error("resource_limit", "Plugin storage queue")), false,
                                    false, package_id, PluginAssetCompletion::Delivery::push}});
        else
            host_response(effect.key, Result<JsonValue>::failure(sc_error("resource_limit", "Plugin storage queue")));
    }
}
void Application::route(PluginEffect effect) {
    std::visit(
        Visitor{
            [this](ReadPluginAsset e) { read_plugin(e); },
            [this](ExecuteGuest e) {
                diagnostic(sc_error("engine_contract_violation", "execute_guest escaped Task 04 engine ownership"),
                           "plugin");
                event(PluginEvent{now_ms(), PluginExecutionTrapped{e.key, sc_error("engine_contract_violation",
                                                                                   "Unowned guest execution effect")}});
            },
            [this](TerminateGuest) {
                diagnostic(sc_error("engine_contract_violation", "terminate_guest escaped Task 04 engine ownership"),
                           "plugin");
            },
            [this](SceneChanged e) {
                if (e.key && core_links_.size() >= 128) {
                    host_response(*e.key, Result<JsonValue>::failure(
                                              sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                const auto child = key();
                if (e.key)
                    core_links_[child] = {Service::plugin, *e.key, child, {}, {}, false};
                event(CoreEvent{now_ms(), PluginScene{e.session_id, std::move(e.screen),
                                                      e.key ? std::optional<RequestKey>{child} : std::nullopt,
                                                      e.scene_revision}});
            },
            [this](PluginCoreAction e) {
                if (core_links_.size() >= 128) {
                    host_response(
                        e.key, Result<JsonValue>::failure(sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                const auto child = key();
                core_links_[child] = {Service::plugin, e.key, child, {}, {}, false};
                if (e.action.kind == Action::Kind::show_dialog)
                    plugin_dialogs_[child] = {e.key, std::nullopt, e.action.dialog.id};
                event(CoreEvent{now_ms(), CorePluginAction{child, e.session_id, std::move(e.action)}});
            },
            [this](PluginStateRequest e) {
                if (core_links_.size() >= 128) {
                    host_response(
                        e.key, Result<JsonValue>::failure(sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                const auto child = key();
                core_links_[child] = {Service::plugin, e.key, child, {}, {}, false};
                event(CoreEvent{now_ms(), CorePluginStateRequest{child, e.session_id, e.operation,
                                                                 std::move(e.state_key), std::move(e.value)}});
            },
            [this](MachineRequestEffect e) { machine_request(Service::plugin, e.key, e.intent, e.key.session_id); },
            [this](PluginSoundRequest e) {
                sounds_[e.key] = Service::plugin;
                auto s = audio_.play(e.key, e.asset, e.tone, e.asset ? file_record(*e.asset) : std::nullopt,
                                     [this, key = e.key](Result<JsonValue> result) {
                                         PluginHostResponse response;
                                         response.key = key;
                                         response.result = std::move(result);
                                         enqueue(PluginEvent{now_ms(), PluginRequestEvent{key, std::move(response)}});
                                     });
                if (!s.ok()) {
                    sounds_.erase(e.key);
                    host_response(e.key, json_result(s));
                }
            },
            [this](DialogRequest e) {
                if (core_links_.size() >= 128) {
                    host_response(
                        e.key, Result<JsonValue>::failure(sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                auto scope = plugin_scopes_.find(e.key.session_id);
                if (scope == plugin_scopes_.end()) {
                    host_response(e.key,
                                  Result<JsonValue>::failure(sc_error("retired_session", "Unknown modal owner")));
                    return;
                }
                const auto child = key();
                core_links_[child] = {Service::plugin, e.key, child, {}, {}, false};
                plugin_dialogs_[child] = {e.key, std::nullopt, e.dialog.id};
                Action action;
                action.kind = Action::Kind::show_dialog;
                action.dialog = std::move(e.dialog);
                event(CoreEvent{now_ms(), CorePluginAction{child, scope->first, std::move(action)}});
            },
            [this](RetireScope e) {
                authorization_.revoke_owner(Origin::Service::plugin, e.session_id);
                plugin_grants_.erase(e.session_id);
                for (auto link = core_links_.begin(); link != core_links_.end();)
                    if (link->second.parent_key.session_id == e.session_id) {
                        plugin_dialogs_.erase(link->first);
                        link = core_links_.erase(link);
                    } else
                        ++link;
                for (const auto &pending : e.pending_keys)
                    cancel(pending);
                for (auto &link : machine_links_)
                    if (link.second.origin.service == Origin::Service::plugin &&
                        link.second.origin.session_id == e.session_id) {
                        link.second.retired = true;
                        event(MachineEvent{now_ms(), CancelRequest{link.first}});
                    }
                event(CoreEvent{now_ms(), PluginScopeRetired{e.session_id, "plugin_retired"}});
                auto scope = plugin_scopes_.find(e.session_id);
                if (scope != plugin_scopes_.end()) {
                    scope->second.retired = true;
                    for (auto &record : plugin_records_)
                        if (record.second.session == e.session_id)
                            record.second.retired = true;
                    // Scope retirement does not imply the engine has released bytes.
                    // Package pins are retained until orderly engine disposal.
                }
            },
            [this](RequestCompleted e) { plugin_completed(e); },
            [this](smoothie_control::Diagnostic e) { diagnostic(e.error, "plugin"); }},
        std::move(effect));
}
void Application::route(PackageEffect effect) {
    std::visit(
        Visitor{[this](InspectFile e) {
                    auto candidate = candidates_.find(e.key);
                    if (candidate == candidates_.end()) {
                        event(PackageEvent{
                            now_ms(),
                            InspectionFailed{e.key, e.path, sc_error("retired_session", "Unknown package candidate")}});
                        return;
                    }
                    const auto revision = candidate->second;
                    auto op = std::make_shared<Operation>(operation_id(e.key), now_ms() + 30000);
                    if (!storage_work(op, [this, e, revision, op] {
                            FileInfo info;
                            auto s = op->cancelled() ? Status::failure("cancelled", "Package inspection cancelled")
                                                     : store_.inspect(revision, e.path, e.max_bytes,
                                                                      e.include_document_bytes, info, op.get());
                            if (op->finish_once()) {
                                if (s.ok())
                                    enqueue(PackageEvent{
                                        now_ms(), FileInspected{e.key, e.path, info.bytes, info.sha256,
                                                                e.include_document_bytes
                                                                    ? std::optional<Bytes>{std::move(info.document)}
                                                                    : std::nullopt}});
                                else
                                    enqueue(PackageEvent{now_ms(), InspectionFailed{e.key, e.path, canonical(s)}});
                            }
                        }))
                        event(PackageEvent{
                            now_ms(),
                            InspectionFailed{e.key, e.path, sc_error("resource_limit", "Package inspection queue")}});
                },
                [this](Publish e) {
                    if(interface_selections_.count(e.key)) {
                        // Installed folders are durable already. Their boot choice is committed
                        // with adoption, never through imported revision publication receipts.
                        event(PackageEvent{now_ms(),PublicationResult{e.key,Result<void>::success()}});
                        return;
                    }
                    auto deadline = candidate_deadlines_.find(e.key);
                    auto op = std::make_shared<Operation>(
                        operation_id(e.key), deadline == candidate_deadlines_.end() ? now_ms() : deadline->second);
                    publications_[e.key] = op;
                    if (!storage_work(
                            op,
                            [this, e, op] {
                                Selection record;
                                auto s = op->cancelled()
                                             ? Status::failure("cancelled", "Package publication cancelled")
                                             : store_.publication(e.plan.revision, e.plan.manifest_digest, record, *op);
                                PackageEvent completed{
                                    now_ms(), PublicationResult{e.key, s.ok() ? Result<void>::success()
                                                                              : Result<void>::failure(canonical(s))}};
                                if (op->finish_once())
                                    enqueue(std::move(completed));
                            },
                            [this, key = e.key, op] {
                                PackageEvent completed{
                                    now_ms(),
                                    PublicationResult{
                                        key, Result<void>::failure(sc_error(
                                                 op->committing() ? "publication_outcome_unknown" : "resource_limit",
                                                 "allocation"))}};
                                if (op->finish_once())
                                    enqueue(std::move(completed));
                            }))
                        event(PackageEvent{
                            now_ms(), PublicationResult{e.key, Result<void>::failure(
                                                                   sc_error("resource_limit", "Publication queue"))}});
                },
                [this](ActivationCompleted e) { activated(e); },
                [this](smoothie_control::Diagnostic e) { diagnostic(e.error, "packages"); }},
        std::move(effect));
}
void Application::recovery_shell(const std::string &text) {
    renderer_.recovery(text, {{"Choose interface", [this] { interface_chooser(); }},
                              {"Retry content recovery",
                               [this] {
                                   if (!stopping_ && !recovery_key_)
                                       begin_recovery(true);
                               }},
                              {"Show last error", [this] {
                                   auto entries = diagnostics_.snapshot();
                                   renderer_.recovery(
                                       entries.empty() ? "No diagnostic recorded"
                                                       : entries.back().operation + ": " + entries.back().code + "\n" +
                                                             entries.back().detail,
                                       {{"Return to recovery", [this] {
                                             recovery_shell("No machine connection is implied by panel recovery.");
                                         }}});
                               }}});
}
void Application::interface_chooser(size_t index,const std::string& message) {
    if (stopping_ || recovery_key_) return;
    if(interface_catalogue_.empty()){recovery_shell("No valid interface metadata found on the SD card.");return;}
    index%=interface_catalogue_.size();
    interface_chooser_visible_=true;
    pending_frame_.reset();pending_asset_count_=0;
    renderer_.recovery("Interface "+std::to_string(index+1)+" / "+std::to_string(interface_catalogue_.size())+"\n"+interface_catalogue_[index].title+"\n"+interface_catalogue_[index].description+"\n"+message,
        {{"Use this interface",[this,index]{
            const auto status=select_interface_owned(key(),interface_catalogue_[index].id,true,[this,index](AdminResult result){
                if(!result.result.ok)interface_chooser(index,result.result.error.message);
            },true);
            if(!status.ok())interface_chooser(index,status.message);
            else renderer_.recovery("Checking selected interface from SD. Existing machine connection is unchanged.",{});
        }},
         {"Next interface",[this,index]{interface_chooser(index+1);}},
         {"Return to screen",[this]{
            interface_chooser_visible_=false;
            if(runtime_&&runtime_->get_snapshot().screen_instance_id)event(CoreEvent{now_ms(),MeasurementsChanged{++measure_generation_}});
            else begin_recovery();
         }}});
}
Status Application::select_interface(RequestKey request,const std::string& family,bool authorized,AdminSink sink) {
    return select_interface_owned(request,family,authorized,std::move(sink),false);
}
Status Application::select_interface_owned(RequestKey request,const std::string& family,bool authorized,AdminSink sink,bool internal) try {
    if (!authorized) return {"permission_denied","Interface selection requires an operator gesture"};
    if (xTaskGetCurrentTaskHandle()!=scheduler_task_)return {"wrong_owner","Interface selection belongs to scheduler task"};
    if(stopping_||!services_ready_||!sink||recovery_key_||!candidates_.empty())return {"administration_unavailable","Wait for active content transaction"};
    if(std::none_of(interface_catalogue_.begin(),interface_catalogue_.end(),[&](const auto& item){return item.id==family;}))return {"interface_unknown","Interface is absent from the verified SD catalogue"};
    if(internal){
        // Only this private scheduler-owned picker route may reserve host keys.
        if(request.session_id!=host_session_||!request.request_id)return {"request_key_invalid","Picker requires its allocated host key"};
        if(pending_admin_operations_.count(request)||admin_activations_.count(request)||candidates_.count(request))return {"request_key_busy","Interface transaction key is occupied"};
        if(pending_admin_operations_.size()>=32)return {"resource_limit","Interface ownership table"};
        pending_admin_operations_.insert(request);
    }else{const auto reserved=reserve_admin(request);if(!reserved.ok())return reserved;}
    interface_selections_.insert(request);
    const std::string revision="interface-"+family;
    auto op=std::make_shared<Operation>(operation_id(request),now_ms()+30000);
    auto failed=[this,request,sink]{enqueue(ImportFinished{request,Result<PackageBegin>::failure(sc_error("resource_limit","Interface selection allocation")),sink});};
    if(!storage_work(op,[this,request,revision,family,sink,op]{
        Bytes bytes;auto status=store_.read(revision,"package.yaml",262144,bytes,op.get());
        auto manifest=status.ok()?decode_manifest(bytes,Limits{}):Result<PackageManifest>::failure(canonical(status));
        std::vector<std::string> paths;
        if(manifest.ok){
            std::vector<InterfaceInfo> current;status=store_.interfaces(current);
            if(status.ok() && std::none_of(current.begin(),current.end(),[&](const auto& item){return item.id==family && item.manifest_digest==sha256_hex(bytes.data(),bytes.size());}))status={"interface_metadata_invalid","Selected interface metadata changed or is invalid"};
            if(status.ok()){
                std::vector<FileInfo> declared;for(const auto& file:manifest.value.files)declared.push_back({file.path,file.sha256,file.byte_length,{}});
                status=store_.index(revision,4097,paths,declared);
            }
            if(status.ok()){
                std::set<std::string> expected{"package.yaml"};for(const auto& file:manifest.value.files)expected.insert(file.path);
                if(std::set<std::string>(paths.begin(),paths.end())!=expected)status={"content_inventory_mismatch","Selected SD interface has missing or unlisted files"};
            }
        }
        if(!manifest.ok)status={manifest.error.code,manifest.error.message};
        const auto previous=store_.selected();
        auto result=status.ok()?Result<PackageBegin>::success(PackageBegin{request,revision,previous.empty()?std::nullopt:std::optional<std::string>{previous},std::move(bytes)}):Result<PackageBegin>::failure(canonical(status));
        if(op->finish_once())enqueue(ImportFinished{request,std::move(result),sink});
    },std::move(failed))){pending_admin_operations_.erase(request);interface_selections_.erase(request);return {"resource_limit","Interface selection storage queue"};}
    return {};
} catch(const std::bad_alloc&) {AllocationBoundary::failed();return {"resource_limit","Interface selection allocation"};}
  catch(const std::length_error&) {AllocationBoundary::failed();return {"resource_limit","Interface selection length"};}
void Application::begin_recovery(bool retry_storage_mount) {
    if (stopping_ || recovery_key_)
        return;
    renderer_.recovery(kS3UsbLocalOnly
        ? "USB-only local mode. Machine access disabled. Loading internal content."
        : "Loading content from the SD card.",{});
    auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 30000);
    if (!storage_work(op, [this, op, retry_storage_mount] {
            std::vector<Selection> records;
            Status status;
            if (op->cancelled() || op->expired())
                status = {"cancelled", "Content recovery cancelled or expired"};
            if (status.ok() && store_.state() != StorageState::ready && store_.state() != StorageState::read_only) {
                if (retry_storage_mount) {
                    // An explicit operator retry may remount SD, but never revoke
                    // pins held by the visible frame or a guest to force it.
                    status = store_.unmount();
                    if (status.ok())
                        status = store_.mount();
                } else {
                    // Startup must reach the immutable fallback immediately when
                    // no usable card was mounted; retries belong to the recovery
                    // action, not the automatic boot path.
                    status = {"storage_unavailable", "SD was not available during startup mount"};
                }
            }
            if (status.ok())
                status = store_.recovery(records);
            // Content lives only on the SD card: valid generations first, then the
            // bundled interface folders (interfaces/<name>), preferring the saved choice.
            if(status.ok()||status.code=="content_selection_missing"){
                Bytes preference;std::string wanted;
                if(settings_.read("interface",preference).ok())wanted.assign(preference.begin(),preference.end());
                std::vector<InterfaceInfo> discovered;
                const auto discovery=store_.interfaces(discovered);
                if(!discovery.ok())ESP_LOGW("sc_content","Interface discovery: %s",discovery.code.c_str());
#if defined(SC_EMBEDDED_DEMO)
                if(empty_sd_may_use_embedded_demo(status,records,discovery,discovered))
                    if(const auto demo=store_.embedded_demo()){
                        ESP_LOGW("sc_content","No SD selection or interfaces; using immutable internal demo");
                        enqueue(RecoveryListReady{Status{},std::vector<Selection>{*demo}});
                        return;
                    }
#endif
                records=order_recovery_candidates(std::move(records),discovered,wanted);
                enqueue(RecoveryListReady{status.code=="content_selection_missing"&&!records.empty()?Status{}:status,std::move(records),std::move(discovered)});
                return;
            }
#if defined(SC_EMBEDDED_DEMO)
            // A missing or unreadable card must not prevent the immutable demo
            // from starting. Retain the SD error for diagnostics, and never
            // format, repair or overwrite the card as part of this fallback.
            if(status.code!="cancelled" && store_.state()!=StorageState::ready &&
               store_.state()!=StorageState::read_only)if(const auto demo=store_.embedded_demo()){
                ESP_LOGW("sc_content","SD unavailable (%s); using internal demo",status.code.c_str());
                enqueue(RecoveryListReady{Status{},std::vector<Selection>{*demo}});
                return;
            }
#endif
            enqueue(RecoveryListReady{status, std::move(records)});
        }))
        enqueue(RecoveryListReady{Status::failure("resource_limit", "Recovery worker queue"), {}});
}
void Application::recover_next() {
    if (stopping_)
        return;
    if (recovery_candidates_.empty()) {
        recovery_key_.reset();
        recovery_shell(std::string("Interface data missing or invalid on the SD card.\nCopy the Smoothie Control data folders (interfaces/ and data/) onto the SD card, then retry.\n")+kSdDataDocumentationUrl);
        return;
    }
    const auto record = recovery_candidates_.front();
    recovery_candidates_.erase(recovery_candidates_.begin());
    const auto request = key();
    recovery_key_ = request;
    candidates_[request] = record.revision;
    recovering_[request] = record;
    auto op = std::make_shared<Operation>(operation_id(request), now_ms() + 30000);
    if (!storage_work(op, [this, request, record, op] {
            Bytes manifest;
            debug_stage("recovery_manifest_read");
            auto status = store_.read(record.revision, "package.yaml", 262144, manifest, op.get());
            debug_stage("recovery_read_done");
            if (status.ok() && sha256_hex(manifest.data(), manifest.size()) != record.manifest_digest)
                status = {"manifest_digest_mismatch", "Recovery selection differs from manifest"};
            debug_stage("recovery_digest_done");
            std::vector<std::string> paths;
            auto decoded = status.ok() ? decode_manifest(manifest, Limits{})
                                       : Result<PackageManifest>::failure(canonical(status));
            debug_stage("recovery_manifest_decoded");
            if (decoded.ok) {
                std::vector<FileInfo> declared;
                declared.reserve(decoded.value.files.size());
                for (const auto& file : decoded.value.files)
                    declared.push_back({file.path, file.sha256, file.byte_length, {}});
                status = store_.index(record.revision, 4097, paths, declared);
                if (!status.ok())
                    decoded = Result<PackageManifest>::failure(canonical(status));
            }
            ESP_LOGI("sc_content","Recovery inventory: %u files; storage stack minimum %u bytes",static_cast<unsigned>(paths.size()),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
            debug_stage("recovery_indexed");
            if (decoded.ok) {
                std::set<std::string> expected{"package.yaml"};
                for (auto &file : decoded.value.files)
                    expected.insert(file.path);
                const std::set<std::string> actual(paths.begin(), paths.end());
                if (actual != expected)
                    decoded = Result<PackageManifest>::failure(
                        sc_error("content_inventory_mismatch", "Recovery revision has missing or unlisted files"));
            }
            bool cached=false;
            if(decoded.ok && record.revision==builtin_revision()) {
                DemoValidationCache cache(settings_,record.revision,record.manifest_digest,executable_identity());
                cached=cache.valid();
            }
            enqueue(RecoveryReady{request, record, std::move(decoded), std::move(manifest),cached});
        }))
        enqueue(RecoveryReady{request,
                              record,
                              Result<PackageManifest>::failure(sc_error("resource_limit", "Recovery validation queue")),
                              {}});
}
Result<ThemeTokens> Application::package_theme(const std::string &revision, const PackageManifest &manifest,
                                               const std::shared_ptr<Operation> &op) {
    ThemeResolutionConfig config;
    config.base = base_theme_;
    config.limits = Limits{};
    config.user_override = configuration_.theme_override;
    std::set<std::string> seen;
    auto path = manifest.theme;
    while (path) {
        if (!seen.insert(*path).second || seen.size() > 8)
            return Result<ThemeTokens>::failure(
                sc_error("theme_cycle", "Package theme ancestry exceeds finite acyclic bound"));
        auto file = std::find_if(manifest.files.begin(), manifest.files.end(),
                                 [&](const auto &item) { return item.path == *path; });
        if (file == manifest.files.end())
            return Result<ThemeTokens>::failure(
                sc_error("theme_inventory_missing", "Theme ancestor is absent from the pinned manifest"));
        FileInfo info;
        auto status = store_.inspect(revision, *path, 262144, true, info, op.get());
        if (!status.ok())
            return Result<ThemeTokens>::failure(canonical(status));
        if (info.bytes != file->byte_length || info.sha256 != file->sha256)
            return Result<ThemeTokens>::failure(
                sc_error("content_digest_mismatch", "Theme changed after inventory validation"));
        auto decoded = decode_theme(info.document, config.limits, *path);
        if (!decoded.ok)
            return decoded;
        if (!config.package_theme)
            config.package_theme = decoded.value;
        else
            config.parents[*path] = decoded.value;
        path = decoded.value.extends;
    }
    auto resolved = resolve_theme(config);
    if (!resolved.diagnostics.empty())
        return Result<ThemeTokens>::failure(resolved.diagnostics.front());
    return Result<ThemeTokens>::success(std::move(resolved.tokens));
}
void Application::activated(const ActivationCompleted &completed) {
    debug_stage("activated");
    candidate_deadlines_.erase(completed.key);
    if (!completed.result.ok) {
        auto publication = publications_.find(completed.key);
        if (publication != publications_.end())
            publication->second->cancel();
    }
    auto candidate = candidates_.find(completed.key);
    if (candidate == candidates_.end()) {
        diagnostic(sc_error("stale_completion", "Activation owner missing"), "activation");
        return;
    }
    if (!completed.result.ok) {
        adoption_ready({completed, {completed.result.error.code, completed.result.error.message}, {}});
        return;
    }
    const auto plan = completed.result.value;
    auto manifest = manifests_.find(plan.revision);
    if (manifest == manifests_.end()) {
        adoption_ready({completed, {"manifest_missing", "Activation manifest missing"}, {}});
        return;
    }
    Selection selection{0, plan.revision, plan.manifest_digest};
    auto recovered = recovering_.find(completed.key);
    if (recovered != recovering_.end())
        selection = recovered->second;
    auto op = std::make_shared<Operation>(operation_id(completed.key), now_ms() + 30000);
    const bool interface_selection=interface_selections_.count(completed.key)>0;
    // A package whose members are still being validated in the background has not earned its receipt yet.
    const bool validation_deferred=validation_pending(selection.revision);
    if (!storage_work(op, [this, completed, selection, manifest = manifest->second, op, interface_selection, validation_deferred] {
            auto theme = package_theme(selection.revision, manifest, op);
            std::string entry_screen_id;
            Status entry_status;
            if(interface_selection){
                const auto record=std::find_if(manifest.files.begin(),manifest.files.end(),[&](const auto& item){return item.path==manifest.entry_screen;});
                FileInfo entry;
                if(record==manifest.files.end())entry_status={"interface_home_missing","Declared home is not pinned"};
                else {
                    entry_status=store_.inspect(selection.revision,manifest.entry_screen,262144,true,entry,op.get());
                    if(entry_status.ok() && (entry.bytes!=record->byte_length||entry.sha256!=record->sha256))entry_status={"content_digest_mismatch","Declared home changed after validation"};
                    if(entry_status.ok()){
                        const auto screen=decode_screen(entry.document,Limits{},manifest.entry_screen,&generated_component_registry());
                        if(!screen.ok)entry_status={screen.error.code,screen.error.message};
                        else entry_screen_id=screen.value.id;
                    }
                }
            }
            auto status = !entry_status.ok()?entry_status:theme.ok ? store_.pin(selection.revision) : Status{theme.error.code, theme.error.message};
            if (status.ok()) {
                status = op->cancelled() ? Status::failure("cancelled", "Activation retired before adoption")
                                         : interface_selection ? Status{} : store_.select_verified(selection);
                if (!status.ok())
                    store_.release(selection.revision);
            }
            // Reached after full validation or an exact executable/content cache hit, or, when validation_deferred,
            // not until the background validation passes (finish_deferred_validation).
            if(status.ok() && selection.revision==builtin_revision() && !validation_deferred)
                remember_demo_validation(selection);
            enqueue(ActivationReady{completed, status, std::move(theme.value),std::move(entry_screen_id)});
        }))
        adoption_ready({completed, {"resource_limit", "Activation storage queue"}, {}});
}
void Application::remember_demo_validation(const Selection &selection) {
    // A failed NVS write merely leaves the next boot on the full validation path.
    DemoValidationCache cache(settings_,selection.revision,selection.manifest_digest,executable_identity());
    if(cache.valid())return;
    const auto saved=cache.remember();
    if(!saved.ok())ESP_LOGW("sc_content","Demo validation cache unavailable: %s",saved.code.c_str());
}
void Application::adoption_ready(ActivationReady ready) {
    debug_stage("adoption_ready");
    const auto request = ready.completed.key;
    const bool selecting_interface=interface_selections_.erase(request)>0;
    const bool published = committed_publication_ && *committed_publication_ == request;
    if (published)
        committed_publication_.reset();
    if (uncertain_publication_ && *uncertain_publication_ == request)
        uncertain_publication_.reset();
    auto candidate = candidates_.find(request);
    if (candidate == candidates_.end())
        return;
    auto finish_admin = [&](Result<JsonValue> result) {
        auto admin = admin_activations_.find(request);
        if (admin != admin_activations_.end()) {
            auto callback = std::move(admin->second);
            admin_activations_.erase(admin);
            if (callback)
                callback({request, "content_activation", std::move(result)});
        }
    };
    if (!ready.status.ok() || stopping_) {
        if (ready.status.ok() && ready.completed.result.ok)
            store_.release(ready.completed.result.value.revision);
        const auto error = published           ? sc_error("content_published_adoption_failed",
                                                          "Durable selection committed; runtime adoption did not complete")
                           : ready.status.ok() ? sc_error("cancelled", "Application retired before content adoption")
                                               : canonical(ready.status);
        if (background_)
            background_->abandon_validation(candidate->second);
        if (!revision_pins_.count(candidate->second))
            manifests_.erase(candidate->second);
        diagnostic(error, "activation");
        candidates_.erase(candidate);
        finish_admin(Result<JsonValue>::failure(error));
        if (recovering_.erase(request) && !stopping_) {
            recover_next();
            return;
        }
        if (importer_) {
            auto op = std::make_shared<Operation>(operation_id(request), now_ms() + 1000);
            update_worker_.submit(op, [this, request] { importer_->abort(request); });
        }
        return;
    }
    if(selecting_interface){
        if(!sd_fonts::loaded()){
            store_.release(ready.completed.result.value.revision);candidates_.erase(request);
            finish_admin(Result<JsonValue>::failure(sc_error("data_missing","Required SD fonts are not loaded")));
            return;
        }
        const auto& plan=ready.completed.result.value;
        const auto manifest=manifests_.find(plan.revision);
        if(manifest==manifests_.end()){store_.release(plan.revision);finish_admin(Result<JsonValue>::failure(sc_error("manifest_missing","Interface manifest missing")));return;}
        auto config=runtime_configuration_;runtime_context_.configure(config);config.theme=ready.theme;
        const auto session=runtime_context_.reserve_session(runtime_->get_snapshot().session_id);
        if(!session){store_.release(plan.revision);candidates_.erase(request);finish_admin(Result<JsonValue>::failure(sc_error("request_exhausted","Interface runtime sessions exhausted")));return;}
        config.initial_session_id=*session;
        auto candidate_runtime=create_runtime(config);
        if(!candidate_runtime.ok){store_.release(plan.revision);candidates_.erase(request);finish_admin(Result<JsonValue>::failure(candidate_runtime.error));return;}
        InterfaceTrial trial;
        trial.key=request;trial.selection={0,plan.revision,plan.manifest_digest};
        trial.previous_theme=runtime_configuration_.theme;trial.previous_revision=store_.selected();trial.entry_screen_id=std::move(ready.entry_screen_id);
        trial.deadline=now_ms()+30000;
        ++revision_pins_[plan.revision];
        discard_interface_runtime_frames(effects_,effect_payload_bytes_,effect_bytes);
        trial.previous=std::move(runtime_);
        interface_trial_.emplace(std::move(trial));
        runtime_=std::move(candidate_runtime.value);
        interface_chooser_visible_=false;pending_frame_.reset();pending_asset_count_=0;
        interface_trial_begin();
        return;
    }
    interface_chooser_visible_ = false;
    const auto &plan = ready.completed.result.value;
    ESP_LOGI("sc_content","Activated package revision: %s",plan.revision.c_str());
    ++revision_pins_[plan.revision];
    auto manifest = manifests_.find(plan.revision);
    if (manifest == manifests_.end())
        return;
    for (auto &scope : plugin_scopes_)
        if (!scope.second.retired)
            event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginStop{scope.second.plugin_id}}});
    runtime_configuration_.theme=ready.theme;
    renderer_.theme_tokens(ready.theme);
    event(CoreEvent{now_ms(), ThemeChanged{std::move(ready.theme)}});
    failed_assets_.clear();
    event(CoreEvent{now_ms(), CoreStart{plan.revision, manifest->second.entry_screen}});
    candidates_.erase(request);
    recovering_.erase(request);
    recovery_key_.reset();
    recovery_candidates_.clear();
    recovery_readable_ = true;
    if (importer_) {
        auto op = std::make_shared<Operation>(operation_id(request), now_ms() + 1000);
        update_worker_.submit(op, [this, request] { importer_->abort(request); });
    }
    finish_admin(Result<JsonValue>::success(JsonValue::Object{{"revision", plan.revision}}));
}
std::optional<FileRecord> Application::file_record(const AssetReference &asset) const {
    auto inventory = manifests_.find(asset.package_revision);
    if (inventory == manifests_.end())
        return {};
    for (const auto &record : inventory->second.files)
        if (record.path == asset.path)
            return record;
    return {};
}
void Application::inspect_asset(AssetReference reference, uint64_t frame_revision) {
    const auto identity = reference.package_revision + "\n" + reference.path;
    const auto admitted = asset_read_frames_.emplace(identity, frame_revision);
    if (!admitted.second) {
        // Storage can outlive many animation/measurement frames. Publishing
        // another identical read per frame exhausts the bounded work queue and
        // turns a transient backlog into a permanently failed icon.
        admitted.first->second = frame_revision;
        return;
    }
    auto manifest = manifests_.find(reference.package_revision);
    std::optional<FileRecord> file;
    if (manifest != manifests_.end())
        for (const auto &entry : manifest->second.files)
            if (entry.path == reference.path)
                file = entry;
    if (!file) {
        enqueue(AssetReady{reference,
                           {},
                           {},
                           Status::failure("asset_inventory_missing", "Render asset absent from pinned manifest"),
                           frame_revision});
        return;
    }
    const auto record = *file;
    auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 30000);
    if (!storage_work(op, [this, reference, record, frame_revision, op] {
            Bytes bytes;
            auto s = op->cancelled() ? Status::failure("cancelled", "Asset read cancelled")
                                     : store_.read(reference.package_revision, reference.path, CONFIG_SC_ASSET_BYTES,
                                                   bytes, op.get());
            if (s.ok() && bytes.size() != record.byte_length)
                s = {"content_length_mismatch", "Asset length differs from pinned manifest"};
            if (op->finish_once())
                enqueue(AssetReady{reference, record.sha256, std::move(bytes), s, frame_revision});
        }))
        enqueue(AssetReady{reference,
                           record.sha256,
                           {},
                           Status::failure("resource_limit", "Render asset storage queue"),
                           frame_revision});
}
void Application::interface_trial_complete(Result<JsonValue> result) {
    if(!interface_trial_)return;
    const auto request=interface_trial_->key;
    candidates_.erase(request);candidate_deadlines_.erase(request);
    recovering_.erase(request);recovery_key_.reset();
    interface_trial_.reset();lifetime_dirty_=true;
    const auto admin=admin_activations_.find(request);
    if(admin!=admin_activations_.end()){
        auto callback=std::move(admin->second);admin_activations_.erase(admin);
        if(callback)callback({request,"interface_selection",std::move(result)});
    }
}
void Application::interface_trial_begin() {
    if(!interface_trial_)return;
    const auto request=interface_trial_->key;
    interface_trial_->coordinator=std::make_shared<InterfaceTrialCoordinator>(InterfaceTrialCoordinator::Ports{
        [this]()->std::optional<ScError>{
            const auto replay=runtime_context_.replay([this](CoreEvent event)->std::optional<ScError>{
                dispatch_core(std::move(event));
                if(!interface_trial_||!interface_trial_->previous)return sc_error("cancelled","Candidate context replay failed");
                return {};
            },now_ms());
            if(replay)return replay;
            if(!interface_trial_)return sc_error("cancelled","Candidate retired during context replay");
            const auto revision=interface_trial_->selection.revision;
            dispatch_core(CoreEvent{now_ms(),CoreStart{revision,manifests_.at(revision).entry_screen}});
            return {};
        },
        [this,request]{
            const auto revision=interface_trial_->selection.revision;
            auto receipt=[this,request](std::optional<ScError> error){
                enqueue(AdminFinished{[this](AdminResult result){interface_trial_saved(std::move(result));},
                    {request,"interface_preference",error?Result<JsonValue>::failure(*error):Result<JsonValue>::success(JsonValue{})}});
            };
            auto op=std::make_shared<Operation>(operation_id(request),now_ms()+30000);
            return storage_work(op,[this,revision,receipt]{
                const auto status=settings_.write("interface",Bytes(revision.begin(),revision.end()));
                receipt(status.ok()?std::optional<ScError>{}:canonical(status));
            },[receipt]{receipt(sc_error("resource_limit","Interface preference allocation"));});
        },
        [this]()->std::optional<ScError>{
            auto& trial=*interface_trial_;
            if(!trial.frame)return sc_error("interface_home_missing","Candidate home frame missing");
            if(trial.frame->theme_tokens)renderer_.theme_tokens(*trial.frame->theme_tokens);
            renderer_.package_revision(trial.selection.revision);
            const auto status=renderer_.present(*trial.frame);
            return status.ok()?std::optional<ScError>{}:canonical(status);
        },
        [this]()->std::optional<ScError>{
            auto& trial=*interface_trial_;
            const auto selected=store_.select_verified(trial.selection);
            if(!selected.ok())return canonical(selected);
            if(trial.frame->theme_tokens)runtime_configuration_.theme=*trial.frame->theme_tokens;
            interface_entry_screen_=runtime_->get_snapshot().screen_id;
            return {};
        },
        [this]{
            auto& trial=*interface_trial_;
            if(!trial.previous)return;
            discard_interface_runtime_frames(effects_,effect_payload_bytes_,effect_bytes);
            runtime_=std::move(trial.previous);
            runtime_configuration_.theme=trial.previous_theme;
            renderer_.theme_tokens(trial.previous_theme);renderer_.package_revision(trial.previous_revision);
            interface_entry_screen_=runtime_->get_snapshot().screen_id;
            pending_frame_.reset();pending_asset_count_=0;
            runtime_context_.replay([this](CoreEvent event)->std::optional<ScError>{dispatch_core(std::move(event));return {};},now_ms());
            runtime_context_.configure(runtime_configuration_);
            dispatch_core(CoreEvent{now_ms(),ControlsChanged{runtime_configuration_.controls}});
            dispatch_core(CoreEvent{now_ms(),ViewportChanged{runtime_configuration_.viewport}});
            dispatch_core(CoreEvent{now_ms(),MeasurementsChanged{++measure_generation_}});
        },
        [this,request]{
            const auto previous=interface_trial_->previous_revision;
            auto receipt=[this,request](std::optional<ScError> error){
                enqueue(AdminFinished{[this](AdminResult result){
                    if(!interface_trial_||!(interface_trial_->key==result.key))return;
                    auto coordinator=interface_trial_->coordinator;
                    coordinator->rolled_back(result.result.ok?std::optional<ScError>{}:result.result.error);
                },{request,"interface_rollback",error?Result<JsonValue>::failure(*error):Result<JsonValue>::success(JsonValue{})}});
            };
            auto op=std::make_shared<Operation>(operation_id(request),now_ms()+30000);
            return storage_work(op,[this,previous,receipt]{
                const auto status=settings_.write("interface",Bytes(previous.begin(),previous.end()));
                receipt(status.ok()?std::optional<ScError>{}:canonical(status));
            },[receipt]{receipt(sc_error("resource_limit","Interface rollback allocation"));});
        },
        [this]{
            const auto revision=interface_trial_->selection.revision;
            const auto pin=revision_pins_.find(revision);
            if(pin!=revision_pins_.end()&&pin->second){store_.release(revision);if(!--pin->second)revision_pins_.erase(pin);}
        },
        [this](Result<JsonValue> result){
            if(result.ok)result=Result<JsonValue>::success(JsonValue::Object{{"revision",interface_trial_->selection.revision}});
            interface_trial_complete(std::move(result));
            dispatch_core(CoreEvent{now_ms(),MeasurementsChanged{++measure_generation_}});
        }
    });
    auto coordinator=interface_trial_->coordinator;
    coordinator->start();
}
void Application::interface_trial_fail(ScError error) {
    if(!interface_trial_||!interface_trial_->coordinator)return;
    auto coordinator=interface_trial_->coordinator;
    coordinator->fail(std::move(error));
}
void Application::interface_trial_saved(AdminResult result) {
    if(!interface_trial_||!(interface_trial_->key==result.key))return;
    auto coordinator=interface_trial_->coordinator;
    if(stopping_)coordinator->fail(sc_error("cancelled","Shutdown before interface home presentation"));
    coordinator->saved(result.result.ok?std::optional<ScError>{}:result.result.error);
}
void Application::frame(RenderFrame next) {
    DebugSpan debug_frame("frame");
    if (interface_chooser_visible_) return;
    if (!runtime_ || !frame_admission::current_screen_owner(next, runtime_->get_snapshot())) {
        diagnostic(sc_error("stale_render", "Render owner is no longer the visible screen"), "render");
        return;
    }
    // Admitted once here; present() runs again for this frame when its assets arrive and does not repeat the walk.
    if (const auto refused = frame_admission::refusal(next)) {
        debug_record("frame_failed", 0, next.revision);
        if(interface_trial_)interface_trial_fail(sc_error(refused->code,refused->message));else diagnostic(sc_error(refused->code, refused->message), "render");
        return;
    }
    if(interface_trial_ && interface_trial_->previous){
        auto& trial=*interface_trial_;
        const auto snapshot=runtime_->get_snapshot();
        const auto manifest=manifests_.find(trial.selection.revision);
        if(manifest==manifests_.end()||!matches_interface_home(snapshot,trial.selection.revision,trial.entry_screen_id)){interface_trial_fail(sc_error("interface_home_missing","Candidate did not enter its declared home"));return;}
        if(!trial.coordinator->loading()||!trial.pending_assets.empty())return;
        std::vector<AssetReference> missing;
        std::set<std::string> seen;
        auto prepare=[&](const AssetReference& reference){
            if(!seen.insert(reference.path).second)return;
            if(auto asset=assets_.find(reference))trial.prepared_assets.push_back(std::move(asset));
            else {trial.pending_assets.insert(reference.path);missing.push_back(reference);}
        };
        for(const auto& node:next.nodes){
            if(node.asset)prepare(*node.asset);
            for(const auto& draw:node.draw)if(draw.kind==DrawPrimitive::Kind::image)prepare({trial.selection.revision,draw.asset});
        }
        if(missing.size()>64){interface_trial_fail(sc_error("resource_limit","Candidate home asset count exceeds 64"));return;}
        trial.frame=std::move(next);
        if(!missing.empty()){
            for(auto& reference:missing)inspect_asset(std::move(reference),trial.frame->revision);
            return;
        }
        auto coordinator=trial.coordinator;
        coordinator->home_ready();
        return;
    }
    debug_record("frame_scene", next.screen_instance_id.value_or(0), next.revision);
    if (next.screen_instance_id)
        screen_trace_.presented(*next.screen_instance_id, esp_timer_get_time());
    if(!interface_entry_screen_)interface_entry_screen_=runtime_->get_snapshot().screen_id;
    active_viewport_ = next.viewport;
    if (next.theme_tokens)
        active_theme_id_ = next.theme_tokens->id;
    if (next.theme_tokens)
        audio_.preferences(configuration_.sound_enabled && next.theme_tokens->sound.enabled,
                           std::min(configuration_.sound_volume, next.theme_tokens->sound.volume));
    std::vector<AssetReference> missing;
    std::set<std::string> unique;
    auto include = [&](AssetReference reference) {
        // AssetReady records the first failure with its cause. Re-reporting
        // cached failures every frame would evict that evidence from the ring.
        if (unique.insert(reference.package_revision + "\n" + reference.path).second &&
            !failed_assets_.count(reference.package_revision + "\n" + reference.path) && !assets_.find(reference))
            missing.push_back(std::move(reference));
    };
    const auto snapshot = runtime_->get_snapshot();
    renderer_.package_revision(snapshot.package_revision.value_or(""));
    for (const auto &node : next.nodes) {
        if (node.asset)
            include(*node.asset);
        for (const auto &draw : node.draw)
            if (draw.kind == DrawPrimitive::Kind::image)
                include({snapshot.package_revision.value_or(""), draw.asset});
    }
    debug_record("frame_assets", missing.size(), next.revision);
    if (missing.empty()) {
        pending_frame_.reset();
        pending_asset_count_ = 0;
        const auto revision = next.revision;
        auto s = renderer_.present(std::move(next));
        if (!s.ok()) {
            debug_record("frame_failed", 0, revision);
            diagnostic(canonical(s), "render");
        }
        return;
    }
    if (missing.size() > 64) {
        diagnostic(sc_error("resource_limit", "Frame asset count"), "render");
        renderer_.present(std::move(next));
        return;
    }
    pending_asset_count_ = missing.size();
    pending_frame_ = std::move(next);
    // Display the coherent frame with missing-asset fallbacks while loading.
    const auto presented = renderer_.present(*pending_frame_);
    if (!presented.ok()) debug_record("frame_failed", 0, pending_frame_->revision);
    for (auto &reference : missing)
        inspect_asset(std::move(reference), pending_frame_->revision);
}
void Application::cancel(RequestKey request) {
    if (platform_dialog_key_ && *platform_dialog_key_ == request) {
        renderer_.cancel_dialog();
        platform_dialog_key_.reset();
    }
    for (auto i = load_starts_.begin(); i != load_starts_.end();) {
        if (!(i->second.key == request)) {
            ++i;
            continue;
        }
        const auto child = i->first;
        storage_worker_.cancel(operation_id(child));
        for (auto &work : pending_storage_)
            if (work.operation->id == operation_id(child))
                work.operation->cancel();
        if (auto start = std::get_if<PluginStart>(&i->second.request))
            event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginStop{start->plugin_id}}});
        i = load_starts_.erase(i);
    }
    storage_worker_.cancel(operation_id(request));
    for (auto &work : pending_storage_)
        if (work.operation->id == operation_id(request))
            work.operation->cancel();
    audio_.cancel(request);
    transport_worker_.cancel(operation_id(request));
    for (auto &link : machine_links_)
        if (link.second.parent_key == request) {
            link.second.retired = true;
            authorization_.revoke(link.second.grant);
            event(MachineEvent{now_ms(), CancelRequest{link.first}});
        }
    for (auto i = core_links_.begin(); i != core_links_.end();)
        if (i->second.parent_key == request) {
            plugin_dialogs_.erase(i->first);
            i = core_links_.erase(i);
        } else
            ++i;
}
void Application::synchronize_lifetimes() {
    // The snapshot only changes when the core dispatches an event (dispatch_core is the only mutator).
    if (interface_trial_ || !runtime_ || !lifetime_dirty_)
        return;
    lifetime_dirty_ = false;
    auto current = runtime_->get_snapshot();
    if (current.session_id != last_snapshot_.session_id) {
        authorization_.revoke_owner(Origin::Service::core, last_snapshot_.session_id);
        inputs_.set_session(++input_generation_);
        for (auto &link : machine_links_)
            if (link.second.origin.service == Origin::Service::core &&
                link.second.origin.session_id != current.session_id) {
                link.second.retired = true;
                event(MachineEvent{now_ms(), CancelRequest{link.first}});
            }
        renderer_.cancel_dialog();
        renderer_.cancel_editor();
    } else if (current.screen_instance_id != last_snapshot_.screen_instance_id) {
        authorization_.revoke_screen(last_snapshot_.session_id, last_snapshot_.screen_instance_id);
        inputs_.set_session(++input_generation_);
        for (auto &link : machine_links_)
            if (link.second.origin.service == Origin::Service::core &&
                link.second.origin.screen_instance_id == last_snapshot_.screen_instance_id) {
                link.second.retired = true;
                event(MachineEvent{now_ms(), CancelRequest{link.first}});
            }
    }
    if (current.focus_id != last_snapshot_.focus_id) {
        ESP_LOGI("sc_input","Focus changed: %s",current.focus_id?current.focus_id->c_str():"none");
        ESP_LOGI("sc_input","TEMP heap free %u largest %u min %u",(unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),(unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),(unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)); // TEMP
        inputs_.focus_changed();
    }
    last_snapshot_ = current;
}
void Application::start_pump() {
    if (!engine_ || pump_pending_.exchange(true))
        return;
    auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 1000);
    if (!plugin_worker_.submit(op, [this, op] {
            if (!op->cancelled())
                engine_->pump();
            pump_pending_.store(false);
        }))
        pump_pending_.store(false);
}
bool Application::storage_work(std::shared_ptr<Operation> operation, std::function<void()> call,
                               std::function<void()> allocation_failure) {
    // Package inspection waves can exceed the executor's 32 slots. Retain them
    // in an owned bounded admission queue instead of failing an arbitrary file
    // in an otherwise valid package or blocking the UI while callbacks wait.
    if (pending_storage_.size() >= 640)
        return false;
    pending_storage_.push_back({std::move(operation), std::move(call), std::move(allocation_failure)});
    return true;
}
void Application::admit_storage() {
    unsigned budget = 8;
    while (budget-- && !pending_storage_.empty() && storage_worker_.available()) {
        auto &next = pending_storage_.front();
        if (!storage_worker_.submit(next.operation, next.call, next.allocation_failure))
            break;
        pending_storage_.pop_front();
    }
}
void Application::turn() {
    DebugSpan debug_turn("scheduler");
    if (disposed_)
        return;
    if (AllocationBoundary::is_failed() && !stopping_) {
        stopping_ = true;
        authorization_.shutdown();
        return;
    }
    ++turns_;
#if CONFIG_SC_DEBUG_TRACE
    {
        // Debug-trace only: scheduler gap and heap trace for navigation-depth diagnosis. "nav_turn_gap" = us since the previous
        // turn began (recorded when over 100 ms); "nav_heap_int"/"nav_heap_psram" = free bytes, value = largest free block,
        // at most four per second.
        static uint64_t previous_turn_us = 0, heap_at_ms = 0;
        const uint64_t now_us = uint64_t(esp_timer_get_time());
        if (previous_turn_us && now_us - previous_turn_us > 100000)
            debug_record("nav_turn_gap", now_us - previous_turn_us, turns_);
        previous_turn_us = now_us;
        const uint64_t now_ms_value = now_us / 1000;
        if (now_ms_value >= heap_at_ms + 250) {
            heap_at_ms = now_ms_value;
            debug_record("nav_heap_int", heap_caps_get_free_size(MALLOC_CAP_INTERNAL), heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
            debug_record("nav_heap_psram", heap_caps_get_free_size(MALLOC_CAP_SPIRAM), heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
        }
    }
#endif
#if CONFIG_SC_DIAG_AUTOSWITCH_MS > 0
    {
        // Bring-up self-test: alternate activate/back (plus an occasional focus move) so screens keep switching.
        static uint64_t next_at = 0, switches = 0, dump_at = 0;
        static unsigned step = 0;
        const uint64_t now = now_ms();
        static size_t last_psram = 0;
        const size_t psram_now = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        if (last_psram && psram_now + 65536 < last_psram) // a turn that took 64 KiB or more of PSRAM
            ESP_LOGW("sc_diag", "psram_drop t=%llu turn=%llu lost=%u free=%u", (unsigned long long)now,
                     (unsigned long long)turns_, unsigned(last_psram - psram_now), unsigned(psram_now));
        last_psram = psram_now;
        if (runtime_ && now > 20000 && now >= next_at) {
            next_at = now + CONFIG_SC_DIAG_AUTOSWITCH_MS;
            InputEvent ev;
            ev.source = InputEvent::Source::platform;
            ev.timestamp = now;
            const unsigned phase = step++ % 3;
            ev.kind = phase == 0 ? InputEvent::Kind::activate : phase == 1 ? InputEvent::Kind::back : InputEvent::Kind::focus_next;
            if (phase != 2)
                ++switches;
            const auto snap = runtime_->get_snapshot();
            const auto dc = runtime_->definition_cache_stats();
            ESP_LOGW("sc_diag", "defcache entries=%u src=%u compiled=%u/%u evictions=%llu hits=%llu misses=%llu", unsigned(dc.entries),
                     unsigned(dc.source_bytes), unsigned(dc.compiled_entries), unsigned(dc.compiled_bytes),
                     (unsigned long long)dc.evictions, (unsigned long long)dc.hits, (unsigned long long)dc.misses);
            ESP_LOGW("sc_diag", "t=%llu switch#%llu phase=%u depth=%u screen=%s turns=%llu heap_int=%u min_int=%u big_int=%u psram=%u min_psram=%u",
                     (unsigned long long)now, (unsigned long long)switches, phase, unsigned(snap.stack_depth),
                     snap.screen_id ? snap.screen_id->c_str() : "-", (unsigned long long)turns_,
                     (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
                     (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
                     (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM));
            if (const auto scan = renderer_.scan_stats_line(); !scan.empty())
                ESP_LOGW("sc_diag", "%s", scan.c_str());
            (void)incoming_.push(Event{CoreEvent{now, CoreInput{std::move(ev)}}}, false);
#if CONFIG_SC_DIAG_FBDUMP_EVERY > 0
            if (phase != 2 && switches % CONFIG_SC_DIAG_FBDUMP_EVERY == 0)
                dump_at = now + 1000;
#endif
        }
#if CONFIG_SC_DIAG_FBDUMP_EVERY > 0
        if (dump_at && now >= dump_at && renderer_.frame_flushed()) {
            dump_at = 0;
            renderer_.diag_dump_framebuffer();
            next_at = esp_timer_get_time() / 1000 + CONFIG_SC_DIAG_AUTOSWITCH_MS;
        }
#endif
    }
#endif
    if(interface_trial_ && interface_trial_->previous && interface_trial_->coordinator->loading() && now_ms()>=interface_trial_->deadline)interface_trial_fail(sc_error("timeout","Candidate interface home did not render before deadline"));
    admit_storage();
    // Dispatches the frozen arrival batch, then whatever effects it returns,
    // within the per-turn event, byte and time budgets. A budget stop leaves the
    // remainder for the next turn. It is a lambda so a freshly admitted control
    // input can run the same bounded path before the renderer, below.
    auto run_frozen_batch = [this] {
        // Freeze the arrival batch. Existing events drain before returned effects;
        // newly arriving callback completions stay in incoming_ until both drain.
        if (!frozen_remaining_ && events_.empty() && effects_.empty())
            frozen_remaining_ = incoming_.size();
        const auto turn_started = esp_timer_get_time();
        size_t budget = 64, byte_work = 0;
        while (budget-- && esp_timer_get_time() - turn_started < 4000 &&
               (frozen_remaining_ || !events_.empty() || !effects_.empty())) {
            if (events_.empty() && frozen_remaining_) {
                auto next = incoming_.pop();
                if (!next) {
                    queue_failed_.store(true);
                    break;
                }
                --frozen_remaining_;
                events_.push_back(std::move(*next));
            }
            if (!events_.empty()) {
                const auto cost = event_bytes(events_.front());
                if (byte_work && cost > 524288 - std::min<size_t>(byte_work, 524288))
                    break;
                byte_work = accounting::sum(byte_work, cost);
                auto next = std::move(events_.front());
                events_.pop_front();
                const auto started = esp_timer_get_time();
                dispatch(std::move(next));
                max_event_us_ = std::max(max_event_us_, uint64_t(esp_timer_get_time() - started));
            } else {
                const auto cost = effect_bytes(effects_.front());
                if (byte_work && cost > 524288 - std::min<size_t>(byte_work, 524288))
                    break;
                byte_work = accounting::sum(byte_work, cost);
                effect_payload_bytes_ -= std::min(effect_payload_bytes_, cost);
                auto next = std::move(effects_.front());
                effects_.pop_front();
                const auto started = esp_timer_get_time();
                std::visit([this](auto e) { route(std::move(e)); }, std::move(next));
                max_effect_us_ = std::max(max_effect_us_, uint64_t(esp_timer_get_time() - started));
            }
        }
    };
    run_frozen_batch();
    const auto lifetime_started = esp_timer_get_time();
    synchronize_lifetimes();
    max_lifetime_us_ = std::max(max_lifetime_us_, uint64_t(esp_timer_get_time() - lifetime_started));
    if (!stopping_ && pending_settings_ && now_ms() >= pending_settings_->due) {
        auto pending = std::move(*pending_settings_);
        pending_settings_.reset();
        auto callback = pending.sink;
        auto request = pending.key;
        auto status = admin_work(request, "configuration_saved_for_next_start", callback,
                                 [this, bytes = std::move(pending.bytes)](const auto &) {
                                     return save_host_configuration(settings_, bytes, true);
                                 });
        if (!status.ok())
            callback({request, "configuration_saved_for_next_start", json_result(status)});
    }
    if (!stopping_) {
        const auto input_at = now_ms();
        if (last_input_poll_)
            max_input_poll_gap_ = std::max(max_input_poll_gap_, input_at - last_input_poll_);
        last_input_poll_ = input_at;
        const auto input_started = esp_timer_get_time();
        renderer_.complete_flush();
        debug_poll();
        const auto admitted_inputs = inputs_.poll(input_at);
        note_input_activity(admitted_inputs != 0);
        max_input_us_ = std::max(max_input_us_, uint64_t(esp_timer_get_time() - input_started));
        // A press admitted now would otherwise wait out the renderer tick (an
        // LCD flush wait of tens of ms) and the scheduler delay before the next
        // turn froze it into a batch. When this turn left no earlier work
        // pending, dispatch it immediately; FIFO order in incoming_ is kept, so
        // callback completions that arrived first still run first.
        if (admitted_inputs && !stopping_ && events_.empty() && effects_.empty() && !frozen_remaining_) {
            run_frozen_batch();
            // The first pass spends its 4 ms budget on the press itself (a
            // scene rebuild takes far longer), which leaves the returned Render
            // effect queued. A second pass under a fresh budget hands that frame
            // to the renderer so the tick below paints it in this turn, not the next.
            run_frozen_batch();
            synchronize_lifetimes();
        }
        // Bounded liveness evidence distinguishes missed short presses from
        // an idle USB console or a scheduler that stopped polling altogether.
        if (input_at - last_input_health_ >= 5000) {
            ESP_LOGI("sc_input", "Polling alive: max gap %lu ms, callbacks %u, events %u, effects %u",
                     static_cast<unsigned long>(max_input_poll_gap_), unsigned(incoming_.size()),
                     unsigned(events_.size()), unsigned(effects_.size()));
            last_input_health_ = input_at;
            max_input_poll_gap_ = 0;
            // Aggregate maxima avoid per-frame serial traffic changing the latency under investigation.
            ESP_LOGI("sc_latency", "Max stage us: event %lu, effect %lu, lifetime %lu, input %lu, display %lu",
                     static_cast<unsigned long>(max_event_us_), static_cast<unsigned long>(max_effect_us_),
                     static_cast<unsigned long>(max_lifetime_us_), static_cast<unsigned long>(max_input_us_),
                     static_cast<unsigned long>(max_render_us_));
            max_event_us_ = max_effect_us_ = max_lifetime_us_ = max_input_us_ = max_render_us_ = 0;
        }
        if (power_.take_wake_reset())
            inputs_.set_session(++input_generation_);
        if (transport_)
            transport_->poll();
        const auto at = now_ms();
        // poll() queues input in incoming_, drained at the start of the next
        // frozen batch. Generating periodic events here before that batch is
        // admitted can keep events_ nonempty and starve freshly read controls.
        const bool can_tick=events_.empty() && effects_.empty() &&
                            !frozen_remaining_ && incoming_.size()==0;
        const bool core_tick_due = at >= core_tick_due_at();
        const bool housekeeping_due = at - last_tick_ >= housekeeping_tick_ms;
        if (can_tick && (core_tick_due || housekeeping_due)) {
            // Event order matches the old fixed cadence: core, machine, plugin, package.
            if (core_tick_due) {
                last_core_tick_ = at;
                event(CoreEvent{at, Tick{}});
            }
            if (housekeeping_due) {
                last_tick_ = at;
                event(MachineEvent{at, Tick{}});
                event(PluginEvent{at, Tick{}});
                event(PackageEvent{at, Tick{}});
            }
        }
        start_pump();
    }
    const auto render_started = esp_timer_get_time();
    renderer_.tick();
    if(interface_trial_ && interface_trial_->coordinator->presenting() && renderer_.frame_flushed()){
        auto coordinator=interface_trial_->coordinator;
        if(stopping_)coordinator->fail(sc_error("cancelled","Shutdown before interface home acknowledgement"));
        else coordinator->flushed();
    }
    max_render_us_ = std::max(max_render_us_, uint64_t(esp_timer_get_time() - render_started));
    if (!stopping_ && services_ready_)
        run_background_work();
    if (!stopping_)
        power_.tick(now_ms());
    host_services_turn(now_ms());
    if (queue_failed_.exchange(false)) {
        diagnostic(sc_error("scheduler_overflow", "Queue overflow: reject new work and retire affected owners"),
                   "scheduler");
        stopping_ = true;
        event(CoreEvent{now_ms(), Shutdown{}});
        event(PluginEvent{now_ms(), Shutdown{}});
        event(MachineEvent{now_ms(), Shutdown{}});
        // shutdown() settles a publication that already owns its commit phase
        // before dispatching PackageShutdown; overflow cannot revoke that write.
    }
    if (turns_ > 1 && !stopping_ && !AllocationBoundary::is_failed()) {
        // Read-only SD can render existing revisions; confirmation of a new
        // firmware image also requires writable recovery publication capability.
        const auto health=boot_health();
        const bool recovery_confirmed=recovery_boot_healthy(boot_health_ready(health));
        if (recovery_confirmed && firmware_.state() == FirmwareState::pending_boot_confirmation) {
            auto confirmed = firmware_.confirm(health);
#if CONFIG_SC_MACHINE_ENABLED
            if (!kS3UsbLocalOnly && confirmed.ok() &&
                firmware_.state() == FirmwareState::confirmed) {
                machine_permitted_ = hardware_ready_ && configuration_valid_ && configuration_.allow_machine;
                authorization_.configure(machine_permitted_, configuration_.allow_mutations,
                                         configuration_.allow_console);
            }
#endif
        }
    }
}
Status Application::reserve_admin(RequestKey request) try {
    if (!request.session_id || !request.request_id || request.session_id == host_session_)
        return {"request_key_invalid",
                "Administration requires a nonzero caller session distinct from the reserved host session"};
    if (pending_admin_operations_.count(request) || admin_activations_.count(request) || candidates_.count(request))
        return {"request_key_busy", "Wait for the current administration completion before reusing a transaction key"};
    if (pending_admin_operations_.size() >= 32)
        return {"resource_limit", "Administration operation ownership table"};
    pending_admin_operations_.insert(request);
    return {};
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::admin_work(RequestKey request, std::string operation, AdminSink sink,
                               std::function<Status(const std::shared_ptr<Operation> &)> work) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Host administration must be admitted on the scheduler task"};
    if (stopping_ || !services_ready_ || !request.session_id || !request.request_id || !sink)
        return {"administration_unavailable", "Live request key and completion sink required"};
    if (pending_settings_ && pending_settings_->key == request)
        return {"request_key_busy", "Settings debounce owns this request key"};
    auto reserved = reserve_admin(request);
    if (!reserved.ok())
        return reserved;
    auto op = std::make_shared<Operation>(operation_id(request), now_ms() + 300000);
    auto failed = [this, request, operation, sink, op] {
        if (op->finish_once())
            enqueue(AdminFinished{
                sink, {request, operation, Result<JsonValue>::failure(sc_error("resource_limit", "allocation"))}});
    };
    if (!update_worker_.submit(
            op,
            [this, request, operation = std::move(operation), sink = std::move(sink), work = std::move(work), op] {
                auto status = (op->cancelled() || op->expired())
                                  ? Status::failure("cancelled", "Administration cancelled or expired before work")
                                  : work(op);
                AdminFinished completed{sink, {request, operation, json_result(status)}};
                if (op->finish_once())
                    enqueue(std::move(completed));
            },
            std::move(failed))) {
        pending_admin_operations_.erase(request);
        return {"resource_limit", "Administration worker queue"};
    }
    return {};
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::begin_content_import(RequestKey request, std::string revision, uint64_t bytes, std::string source,
                                         bool authorized, AdminSink sink) try {
    return admin_work(
        request, "content_begin", std::move(sink),
        [this, request, revision = std::move(revision), bytes, source = std::move(source), authorized](const auto &) {
            return importer_ ? importer_->begin(request, revision, bytes, source, authorized)
                             : Status::failure("storage_unavailable", "Content importer not initialized");
        });
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::import_chunk(RequestKey request, const ContentPath &path, uint64_t offset, Bytes bytes, bool last,
                                 AdminSink sink) try {
    if (bytes.size() > 16384)
        return {"resource_limit", "Content chunk admission bound"};
    return admin_work(request, "content_chunk", std::move(sink),
                      [this, request, path, offset, bytes = std::move(bytes), last](const auto &) {
                          return importer_ ? importer_->chunk(request, path, offset, bytes.data(), bytes.size(), last)
                                           : Status::failure("storage_unavailable", "Content importer not initialized");
                      });
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::finish_content_import(RequestKey request, AdminSink sink) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Host administration requires scheduler task"};
    if (stopping_ || !services_ready_ || !importer_ || !sink)
        return {"administration_unavailable", "Content importer and callback required"};
    if (admin_activations_.count(request))
        return {"request_key_busy", "Content activation still owns the transaction"};
    auto reserved = reserve_admin(request);
    if (!reserved.ok())
        return reserved;
    auto op = std::make_shared<Operation>(operation_id(request), now_ms() + 300000);
    auto failed = [this, request, sink, op] {
        if (op->finish_once())
            enqueue(
                ImportFinished{request, Result<PackageBegin>::failure(sc_error("resource_limit", "allocation")), sink});
    };
    if (!update_worker_.submit(
            op,
            [this, request, sink = std::move(sink), op] {
                auto previous = store_.selected();
                auto result = op->cancelled()
                                  ? Result<PackageBegin>::failure(sc_error("cancelled", "Content finish cancelled"))
                                  : importer_->finish(request, previous.empty() ? std::nullopt
                                                                                : std::optional<std::string>{previous});
                ImportFinished completed{request, std::move(result), sink};
                if (op->finish_once())
                    enqueue(std::move(completed));
            },
            std::move(failed))) {
        pending_admin_operations_.erase(request);
        return {"resource_limit", "Content finalization queue"};
    }
    return {};
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::download_content(ContentDownload request, AdminSink sink) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Host administration requires scheduler task"};
    if (stopping_ || !services_ready_ || !importer_ || !sink)
        return {"administration_unavailable", "Content importer and callback required"};
    if (request.manifest_bytes.size() > 262144)
        return {"resource_limit", "Manifest admission bound"};
    if (admin_activations_.count(request.key))
        return {"request_key_busy", "Content activation still owns the transaction"};
    auto reserved = reserve_admin(request.key);
    if (!reserved.ok())
        return reserved;
    const auto operation_key = request.key;
    auto op = std::make_shared<Operation>(operation_id(request.key), now_ms() + 300000);
    auto failed = [this, operation_key, sink, op] {
        if (op->finish_once())
            enqueue(ImportFinished{operation_key,
                                   Result<PackageBegin>::failure(sc_error("resource_limit", "allocation")), sink});
    };
    if (!update_worker_.submit(
            op,
            [this, request = std::move(request), sink = std::move(sink), op] {
                Limits limits;
                limits.max_package_bytes = CONFIG_SC_PACKAGE_BYTES;
                limits.max_asset_bytes = CONFIG_SC_ASSET_BYTES;
                PackageDownloader downloader(*importer_, network_, limits);
                auto previous = store_.selected();
                auto result = downloader.download(
                    request, previous.empty() ? std::nullopt : std::optional<std::string>{previous}, op);
                ImportFinished completed{request.key, std::move(result), sink};
                if (op->finish_once())
                    enqueue(std::move(completed));
            },
            std::move(failed))) {
        pending_admin_operations_.erase(operation_key);
        return {"resource_limit", "Content download queue"};
    }
    return {};
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::save_configuration(RequestKey request, Bytes bytes, bool authorized, AdminSink sink) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Settings admission requires scheduler task"};
    if (stopping_ || !services_ready_ || !sink || !request.session_id || !request.request_id)
        return {"administration_unavailable", "Live settings request and callback required"};
    if (!authorized)
        return {"permission_denied", "Host configuration requires operator authorization"};
    if (bytes.size() > 16384)
        return {"resource_limit", "Host settings admission bound"};
    auto decoded = decode_host_configuration(bytes);
    if (!decoded.ok)
        return {decoded.error.code, decoded.error.message};
    if (request.session_id == host_session_ || pending_admin_operations_.count(request) ||
        (pending_settings_ && pending_settings_->key == request))
        return {"request_key_busy", "Settings request key is reserved or already live"};
    if (pending_settings_) {
        auto previous = std::move(*pending_settings_);
        pending_settings_.reset();
        previous.sink(
            {previous.key, "configuration_saved_for_next_start",
             Result<JsonValue>::failure(sc_error("superseded", "Newer settings replaced the debounced write"))});
    }
    pending_settings_ = PendingSettings{request, std::move(bytes), std::move(sink), now_ms() + 600};
    return {};
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::provision_network(RequestKey request, std::string ssid, std::string password, bool authorized,
                                      AdminSink sink) try {
    if (ssid.empty() || ssid.size() > 32 || password.size() > 64 || ssid.find('\0') != std::string::npos ||
        password.find('\0') != std::string::npos)
        return {"network_configuration_invalid", "SSID/password bounds"};
    return admin_work(request, "network_saved_for_next_start", std::move(sink),
                      [this, ssid = std::move(ssid), password = std::move(password), authorized](const auto &) {
                          if (!authorized)
                              return Status::failure("permission_denied",
                                                     "Network provisioning authorization required");
                          // One atomic secret record prevents pairing a new SSID with an old key.
                          Bytes record;
                          record.push_back(uint8_t(ssid.size()));
                          record.insert(record.end(), ssid.begin(), ssid.end());
                          record.insert(record.end(), password.begin(), password.end());
                          const auto saved = settings_.write("wifi_station", record, true);
                          if (!saved.ok())
                              return saved;
                          // config.yaml wins over the NVS bootstrap record, so the provisioned network must land there too;
                          // the scheduler turn persists, publishes and reconnects.
                          bool changed = false;
                          if (SettingsStore::validate("wifi.ssid", ssid).ok() &&
                              SettingsStore::validate("wifi.password", password).ok()) {
                              host_settings_.set("wifi.ssid", ssid, changed);
                              host_settings_.set("wifi.password", password, changed);
                              settings_changed_externally_.store(true);
                          }
                          return saved;
                      });
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::begin_firmware_import(RequestKey request, FirmwareApproval approval, std::string key_pem,
                                          bool authorized, AdminSink sink) try {
    if (key_pem.size() > 8192 || approval.signature.size() > 1024)
        return {"resource_limit", "Publisher trust material admission bound"};
    return admin_work(
        request, "firmware_begin", std::move(sink),
        [this, request, approval = std::move(approval), key_pem = std::move(key_pem), authorized](const auto &) {
            if (!authorized || !hardware_ready_)
                return Status::failure("permission_denied",
                                       "Confirmed hardware and explicit firmware authorization required");
            if (firmware_.state() != FirmwareState::idle && firmware_.state() != FirmwareState::failed &&
                firmware_.state() != FirmwareState::confirmed && firmware_.state() != FirmwareState::rollback_detected)
                return Status::failure("update_busy", "Abort or finish current firmware transaction first");
            auto trust = std::make_unique<SignedFirmwareTrust>(key_pem);
            auto status = trust->approve(approval, board_.profile());
            if (!status.ok())
                return status;
            firmware_trust_ = std::move(trust);
            firmware_.trust(firmware_trust_.get());
            auto result = firmware_.begin(approval.image_bytes, approval.image_digest, true);
            if (result.ok())
                firmware_owner_ = request;
            return result;
        });
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::firmware_chunk(RequestKey request, Bytes bytes, AdminSink sink) try {
    if (bytes.empty() || bytes.size() > 16384)
        return {"resource_limit", "Firmware chunk admission bound"};
    return admin_work(request, "firmware_chunk", std::move(sink),
                      [this, request, bytes = std::move(bytes)](const auto &) {
                          if (!firmware_owner_ || !(*firmware_owner_ == request))
                              return Status::failure("firmware_transaction_invalid", "Firmware chunk owner mismatch");
                          return firmware_.write(bytes.data(), bytes.size());
                      });
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::finish_firmware_import(RequestKey request, AdminSink sink) try {
    return admin_work(request, "firmware_staged", std::move(sink), [this, request](const auto &op) {
        if (!firmware_owner_ || !(*firmware_owner_ == request))
            return Status::failure("firmware_transaction_invalid", "Firmware finish owner mismatch");
        return firmware_.finish(op.get());
    });
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::activate_firmware(RequestKey request, bool authorized, AdminSink sink) try {
    return admin_work(request, "firmware_boot_selected_reboot_requires_separate_lifecycle_action", std::move(sink),
                      [this, authorized](const auto &op) { return firmware_.activate(authorized, op.get()); });
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::abort_firmware_import(RequestKey request, RequestKey transaction, AdminSink sink) try {
    if (request == transaction || !transaction.session_id || !transaction.request_id)
        return {"request_key_invalid", "Firmware abort requires a distinct control key and transaction identity"};
    auto admitted = admin_work(request, "firmware_aborted", std::move(sink), [this, transaction](const auto &) {
        if (!firmware_owner_ || !(*firmware_owner_ == transaction))
            return Status::failure("firmware_transaction_invalid", "Firmware abort owner mismatch");
        if (firmware_.state() == FirmwareState::reboot_pending)
            return Status::failure("firmware_boot_already_selected",
                                   "Aborting reception cannot withdraw an authorized boot selection");
        firmware_.abort();
        firmware_owner_.reset();
        return Status{};
    });
    if (admitted.ok())
        update_worker_.cancel(operation_id(transaction));
    return admitted;
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::navigate(ContentPath path, AdminSink sink) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Host navigation requires scheduler task"};
    if (stopping_ || !runtime_ || !sink)
        return {"administration_unavailable", "Navigation callback and live runtime required"};
    auto normalized = normalize_content_path(path);
    if (!normalized.ok)
        return {normalized.error.code, normalized.error.message};
    if (admin_core_.size() >= 16)
        return {"resource_limit", "Host navigation requests"};
    auto request = key();
    admin_core_[request] = std::move(sink);
    event(CoreEvent{now_ms(), CoreNavigate{normalized.value, Action::NavigationMode::push, request}});
    return {};
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Result<RetiredMachineOutcomes> Application::take_retired_machine_outcomes() try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return Result<RetiredMachineOutcomes>::failure(sc_error("wrong_owner", "Scheduler owner required"));
    RetiredMachineOutcomes out;
    out.reserve(retired_outcomes_.size());
    // Copy before consuming the journal: a failed export preserves every result.
    for (const auto &result : retired_outcomes_)
        out.emplace_back(result.parent_key, result.completion);
    retired_outcomes_.clear();
    return Result<RetiredMachineOutcomes>::success(std::move(out));
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    return Result<RetiredMachineOutcomes>::failure(sc_error("resource_limit", "allocation"));
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    return Result<RetiredMachineOutcomes>::failure(sc_error("resource_limit", "allocation"));
}
Result<JsonValue> Application::resource_snapshot() try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return Result<JsonValue>::failure(sc_error("wrong_owner", "Diagnostic export requires the scheduler owner"));
    const auto health=boot_health();
    const char *storage = "absent";
    switch (store_.state()) {
    case StorageState::absent:
        break;
    case StorageState::mounting:
        storage = "mounting";
        break;
    case StorageState::ready:
        storage = "ready";
        break;
    case StorageState::read_only:
        storage = "read_only";
        break;
    case StorageState::failed:
        storage = "failed";
        break;
    case StorageState::removed:
        storage = "removed";
        break;
    }
    JsonValue::Array entries;
    for (const auto &entry : diagnostics_.snapshot())
        entries.emplace_back(JsonValue::Object{
            {"at", double(entry.at)}, {"operation", entry.operation}, {"code", entry.code}, {"detail", entry.detail}});
    return Result<JsonValue>::success(JsonValue::Object{
        {"profile", board_.profile().id},
        {"profile_revision", board_.profile().revision},
        {"boot_health_mode", kS3UsbLocalOnly ? "s3_usb_local_only" : "full"},
        {"boot_trial_health_ready", boot_health_ready(health)},
        {"boot_local_settings_valid", health.local_settings},
        {"boot_usb_recovery_usable", health.usb_recovery},
        {"boot_rescue_metadata_valid", health.rescue_metadata},
        {"ota_running_valid", running_ota_valid()},
        {"machine_permitted", machine_permitted_},
        {"hardware_ready", hardware_ready_},
        {"services_ready", services_ready_ && !stopping_},
        {"stopping", stopping_},
        {"disposed", disposed_},
        {"storage", storage},
        {"scheduler_turns", double(turns_)},
        {"queued_callbacks", double(incoming_.size())},
        {"queued_effects", double(effects_.size())},
        {"effect_payload_bytes", double(effect_payload_bytes_)},
        {"deferred_storage", double(pending_storage_.size())},
        {"pinned_revisions", double(revision_pins_.size())},
        {"machine_correlations", double(machine_links_.size())},
        {"retired_machine_outcomes", double(retired_outcomes_.size())},
        {"plugin_scopes", double(plugin_scopes_.size())},
        {"internal_free_bytes", double(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT))},
        {"internal_largest_bytes", double(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT))},
        {"psram_free_bytes", double(heap_caps_get_free_size(MALLOC_CAP_SPIRAM))},
        {"scheduler_stack_free_bytes", double(uxTaskGetStackHighWaterMark(nullptr))},
        {"content_background", background_snapshot()},
        {"diagnostics", std::move(entries)}});
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    return Result<JsonValue>::failure(sc_error("resource_limit", "allocation"));
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    return Result<JsonValue>::failure(sc_error("resource_limit", "allocation"));
}
Status Application::abort_content_import(RequestKey request, RequestKey transaction, AdminSink sink) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Host administration requires scheduler task"};
    if (request == transaction || !transaction.session_id || !transaction.request_id)
        return {"request_key_invalid", "Abort requires a distinct control key and a live transaction identity"};
    if (stopping_ || !services_ready_ || !sink || !request.session_id || !request.request_id ||
        request.session_id == host_session_)
        return {"administration_unavailable", "Live caller key and completion sink required"};
    if (pending_admin_operations_.count(request) || admin_activations_.count(request) || candidates_.count(request))
        return {"request_key_busy", "Control request key is already owned"};
    if (pending_admin_operations_.size() >= 32 || !update_worker_.available())
        return {"resource_limit", "Abort control admission"};
    if (uncertain_publication_ && *uncertain_publication_ == transaction)
        return {"publication_outcome_unknown",
                "Readback could not establish selection; cancellation cannot assert rollback"};
    if (committed_publication_ && *committed_publication_ == transaction)
        return {"publication_committed", "Durable publication has settled; cancellation cannot undo it"};
    auto publication = publications_.find(transaction);
    if (publication != publications_.end() && !publication->second->cancel())
        return {"publication_committed", "Durable publication crossed its commit boundary; await its actual result"};
    auto admitted =
        admin_work(request, "content_aborted_candidate_preserved", std::move(sink), [this, transaction](const auto &) {
            if (importer_)
                importer_->abort(transaction);
            return Status{};
        });
    if (!admitted.ok())
        return admitted;
    update_worker_.cancel(operation_id(transaction));
    storage_worker_.cancel(operation_id(transaction));
    for (auto &work : pending_storage_)
        if (work.operation->id == operation_id(transaction))
            work.operation->cancel();
    event(PackageEvent{now_ms(), PackageAbort{transaction}});
    return {};
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::safe_reboot_decision(bool authorized) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Lifecycle decision requires scheduler task"};
    if (!authorized)
        return {"reboot_denied", "Separate host lifecycle authorization required"};
    if (firmware_.state() != FirmwareState::reboot_pending)
        return {"firmware_not_selected", "No staged firmware boot selection"};
    shutdown();
    return firmware_.request_reboot(true, disposed_);
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
Status Application::deep_sleep_decision(bool authorized) try {
    if (xTaskGetCurrentTaskHandle() != scheduler_task_)
        return {"wrong_owner", "Lifecycle decision requires scheduler task"};
    // Reject an unknown wake configuration before disrupting live services.
    return power_.can_deep_sleep(authorized, disposed_);
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    stopping_ = true;
    authorization_.shutdown();
    return {"resource_limit", "allocation"};
}
void Application::shutdown() {
    debug_stop();
    if (disposed_ || now_ms() < cleanup_retry_at_)
        return;
    stopping_ = true;
    if(interface_trial_)interface_trial_fail(sc_error("cancelled","Shutdown before interface preference commit"));
    // Preference completion/rollback belongs to this transaction and must drain
    // before cancelling storage workers. A power loss cannot run this boundary.
    while(interface_trial_){turn();vTaskDelay(1);}
    authorization_.shutdown();
    storage_worker_.cancel_all();
    transport_worker_.cancel_all();
    audio_worker_.cancel_all();
    plugin_worker_.cancel_all();
    update_worker_.cancel_all();
    network_worker_.cancel_all();
    while (
        std::any_of(publications_.begin(), publications_.end(), [](const auto &p) { return p.second->committing(); })) {
        turn();
        vTaskDelay(1);
    }
    if (pending_settings_) {
        auto pending = std::move(*pending_settings_);
        pending_settings_.reset();
        pending.sink({pending.key, "configuration_saved_for_next_start",
                      Result<JsonValue>::failure(sc_error("cancelled", "Shutdown before debounced settings commit"))});
    }
    if (runtime_)
        event(CoreEvent{now_ms(), Shutdown{}});
    if (plugins_)
        event(PluginEvent{now_ms(), Shutdown{}});
    if (machine_)
        event(MachineEvent{now_ms(), Shutdown{}});
    if (packages_)
        event(PackageEvent{now_ms(), Shutdown{}});
    for (auto &work : pending_storage_)
        work.operation->cancel();
    if (AllocationBoundary::is_failed())
        pending_storage_.clear();
    while (incoming_.size() || !events_.empty() || !effects_.empty() || !pending_storage_.empty()) {
        turn();
        vTaskDelay(1);
    }
    // Workers retain callbacks and buffers until their current operation returns.
    // Bounded I/O deadlines establish uncertainty; guest execution has no claimed
    // hard interrupt and remains owned until engine.dispose reports retirement.
    storage_worker_.request_stop();
    audio_worker_.request_stop();
    transport_worker_.request_stop();
    plugin_worker_.request_stop();
    update_worker_.request_stop();
    network_worker_.request_stop();
    while (!storage_worker_.finished() || !audio_worker_.finished() || !transport_worker_.finished() ||
           !plugin_worker_.finished() || !update_worker_.finished() || !network_worker_.finished()) {
        turn();
        vTaskDelay(1);
    }
    storage_worker_.shutdown();
    audio_worker_.shutdown();
    transport_worker_.shutdown();
    plugin_worker_.shutdown();
    update_worker_.shutdown();
    network_worker_.shutdown();
    while (auto pending = incoming_.pop())
        dispatch(std::move(*pending));
    while (incoming_.size() || !events_.empty() || !effects_.empty())
        turn();
    if (engine_ && !engine_->dispose()) {
        diagnostic(sc_error("guest_still_executing", "Cannot release guest engine/arena"), "shutdown");
        // Destructor cannot safely continue. app_main keeps this object alive;
        // a trusted nonterminating guest is excluded by default configuration.
        while (!engine_->dispose())
            vTaskDelay(pdMS_TO_TICKS(20));
    }
    firmware_.shutdown();
    firmware_trust_.reset();
    firmware_owner_.reset();
    importer_.reset();
    engine_.reset();
    if (plugins_)
        plugins_->dispose();
    if (machine_)
        machine_->dispose();
    if (packages_)
        packages_->dispose();
    if (runtime_)
        runtime_->dispose();
    plugins_.reset();
    machine_.reset();
    packages_.reset();
    runtime_.reset();
    engine_arena_.reset();
    const auto cancelled = sc_error("cancelled", "Application shut down before administration completion");
    for (auto &pending : admin_core_)
        if (pending.second)
            pending.second({pending.first, "navigation", Result<JsonValue>::failure(cancelled)});
    for (auto &pending : admin_activations_)
        if (pending.second)
            pending.second({pending.first, "content_activation", Result<JsonValue>::failure(cancelled)});
    admin_core_.clear();
    admin_activations_.clear();
    if (transport_) {
        auto closed = transport_->shutdown();
        if (!closed.ok()) {
            diagnostic(canonical(closed), "shutdown_transport_retained");
            cleanup_retry_at_ = now_ms() + 1000;
            return;
        }
    }
    auto detach = [this](Status status, const char *owner) {
        if (status.ok())
            return true;
        diagnostic(canonical(status), owner);
        cleanup_retry_at_ = now_ms() + 1000;
        return false;
    };
    if (!detach(audio_.shutdown(), "shutdown_audio_retained"))
        return;
    if (!detach(inputs_.shutdown(), "shutdown_inputs_retained"))
        return;
    if (!detach(power_.shutdown(), "shutdown_power_retained"))
        return;
    if (!detach(renderer_.shutdown(), "shutdown_renderer_retained"))
        return;
    assets_.clear();
    for (auto &revision : revision_pins_)
        for (size_t i = 0; i < revision.second; ++i)
            store_.release(revision.first);
    revision_pins_.clear();
#if CONFIG_SC_USB_COMPOSITE
    if (!detach(usb_storage_shutdown(), "shutdown_usb_storage_retained"))
        return;
#endif
    auto unmounted = store_.unmount();
    if (!unmounted.ok()) {
        diagnostic(canonical(unmounted), "shutdown_storage_retained");
        cleanup_retry_at_ = now_ms() + 1000;
        return;
    }
    if (!detach(network_.shutdown(), "shutdown_network_retained"))
        return;
    if (!detach(board_.shutdown(), "shutdown_board_retained"))
        return;
    publications_.clear();
    candidate_deadlines_.clear();
    committed_publication_.reset();
    uncertain_publication_.reset();
    settings_.shutdown();
    AllocationBoundary::release();
    incoming_.close();
    disposed_ = true;
}
} // namespace smoothie_control::platform
