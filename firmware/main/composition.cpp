#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/network_time.hpp"
#include "composition.hpp"
#include "sc_platform/screen_edit.hpp"
#include "smoothie_control/screen_pack.hpp"
#include "sc_platform/sd_fonts.hpp"
#include "sc_platform/validation_worker_budget.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/web_console.hpp"
#include "sc_platform/recovery_boot.hpp"
#include "sc_platform/frame_admission.hpp"
#include "sc_platform/gesture_preferences.hpp"
#if CONFIG_SC_USB_COMPOSITE
#include "sc_platform/interface_flash.hpp"
#include "sc_platform/mtp_responder.hpp"
#include "sc_platform/usb_device.hpp"
#endif
#include "accounting.hpp"
#include "sdkconfig.h"
#include "sc_platform/diagnostic_configuration.hpp"
#include "sc_platform/builtin_content.hpp"
#include "sc_platform/builtin_demo.hpp"
#include <esp_app_desc.h>
#include <esp_system.h>
#include <esp_random.h>
#include <sc_platform/http_get.hpp>
#include <array>
#include <cstring>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_vfs_fat.h>
// The C6 has no PSRAM and about 350 KiB of heap, and its Wasm and audio engines are off: worker stacks are heap-allocated, so they are sized down there.
#if defined(CONFIG_IDF_TARGET_ESP32C6)
#define SC_STACK(full, small) (small)

#else
#define SC_STACK(full, small) (full)
#endif
namespace smoothie_control::platform {
namespace {
const char *control_scheme_name(ControlScheme scheme) {
    switch (scheme) {
    case ControlScheme::encoder: return "encoder";
    case ControlScheme::cross: return "cross";
    case ControlScheme::two_button: return "two_button";
    case ControlScheme::none: return "none";
    }
    return "none";
}
}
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
#if !CONFIG_SC_SCREEN_AI_KILO_DIRECT
std::string screen_ai_endpoint_origin(const std::string& url) {
    if (url.compare(0, 8, "https://") != 0 || url.find_first_of("@?#\\ \t\r\n") != std::string::npos) return {};
    const auto end = url.find('/', 8);
    if (end == 8 || url.size() <= 8 || url.size() > 256) return {};
    auto origin = url.substr(0, end);
    for (auto& ch : origin) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    if (origin.size() > 4 && origin.compare(origin.size() - 4, 4, ":443") == 0) origin.resize(origin.size() - 4);
    return origin;
}
#endif

std::string screen_ai_request_id() {
    std::array<uint8_t, 16> random{};
    esp_fill_random(random.data(), random.size());
    static constexpr char hex[] = "0123456789abcdef";
    std::string id;
    id.reserve(32);
    for (const auto value : random) {
        id += hex[value >> 4];
        id += hex[value & 15];
    }
    return id;
}

std::string dialog_choice(const JsonValue& reply) {
    const auto* object = std::get_if<JsonValue::Object>(&reply.data);
    if (!object) return {};
    const auto choice = object->find("choice");
    if (choice == object->end()) return {};
    const auto* key = std::get_if<std::string>(&choice->second.data);
    return key ? *key : std::string{};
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
                             {"status_work_axes", observations(snapshot.status_work_axes)},
                             {"status_machine_axes", observations(snapshot.status_machine_axes)},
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
            [&](const PluginAssetReady &e) { bytes = sum(bytes, e.completion.result.value.capacity()); },
            [&](const AssetReady &e) { bytes = sum(bytes, e.bytes.capacity()); },
            [&](const AdminFinished &e) { bytes = sum(bytes, result(e.result.result)); },
            [&](const CatalogueReady &e) { bytes = sum(bytes, sum(1024, e.entries.size() * sizeof(InterfaceEntry))); },
            [&](const InterfacesRescanned &e) { bytes = sum(bytes, sum(1024, e.entries.size() * sizeof(InterfaceEntry))); },
            [&](const InterfaceLoaded &e) { bytes = sum(bytes, sum(theme(e.theme), text(e.interface_id))); },
            [&](const ScreenEditReady &e) { if(e.completed.result.ok)bytes=sum(bytes,e.completed.result.value.bytes.capacity());},
            [&](const ScreenAiSaveReady &e) { bytes = sum(bytes, sum(text(e.status.code), text(e.status.message))); },
            [&](const ScreenAiGenerationReady &e) {
                if (e.generated.ok) bytes = sum(bytes, e.generated.value.capacity());
                else bytes = sum(bytes, sum(text(e.generated.error.code), text(e.generated.error.message)));
            },
            [&](const ScreenAiPreviewReady &e) {
                bytes = sum(bytes, e.candidate.capacity());
                if (!e.preview.ok) {
                    bytes = sum(bytes, sum(text(e.preview.error.code), text(e.preview.error.message)));
                    return;
                }
                bytes = sum(bytes, e.preview.value.pack.capacity());
                bytes = sum(bytes, e.preview.value.baseline_pack.capacity());
                for (const auto& [path, source] : e.preview.value.dependencies)
                    bytes = sum(bytes, sum(text(path.relative), source.capacity()));
            },
            [&](const ScreenAiSourceReady &e) {
                bytes = sum(bytes, sum(text(e.origin.interface_id), sum(text(e.origin.path), text(e.path.relative))));
                for (const auto& [name, value] : e.origin.parameters)
                    bytes = sum(bytes, sum(text(name), json(value)));
                if (!e.captured.ok) {
                    bytes = sum(bytes, sum(text(e.captured.error.code), text(e.captured.error.message)));
                    return;
                }
                const auto& source = e.captured.value;
                bytes = sum(bytes, source.base.capacity());
                if (source.effective_override.source) bytes = sum(bytes, source.effective_override.source->capacity());
                if (source.effective_override.stale_record) bytes = sum(bytes, source.effective_override.stale_record->capacity());
                for (const auto& [name, argument] : source.arguments)
                    bytes = sum(bytes, sum(text(name), text(argument)));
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
                    [&](const Render &e) { bytes = accounting::sum(bytes, accounting::frame(e.frame())); },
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
// The emulator serves uncached content over UART and compiles it in software.
// Local validation and revision-checked writes need a longer budget there.
#if CONFIG_SC_BOARD_EMULATED
constexpr uint64_t screen_ai_storage_budget_ms = 180000;
#else
constexpr uint64_t screen_ai_storage_budget_ms = 30000;
#endif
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
    ESP_LOGW("sc_platform", "%s: %s %.160s", operation, error.code.c_str(), error.message.c_str());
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
#if defined(CONFIG_SC_DIAG_PROVISION_LOCAL_CONFIGURATION) && CONFIG_SC_DIAG_PROVISION_LOCAL_CONFIGURATION
    settings = provision_missing_machine_disabled_configuration(settings_, settings);
#endif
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
#if defined(CONFIG_SC_DEBUG_TRUSTED_PLUGIN_SHA256)
    // Development images only: trust one module by build-time identity (production leaves these empty). A missing
    // record means the default machine-disabled configuration; corrupt or future records stay invalid.
    if (!configuration_valid_ && !configuration.ok && configuration.error.code == "settings_not_found" && settings.ok() &&
        CONFIG_SC_DEBUG_TRUSTED_PLUGIN_PACKAGE[0]) {
        configuration_.machine.id = "unconfigured"; // same default the decoder gives a stored record
        configuration_valid_ = true;
    }
    if (configuration_valid_ && CONFIG_SC_DEBUG_TRUSTED_PLUGIN_PACKAGE[0] && CONFIG_SC_DEBUG_TRUSTED_PLUGIN_ID[0] &&
        sizeof(CONFIG_SC_DEBUG_TRUSTED_PLUGIN_SHA256) == 65) {
        configuration_.allow_cooperative_trusted_plugins = true;
        configuration_.trusted_plugins[std::string(CONFIG_SC_DEBUG_TRUSTED_PLUGIN_PACKAGE) + "/" +
                                       CONFIG_SC_DEBUG_TRUSTED_PLUGIN_ID] = CONFIG_SC_DEBUG_TRUSTED_PLUGIN_SHA256;
    }
#endif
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
#elif CONFIG_SC_DIAG_ROUND_STORAGE_STACK
                              kValidationWorkerStackBytes,
#else
                              SC_STACK(32768, 16384),
#endif
                              3);
    if (!s.ok())
        return s;
    s = transport_worker_.start("sc_transport", 8192, 5, true);
    if (!s.ok())
        return s;
#if CONFIG_SC_AUDIO_WORKER
    s = audio_worker_.start("sc_audio", SC_STACK(6144, 3072), 3);
    if (!s.ok())
        return s;
#endif
    s = plugin_worker_.start("sc_guest", SC_STACK(32768, 4096), 2, true, true);
    if (!s.ok())
        return s;
    s = update_worker_.start("sc_update",
#if CONFIG_SC_BOARD_EMULATED
                             // Diagnostic: exercise the complete import path while
                             // measuring the production worker's required stack.
                             131072,
#else
                             SC_STACK(6144, 4096),
#endif
                             2);
    if (!s.ok())
        return s;
    s = network_worker_.start("sc_net", SC_STACK(8192, 4096), 2);
    if (!s.ok())
        return s;
    online_ = std::make_unique<OnlineServices>(
        network_, [](const std::string &url) {
            if (url == OnlineServices::public_ip_url) {
                const auto synchronized = synchronize_network_time();
                if (!synchronized.ok()) return HttpResult{synchronized, 0, {}};
            }
            return http_get(url);
        },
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
        audio_.preferences(configuration_.sound_enabled, configuration_.sound_volume);
#if CONFIG_SC_BOARD_EMULATED
        // Emulation-only self-test: exercises the virtual Wi-Fi station and the virtual PCM sink once at boot so a run's
        // log shows them working. Not part of any hardware build.
        (void)network_.reconfigure("QEMU-Virtual-AP", "");
        (void)audio_.play(RequestKey{0xE0, 1}, std::nullopt, Tone{440.0, 100.0}, Audio::Reader{}, [](Result<JsonValue>) {});
#endif
        // Plain-path access to the SD and interface-flash roots; it registers with the volume before the
        // first mount so every mount, remount and card swap reaches it (plan §3.3).
        if (!files_)
            files_ = make_content_files(store_);
        debug_stage("sd_mount");
        auto mounted = store_.mount();
        if (!mounted.ok())
            diagnostic(canonical(mounted), "sd_mount");
    }
#if CONFIG_SC_USB_COMPOSITE
    debug_stage("interface_flash_mount");
    if(hardware_ready_){renderer_.recovery("Preparing interface storage.",{});renderer_.tick();}
    if(hardware_ready_){const auto mounted=interface_flash_mount(store_);if(!mounted.ok())diagnostic(canonical(mounted),"interface_flash");}
    debug_stage("interface_flash_ready");
    if(hardware_ready_){renderer_.recovery("Starting USB connection.",{});renderer_.tick();}
#endif
#if CONFIG_SC_USB_COMPOSITE
    {   // USB/MTP device name from /sd/config.yaml (usb.mtp_name), read before the USB stack enumerates.
        std::vector<uint8_t> raw;
        if(store_.read_root_file("config.yaml",SettingsStore::max_file_bytes,raw).ok()){
            const std::string text(raw.begin(),raw.end());
            const std::string key="usb.mtp_name:";
            for(size_t at=text.find(key);at!=std::string::npos;at=text.find(key,at+1)){
                if(at!=0&&text[at-1]!='\n')continue;
                const size_t begin=at+key.size(),end=text.find('\n',begin);
                std::string value=text.substr(begin,end==std::string::npos?std::string::npos:end-begin);
                const char* blank=" \t\r\"'";
                value.erase(0,value.find_first_not_of(blank));
                value.erase(value.find_last_not_of(blank)+1);
                usb_device_set_name(value);
                break;
            }
        }
    }
#endif
    if (hardware_ready_) {
        Bytes control_document;
        const auto read = store_.read_root_file("controls.yaml", 16384, control_document);
        if (read.ok()) {
            auto panel_settings = decode_host_configuration(control_document);
            configuration_.controls.emplace();
            if (!panel_settings.ok) {
                configuration_.controls_error = {panel_settings.error.code, panel_settings.error.message};
            } else if (!panel_settings.value.controls) {
                configuration_.controls_error = Status::failure("configuration_missing", "controls.yaml: controls");
            } else {
                auto &panel = panel_settings.value;
                configuration_.controls = std::move(panel.controls);
                configuration_.controls_error = std::move(panel.controls_error);
                configuration_.buttons = std::move(panel.buttons);
                configuration_.button_pins = std::move(panel.button_pins);
                configuration_.encoder = std::move(panel.encoder);
                configuration_.joystick = std::move(panel.joystick);
            }
        } else if (read.code != "storage_unavailable" && read.code != "storage_path_missing") {
            configuration_.controls.emplace();
            configuration_.controls_error = read;
        }
        if (configuration_.controls) {
            const auto configured = inputs_.initialize_configured_controls(configuration_);
            if (!configured.ok()) {
                configuration_.controls_error = configured;
                diagnostic(canonical(configured), "controls");
            }
            auto touch = inputs_.initialize_touch();
            if (!touch.ok())
                diagnostic(canonical(touch), "touch");
            if (configured.ok()) {
                const auto poller = inputs_.start_button_level_poller();
                if (!poller.ok())
                    diagnostic(canonical(poller), "controls");
            }
        } else {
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
        }
    }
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
    },[this]{renderer_.request_repaint();});
#if CONFIG_SC_USB_COMPOSITE
    // USB file access (plan §3.10): the composite device's MTP interface serves the SD card and interface flash
    // through ContentFiles, so every host write takes the same atomic, hooked path as the editor and the shell.
    if(files_ && !mtp_) {
        MtpVolumes volumes;
        volumes.available=[this](ContentRoot root){
            if(root==ContentRoot::flash)return store_.flash_mounted();
            const auto state=store_.state();
            return root==ContentRoot::sd && (state==StorageState::ready||state==StorageState::read_only);
        };
        volumes.space=[this](ContentRoot root,uint64_t& total,uint64_t& free){
            return content_root_space(store_,root,total,free).ok();
        };
        MtpIdentity identity;
        identity.version=esp_app_get_description()->version;
        if(!usb_device_serial(identity.serial))identity.serial="0";
        mtp_=std::make_unique<MtpResponder>(*files_,std::move(volumes),std::move(identity));
        usb_device_set_mtp(mtp_.get());
    }
    debug_storage_status([]{return interface_flash_info()+" "+usb_device_mtp_status();});
#endif
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
    debug_console_extension([this](const std::vector<std::string>& args) {
        if (auto reply = screen_packs_command(args); !reply.empty()) return reply;
        // `scan`: RGB scan-out health (vsyncs, frames, long frames = stalls that make the picture glitch); only on the RGB panel.
        // `stages`: boot timeline, stage=milliseconds since reset (where a slow start spends its time).
        if (args.size() == 2 && args[1] == "stages") return "OK " + debug_stage_timeline();
        if (args.size() == 2 && args[1] == "netstat") return "OK " + network_tcp_diagnostics();
        // `hostconfig show` / `hostconfig set HEX`: read or replace the NVS host configuration (the YAML bytes in
        // hex); the document is fully validated by save_host_configuration and applies after `reboot`.
        if (args.size() >= 2 && args[0] == "hostconfig") {
            if (args.size() == 2 && args[1] == "show") {
                Bytes current;
                auto read = settings_.read("host_config", current);
                if (!read.ok()) return "ERR " + read.code;
                return "OK bytes=" + std::to_string(current.size()) + " text=" + std::string(current.begin(), current.end());
            }
            if (args.size() == 3 && args[1] == "set" && args[2].size() % 2 == 0 && args[2].size() <= 32768) {
                Bytes document;
                for (size_t i = 0; i < args[2].size(); i += 2) {
                    const auto nibble = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
                    const int hi = nibble(args[2][i]), lo = nibble(args[2][i + 1]);
                    if (hi < 0 || lo < 0) return std::string("ERR bad_hex");
                    document.push_back(uint8_t(hi << 4 | lo));
                }
                auto saved = save_host_configuration(settings_, document, true);
                return saved.ok() ? "OK saved=" + std::to_string(document.size()) + " reboot_to_apply"
                                  : "ERR " + saved.code + " " + saved.message;
            }
            return std::string("ERR usage hostconfig show | hostconfig set HEX");
        }
        if (args.size() == 2 && args[1] == "scan") {
            const auto line = renderer_.scan_stats_line();
            return line.empty() ? std::string("ERR unsupported") : "OK " + line;
        }
        {
            auto reply = sd_ota_command(args);
            if (!reply.empty()) return reply;
        }
        if (sd_shell_) {
            auto reply=sd_shell_->command(args, debug_command_from_web() ? ChangeOrigin::web : ChangeOrigin::shell);
            if (!reply.empty()) return reply;
        }
        if (sd_import_controller_) {
            auto reply=sd_import_controller_->command(args);
            if (!reply.empty()) return reply;
        }
        return std::string{};
    });
#else
    // QEMU and other non-USB debug transports: the screen pack commands only.
    debug_console_extension([this](const std::vector<std::string>& args) { return screen_packs_command(args); });
#endif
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
    // Serial sd-import uploads whole interface folders through ContentFiles (plan Task 1.7).
    if (files_)
        folder_import_ = std::make_unique<FolderImport>(*files_);
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
    // Font writes go through ContentFiles (origin fonts), like every other SD write.
    // The emulator's create-only font publication remains unqualified.
#if CONFIG_IDF_TARGET_ESP32S3 && !CONFIG_SC_BOARD_EMULATED
    if (files_) sd_import_fonts_ = std::make_unique<SdFontFileStore>(*files_);
#endif
    if (folder_import_)
        sd_import_worker_ = std::make_unique<ImportTransferWorker>(*folder_import_, sd_import_fonts_.get());
    // Shell reads and writes go through ContentFiles (plan Task 1.8); without it there is no fs shell.
    if (files_) sd_shell_ = std::make_unique<SdShell>(*files_,
        [](uint64_t& total, uint64_t& free_bytes) {
            return esp_vfs_fat_info(Volume::root, &total, &free_bytes) == ESP_OK;
        });
    sd_import_controller_ = std::make_unique<ImportCommandController>(
        [this](const ImportWireRequest& request) { return submit_sd_import(request); },
        sd_import_fonts_ != nullptr);
#endif
    RuntimeConfig runtime_config;
    runtime_config.registry = &generated_component_registry();
    runtime_config.request_toasts = true;
    runtime_config.limits = limits;
    // Bounded by the board's PSRAM: the defaults of the core keep six decoded screens (about 1 MiB each here).
    runtime_config.definition_cache.max_entries = CONFIG_SC_DEFINITION_CACHE_ENTRIES;
    runtime_config.definition_cache.max_source_bytes = CONFIG_SC_DEFINITION_CACHE_SOURCE_BYTES;
    // The engine draws the key hints for the physical controls that are actually attached; hosts only translate input.
    // Without working board hardware there are no physical controls and the scheme stays none (touch only).
    control_scheme_ = hardware_ready_ ? (configuration_.controls ? inputs_.controls() : inputs_.derive_controls()) : ControlScheme::none;
    inputs_.controls(control_scheme_);
    const auto restored_favorites=GesturePreferences(settings_).read_favorites(favorite_configuration_);
    if(!restored_favorites.ok())diagnostic(sc_error(restored_favorites.code,restored_favorites.message),"favorites_restore");
    else {
        favorite_editor_=std::make_unique<FavoritePreferenceEditor>();
        favorite_save_=std::make_unique<FavoritePreferenceSave>(favorite_configuration_);
        if(!favorite_configuration_.entries.empty())favorite_editor_->select(favorite_configuration_,favorite_configuration_.entries.front().id);
        favorite_settings_status_="Saved";
    }
    if (control_scheme_ != ControlScheme::none) {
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
    ESP_LOGI("sc_input", "Control scheme: %s", control_scheme_name(control_scheme_));
    runtime_config.measurement_port = &renderer_;
    runtime_config.viewport.width = board_.profile().width;
    runtime_config.viewport.height = board_.profile().height;
    runtime_config.viewport.shape = board_.profile().round_panel ? Viewport::Shape::round : Viewport::Shape::rect;
    // The exact-chord round layout needs the full 360 px circle; the old 53 px insets only emulated the inscribed safe square.
    runtime_config.viewport.safe_insets = {0, 0, 0, 0};
    runtime_config.viewport.density = configuration_.density;
    runtime_config.viewport.pixels_per_mm = board_.profile().pixels_per_mm;
    // The panel never changes size, shape or density at runtime, so variants made for other displays are not kept in RAM.
    runtime_config.prune_unreachable_variants = true;
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
    const bool screen_ai_enabled = hardware_ready_;
#else
    const bool screen_ai_enabled = hardware_ready_ && !screen_ai_endpoint_origin(CONFIG_SC_SCREEN_AI_PRIMARY_URL).empty();
#endif
#if CONFIG_SC_BOARD_EMULATED
    // After an edit, the updated source is read from the serial-backed card.
    if (screen_ai_enabled) runtime_config.limits.request_timeout_ms = screen_ai_storage_budget_ms;
#endif
    runtime_config.capabilities = {
        {"display", hardware_ready_},
        {"input_back", inputs_.has_back_button()},
        {"input_touch", inputs_.has_touch()},
        {"input_buttons", inputs_.has_buttons()},
        {"input_encoder", inputs_.has_encoder()},
        {"input_joystick", inputs_.has_joystick()},
        {"touch", hardware_ready_},
        {"audio", hardware_ready_ && board_.profile().audio == Presence::present},
        {"screen_ai_edit", screen_ai_enabled},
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
        if(files_ && files_->read(ContentPath{ContentRoot::flash,"themes/material-dark.yaml"},262144,flash_document).ok()){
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
    // Language: the SD file i18n/selected names a catalogue i18n/<name>.yaml; without it screens stay English.
    Bytes selected;
    if(files_ && files_->read(ContentPath{ContentRoot::sd,"i18n/selected"},64,selected).ok()){
        std::string name(selected.begin(),selected.end());
        while(!name.empty()&&std::isspace(static_cast<unsigned char>(name.back())))name.pop_back();
        const auto path="i18n/"+name+".yaml";
        Bytes catalogue;
        if(name.find('/')==std::string::npos && files_->read(ContentPath{ContentRoot::sd,path},262144,catalogue).ok()){
            auto decoded=decode_locale(catalogue,limits,path);
            if(decoded.ok)runtime_config.locale=std::make_shared<const Locale>(std::move(decoded.value));
            else diagnostic(decoded.error,"locale");
        } else diagnostic(sc_error("locale_missing","No catalogue "+path+"; showing English"),"locale");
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
    start_screen_packs();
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
#if CONFIG_SC_BOARD_EMULATED
    // QEMU interprets the interpreter: module load alone can exceed the 1 s hardware budget.
    plugin_config.limits.execution_timeout_ms = 20000;
#endif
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
        options.log = [](U32 session, U32 level, const std::string &text, U32 dropped) {
            ESP_LOGW("sc_guest_log", "session=%u level=%u dropped=%u %s", (unsigned)session, (unsigned)level, (unsigned)dropped, text.c_str());
        };
        auto engine = bind_wamr_engine(*plugins_, options);
        if (engine.ok)
            engine_ = std::move(engine.value);
        else
            diagnostic(engine.error, "plugin_engine");
    } else
        diagnostic(sc_error("resource_limit", platform::kHasBulkMemory ? "No PSRAM for guest arena" : "Plugin engine disabled on a board without PSRAM"), "plugin_engine");
    // Prefetch, the SD screen cache and deferred validation identify content by manifest hashes, which
    // plain folders no longer have (plan Task 1.5); compiled packs replace them in Phase 4.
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
                               line += std::string(" control_scheme=") + control_scheme_name(control_scheme_);
                               line += std::string(" control_settings=") +
                                   (!configuration_.controls ? "legacy" :
                                    configuration_.controls_error.ok() ? "explicit" : "rejected");
                               line+=" "+format_boot_health(health);
                               line += " lcd_spi_bytes=" + std::to_string(renderer_.completed_spi_bytes());
                               if(runtime_){ // current screen id, lets host tools (the navigation walk) avoid settings screens
                                   const auto snapshot=runtime_->get_snapshot();
                                   line+=" screen="+(snapshot.screen_id?*snapshot.screen_id:std::string("none"));
                                   line += " screen_pending=" + std::to_string(snapshot.pending_count);
                                   line += " screen_deadline_ms=" + std::to_string(snapshot.next_deadline_ms.value_or(0));
                                   line += " screen_error=" + (snapshot.last_error ? snapshot.last_error->code : std::string("none"));
                                   line += " screen_builtin=" + std::to_string(snapshot.interface_id == kBuiltinInterfaceId);
                                   line += " screen_interface_trial=" + std::to_string(boot_trial_.active());
                                   line += " screen_catalogue=" + std::to_string(interface_chooser_visible_);
                                   line += " screen_stack_depth=" + std::to_string(snapshot.stack_depth);
                                   line += " screen_interface_entry=" + interface_entry_screen_.value_or("none");
                                   line+=" screen_ai_editor="+std::to_string(screen_ai_editor_.has_value());
                                   line += " screen_ai_network=" + std::to_string(!network_.status().ip.empty());
                                   if (screen_ai_editor_)
                                       line += " screen_ai_stale_override=" + std::to_string(screen_ai_editor_->stale_override);
                                   const auto editor_dialog = renderer_.screen_ai_dialog_id();
                                   line += " screen_ai_dialog=";
                                   line += editor_dialog.empty() ? std::string_view("none") : editor_dialog;
                                   if (editor_dialog == "screen_ai_generating" && screen_ai_editor_)
                                       line += screen_ai_editor_->checking_preview ? " screen_ai_phase=validation" : " screen_ai_phase=provider";
                               }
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
    if (screen_ai_editor_ && !renderer_.alarm_overlay_visible() && std::holds_alternative<CoreGesture>(e.data)) return;
    runtime_context_.observe(e);
    runtime_context_.configure(runtime_configuration_);
    std::optional<uint64_t> input_origin; // console request id of the injected input being dispatched
    if (auto *input = std::get_if<CoreInput>(&e.data)) {
        if (packs_) packs_->checker->on_input();  // the background checker pauses while the user is active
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
            if (!renderer_.alarm_overlay_visible() && !renderer_.input_owner(current.screen_instance_id, visible.second))
                return;
            const auto owner = renderer_.visible_owner();
            if (renderer_.content_input(input->event, [this, owner](InputEvent input) {
                    event(EditorInput{std::move(input), owner.first, owner.second});
                }))
                return;
            if (!renderer_.alarm_overlay_visible() && input->event.kind==InputEvent::Kind::back && current.stack_depth<=1 && current.screen_id && current.screen_id==interface_entry_screen_) {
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
    // A theme pack arrives decoded (screen_packs.cpp).
    if (auto ready = std::get_if<ThemeReady>(&e.data)) {
        theme_reads_.consume(ready->key);
        renderer_.theme_tokens(ready->theme);
    }
    if (std::holds_alternative<CoreStart>(e.data)) {
        interface_entry_screen_.reset();
        entry_start_session_ = runtime_->get_snapshot().session_id;
    }
    e.now_ms = now_ms();
    const auto dispatch_started_us = esp_timer_get_time();
    auto result = runtime_->dispatch(e);
    lifetime_dirty_ = true;
    note_content_dispatched(e, result, dispatch_started_us);
    if (input_origin && result.ok)
        attribute_reads_to_input(result.value, *input_origin);
    if (!result.ok) {
        std::optional<RequestKey> completion;
        std::visit(Visitor{[&](const CoreNavigate &p) { completion = p.key; },
                           [&](const CoreReloadEditedScreen &p) { completion = p.key; },
                           [&](const CorePluginAction &p) { completion = p.key; },
                           [&](const CorePluginStateRequest &p) { completion = p.key; },
                           [&](const PluginScene &p) { completion = p.key; }, [&](const auto &) {}},
                   e.data);
        if (completion)
            route(CoreEffect{RequestCompleted{*completion, Result<JsonValue>::failure(result.error)}});
        // The compile-error screen of a screen reached by a replace navigation (or a live reload of a root screen) has
        // no previous screen, so its Back would do nothing: it restarts the interface at its entry screen instead, or
        // opens the interface chooser when the entry screen itself is the one that does not compile.
        if (result.error.code == "at_root" && std::holds_alternative<CoreInput>(e.data)) {
            const auto shown = runtime_->get_snapshot();
            const auto metadata = shown.interface_id ? metadata_.find(*shown.interface_id) : metadata_.end();
            if (shown.screen_id == std::optional<std::string>("system_compile_error") && metadata != metadata_.end()) {
                if (shown.screen_path == metadata->second.entry_screen) {
                    interface_chooser();
                } else {
                    ESP_LOGI("sc_content", "Back from a root compile-error screen: restarting %s at its entry screen",
                             shown.interface_id->c_str());
                    // As interface_loaded() does.
                    event(CoreEvent{now_ms(), CoreStart{*shown.interface_id, metadata->second.entry_screen, metadata->second.frame}});
                }
            }
        }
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
                [this](PluginAssetReady e) {
                    if (plugins_)
                        add_effects(complete_plugin_asset(*plugins_, e.completion, now_ms()),
                                    "plugin_asset_completion");
                },
                [this](AssetReady ready) {
                    const auto read_identity = ready.reference.interface_id + "\n" + ready.reference.path;
                    const auto outstanding = asset_read_frames_.find(read_identity);
                    if (outstanding != asset_read_frames_.end()) {
                        ready.frame_revision = outstanding->second;
                        asset_read_frames_.erase(outstanding);
                    }
                    if (!pending_frame_ || pending_frame_->revision != ready.frame_revision || !runtime_ ||
                        runtime_->get_snapshot().interface_id !=
                            std::optional<std::string>{ready.reference.interface_id})
                        return;
                    const auto &identity = read_identity;
                    std::shared_ptr<AssetCache::Entry> asset;
                    const bool reading = !ready.status.ok();
                    const auto status = reading ? ready.status :
                        assets_.ingest(ready.reference, ready.digest, std::move(ready.bytes), asset);
                    if (asset && status.ok()) {
                        asset_retry_.resolved(identity);
                        // Only image nodes consult geometry. Canvas images use explicit dimensions,
                        // and the placeholder measurement already reports 32 by 32.
                        if (asset->image.header.w != 32 || asset->image.header.h != 32) {
                            for (const auto &node : pending_frame_->nodes)
                                if (node.asset && node.asset->path == ready.reference.path &&
                                    node.asset->interface_id == ready.reference.interface_id &&
                                    !node.icon_stack && !(node.kind == PrimitiveKind::button && node.text_rotation))
                                    pending_asset_metrics_ = true;
                        }
                        arriving_assets_.push_back(std::move(asset));
                        pending_asset_repaint_ = true;
                    } else if (!status.ok()) {
                        if (asset_retry_.retry(identity, status, reading, now_ms())) {
                            inspect_asset(ready.reference, ready.frame_revision);
                            return;
                        }
#if CONFIG_SC_BOARD_EMULATED
                        ESP_LOGW("sc_assets", "%s rejected: %s (%s); bulk largest=%u", reading ? "read" : "decode",
                                 status.code.c_str(), status.message.c_str(), unsigned(heap_caps_get_largest_free_block(kBulkCaps)));
#endif
                        trace_asset_failure(ready.reference.path, status.code, ready.frame_revision);
                        diagnostic(canonical(status), reading ? "asset_read" : "asset_decode");
                    }
                    if (pending_asset_count_) --pending_asset_count_;
                    if (!pending_asset_count_) {
                        if (!interface_chooser_visible_) {
                            debug_record("frame_scene", pending_frame_->screen_instance_id.value_or(0), pending_frame_->revision);
                            debug_record("frame_assets", 0, pending_frame_->revision);
                        }
                        paint_arrivals();
                        pending_frame_.reset();
                        if (pending_asset_metrics_) event(CoreEvent{now_ms(), MeasurementsChanged{++measure_generation_}});
                        pending_asset_metrics_ = false;
                    }
                },
                [this](AdminFinished e) {
                    pending_admin_operations_.erase(e.result.key);
                    if (e.sink)
                        e.sink(std::move(e.result));
                },
                [this](CatalogueReady e) {
                    // LV_OS_NONE requires font creation and rendering on the same
                    // scheduler thread; the storage worker only discovers data.
                    const bool needs_sd_fonts=std::any_of(e.candidates.begin(),e.candidates.end(),
                        [](const std::string& id){return id!=kBuiltinInterfaceId;});
                    if (needs_sd_fonts &&
                        (store_.state() == StorageState::ready || store_.state() == StorageState::read_only)) {
                        debug_stage("sd_fonts_load");
                        const auto fonts = store_.with_readable_sd(
                            [](uint64_t generation) { return sd_fonts::load("/sd", generation); });
                        debug_stage("sd_fonts_ready");
                        if (!fonts.ok() || !sd_fonts::loaded_for(store_.identity())) {
                            const Status error{"content_selection_missing", fonts.ok() ?
                                "SD mount changed while fonts were loading; restart the application" : fonts.message};
                            diagnostic(canonical(error), "content_recovery");
                            // Folder interfaces render with the SD fonts; only the builtin demo remains usable.
                            e.candidates.erase(std::remove_if(e.candidates.begin(),e.candidates.end(),
                                [](const std::string& id){return id!=kBuiltinInterfaceId;}),e.candidates.end());
                        }
                    }
                    if(std::any_of(e.entries.begin(),e.entries.end(),[](const auto& entry){return !entry.valid();}))
                        recovery_catalogue_warning_=Status::failure("interface_invalid","Some interface folders are not usable");
                    interfaces_=std::move(e.entries);
                    settings_publish_pending_=true;
                    recovery_readable_ = e.status.ok();
                    if (!e.status.ok())
                        diagnostic(canonical(e.status), "content_recovery");
                    for(const auto& entry:interfaces_)
                        if(!entry.valid())ESP_LOGW("sc_content","Interface %s unusable: %s: %s",entry.interface_id.c_str(),
                                                   entry.error.code.c_str(),entry.error.message.c_str());
                    boot_candidates_=std::move(e.candidates);
                    boot_pending_switch_=e.pending_switch;
                    boot_previous_=std::move(e.previous);
                    debug_stage("interface_recovery_begin");
                    start_next_interface();
                },
                [this](InterfaceLoaded e) { interface_loaded(std::move(e)); },
                [this](InterfacesRescanned e) {
                    interfaces_=std::move(e.entries);
                    settings_publish_pending_=true;
                },
                [this](ScreenEditReady e) { dispatch_core(CoreEvent{now_ms(),std::move(e.completed)}); },
                [this](ScreenAiSourceReady e) { accept_screen_ai_source(std::move(e)); },
                [this](ScreenAiGenerationReady e) { accept_screen_ai_generation(std::move(e)); },
                [this](ScreenAiPreviewReady e) { accept_screen_ai_preview(std::move(e)); },
                [this](ScreenAiSaveReady e) { accept_screen_ai_save(std::move(e)); },
                },
        std::move(value));
}
bool Application::screen_ai_origin_active(const OpenScreenAiEditor& origin) const {
    if (!runtime_ || boot_trial_.active()) return false;
    const auto current = runtime_->get_snapshot();
    return current.session_id == origin.session_id && current.screen_instance_id == origin.screen_instance_id &&
           current.interface_id == origin.interface_id && current.screen_path == origin.path;
}

void Application::capture_screen_ai_source(OpenScreenAiEditor origin) {
    if (!screen_ai_origin_active(origin)) return;
    const auto target = interface_content_path(origin.interface_id, origin.path);
    if (!target || !files_) {
        show_screen_ai_failure(sc_error("edit_unavailable", "This screen has no writable local source"));
        return;
    }
    const auto request = key();
    if (!request.request_id) return;
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + 30000);
    const auto limits = runtime_configuration_.limits;
    const auto* registry = runtime_configuration_.registry;
    auto failed = [this, origin, path = *target] {
        enqueue(ScreenAiSourceReady{origin, path, Result<CapturedScreenEdit>::failure(
            sc_error("resource_limit", "Screen edit storage worker allocation failed"))});
    };
    if (!storage_work(operation, [this, origin = std::move(origin), path = *target, operation, limits, registry]() mutable {
        ContentEditService editor(*files_, limits, registry);
        auto captured = editor.capture(path, origin);
        if (operation->expired()) captured = Result<CapturedScreenEdit>::failure(sc_error("timeout", "Screen source capture expired"));
        if (operation->finish_once())
            enqueue(ScreenAiSourceReady{std::move(origin), std::move(path), std::move(captured)});
    }, failed)) failed();
}

void Application::accept_screen_ai_source(ScreenAiSourceReady ready) {
    if (!screen_ai_origin_active(ready.origin)) return;
    if (!ready.captured.ok) {
        show_screen_ai_failure(ready.captured.error);
        return;
    }
    auto& captured = ready.captured.value;
    auto& variant = captured.effective_override.source;
    const bool has_override = variant.has_value();
    Bytes effective = variant ? std::move(*variant) : std::move(captured.base);
    std::optional<Bytes> base;
    if (has_override) base.emplace(std::move(captured.base));
    screen_ai_editor_.emplace(ScreenAiEditor{std::move(ready.path), std::move(captured.arguments),
        captured.effective_override.stale, has_override, std::move(captured.effective_override.stale_record),
        ScreenAiEditSession(std::move(ready.origin), std::move(effective), std::move(base)), {}, {}, {}, {}, {}, {}, false, {}, {}});
    show_screen_ai_scope();
}

void Application::show_screen_ai_scope() {
    auto& editor = *screen_ai_editor_;
    if (editor.arguments.empty()) { show_screen_ai_prompt(); return; }
    std::string current = "This version";
    for (const auto& [name, value] : editor.arguments) current += " · " + name + "=" + value;
    DialogDefinition dialog{"screen_ai_scope", editor.stale_override
        ? "This version's saved edit is stale. An all-versions edit updates the shared screen."
        : "Choose which versions to edit. An all-versions edit makes saved version edits stale.",
        {{"current", std::move(current)}, {"all", "All versions"}, {"discard", "Discard"}}, true, {}};
    auto shown = renderer_.show_dialog(std::move(dialog), [this](std::string, JsonValue reply) {
        if (!screen_ai_editor_) return;
        const auto choice = dialog_choice(reply);
        if (choice != "current" && choice != "all") { screen_ai_editor_.reset(); return; }
        const auto selected = screen_ai_editor_->session.select_scope(choice == "all"
            ? ScreenAiEditSession::Scope::all_versions : ScreenAiEditSession::Scope::current_version);
        if (!selected.ok) { diagnostic(selected.error, "screen_ai_edit"); return; }
        show_screen_ai_prompt();
    });
    if (!shown.ok()) { diagnostic(canonical(shown), "screen_ai_edit"); screen_ai_editor_.reset(); }
}

void Application::show_screen_ai_prompt() {
    auto& editor = *screen_ai_editor_;
    entry::Config config;
    config.mode = entry::derive_mode(control_scheme_, true, false);
    config.charset = entry::Charset::multiline;
    config.max_length = 32768;
    config.title = "What should change?";
    config.initial = editor.draft;
    auto shown = renderer_.show_text_entry(std::move(config), [this](bool accepted, std::string draft) {
        if (!screen_ai_editor_) return;
        screen_ai_editor_->draft = std::move(draft);
        if (accepted) confirm_screen_ai_generation();
        else screen_ai_editor_.reset();
    });
    if (!shown.ok()) { diagnostic(canonical(shown), "screen_ai_edit"); screen_ai_editor_.reset(); }
}

void Application::confirm_screen_ai_generation() {
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
    const std::string primary = "Kilo Gateway";
    const std::string fallback;
#else
    const auto primary = screen_ai_endpoint_origin(CONFIG_SC_SCREEN_AI_PRIMARY_URL);
    const auto fallback = screen_ai_endpoint_origin(CONFIG_SC_SCREEN_AI_FALLBACK_URL);
#endif
    if (primary.empty()) { diagnostic(sc_error("edit_unavailable", "Screen generation is not configured"), "screen_ai_edit"); return; }
    DialogDefinition dialog{"screen_ai_consent", "Send this screen, display geometry and instruction to " + primary +
        "? Continue only if they contain no private or secret data.",
        {{"primary", "Send"}, {"back", "Back"}}, true, {}};
    if (!fallback.empty() && fallback != primary) {
        dialog.text += " Optional fallback: " + fallback;
        dialog.choices.insert(dialog.choices.begin() + 1, {"fallback", "Send with fallback"});
    }
    auto shown = renderer_.show_dialog(std::move(dialog), [this](std::string, JsonValue reply) {
        if (!screen_ai_editor_) return;
        const auto choice = dialog_choice(reply);
        if (choice == "primary" || choice == "fallback") generate_screen_ai_preview(choice == "fallback");
        else show_screen_ai_prompt();
    });
    if (!shown.ok()) diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::generate_screen_ai_preview(bool allow_fallback, bool retry) {
    auto& editor = *screen_ai_editor_;
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
    if (!screen_ai_origin_active(editor.session.target())) return;
    allow_fallback = false;
#else
    const std::string primary = CONFIG_SC_SCREEN_AI_PRIMARY_URL;
    const std::string fallback = CONFIG_SC_SCREEN_AI_FALLBACK_URL;
    const auto primary_origin = screen_ai_endpoint_origin(primary);
    const auto fallback_origin = screen_ai_endpoint_origin(fallback);
    if (primary_origin.empty() || !screen_ai_origin_active(editor.session.target())) return;
    allow_fallback = allow_fallback && !fallback_origin.empty() && fallback_origin != primary_origin;
#endif
    editor.allow_fallback = allow_fallback;
    editor.checking_preview = false;
    const auto request = key();
    if (!request.request_id) return;
    auto attempt = retry ? editor.session.retry() : editor.session.generate(editor.draft);
    if (!attempt.ok) { diagnostic(attempt.error, "screen_ai_edit"); show_screen_ai_prompt(); return; }
    const auto sequence = attempt.value.sequence;
    const auto max_source = runtime_configuration_.limits.max_document_bytes;
#if !CONFIG_SC_SCREEN_AI_KILO_DIRECT
    const auto id = screen_ai_request_id();
    auto encoded = encode_screen_ai_request(id, editor.session.target(), attempt.value, max_source, active_viewport_);
    if (!encoded.ok) {
        editor.session.generation_failed(sequence);
        diagnostic(encoded.error, "screen_ai_edit");
        show_screen_ai_prompt();
        return;
    }
#endif
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + 60000);
    editor.generation = request;
    editor.operation = operation;
    auto shown = renderer_.show_dialog({"screen_ai_generating", "Generating and checking preview…",
        {{"cancel", "Cancel generation"}}, true, {}}, [this, request](std::string, JsonValue) {
        if (!screen_ai_editor_ || !(screen_ai_editor_->generation == request) || !screen_ai_editor_->operation) return;
        auto& current = *screen_ai_editor_;
        current.operation->cancel();
        current.operation.reset();
        current.generation = {};
        current.session.cancel_generation();
        if (current.preview_frame) show_screen_ai_review(true); else show_screen_ai_prompt();
    });
    if (!shown.ok()) {
        editor.operation.reset();
        editor.session.generation_failed(sequence);
        diagnostic(canonical(shown), "screen_ai_edit");
        return;
    }
    auto failed = [this, request, sequence] {
        enqueue(ScreenAiGenerationReady{request, sequence, Result<Bytes>::failure(
            sc_error("resource_limit", "Generation worker is unavailable"))});
    };
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
    auto generate = [this, operation, request, sequence, max_source, target = editor.session.target(),
                     attempt = std::move(attempt.value), viewport = active_viewport_,
                     registry = runtime_configuration_.registry] {
        auto generate_candidate = [&]() -> Result<Bytes> {
            auto prompt = build_kilo_screen_edit_prompt(target, attempt, max_source, viewport, registry);
            if (!prompt.ok) return Result<Bytes>::failure(std::move(prompt.error));
            auto body = encode_kilo_screen_edit(prompt.value);
            if (!body.ok) return Result<Bytes>::failure(std::move(body.error));
            auto reply = http_post_kilo_screen_json(body.value, 512 * 1024, *operation);
            if (reply.code == 429 || reply.code == 502 || reply.code == 503 || reply.code == 504 ||
                (!reply.status.ok() && reply.code == 0))
                return Result<Bytes>::failure(sc_error("generation_unavailable", "Kilo Gateway is unavailable"));
            if (!reply.status.ok()) return Result<Bytes>::failure(canonical(reply.status));
            if (reply.code < 200 || reply.code >= 300)
                return Result<Bytes>::failure(sc_error("generation_rejected", "Kilo Gateway declined the request"));
            return decode_kilo_screen_edit(reply.body, max_source);
        };
        auto generated = generate_candidate();
        if (operation->finish_once()) enqueue(ScreenAiGenerationReady{request, sequence, std::move(generated)});
    };
    if (!network_worker_.submit(operation, std::move(generate), failed)) failed();
#else
    if (!network_worker_.submit(operation, [this, primary, fallback, allow_fallback, operation, request, sequence,
                                            id, max_source, body = std::move(encoded.value)] {
        unsigned retry_after_ms = 0;
        const auto send = [&](const std::string& url) -> Result<Bytes> {
            const auto now = now_ms();
            if (operation->cancelled() || now >= operation->deadline)
                return Result<Bytes>::failure(sc_error("cancelled", "Screen generation ended"));
            const auto timeout = static_cast<unsigned>(std::min<uint64_t>(30000, operation->deadline - now));
            const auto reply = http_post_json(url, body, 2 * 1024 * 1024, timeout, *operation);
            if (operation->cancelled() || operation->expired())
                return Result<Bytes>::failure(sc_error("cancelled", "Screen generation ended"));
            if (reply.code == 429 || reply.code == 502 || reply.code == 503 || reply.code == 504) {
                retry_after_ms = reply.retry_after_ms;
                return Result<Bytes>::failure(sc_error("generation_unavailable", "Screen generation is unavailable"));
            }
            if (!reply.status.ok()) {
                const auto& code = reply.status.code;
                const bool invalid = code == "resource_limit" || code == "http_url_invalid" ||
                                     code == "http_request_limit" || code == "http_response_too_large";
                const bool unavailable = reply.code == 0 && !invalid;
                return Result<Bytes>::failure(sc_error(unavailable ? "generation_unavailable" : "generation_invalid", "Screen generation request failed"));
            }
            if (reply.code < 200 || reply.code >= 300)
                return Result<Bytes>::failure(sc_error("generation_rejected", "Screen generation request was declined"));
            return decode_screen_ai_reply(reply.body, id, max_source);
        };
        auto generated = send(primary);
        if (!generated.ok && generated.error.code == "generation_unavailable" && allow_fallback) {
            const auto retry_at = std::min(operation->deadline, now_ms() + retry_after_ms);
            while (!operation->cancelled() && now_ms() < retry_at)
                vTaskDelay(std::max<TickType_t>(1, pdMS_TO_TICKS(20)));
            if (!operation->cancelled() && !operation->expired()) generated = send(fallback);
        }
        if (operation->finish_once()) enqueue(ScreenAiGenerationReady{request, sequence, std::move(generated)});
    }, failed)) failed();
#endif
}

void Application::accept_screen_ai_generation(ScreenAiGenerationReady ready) {
    if (!screen_ai_editor_ || !(screen_ai_editor_->generation == ready.request) ||
        !screen_ai_origin_active(screen_ai_editor_->session.target())) return;
    auto& editor = *screen_ai_editor_;
    editor.operation.reset();
    if (!ready.generated.ok) {
        if (renderer_.screen_ai_dialog_visible()) renderer_.cancel_dialog();
        if (editor.session.generation_failed(ready.sequence)) {
            show_screen_ai_failure(ready.generated.error);
        }
        return;
    }
    const auto request = ready.request;
    const auto sequence = ready.sequence;
    const auto limits = runtime_configuration_.limits;
    const auto viewport = runtime_configuration_.viewport;
    const auto* registry = runtime_configuration_.registry;
    const bool compare_shared_base = !editor.arguments.empty() && editor.session.scope() == ScreenAiEditSession::Scope::all_versions;
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + screen_ai_storage_budget_ms);
    editor.operation = operation;
    editor.checking_preview = true;
    auto failed = [this, request, sequence] {
        enqueue(ScreenAiPreviewReady{request, sequence, {}, Result<ScreenEditPreview>::failure(
            sc_error("resource_limit", "Preview storage worker is unavailable"))});
    };
    if (!storage_work(operation, [this, request, sequence, path = editor.path, original = editor.session.original(),
                                   candidate = std::move(ready.generated.value), operation, limits, viewport, registry, compare_shared_base]() mutable {
        ContentEditService content(*files_, limits, registry);
        auto preview = content.preview(path, original, candidate, viewport, *operation, compare_shared_base);
        if (operation->finish_once())
            enqueue(ScreenAiPreviewReady{request, sequence, std::move(candidate), std::move(preview)});
    }, failed)) failed();
}

Result<RenderFrame> Application::render_screen_ai_review(const Bytes& pack,
        const std::map<std::string,std::string>& arguments) {
    auto config = runtime_configuration_;
    config.viewport = active_viewport_;
    const MachineSnapshot disconnected;
    const auto& machine = runtime_context_.machine();
    auto result = render_screen_edit_preview(pack, config, arguments, machine ? *machine : disconnected);
    if (result.ok) {
        if (const auto refused = frame_admission::refusal(result.value))
            return Result<RenderFrame>::failure(sc_error(refused->code, refused->message));
    }
    return result;
}

void Application::accept_screen_ai_preview(ScreenAiPreviewReady ready) {
    if (!screen_ai_editor_ || !(screen_ai_editor_->generation == ready.request) ||
        !screen_ai_origin_active(screen_ai_editor_->session.target())) return;
    auto& editor = *screen_ai_editor_;
    editor.operation.reset();
    if (renderer_.screen_ai_dialog_visible()) renderer_.cancel_dialog();
    if (!ready.preview.ok) {
        if (editor.session.generation_failed(ready.sequence)) {
            show_screen_ai_failure(ready.preview.error);
        }
        return;
    }
    auto rendered = render_screen_ai_review(ready.preview.value.pack, editor.arguments);
    if (!rendered.ok) {
        if (editor.session.generation_failed(ready.sequence)) {
            show_screen_ai_failure(rendered.error);
        }
        return;
    }
    std::optional<RenderFrame> baseline;
    std::map<std::string,ScreenParameter> review_parameters;
    if (!ready.preview.value.baseline_pack.empty()) {
        const auto& pack = ready.preview.value.baseline_pack;
        auto definition = decode_screen_pack(pack.data(), pack.size(), runtime_configuration_.limits);
        if (!definition.ok) {
            if (editor.session.generation_failed(ready.sequence)) show_screen_ai_failure(definition.error);
            return;
        }
        review_parameters = definition.value->parameters;
        auto comparison = render_screen_ai_review(pack, editor.arguments);
        if (!comparison.ok) {
            if (editor.session.generation_failed(ready.sequence)) show_screen_ai_failure(comparison.error);
            return;
        }
        baseline = std::move(comparison.value);
    }
    if (!editor.session.accept_preview(ready.sequence, std::move(ready.candidate))) return;
    editor.preview = std::move(ready.preview.value);
    editor.preview_frame = std::move(rendered.value);
    editor.baseline_frame = std::move(baseline);
    editor.review_parameters = std::move(review_parameters);
    editor.review_arguments = editor.arguments;
    show_screen_ai_review(true);
}

void Application::show_screen_ai_failure(const ScError& error) {
    diagnostic(error, "screen_ai_edit");
    const auto back = [this] {
        if (!screen_ai_editor_) return;
        if (screen_ai_editor_->preview_frame) show_screen_ai_review(true);
        else show_screen_ai_prompt();
    };
    const char* message = "A preview could not be generated or displayed. Your instruction is still available.";
    if (!screen_ai_editor_)
        message = error.code == "edit_stale" ? "The screen source changed. Reopen the screen and try again." :
            "The editor could not open this screen's local source.";
    else if (error.code == "generation_unavailable")
        message = "Screen generation is unavailable. You can try again.";
    else if (error.code == "preview_timeout")
        message = "The preview took too long to check. Your instruction is still available.";
    else if (error.code == "generation_rejected")
        message = "The generation service declined this request.";
    else if (error.code == "screen_edit_policy")
        message = "The generated screen changed behavior outside the permitted edits.";
    const auto shown = renderer_.show_dialog({"screen_ai_failure", message, {{"back", "Back"}}, true, {}},
        [back](std::string, JsonValue) { back(); });
    if (!shown.ok()) back();
}

void Application::show_screen_ai_review(bool candidate) {
    auto& editor = *screen_ai_editor_;
    const bool can_apply = editor.session.can_apply();
    DialogDefinition dialog{"screen_ai_review", candidate ? (can_apply ? "Preview" : "Preview: no changes to save") : "Original",
        {{"compare", candidate ? "Show original" : "Show preview"}, {"refine", "Refine"},
         {"retry", "Try again"}, {"discard", "Discard"}}, true, {}};
    if (can_apply) dialog.choices.insert(dialog.choices.begin(), {"apply", "Apply changes"});
    if (!editor.review_parameters.empty()) dialog.choices.push_back({"parameters", "Preview parameters"});
    auto shown = renderer_.show_screen_edit_review(std::move(dialog), candidate ? editor.preview_frame : editor.baseline_frame,
        [this, candidate](std::string, JsonValue reply) {
            if (!screen_ai_editor_) return;
            const auto choice = dialog_choice(reply);
            if (choice == "apply") save_screen_ai_edit(false);
            else if (choice == "compare") show_screen_ai_review(!candidate);
            else if (choice == "refine") show_screen_ai_prompt();
            else if (choice == "retry") generate_screen_ai_preview(screen_ai_editor_->allow_fallback, true);
            else if (choice == "parameters") show_screen_ai_review_parameters(candidate);
            else screen_ai_editor_.reset();
        });
    if (!shown.ok()) diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::show_screen_ai_review_parameters(bool candidate, std::optional<std::string> name) {
    auto& editor = *screen_ai_editor_;
    DialogDefinition dialog{"screen_ai_review_parameters", name ? "Preview " + *name : "Preview parameters", {}, true, {}};
    if (name) {
        for (const auto& value : editor.review_parameters.at(*name).values)
            dialog.choices.push_back({std::to_string(dialog.choices.size()), value});
    } else {
        for (const auto& [key, parameter] : editor.review_parameters) {
            (void)parameter;
            dialog.choices.push_back({key, key + ": " + editor.review_arguments.at(key)});
        }
    }
    std::vector<std::string> values;
    if (name) values = editor.review_parameters.at(*name).values;
    auto shown = renderer_.show_dialog(std::move(dialog),
        [this, candidate, name = std::move(name), values = std::move(values)](std::string, JsonValue reply) {
            if (!screen_ai_editor_) return;
            auto& active = *screen_ai_editor_;
            const auto choice = dialog_choice(reply);
            if (!name && active.review_parameters.count(choice)) {
                show_screen_ai_review_parameters(candidate, choice);
                return;
            }
            for (std::size_t index = 0; name && index < values.size(); ++index) {
                if (choice != std::to_string(index)) continue;
                auto arguments = active.review_arguments;
                arguments[*name] = values[index];
                auto preview = render_screen_ai_review(active.preview->pack, arguments);
                auto baseline = render_screen_ai_review(active.preview->baseline_pack, arguments);
                if (preview.ok && baseline.ok) {
                    active.review_arguments = std::move(arguments);
                    active.preview_frame = std::move(preview.value);
                    active.baseline_frame = std::move(baseline.value);
                } else {
                    const auto& error = preview.ok ? baseline.error : preview.error;
                    show_screen_ai_failure(error);
                    return;
                }
                break;
            }
            show_screen_ai_review(candidate);
        });
    if (!shown.ok()) diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::save_screen_ai_edit(bool undo) {
    auto& editor = *screen_ai_editor_;
    if (editor.operation || !screen_ai_origin_active(editor.session.target())) return;
    if (!editor.preview || !editor.session.can_apply() || (undo && editor.edit_id.empty())) return;
    const auto request = key();
    if (!request.request_id) return;
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + screen_ai_storage_budget_ms);
    auto shown = renderer_.show_dialog({"screen_ai_saving", undo ? "Undoing screen edit…" : "Saving screen edit…",
        {{"wait", "Please wait"}}, false, {}}, [](std::string, JsonValue) {});
    if (!shown.ok()) { diagnostic(canonical(shown), "screen_ai_edit"); return; }
    editor.operation = operation;
    editor.generation = request;
    if (!undo) editor.edit_id = screen_ai_request_id();
    const auto config = runtime_configuration_;
    auto failed = [this, request, undo] {
        enqueue(ScreenAiSaveReady{request, undo, Status::failure("resource_limit", "Screen edit storage worker is unavailable")});
    };
    if (!storage_work(operation, [this, request, operation, undo, path = editor.path, args = editor.arguments,
        base = editor.session.base(), original = editor.session.original(), candidate = *editor.session.candidate(),
        all = editor.session.scope() == ScreenAiEditSession::Scope::all_versions,
        has_override = editor.has_override, stale_record = editor.stale_record, edit_id = editor.edit_id,
        limits = config.limits, registry = config.registry,
        snapshots = undo ? std::vector<std::pair<ContentPath, Bytes>>() : editor.preview->dependencies]() mutable {
        ContentEditService content(*files_, limits, registry);
        std::vector<ContentWriteExpectation> dependencies;
        for (const auto& [dependency, bytes] : snapshots) dependencies.push_back({dependency, &bytes});
        Status status;
        if (all) {
            status = undo ? content.undo_base(path, edit_id, *operation)
                          : content.publish_base(path, base, candidate, edit_id, std::move(dependencies), *operation);
        } else if (stale_record) {
            status = content.swap_stale_override(path, base, *stale_record, candidate, args, undo, std::move(dependencies), *operation);
        } else if (undo) {
            status = has_override ? content.replace_override(path, base, candidate, original, args, {}, *operation)
                                  : content.undo_created_override(path, base, candidate, args, *operation);
        } else {
            status = has_override ? content.replace_override(path, base, original, candidate, args, std::move(dependencies), *operation)
                                  : content.create_override(path, base, candidate, args, std::move(dependencies), *operation);
        }
        if (operation->finish_once()) enqueue(ScreenAiSaveReady{request, undo, std::move(status)});
    }, failed)) failed();
}

void Application::accept_screen_ai_save(ScreenAiSaveReady ready) {
    if (!screen_ai_editor_ || !(screen_ai_editor_->generation == ready.request)) return;
    auto& editor = *screen_ai_editor_;
    editor.operation.reset();
    if (!ready.status.ok()) {
        if (renderer_.screen_ai_dialog_visible()) renderer_.cancel_dialog();
        diagnostic(canonical(ready.status), "screen_ai_edit");
        const auto back = [this, undo = ready.undo] {
            if (!screen_ai_editor_) return;
            if (undo) show_screen_ai_saved(); else show_screen_ai_review(true);
        };
        const auto message = ready.undo
            ? "The previous screen could not be restored. Check storage and reopen the screen before trying again."
            : "The preview could not be saved. Return to review and check storage or reopen the screen if its source changed.";
        const auto shown = renderer_.show_dialog({"screen_ai_save_failed", message, {{"back", "Back"}}, true, {}},
            [back](std::string, JsonValue) { back(); });
        if (!shown.ok()) back();
        return;
    }
    const auto& origin = editor.session.target();
    editor.reload_undo = ready.undo;
    event(CoreEvent{now_ms(), CoreReloadEditedScreen{origin.session_id, origin.screen_instance_id, ready.request}});
}

void Application::accept_screen_ai_reload(RequestCompleted completion) {
    auto& editor = *screen_ai_editor_;
    const bool undo = *editor.reload_undo;
    editor.reload_undo.reset();
    if (renderer_.screen_ai_dialog_visible()) renderer_.cancel_dialog();
    if (!completion.result.ok) diagnostic(completion.result.error, "screen_ai_edit");
    if (!undo) {
        show_screen_ai_saved(completion.result.ok);
        return;
    }
    screen_ai_editor_.reset();
    if (!completion.result.ok) {
        const auto shown = renderer_.show_dialog({"screen_ai_reload_failed",
            "Undo was saved. Reopen this screen to display the restored version.",
            {{"done", "Done"}}, true, {}}, [](std::string, JsonValue) {});
        if (!shown.ok()) diagnostic(canonical(shown), "screen_ai_edit");
    }
}

void Application::show_screen_ai_saved(bool reloaded) {
    const auto shown = renderer_.show_dialog({reloaded ? "screen_ai_saved" : "screen_ai_reload_failed",
        reloaded ? "Screen edit saved." :
        "Edit saved. Reopen this screen to display the saved version.",
        {{"done", "Done"}, {"undo", "Undo screen edit"}}, true, {}},
        [this](std::string, JsonValue reply) {
            if (!screen_ai_editor_) return;
            if (dialog_choice(reply) == "undo") save_screen_ai_edit(true);
            else screen_ai_editor_.reset();
        });
    if (!shown.ok()) diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::route(CoreEffect effect) {

    std::visit(
        Visitor{
            [this](ReadContent e) {
                ScError refused;
                auto prepared = prepare_read(e.interface_id, e.path, refused);
                if (!prepared) {
                    event(CoreEvent{now_ms(), ContentFailed{e.key, std::move(refused)}});
                    return;
                }
                note_read_requested(e);
                const auto limits = runtime_configuration_.limits;
                auto op = std::make_shared<Operation>(operation_id(e.key), now_ms() + limits.request_timeout_ms);
                const auto registry = runtime_configuration_.registry;
                if (!storage_work(op, [this, e, op, limits, registry, read = std::move(*prepared)] {
                        // Packs first (screen_packs.cpp); the lambda is the YAML route, unchanged.
                        load_screen_content(e, op, [this, e, op, limits, registry, read] {
                        FileInfo info;
                        const bool expired_before_read=op->expired();
                        const auto read_started_us = esp_timer_get_time();
                        auto s = read_interface(read, e.max_bytes, info, op.get());
                        if (s.ok() && e.screen_arguments && files_ && !op->cancelled() && !op->expired()) {
                            if (const auto path = interface_content_path(read.interface_id, read.path)) {
                                ContentEditService editor(*files_, limits, registry);
                                auto effective = editor.read_override(*path, info.document, *e.screen_arguments);
                                if (!effective.ok) s = Status::failure(effective.error.code, effective.error.message);
                                else if (effective.value.source) {
                                    if (effective.value.source->size() > e.max_bytes)
                                        s = Status::failure("content_too_large", "Saved screen override exceeds the current read limit");
                                    else info.document = std::move(*effective.value.source);
                                } else if (effective.value.stale) {
                                    diagnostic(sc_error("screen_override_stale", "A saved edit for this screen version is stale. The base screen is displayed."), "read_content");
                                }
                            }
                        }
                        if(s.code=="timeout")s.message=expired_before_read?"Screen read expired in storage queue":"Screen read expired during I/O";
                        read_durations_.post(e.key, uint64_t(esp_timer_get_time() - read_started_us));
                        if (op->finish_once()) {
                            if (s.ok())
                                enqueue(CoreEvent{now_ms(), ContentLoaded{e.key, e.path, std::move(info.document)}});
                            else
                                enqueue(CoreEvent{now_ms(), ContentFailed{e.key, canonical(s)}});
                        }
                        });
                    }))
                    event(CoreEvent{now_ms(), ContentFailed{e.key, sc_error("resource_limit", "Storage queue full")}});
            },
            [this](OpenScreenAiEditor e) { capture_screen_ai_source(std::move(e)); },
            [this](ScreenEdit e) {
                auto fail=[this,key=e.key](ScError error){enqueue(ScreenEditReady{CoreScreenEditCompleted{key,Result<ScreenEditCommit>::failure(std::move(error))}});};
                if(boot_trial_.active()){fail(sc_error("navigation_busy","Screen customization is unavailable while an interface loads"));return;}
                // Folder interfaces are edited in place (plan Task 1.6); built-in and legacy revision content is read-only.
                const auto target=interface_content_path(e.base_interface_id,e.path);
                if(!target||!files_){fail(sc_error("edit_unavailable","Only interface folders on the SD card or flash can be customized"));return;}
                const auto limits=runtime_configuration_.limits;
                const auto registry=runtime_configuration_.registry;
                auto op=std::make_shared<Operation>(operation_id(e.key),now_ms()+30000);
#if CONFIG_SC_SCREEN_COMPILER_WASM
                // Plan Task 6.5: the customization runs in the screen compiler module on the compile worker (PSRAM
                // stack, one module job at a time); only the file read and the write run on the storage worker, so a
                // running compile that reads sources through the storage worker never waits on this edit.
                if(packs_){
                    auto finish=[this,key=e.key,op](Result<EditOutcome> result,const ScreenEdit& e){
                        if(!op->finish_once())return;
                        if(!result.ok){enqueue(ScreenEditReady{CoreScreenEditCompleted{key,Result<ScreenEditCommit>::failure(std::move(result.error))}});return;}
                        enqueue(ScreenEditReady{CoreScreenEditCompleted{key,Result<ScreenEditCommit>::success(ScreenEditCommit{e.base_interface_id,e.path,std::move(result.value.bytes),result.value.changed})}});
                    };
                    if(!storage_work(op,[this,e,op,target=*target,limits,finish,fail]() mutable {
                        if(op->cancelled()||op->expired()){finish(Result<EditOutcome>::failure(sc_error("cancelled","Screen edit was cancelled before it started")),e);return;}
                        auto original=std::make_shared<Bytes>();
                        if(auto status=files_->read(target,limits.max_asset_bytes,*original);!status.ok()){finish(Result<EditOutcome>::failure(sc_error(status.code,status.message)),e);return;}
                        auto compile_op=std::make_shared<Operation>(OperationId{0xC0,3},UINT64_MAX);
                        if(!compile_worker_.submit(compile_op,[this,e,op,target,limits,finish,fail,original]() mutable {
                            auto transformed=packs_->backend->customize(*original,*original,e.customization,limits);
                            if(!transformed.ok){finish(Result<EditOutcome>::failure(std::move(transformed.error)),e);return;}
                            if(!transformed.value.changed){EditOutcome unchanged;unchanged.bytes=std::move(*original);finish(Result<EditOutcome>::success(std::move(unchanged)),e);return;}
                            auto bytes=std::make_shared<Bytes>(std::move(transformed.value.bytes));
                            if(!storage_work(op,[this,e,op,target,limits,finish,original,bytes]() mutable {
                                // The file must still be the one customized (an edit in between wins).
                                Bytes now;
                                if(auto status=files_->read(target,limits.max_asset_bytes,now);!status.ok()){finish(Result<EditOutcome>::failure(sc_error(status.code,status.message)),e);return;}
                                if(now!=*original){finish(Result<EditOutcome>::failure(sc_error("edit_conflict","The screen changed while it was customized")),e);return;}
                                ContentEditService editor(*files_,limits,runtime_configuration_.registry);
                                finish(editor.replace_source(target,std::move(*bytes),ChangeOrigin::editor,false,*op),e);
                            },[fail]{fail(sc_error("resource_limit","Screen edit storage queue allocation failed"));}))fail(sc_error("resource_limit","Screen edit storage queue is full"));
                        }))fail(sc_error("resource_limit","Screen compiler worker refused the customization"));
                    },[fail]{fail(sc_error("resource_limit","Screen edit storage queue allocation failed"));}))fail(sc_error("resource_limit","Screen edit storage queue is full"));
                    return;
                }
#endif
                if(!storage_work(op,[this,e,op,target=*target,limits,registry]() mutable {
                    ContentEditService editor(*files_,limits,registry);
                    auto result=editor.customize(target,e.customization,*op);
                    if(!op->finish_once())return;
                    if(!result.ok){enqueue(ScreenEditReady{CoreScreenEditCompleted{e.key,Result<ScreenEditCommit>::failure(std::move(result.error))}});return;}
                    enqueue(ScreenEditReady{CoreScreenEditCompleted{e.key,Result<ScreenEditCommit>::success(ScreenEditCommit{e.base_interface_id,e.path,std::move(result.value.bytes),result.value.changed})}});
                },[fail]{fail(sc_error("resource_limit","Screen edit storage queue allocation failed"));}))fail(sc_error("resource_limit","Screen edit storage queue is full"));
            },
            [this](Render e) { frame(std::move(e.shared)); },
            [this](SettingWrite e) { settings_write(e); },
            [this](MachineRequestEffect e) { machine_request(Service::core, e.key, e.intent, {}, &e.origin, e.direct_activation); },
            [this](CorePluginRequest e) { plugin_start(e); },
            [this](SoundRequest e) {
                auto status = audio_.play(
                    e.key, e.asset ? std::optional<AssetReference>{{e.interface_id, *e.asset}} : std::nullopt,
                    e.tone, e.asset ? sound_reader({e.interface_id, *e.asset}) : Audio::Reader{},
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
                if (screen_ai_editor_ && screen_ai_editor_->reload_undo && screen_ai_editor_->generation == e.key) {
                    accept_screen_ai_reload(std::move(e));
                    return;
                }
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
            [this](smoothie_control::Diagnostic e) {
                // Before the attempted interface shows its first screen, a core diagnostic is the entry
                // screen (or its theme) failing to load: the boot attempt fails (plan §3.2).
                if (boot_trial_.active() && !interface_entry_screen_)
                    if (auto ended = boot_trial_.failed()) {
                        boot_attempt_ended(std::move(*ended), e.error);
                        return;
                    }
                diagnostic(e.error, "core");
            }},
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
                                  std::optional<uint32_t> plugin_session, const Origin *source_origin,
                                  bool direct_activation) {
    if (intent.kind == MachineIntent::Kind::move_absolute_xy &&
        (parent != Service::core || !direct_activation || !source_origin ||
         !source_origin->node_id || source_origin->node_id->empty() || source_origin->plugin_id)) {
        auto denied = Result<JsonValue>::failure(
            sc_error("permission_denied", "Absolute move requires an active operator control"));
        if (parent == Service::core)
            event(CoreEvent{now_ms(), CoreMachineCompleted{parent_key, denied, DeliveryState::not_sent}});
        else
            host_response(parent_key, denied, DeliveryState::not_sent);
        return;
    }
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
        if (runtime_) plugin_base_depth_ = runtime_->get_snapshot().stack_depth;
        // Plain-folder interfaces have no file inventory. The loaded interface's package metadata declares its
        // plugins; trust is decided by the SHA-256 of the module bytes actually read (read_plugin), which must
        // match the configured trusted_plugins allowlist. No digest or length is pinned before the read.
        const auto fail = [&](const char *code, const char *message) {
            event(CoreEvent{now_ms(), PluginFinished{effect.key, Result<JsonValue>::failure(sc_error(code, message))}});
        };
        if (metadata_.empty())
            return fail("package_unavailable", "No interface is loaded");
        const auto &revision = metadata_.begin()->first;
        const auto &package = metadata_.begin()->second;
        auto declaration = std::find_if(package.plugins.begin(), package.plugins.end(),
                                        [&](const auto &p) { return p.id == start->plugin_id; });
        if (declaration == package.plugins.end())
            return fail("plugin_undeclared", "Plugin is not declared by the loaded interface");
        auto record = plugin_records_.find(revision + "\n" + start->plugin_id);
        if (record != plugin_records_.end() && record->second.loaded && !record->second.retired) {
            pending_core_plugins_.insert(effect.key);
            event(PluginEvent{now_ms(), PluginRequestEvent{effect.key, effect.request}});
            return;
        }
        if (record != plugin_records_.end() && record->second.pending_start)
            return fail("plugin_busy", "Module is already loading");
        // A retired scope's engine instance was unloaded when its screen was left: drop the dead bookkeeping so
        // repeated starts of the same plugin never reach the retention ceiling.
        for (auto scope = plugin_scopes_.begin(); scope != plugin_scopes_.end();)
            scope = scope->second.retired ? plugin_scopes_.erase(scope) : std::next(scope);
        for (auto rec = plugin_records_.begin(); rec != plugin_records_.end();)
            rec = (rec->second.retired && !rec->second.pending_start) ? plugin_records_.erase(rec) : std::next(rec);
        if (plugin_scopes_.size() >= 64 || plugin_records_.size() >= 64 || load_starts_.size() >= 16)
            return fail("resource_limit", "Retained plugin scope/module ownership ceiling; orderly restart required");
        auto child = key();
        PluginLoad load;
        load.plugin_id = start->plugin_id;
        load.asset = {revision, declaration->wasm_path};
        load.permissions = declaration->permissions;
        load.package_id = package.package_id;
        load.declared_limits = declaration->limits;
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
                                                  PluginRequestEvent{key(), PluginUnload{scope->second.plugin_id}}});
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
                // A guest belongs to the loaded interface; one that finishes loading after another
                // interface replaced it is refused.
                if (!metadata_.count(item.second.revision)) {
                    event(CoreEvent{
                        now_ms(),
                        PluginFinished{start.key, Result<JsonValue>::failure(sc_error(
                                                      "package_unloaded", "Plugin interface is no longer loaded"))}});
                    return;
                }
                PluginCapabilitySnapshot capability;
                capability.active = true;
                capability.revision = 1;
                auto metadata = metadata_.find(item.second.revision);
                if (metadata != metadata_.end())
                    for (const auto &declaration : metadata->second.plugins)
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
                    event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginUnload{item.second.plugin_id}}});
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
    std::string package_id;
    if (const auto metadata = metadata_.find(effect.asset.interface_id); metadata != metadata_.end())
        package_id = metadata->second.package_id;
    ScError refused;
    auto prepared = package_id.empty() ? std::nullopt : prepare_read(effect.asset.interface_id, effect.asset.path, refused);
    if (!prepared) {
        if (package_id.empty())
            refused = sc_error("asset_inventory_missing", "Plugin asset belongs to no loaded interface");
        auto failure = Result<Bytes>::failure(refused);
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
    std::string plugin_id;
    if (loading) {
        auto start = load_starts_.find(effect.key);
        if (start != load_starts_.end())
            if (auto intent = std::get_if<PluginStart>(&start->second.request))
                plugin_id = intent->plugin_id;
    }
    auto op = std::make_shared<Operation>(operation_id(effect.key), now_ms() + 30000);
    // Trust is decided by the digest of the bytes actually read (plan A11): no inventory hash exists.
    auto trust = [this, package_id, plugin_id](const std::string &digest) {
        return !plugin_id.empty() && trusted_plugin(package_id, plugin_id, digest);
    };
    if (!storage_work(op, [this, effect, read = std::move(*prepared), package_id, loading, trust, op] {
            FileInfo inspected;
            auto s = read_interface(read, loading ? effect.max_bytes : CONFIG_SC_ASSET_BYTES, inspected, op.get());
            const bool trusted = s.ok() && loading && trust(inspected.sha256);
            if (loading)
                ESP_LOGW("sc_plugin", "module read %s bytes=%u sha256=%s trusted=%d config_valid=%d cooperative=%d allowlist=%u",
                         s.ok() ? "ok" : "failed", unsigned(inspected.document.size()), inspected.sha256.c_str(), int(trusted),
                         int(configuration_valid_), int(configuration_.allow_cooperative_trusted_plugins),
                         unsigned(configuration_.trusted_plugins.size()));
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
                                                                     {"sha256", inspected.sha256}});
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
                auto s = audio_.play(e.key, e.asset, e.tone, e.asset ? sound_reader(*e.asset) : Audio::Reader{},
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
void Application::recovery_shell(const std::string &text) {
    interface_chooser_visible_ = false;
    renderer_.recovery(text, {{"Choose interface", [this, text] {
                                   interface_chooser(0, {}, 0, [this, text] { recovery_shell(text); });
                               }},
                              {"Retry content recovery",
                               [this] {
                                   if (!stopping_ && !boot_trial_.active())
                                       begin_recovery(true);
                               }},
                              {"Show last error", [this, text] {
                                   const auto entries = diagnostics_.snapshot();
                                   const auto error = std::find_if(entries.rbegin(), entries.rend(), [](const auto &entry) {
                                       return entry.operation == "interface_boot" || entry.operation == "content_recovery" ||
                                              entry.operation == "sd_mount" || entry.operation == "interface_flash";
                                   });
                                   std::string details = "No interface load error was recorded. Check the SD card or interface flash.";
                                   if (error != entries.rend()) {
                                       details = error->operation + ": " + error->code + "\n" + error->detail;
                                   } else if (std::any_of(interfaces_.begin(), interfaces_.end(),
                                                          [](const auto &entry) { return !entry.valid(); })) {
                                       details = "Some interface folders are not usable. Open Choose interface and select an invalid folder for details.";
                                   }
                                   const auto back = [this, text] { recovery_shell(text); };
                                   renderer_.recovery(details, {{"Return to recovery", back}}, back);
                               }}});
}
void Application::interface_chooser(std::size_t selected, const std::string &message, double scroll,
                                    const std::function<void()> &return_to_recovery) {
    if (stopping_ || boot_trial_.active()) return;
    if (interfaces_.empty()) {
        recovery_shell((message.empty() ? std::string() : message + "\n") +
                       "No interface folders found in data/screens/src/ on the SD card or the interface flash.");
        return;
    }
    interface_chooser_visible_ = true;
    paint_arrivals();
    pending_asset_metrics_ = false;
    pending_frame_.reset();
    pending_asset_count_ = 0;
    selected = std::min(selected, interfaces_.size() - 1);
    if (!message.empty()) {
        interface_details(selected, scroll, message, return_to_recovery);
        return;
    }
    std::vector<std::string> labels;
    std::vector<std::string> ids;
    labels.reserve(interfaces_.size());
    ids.reserve(interfaces_.size());
    for (const auto &entry : interfaces_) {
        labels.push_back(entry.valid() ? entry.info.title + " · " + entry.interface_id
                                       : "Invalid: " + entry.interface_id);
        ids.push_back(entry.interface_id);
    }
    renderer_.recovery_list(std::move(labels), [this, ids = std::move(ids), return_to_recovery](std::size_t index, double offset) {
        const auto current = interface_index(ids[index]);
        if (current) interface_details(*current, offset, {}, return_to_recovery);
        else interface_chooser(0, {}, 0, return_to_recovery);
    }, [this, return_to_recovery] {
        interface_chooser_visible_ = false;
        if (return_to_recovery)
            return_to_recovery();
        else if (runtime_ && runtime_->get_snapshot().screen_instance_id)
            event(CoreEvent{now_ms(), MeasurementsChanged{++measure_generation_}});
        else begin_recovery();
    }, selected, scroll);
}

std::optional<std::size_t> Application::interface_index(std::string_view id) const {
    const auto found = std::find_if(interfaces_.begin(), interfaces_.end(), [id](const auto &entry) {
        return entry.interface_id == id;
    });
    if (found == interfaces_.end()) return {};
    return static_cast<std::size_t>(found - interfaces_.begin());
}

void Application::interface_details(std::size_t selected, double scroll, const std::string &message,
                                    const std::function<void()> &return_to_recovery) {
    if (stopping_ || boot_trial_.active()) return;
    if (selected >= interfaces_.size()) {
        interface_chooser(0, {}, 0, return_to_recovery);
        return;
    }
    const auto &entry = interfaces_[selected];
    std::string text = message.empty() ? std::string() : message + "\n";
    text += entry.info.title + "\nFolder: " + entry.interface_id + "\n" + entry.info.description;
    if (!entry.valid()) text += "\nNot usable: " + entry.error.message;
    std::vector<std::pair<std::string, std::function<void()>>> actions;
    if (entry.valid()) {
        actions.emplace_back("Use interface", [this, scroll, id = entry.interface_id, return_to_recovery] {
            const auto retry = [this, scroll, id, return_to_recovery](const std::string &reason) {
                interface_chooser(interface_index(id).value_or(0), reason, scroll, return_to_recovery);
            };
            const auto status = select_interface_owned(key(), id, true, [retry](AdminResult result) {
                if (!result.result.ok) retry(result.result.error.message);
            }, true);
            if (!status.ok()) retry(status.message);
            else renderer_.recovery("Saving the interface choice. The panel will restart after saving.");
        });
    }
    const auto back = [this, scroll, id = entry.interface_id, return_to_recovery] {
        interface_chooser(interface_index(id).value_or(0), {}, scroll, return_to_recovery);
    };
    actions.emplace_back("Back to list", back);
    renderer_.recovery(text, std::move(actions), back);
}
Status Application::select_interface(RequestKey request,const std::string& interface_id,bool authorized,AdminSink sink) {
    return select_interface_owned(request,interface_id,authorized,std::move(sink),false);
}
// Plan §3.2: the choice is saved with a trial record holding the previous choice, then the panel
// restarts. The boot shows the new interface alone (the CrowPanel's PSRAM cannot hold two); if its
// entry screen is not displayed within 10 s the previous choice is restored and the chooser opens.
Status Application::select_interface_owned(RequestKey request,const std::string& interface_id,bool authorized,AdminSink sink,bool) try {
    if (!authorized) return {"permission_denied","Interface selection requires an operator gesture"};
    if (xTaskGetCurrentTaskHandle()!=scheduler_task_)return {"wrong_owner","Interface selection belongs to scheduler task"};
    if(stopping_||!services_ready_||!sink||boot_trial_.active())return {"administration_unavailable","Wait for the interface to finish loading"};
    const auto target=parse_interface_id(interface_id);
    if(!target)return {"interface_unknown","Interface is absent from the catalogue or not usable"};
    const bool known=std::any_of(interfaces_.begin(),interfaces_.end(),[&](const auto& item){return item.valid()&&item.interface_id==interface_id;});
    if(!known)return {"interface_unknown","Interface is absent from the catalogue or not usable"};
    std::string previous;
    if(runtime_)previous=runtime_->get_snapshot().interface_id.value_or("");
    if(!parse_interface_id(previous))previous.clear();
    auto op=std::make_shared<Operation>(operation_id(request),now_ms()+30000);
    if(!storage_work(op,[this,request,interface_id,previous,sink,op,target=*target]{
        // Check the current tree again before writing a pending switch or restarting.
        const auto candidate=InterfaceCatalogue().inspect(*files_,target.first,target.second);
        if(!candidate.valid()){
            if(op->finish_once())enqueue(AdminFinished{sink,{request,"interface_selection",Result<JsonValue>::failure(canonical(candidate.error))}});
            return;
        }
        // Trial record first: a reset between the two writes boots the previous choice and clears it.
        const auto trial=encode_interface_selection(previous);
        auto status=settings_.write(kInterfaceTrialKey,Bytes(trial.begin(),trial.end()));
        const auto chosen=encode_interface_selection(interface_id);
        if(status.ok())status=settings_.write(kInterfaceSelectionKey,Bytes(chosen.begin(),chosen.end()));
        if(status.ok()){
            ESP_LOGW("sc_content","Interface %s saved; restarting to load it",interface_id.c_str());
            vTaskDelay(pdMS_TO_TICKS(400));
            esp_restart();
        }
        if(op->finish_once())enqueue(AdminFinished{sink,{request,"interface_selection",Result<JsonValue>::failure(canonical(status))}});
    },[this,request,sink]{enqueue(AdminFinished{sink,{request,"interface_selection",Result<JsonValue>::failure(sc_error("resource_limit","Interface selection allocation"))}});}))
        return {"resource_limit","Interface selection storage queue"};
    return {};
} catch(const std::bad_alloc&) {AllocationBoundary::failed();return {"resource_limit","Interface selection allocation"};}
  catch(const std::length_error&) {AllocationBoundary::failed();return {"resource_limit","Interface selection length"};}
void Application::begin_recovery(bool retry_storage_mount) {
    if (stopping_ || boot_trial_.active())
        return;
    renderer_.recovery(kS3UsbLocalOnly
        ? "USB-only local mode. Machine access disabled. Loading internal content."
        : "Loading content from the SD card.",{});
    auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 30000);
    if (!storage_work(op, [this, op, retry_storage_mount] {
            CatalogueReady ready;
            if (op->cancelled() || op->expired())
                ready.status = {"cancelled", "Content recovery cancelled or expired"};
            if (ready.status.ok() && retry_storage_mount && store_.state() != StorageState::ready &&
                store_.state() != StorageState::read_only) {
                auto mounted = store_.unmount();
                if (mounted.ok())
                    mounted = store_.mount();
                // The interface flash and the builtin demo still boot without the card.
                if (!mounted.ok())
                    ESP_LOGW("sc_content", "SD remount: %s: %s", mounted.code.c_str(), mounted.message.c_str());
            }
            if (ready.status.ok() && files_)
                ready.status = InterfaceCatalogue().scan(*files_, ready.entries);
            Bytes value;
            std::optional<std::string> stored;
            if (settings_.read(kInterfaceSelectionKey, value).ok())
                stored = decode_interface_selection(std::string(value.begin(), value.end()));
            if (settings_.read(kInterfaceTrialKey, value).ok()) {
                const std::string trial(value.begin(), value.end());
                if (trial.compare(0, 3, "v2:") == 0) {
                    ready.pending_switch = true;
                    ready.previous = trial.substr(3);
                }
            }
            bool builtin = false;
#if defined(SC_EMBEDDED_DEMO)
            builtin = builtin_content_available();
#endif
            ready.candidates = boot_candidates(ready.entries, stored, ready.pending_switch, builtin);
            ESP_LOGI("sc_content", "Interfaces: %u folders, %u candidates, stored %s%s",
                     unsigned(ready.entries.size()), unsigned(ready.candidates.size()),
                     stored ? stored->c_str() : "(none)", ready.pending_switch ? " (new choice on trial)" : "");
            enqueue(std::move(ready));
        }))
        enqueue(CatalogueReady{Status::failure("resource_limit", "Recovery worker queue"), {}, {}});
}
void Application::start_next_interface() {
    if (stopping_)
        return;
    if (boot_candidates_.empty()) {
        recovery_shell("No interface could be loaded.\n"
                       "Check data/screens/src/ on the SD card or interface flash.\n"
                       "Keep existing files, then retry.\n"
                       "For help, see Installing and switching interfaces in the manual.");
        return;
    }
    const auto id = boot_candidates_.front();
    boot_candidates_.erase(boot_candidates_.begin());
#if CONFIG_SC_BOARD_EMULATED
    // QEMU needs well over 10 s to show a first screen (software SHA, serial SD); a 10 s limit would revert every
    // interface switch in emulation. Hardware keeps InterfaceBootTrial::kDisplayTimeoutMs.
    boot_trial_.start({id, boot_pending_switch_, boot_previous_, now_ms(), 600000});
#else
    boot_trial_.start({id, boot_pending_switch_, boot_previous_, now_ms()});
#endif
    std::optional<PackageMetadata> known;
    for (const auto &entry : interfaces_)
        if (entry.valid() && entry.interface_id == id)
            known = entry.metadata;
    std::vector<std::string> available;
    for (const auto &capability : runtime_configuration_.capabilities)
        if (capability.second)
            available.push_back(capability.first);
    auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 30000);
    if (!storage_work(op, [this, id, known, available, op] {
            InterfaceLoaded loaded{id, {}, {}, {}, {}};
            if (known)
                loaded.metadata = *known;
            else {
                // The builtin demo: its package.yaml is embedded with the firmware.
                FileInfo info;
                loaded.status = read_interface({id, "package.yaml"}, 262144, info, op.get());
                if (loaded.status.ok()) {
                    auto decoded = decode_package_metadata(info.document, Limits{});
                    if (decoded.ok)
                        loaded.metadata = std::move(decoded.value);
                    else
                        loaded.status = {decoded.error.code, decoded.error.message};
                }
            }
            for (const auto &required : loaded.metadata.required_capabilities)
                if (loaded.status.ok() && std::find(available.begin(), available.end(), required) == available.end())
                    loaded.status = {"unsupported_capability", "Interface requires capability " + required};
            if (loaded.status.ok()) {
                auto theme = package_theme(id, loaded.metadata.theme, op);
                if (theme.ok)
                    loaded.theme = std::move(theme.value);
                else
                    loaded.status = {theme.error.code, theme.error.message};
            }
            if (op->finish_once())
                enqueue(std::move(loaded));
        }))
        enqueue(InterfaceLoaded{id, Status::failure("resource_limit", "Interface load queue"), {}, {}, {}});
}
void Application::interface_loaded(InterfaceLoaded loaded) {
    const auto *attempt = boot_trial_.current();
    if (stopping_ || !attempt || attempt->interface_id != loaded.interface_id)
        return;
    if (!loaded.status.ok()) {
        if (auto ended = boot_trial_.failed())
            boot_attempt_ended(std::move(*ended), canonical(loaded.status));
        return;
    }
    interface_chooser_visible_ = false;
    ESP_LOGI("sc_content", "Starting interface %s", loaded.interface_id.c_str());
    for (const auto &warning : loaded.metadata.warnings)
        ESP_LOGW("sc_content", "%s: %s", loaded.interface_id.c_str(), warning.c_str());
    // Plugins of the previous candidate stop before the theme and the new entry screen arrive.
    for (auto &scope : plugin_scopes_)
        if (!scope.second.retired)
            event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginUnload{scope.second.plugin_id}}});
    const auto entry_screen = loaded.metadata.entry_screen;
    const auto package_frame = loaded.metadata.frame;
    screen_packs_interface(loaded.interface_id, loaded.metadata.theme, entry_screen);
    metadata_.clear();
    metadata_[loaded.interface_id] = std::move(loaded.metadata);
    runtime_configuration_.theme = loaded.theme;
    renderer_.theme_tokens(loaded.theme);
    event(CoreEvent{now_ms(), ThemeChanged{std::move(loaded.theme)}});
    asset_retry_.clear();
    event(CoreEvent{now_ms(), CoreStart{loaded.interface_id, entry_screen, package_frame}});
}
void Application::boot_attempt_ended(InterfaceBootTrial::Attempt attempt, std::optional<ScError> error) {
    auto erase_trial = [this] {
        Bytes value;
        if (settings_.read(kInterfaceTrialKey, value).ok())
            (void)settings_.erase_if_equal(kInterfaceTrialKey, value);
    };
    if (!error) {
        ESP_LOGI("sc_content", "Interface %s displayed", attempt.interface_id.c_str());
        boot_candidates_.clear();
        recovery_readable_ = true;
        if (attempt.pending_switch) {
            boot_pending_switch_ = false;
            auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 30000);
            storage_work(op, erase_trial);
        }
        return;
    }
    diagnostic(*error, "interface_boot");
    ESP_LOGW("sc_content", "Interface %s failed: %s: %s", attempt.interface_id.c_str(), error->code.c_str(),
             error->message.c_str());
    if (!attempt.pending_switch) {
        start_next_interface();
        return;
    }
    // A newly chosen interface failed its first display: restore the previous choice and let the
    // user choose again (plan §3.2). The next restart boots the restored choice.
    boot_pending_switch_ = false;
    boot_candidates_.clear();
    const auto message = "Interface " + attempt.interface_id + " could not be shown: " + error->message;
    auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 30000);
    const auto request = key();
    if (!storage_work(op, [this, previous = attempt.previous, erase_trial, request, message] {
            Status status;
            if (previous.empty()) {
                Bytes value;
                status = settings_.read(kInterfaceSelectionKey, value);
                if (status.ok())
                    status = settings_.erase_if_equal(kInterfaceSelectionKey, value);
                else if (status.code == "settings_not_found")
                    status = {};
            } else {
                const auto restored = encode_interface_selection(previous);
                status = settings_.write(kInterfaceSelectionKey, Bytes(restored.begin(), restored.end()));
            }
            if (status.ok())
                erase_trial();
            enqueue(AdminFinished{[this, message](AdminResult result) {
                                      interface_chooser(0, message + (result.result.ok
                                          ? "\nThe previous choice is restored."
                                          : "\nRestoring the previous choice failed: " + result.result.error.message));
                                  },
                                  {request, "interface_rollback",
                                   status.ok() ? Result<JsonValue>::success(JsonValue{})
                                               : Result<JsonValue>::failure(canonical(status))}});
        }))
        interface_chooser(0, message + "\nRestoring the previous choice could not be queued.");
}
Result<ThemeTokens> Application::package_theme(const std::string &interface_id, const std::optional<std::string> &theme,
                                               const std::shared_ptr<Operation> &op) {
    ThemeResolutionConfig config;
    config.base = base_theme_;
    config.limits = Limits{};
    config.user_override = configuration_.theme_override;
    std::set<std::string> seen;
    auto path = theme;
    while (path) {
        if (!seen.insert(*path).second || seen.size() > 8)
            return Result<ThemeTokens>::failure(
                sc_error("theme_cycle", "Package theme ancestry exceeds finite acyclic bound"));
        InterfaceRead read{interface_id, *path};
        FileInfo info;
        auto status = read_interface(read, 262144, info, op.get());
        if (!status.ok())
            return Result<ThemeTokens>::failure(canonical(status));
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
bool Application::is_bundled_screen_context(std::string_view path) {
    return path == "shared/gestures-v1/screen-context.yaml" || path == "shared/gestures-v1/machine-status.yaml";
}

std::optional<Application::InterfaceRead> Application::prepare_read(const std::string &interface_id,
                                                                    const std::string &path, ScError &refused) const {
    if (is_bundled_screen_context(path)) return InterfaceRead{kBuiltinInterfaceId, path};
    if (interface_id == kBuiltinInterfaceId || interface_content_path(interface_id, path))
        return InterfaceRead{interface_id, path};
    refused = parse_interface_id(interface_id)
                  ? sc_error("content_path_invalid", "Content path " + path + " is invalid")
                  : sc_error("asset_inventory_missing", "Content belongs to no known interface");
    return std::nullopt;
}
Status Application::read_interface(const InterfaceRead &read, size_t limit, FileInfo &out, const Operation *operation) {
    out = {};
    out.path = read.path;
    if (operation && operation->cancelled())
        return Status::failure("cancelled", "Content read cancelled");
    if (operation && operation->expired())
        return Status::failure("timeout", "Content read expired");
    if (read.interface_id == kBuiltinInterfaceId) {
        auto status = read_builtin_file(read.path, limit, out.document, operation, &out.sha256);
        out.bytes = out.document.size();
        return status;
    }
    if (const auto path = interface_content_path(read.interface_id, read.path)) {
        if (!files_)
            return Status::failure("storage_unavailable", "Content files are unavailable");
        auto status = files_->read(*path, limit, out.document);
        if (!status.ok())
            return status;
        out.bytes = out.document.size();
        out.sha256 = sha256_hex(out.document.data(), out.document.size());
        return {};
    }
    return Status::failure("asset_inventory_missing", "Content path is not part of the interface");
}
Audio::Reader Application::sound_reader(const AssetReference &asset) const {
    ScError refused;
    auto prepared = prepare_read(asset.interface_id, asset.path, refused);
    if (!prepared)
        return {};
    return [this, read = std::move(*prepared)](FileInfo &out, const Operation *operation) {
        return const_cast<Application *>(this)->read_interface(read, 1048576, out, operation);
    };
}
void Application::inspect_asset(AssetReference reference, uint64_t frame_revision) {
    const auto identity = reference.interface_id + "\n" + reference.path;
    const auto admitted = asset_read_frames_.emplace(identity, frame_revision);
    if (!admitted.second) {
        // Storage can outlive many animation/measurement frames. Publishing
        // another identical read per frame exhausts the bounded work queue and
        // turns a transient backlog into a permanently failed icon.
        admitted.first->second = frame_revision;
        return;
    }
    ScError refused;
    auto prepared = prepare_read(reference.interface_id, reference.path, refused);
    if (!prepared) {
        enqueue(AssetReady{reference, {}, {}, Status::failure(refused.code, refused.message), frame_revision});
        return;
    }
    auto op = std::make_shared<Operation>(operation_id(key()), now_ms() + 30000);
    if (!storage_work(op, [this, reference, read = std::move(*prepared), frame_revision, op] {
#if CONFIG_SC_DIAG_ROUND_STORAGE_STACK
            const bool expired_before_read=op->expired();
#endif
#if CONFIG_SC_BOARD_EMULATED
            const auto started_at = now_ms();
#endif
            FileInfo info;
            auto s = read_interface(read, CONFIG_SC_ASSET_BYTES, info, op.get());
            Bytes bytes = std::move(info.document);
#if CONFIG_SC_DIAG_ROUND_STORAGE_STACK
            if(s.code=="timeout")s.message=expired_before_read?"Asset read expired in storage queue":"Asset read expired during I/O";
#endif
#if CONFIG_SC_BOARD_EMULATED
            if (s.code == "cancelled")
                ESP_LOGW("sc_assets", "retired %s: cancelled=%d expired=%d start_before_deadline_ms=%lld",
                         reference.path.c_str(), int(op->cancelled()), int(op->expired()),
                         static_cast<long long>(op->deadline) - static_cast<long long>(started_at));
#endif
            if (op->finish_once())
                enqueue(AssetReady{reference, info.sha256, std::move(bytes), s, frame_revision});
        }))
        enqueue(AssetReady{reference,
                           {},
                           {},
                           Status::failure("resource_limit", "Render asset storage queue"),
                           frame_revision});
}
void Application::present_recovery_catalogue_warning() {
    if(!recovery_catalogue_warning_)return;
    DialogDefinition warning{"sd-catalogue-warning", "Some interface folders need repair.",
                             {{"view", "View interfaces"}, {"dismiss", "Dismiss"}}, false, {}};
    const auto shown = renderer_.show_dialog(std::move(warning), [this](std::string, JsonValue reply) {
        if (dialog_choice(reply) == "view")
            interface_chooser();
    });
    if(shown.ok())recovery_catalogue_warning_.reset();
}
void Application::paint_arrivals() {
    if (pending_asset_repaint_ && pending_frame_ && !interface_chooser_visible_) {
        if (!renderer_.present(pending_frame_).ok()) debug_record("frame_failed", 0, pending_frame_->revision);
    }
    pending_asset_repaint_ = false;
    arriving_assets_.clear();
}
void Application::frame(std::shared_ptr<const RenderFrame> shared) {
    const auto &next = *shared;
    DebugSpan debug_frame("frame");
    const bool restore_chooser = interface_chooser_visible_ && renderer_.alarm_overlay_visible() &&
                                 !frame_admission::alarm_overlay(next);
    if (interface_chooser_visible_ && !frame_admission::alarm_overlay(next) && !restore_chooser) return;
    if (!runtime_) return;
    const auto snapshot = runtime_->get_snapshot();
    if (!frame_admission::current_screen_owner(next, snapshot)) {
        diagnostic(sc_error("stale_render", "Render owner is no longer the visible screen"), "render");
        return;
    }
    // Admitted once here; present() runs again for this frame when its assets arrive and does not repeat the walk.
    if (const auto refused = frame_admission::refusal(next)) {
        debug_record("frame_failed", 0, next.revision);
        diagnostic(sc_error(refused->code, refused->message), "render");
        return;
    }
    if (restore_chooser) {
        const auto status = renderer_.present(std::move(shared));
        if (!status.ok()) diagnostic(sc_error(status.code, status.message), "render");
        return;
    }
    debug_record("frame_scene", next.screen_instance_id.value_or(0), next.revision);
    if (next.screen_instance_id)
        screen_trace_.presented(*next.screen_instance_id, esp_timer_get_time());
    // The previous screen can repaint until the new session commits. Its
    // compiling placeholder also shares the entry path and must not own Back.
    if (!interface_entry_screen_ && entry_start_session_ != snapshot.session_id &&
        snapshot.screen_id && *snapshot.screen_id != "system_compiling") {
        interface_entry_screen_ = snapshot.screen_id;
        entry_start_session_.reset();
    }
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
        const auto key = reference.interface_id + "\n" + reference.path;
        if (unique.insert(key).second && asset_retry_.allowed(key, now_ms()) && !assets_.find(reference))
            missing.push_back(std::move(reference));
    };
    renderer_.interface_id(snapshot.interface_id.value_or(""));
    for (const auto &node : next.nodes) {
        if (node.asset)
            include(*node.asset);
        for (const auto &draw : node.draw)
            if (draw.kind == DrawPrimitive::Kind::image)
                include({snapshot.interface_id.value_or(""), draw.asset});
    }
    pending_asset_repaint_ = false;
    arriving_assets_.clear();
    debug_record("frame_assets", missing.size(), next.revision);
    if (missing.empty()) {
        if (pending_asset_metrics_) event(CoreEvent{now_ms(), MeasurementsChanged{++measure_generation_}});
        pending_asset_metrics_ = false;
        pending_frame_.reset();
        pending_asset_count_ = 0;
        const auto revision = next.revision;
        auto s = renderer_.present(std::move(shared));
        if (!s.ok()) {
            debug_record("frame_failed", 0, revision);
            diagnostic(canonical(s), "render");
        } else present_recovery_catalogue_warning();
        return;
    }
    if (missing.size() > 64) {
        pending_frame_.reset();
        pending_asset_count_ = 0;
        pending_asset_metrics_ = false;
        diagnostic(sc_error("resource_limit", "Frame asset count"), "render");
        renderer_.present(std::move(shared));
        return;
    }
    pending_asset_count_ = missing.size();
    pending_frame_ = std::move(shared);
    // Display the coherent frame with missing-asset fallbacks while loading.
    const auto presented = renderer_.present(pending_frame_);
    if (!presented.ok()) debug_record("frame_failed", 0, pending_frame_->revision);
    else present_recovery_catalogue_warning();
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
            event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginUnload{start->plugin_id}}});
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
    if (!runtime_ || !lifetime_dirty_)
        return;
    lifetime_dirty_ = false;
    auto current = runtime_->get_snapshot();
    // The plugin scene sits above the screen that started it; once it was shown and the stack is back to that
    // depth the plugin is gone: release the engine instance so it can be started again.
    {
        bool active = false;
        for (auto &scope : plugin_scopes_) active = active || !scope.second.retired;
        if (!active) plugin_scene_seen_ = false;
        else if (current.stack_depth > plugin_base_depth_) plugin_scene_seen_ = true;
        else if (plugin_scene_seen_) {
            plugin_scene_seen_ = false;
            for (auto &scope : plugin_scopes_)
                if (!scope.second.retired)
                    event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginUnload{scope.second.plugin_id}}});
        }
    }
    if (screen_ai_editor_) {
        const auto& origin = screen_ai_editor_->session.target();
        if (current.session_id != origin.session_id || current.screen_instance_id != origin.screen_instance_id ||
            current.interface_id != origin.interface_id || current.screen_path != origin.path) {
            if (screen_ai_editor_->operation) screen_ai_editor_->operation->cancel();
            renderer_.cancel_host_text_entry();
            screen_ai_editor_.reset();
            if (renderer_.screen_ai_dialog_visible()) renderer_.cancel_dialog();
        }
    }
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
            if (!op->cancelled()) {
                pump_busy_since_ms_.store(now_ms());
                {
                    // A guest allocation (for example memory.grow) that the heap cannot satisfy is a refusal the
                    // runtime reports to the guest, not a fatal allocation failure of the whole device. Only
                    // allocations made by this worker task are covered; every other task still trips the boundary.
                    platform::OptionalAllocationScope guest_allocations;
                    engine_->pump();
                    if (guest_allocations.failed())
                        ESP_LOGW("sc_guest", "A guest allocation was refused by the heap");
                }
                pump_busy_since_ms_.store(0);
            }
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
    // A guest that never returns cannot be interrupted inside the interpreter (cooperative, trusted): the engine
    // already settled its call as execution_timeout, but the worker stays inside it. Recover by an orderly restart.
    if (const auto busy = pump_busy_since_ms_.load(); busy && now_ms() > busy + 25000) {
        ESP_LOGE("sc_guest", "Guest worker busy for more than 25 s: restarting to recover");
        esp_restart();
    }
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
            ESP_LOGW("sc_diag", "defcache entries=%u src=%u evictions=%llu hits=%llu misses=%llu", unsigned(dc.entries),
                     unsigned(dc.source_bytes),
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
    // Boot trial (plan §3.2): an interface whose entry screen is not displayed within 10 s fails.
    // Only a newly chosen interface is reverted on timeout; an ordinary boot keeps loading a slow interface
    // (load errors still move to the next candidate) and just stops blocking interface changes.
    if(auto ended=boot_trial_.expired(now_ms())){
        if(ended->pending_switch)
            boot_attempt_ended(std::move(*ended),sc_error("interface_display_timeout","Interface entry screen was not displayed within 10 seconds"));
        else {
            ESP_LOGW("sc_content","Interface %s still loading after 10 s; keeping it",ended->interface_id.c_str());
            boot_candidates_.clear();
            recovery_readable_=true;
        }
    }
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
#if CONFIG_SC_WEB_CONSOLE
        if (!web_console_up_ && now_ms() - web_console_checked_ms_ > 2000) {
            web_console_checked_ms_ = now_ms();
            if (network_.status().state == NetworkStatus::State::connected) web_console_up_ = web_console_start();
        }
#endif
        const auto admitted_inputs = inputs_.poll(input_at);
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
            // Event order matches the old fixed cadence: core, machine, plugin.
            if (core_tick_due) {
                last_core_tick_ = at;
                event(CoreEvent{at, Tick{}});
            }
            if (housekeeping_due) {
                last_tick_ = at;
                event(MachineEvent{at, Tick{}});
                event(PluginEvent{at, Tick{}});
            }
        }
        start_pump();
    }
    const auto render_started = esp_timer_get_time();
    if (pending_asset_repaint_) paint_arrivals();
    renderer_.tick();
    // The first frame of the attempted interface reached the display: the boot attempt succeeded.
    if(boot_trial_.active() && !stopping_ && interface_entry_screen_ && !pending_frame_ && renderer_.frame_flushed() && runtime_){
        const auto shown=runtime_->get_snapshot().interface_id;
        if(shown)if(auto ended=boot_trial_.displayed(*shown))boot_attempt_ended(std::move(*ended),std::nullopt);
    }
    max_render_us_ = std::max(max_render_us_, uint64_t(esp_timer_get_time() - render_started));
    if (!stopping_ && services_ready_)
        run_background_work();
    if (!stopping_)
        power_.tick(now_ms());
    if (screen_ai_editor_ && screen_ai_editor_->operation && screen_ai_editor_->operation->expired() &&
        renderer_.screen_ai_dialog_id() == "screen_ai_generating") {
        auto& editor = *screen_ai_editor_;
        editor.operation->cancel();
        editor.operation.reset();
        editor.generation = {};
        editor.session.cancel_generation();
        renderer_.cancel_dialog();
        show_screen_ai_failure(editor.checking_preview
            ? sc_error("preview_timeout", "Screen preview validation timed out")
            : sc_error("generation_unavailable", "Screen generation timed out"));
    }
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
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
// Completion constructs a large event. Keep that frame separate from the
// import operation, which must fit on the bounded update-worker stack.
[[gnu::noinline]] void Application::complete_sd_import(RequestKey operation_key, const AdminSink& sink,
                                                       const Status& status) {
    enqueue(AdminFinished{sink,{operation_key,"sd_import",json_result(status)}});
}
bool Application::submit_sd_import(const ImportWireRequest& request) {
    if (stopping_ || !services_ready_ || debug_maintenance_mode() || !sd_import_worker_) return false;
    if (request.transfer!=sd_import_transfer_) {
        const auto transaction=key();
        if (!transaction.session_id || !transaction.request_id) return false;
        sd_import_key_=transaction;
        sd_import_transfer_=request.transfer;
    }
    const auto operation_key=key();
    if (!operation_key.session_id || !operation_key.request_id) return false;
#if CONFIG_SC_BOARD_EMULATED
    // The host-backed serial VFS fetches directory listings in bounded pages;
    // this diagnostic deadline does not change the physical-board limit.
    constexpr uint64_t import_deadline_ms = 900000;
#else
    constexpr uint64_t import_deadline_ms = 300000;
#endif
    auto operation=std::make_shared<Operation>(operation_id(operation_key),now_ms()+import_deadline_ms);
    AdminSink sink=[this, transfer=request.transfer, sequence=request.sequence](AdminResult result) {
        const auto code=result.result.ok ? std::string("ok") : result.result.error.code;
        if (!sd_import_controller_->complete(transfer,sequence,code))
            (void)sd_import_controller_->complete(transfer,sequence,"internal_error");
    };
    const auto failed=[this, operation_key, operation, sink] {
        if (operation->finish_once())
            enqueue(AdminFinished{sink,{operation_key,"sd_import",Result<JsonValue>::failure(sc_error("resource_limit","allocation"))}});
    };
    return update_worker_.submit(operation,
        [this, request, transaction=sd_import_key_, operation_key, operation, sink] {
            const auto status=sd_import_worker_->apply(request,transaction,operation.get());
            if (status.ok() && request.operation=="publish" && files_) {
                // List the new folder right away; a scan error keeps the previous list.
                std::vector<InterfaceEntry> entries;
                if (InterfaceCatalogue().scan(*files_,entries).ok()) enqueue(InterfacesRescanned{std::move(entries)});
            }
            if (operation->finish_once())
                complete_sd_import(operation_key,sink,status);
        },failed);
}
#endif
Status Application::reserve_admin(RequestKey request) try {
    if (!request.session_id || !request.request_id || request.session_id == host_session_)
        return {"request_key_invalid",
                "Administration requires a nonzero caller session distinct from the reserved host session"};
    if (pending_admin_operations_.count(request))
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
// Event construction is deliberately separate from storage and import work:
// its large temporary event otherwise remains on the worker stack during I/O.
[[gnu::noinline]] void Application::complete_admin_work(RequestKey request, const std::string& operation,
                                                        const AdminSink& sink, const Status& status,
                                                        const std::shared_ptr<Operation>& op) {
    AdminFinished completed{sink, {request, operation, json_result(status)}};
    if (op->finish_once())
        enqueue(std::move(completed));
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
                complete_admin_work(request, operation, sink, status, op);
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
                      [this, authorized](const auto &op) {
                          // Plan Task 6.7: the SD card must hold the compiler the staged image pins (from the card
                          // root's screen-compiler-v<ABI>.wasm when it is not in data/system/ yet).
#if CONFIG_SC_SCREEN_COMPILER_WASM
                          // Runs on the storage worker: SD writes and the module buffers never use this 6 KiB stack.
                          if (authorized) {
                              Status installed = Status::failure("storage_unavailable", "The storage worker is unavailable");
                              (void)storage_worker_.run_sync(op, [&] { installed = install_update_system_files("/", op.get()); });
                              if (!installed.ok()) return installed;
                          }
#endif
                          return firmware_.activate(authorized, op.get());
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
Status Application::navigate(smoothie_control::ContentPath path, AdminSink sink) try {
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
    authorization_.shutdown();
    storage_worker_.cancel_all();
    transport_worker_.cancel_all();
    audio_worker_.cancel_all();
    plugin_worker_.cancel_all();
    update_worker_.cancel_all();
    network_worker_.cancel_all();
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
    stop_screen_packs();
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
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
    // Workers and their completion callbacks have retired above. Release the
    // import sessions before either referenced store/importer can disappear.
    sd_import_controller_.reset();
    sd_import_worker_.reset();
    sd_import_fonts_.reset();
#endif
    folder_import_.reset();
    engine_.reset();
    if (plugins_)
        plugins_->dispose();
    if (machine_)
        machine_->dispose();
    if (runtime_)
        runtime_->dispose();
    plugins_.reset();
    machine_.reset();
    runtime_.reset();
    engine_arena_.reset();
    const auto cancelled = sc_error("cancelled", "Application shut down before administration completion");
    for (auto &pending : admin_core_)
        if (pending.second)
            pending.second({pending.first, "navigation", Result<JsonValue>::failure(cancelled)});
    admin_core_.clear();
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
#if CONFIG_SC_USB_COMPOSITE
    // debug_stop() above already stopped USB; detach the responder before its files go away.
    usb_device_set_mtp(nullptr);
    if (!detach(interface_flash_unmount(store_), "shutdown_interface_flash_retained"))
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
    settings_.shutdown();
    AllocationBoundary::release();
    incoming_.close();
    disposed_ = true;
}
} // namespace smoothie_control::platform
