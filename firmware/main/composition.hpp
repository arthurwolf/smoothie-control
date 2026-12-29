#pragma once
#include "sc_platform/sd_shell.hpp"
#include <sc_platform/renderer.hpp>
#include <sc_platform/executor_backlog.hpp>
#include <sc_platform/asset_retry.hpp>
#include <sc_platform/validation_worker_budget.hpp>
#include <sc_platform/input.hpp>
#include <sc_platform/audio.hpp>
#include <sc_platform/transport.hpp>
#include <sc_platform/authorization.hpp>
#include <sc_platform/configuration.hpp>
#include <sc_platform/content_update.hpp>
#include <sc_platform/firmware_update.hpp>
#include <sc_platform/update_trust.hpp>
#include <sc_platform/online.hpp>
#include <sc_platform/settings_store.hpp>
#include <sc_platform/card_settings.hpp>
#include <sc_platform/wifi_startup_retry.hpp>
#include <sc_platform/gesture_preferences.hpp>
#include <sc_platform/preference_targets.hpp>
#include <sc_platform/probe_preference_owner.hpp>
#include <sc_platform/probe_preferences.hpp>
#include <sc_platform/console_input_origins.hpp>
#include <sc_platform/debug.hpp>
#include <sc_platform/import_command_controller.hpp>
#include <sc_platform/import_transfer_session.hpp>
#include <sc_platform/sd_font_files.hpp>
#include <sc_platform/screen_change_trace.hpp>
#include <sc_platform/theme_read_ledger.hpp>
#include <sc_platform/interface_trial.hpp>
#include <sc_platform/interface_catalogue.hpp>
#include <sc_platform/interface_changes.hpp>
#include <sc_platform/content_files.hpp>
#include <sc_platform/screen_edit.hpp>
#include <sc_platform/screen_source.hpp>
#include <sc_platform/background_checker.hpp>
#include <sdkconfig.h>
#if CONFIG_SC_USB_COMPOSITE
#include <sc_platform/mtp_responder.hpp>
#endif
#include <smoothie_control/core.hpp>
#include <smoothie_control/screen_ai_edit.hpp>
#include <smoothie_control/machine.hpp>
#include <smoothie_control/plugins.hpp>
#include <sc_platform/storage.hpp>
#include <algorithm>
#include <atomic>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <variant>
#include <vector>
#include <type_traits>
namespace smoothie_control::platform {
struct AdminResult {RequestKey key;std::string operation;Result<JsonValue> result;};
using AdminSink=std::function<void(AdminResult)>;
using RetiredMachineOutcomes=std::vector<std::pair<RequestKey,MachineRequestCompleted>>;
struct ProbeCardArchive;
class Application {
    struct EditorInput {InputEvent input;std::optional<U32> screen,plugin;};
    struct AdminFinished {AdminSink sink;AdminResult result;};
    struct PluginAssetReady {PluginAssetCompletion completion;};
    struct AssetReady {AssetReference reference;std::string digest;Bytes bytes;Status status;uint64_t frame_revision;uint32_t asset_revision;};
    // Boot: the folder catalogue, the stored choice and the candidates to try (plan §3.2).
    struct CatalogueReady {Status status;std::vector<InterfaceEntry> entries;std::vector<std::string> candidates;bool pending_switch=false;std::string previous;};
    /** The interface folders after an upload published one (the chooser and settings list them). */
    struct InterfacesRescanned {std::vector<InterfaceEntry> entries;};
    // One candidate read and prepared on the storage worker: metadata, resolved theme, entry screen id.
    struct InterfaceLoaded {std::string interface_id;Status status;PackageMetadata metadata;ThemeTokens theme;std::string entry_screen_id;};
    struct ScreenEditReady {CoreScreenEditCompleted completed;};
    struct ScreenAiSourceReady {OpenScreenAiEditor origin;ContentPath path;Result<CapturedScreenEdit> captured;};
    struct ScreenAiGenerationReady {RequestKey request;uint64_t sequence;Result<Bytes> generated;};
    struct ScreenAiPreviewReady {RequestKey request;uint64_t sequence;Bytes candidate;Result<ScreenEditPreview> preview;};
    struct ScreenAiSaveReady {RequestKey request;bool undo;Status status;};
    using Event=std::variant<EditorInput,CoreEvent,MachineEvent,PluginEvent,PluginAssetReady,AssetReady,AdminFinished,CatalogueReady,InterfacesRescanned,InterfaceLoaded,ScreenEditReady,ScreenAiSourceReady,ScreenAiGenerationReady,ScreenAiPreviewReady,ScreenAiSaveReady>;
    class EditorService {
        Application& host_;
        struct ScreenAiEditor {
            ContentPath path;
            std::map<std::string,std::string> arguments;
            bool stale_override;
            bool has_override;
            std::optional<Bytes> stale_record;
            ScreenAiEditSession session;
            std::string draft;
            RequestKey generation{};
            std::shared_ptr<Operation> operation;
            std::optional<ScreenEditPreview> preview;
            std::optional<RenderFrame> preview_frame;
            std::optional<RenderFrame> baseline_frame;
            bool allow_fallback = false;
            std::string edit_id;
            std::optional<bool> reload_undo;
            bool checking_preview = false;
            std::map<std::string,ScreenParameter> review_parameters;
            std::map<std::string,std::string> review_arguments;
        };
        std::optional<ScreenAiEditor> session_;
        bool screen_ai_origin_active(const OpenScreenAiEditor&) const;
        void show_screen_ai_scope();
        void show_screen_ai_prompt();
        void confirm_screen_ai_generation();
        void generate_screen_ai_preview(bool allow_fallback, bool retry = false);
        void show_screen_ai_failure(const ScError&);
        void show_screen_ai_review(bool candidate);
        void show_screen_ai_review_parameters(bool candidate, std::optional<std::string> name = {});
        Result<RenderFrame> render_screen_ai_review(const Bytes& pack, const std::map<std::string,std::string>& arguments);
        void save_screen_ai_edit(bool undo);
        void show_screen_ai_saved(bool reloaded = true);
    public:
        explicit EditorService(Application& host) : host_(host) {}
        EditorService(const EditorService&) = delete;
        EditorService& operator=(const EditorService&) = delete;
        bool active() const { return session_.has_value(); }
        bool awaiting_reload(RequestKey request) const {
            return session_ && session_->reload_undo && session_->generation == request;
        }
        bool reloading(const std::string& interface_id, const std::string& path) const {
            return session_ && session_->reload_undo && session_->session.target().interface_id == interface_id &&
                   session_->session.target().path == path;
        }
        void synchronize(const RuntimeSnapshot&);
        void expire();
        void append_status(std::string&) const;
        void capture_screen_ai_source(OpenScreenAiEditor);
        void accept_screen_ai_source(ScreenAiSourceReady);
        void accept_screen_ai_generation(ScreenAiGenerationReady);
        void accept_screen_ai_preview(ScreenAiPreviewReady);
        void accept_screen_ai_save(ScreenAiSaveReady);
        void accept_screen_ai_reload(RequestCompleted);
    };
    EditorService editor_{*this};
    using Effect=std::variant<CoreEffect,MachineEffect,PluginEffect>;
    enum class Service {core,machine,plugin};
    struct Link {Service parent;RequestKey parent_key,child_key;Origin origin;HostGrantRef grant;bool retired=false;};
    struct PluginRecord {std::string revision,plugin_id;uint32_t session=0;bool loaded=false,retired=false;std::optional<CorePluginRequest> pending_start;};
    struct DialogLink {RequestKey child_key;std::optional<RequestKey> modal_key;std::string dialog_id;};
    Board board_;Diagnostics diagnostics_;Volume store_;Settings settings_;
    // Reads (and later writes) of the SD and interface-flash roots by plain path; created before mount.
    InterfaceChanges interface_changes_;
    std::unique_ptr<ContentFiles> files_;
#if CONFIG_SC_USB_COMPOSITE
    // MTP protocol over files_ (declared after it: destroyed first, unsubscribing from files_).
    std::unique_ptr<MtpResponder> mtp_;
#endif
    Executor storage_worker_,transport_worker_,audio_worker_,plugin_worker_,update_worker_;
    // Compiled screen packs (plan Task 4.6, screen_packs.cpp): screens open from packs, compiled on demand by the
    // sc_compile worker; the background checker and live reload follow file changes. Declared after files_ (destroyed
    // first); compile_worker_ after packs_ (stopped before the services it calls are destroyed).
    struct ScreenPacks {
        CheckedSet checked;
#if CONFIG_SC_SCREEN_COMPILER_WASM
        // Plan Task 6.3: data/system/screen-compiler-v1.wasm in WAMR; created in start_screen_packs().
        std::unique_ptr<WasmCompilerBackend> backend;
#else
        NativeCompilerBackend backend;
#endif
        ScreenCompilerBackend& compiler_backend() {
#if CONFIG_SC_SCREEN_COMPILER_WASM
            return *backend;
#else
            return backend;
#endif
        }
        std::unique_ptr<CompileService> compiler;
        std::unique_ptr<PackLoader> loader;
        std::unique_ptr<BackgroundChecker> checker;
        std::unique_ptr<ScreenSource> source;
        PackReadAhead read_ahead;  // packs of the displayed screen's links (Task 4.7)
        std::optional<ContentFiles::ListenerId> listener;
        std::atomic<bool> polling{false};  // a checker slice is queued on the storage worker
        std::atomic<uint64_t> next_poll_ms{0};  // set by the slice when it ends
        uint64_t next_idle_check_ms = 0;        // scheduler only: next Wasm compiler idle-unload check
        std::atomic<uint64_t> last_compile_ms{0}, max_compile_ms{0};  // console `compile PATH` wall times (Task 6.4)
    };
    std::unique_ptr<ScreenPacks> packs_;
    Executor compile_worker_;
    bool web_console_up_=false;uint64_t web_console_checked_ms_=0;
    Network network_;AssetCache assets_;Renderer renderer_;Power power_;Inputs inputs_;Audio audio_;FirmwareUpdate firmware_;
    std::unique_ptr<SignedFirmwareTrust> firmware_trust_;
    Authorization authorization_;HostConfiguration configuration_;bool configuration_valid_=false;
    HostConfigurationSource configuration_source_=HostConfigurationSource::unavailable;
    // config.yaml settings, Wi-Fi/network worker and the internet/live-data services (host_services.cpp).
    SettingsStore host_settings_;Executor network_worker_;std::unique_ptr<OnlineServices> online_;
    std::string interface_selection_error_, loading_interface_;
    bool settings_available_=false,settings_dirty_=false,settings_publish_pending_=false,network_publish_pending_=true,live_publish_pending_=true;
    bool wifi_preferences_dirty_=false,wifi_preferences_writable_=true,wifi_paused_=false;
    std::string wifi_preferences_error_;
    WifiStartupRetry wifi_startup_;
    struct WifiCompletion { WifiStartupRetry::Attempt attempt; WifiStartupRetry::Result result; std::string error; };
    std::mutex wifi_completion_mutex_;std::optional<WifiCompletion> wifi_completion_;
    std::string wifi_apply_error_;
    uint64_t settings_retry_at_=0,last_host_services_=0;
    uint64_t wifi_preferences_retry_at_=0,wifi_preferences_debounce_until_=0;
    CardSettings card_settings_;
    enum class SaveState { idle, queued, saved, retry, rejected };
    std::atomic<SaveState> card_save_{SaveState::idle}, wifi_save_{SaveState::idle};
    std::atomic<bool> settings_changed_externally_{false};
    struct QueuedEffect {
        Effect value;
        size_t cost;
        template<class E> explicit QueuedEffect(E&& e)
            : value(std::forward<E>(e)), cost(Application::effect_bytes(value)) {}
    };
    BoundedQueue<Event> incoming_;
    std::deque<QueuedEffect> effects_;
    size_t effect_payload_bytes_ = 0;
    ExecutorBacklog pending_storage_{640};
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
    std::unique_ptr<ImportCommandController> sd_import_controller_;
    std::unique_ptr<SdShell> sd_shell_;
    std::unique_ptr<SdFontFileStore> sd_import_fonts_;
    std::unique_ptr<ImportTransferWorker> sd_import_worker_;
    RequestKey sd_import_key_{};
    uint64_t sd_import_transfer_=0;
    bool submit_sd_import(const ImportWireRequest&);
    void complete_sd_import(RequestKey, const AdminSink&, const Status&);
#endif
    RuntimeConfig runtime_configuration_;
    InterfaceRuntimeContext runtime_context_;
    InterfaceBootTrial boot_trial_;
    std::vector<std::string> boot_candidates_;
    bool boot_pending_switch_=false;
    std::string boot_previous_;
    void start_next_interface();
    void interface_loaded(InterfaceLoaded);
    void boot_attempt_ended(InterfaceBootTrial::Attempt,std::optional<ScError>);
    std::unique_ptr<Runtime> runtime_;std::unique_ptr<MachineService> machine_;
    std::unique_ptr<PluginService> plugins_;
    std::unique_ptr<Transport> transport_;
    std::shared_ptr<PluginEngine> engine_;
    std::unique_ptr<uint8_t,DmaDelete> engine_arena_;
    std::atomic<bool> pump_pending_{false},queue_failed_{false};
    std::atomic<uint64_t> pump_busy_since_ms_{0};
    std::map<RequestKey,Link> machine_links_,core_links_;
    std::map<RequestKey,CorePluginRequest> load_starts_;std::set<RequestKey> pending_core_plugins_;
    std::map<U32,std::vector<std::string>> plugin_grants_;
    struct RetiredOutcome {RequestKey parent_key;MachineRequestCompleted completion;};
    std::vector<RetiredOutcome> retired_outcomes_;
    bool plugin_scene_seen_=false;size_t plugin_base_depth_=0;
    std::map<uint32_t,PluginRecord> plugin_scopes_;
    std::map<std::string,PluginRecord> plugin_records_;
    std::set<RequestKey> pending_admin_operations_;
    // Folder and builtin interfaces: package.yaml metadata by interface_id ("sd:cnc", "builtin:demo").
    std::map<std::string,PackageMetadata> metadata_;
    std::map<RequestKey,DialogLink> plugin_dialogs_;
    std::map<RequestKey,Service> sounds_;std::map<RequestKey,AdminSink> admin_core_;
    AssetRetry asset_retry_;
    uint32_t asset_revision_ = 0, preference_revision_ = 0;
    void refresh_assets(bool opening);
    std::vector<InterfaceEntry> interfaces_;  // every scanned folder, invalid ones with their error
    std::optional<Status> recovery_catalogue_warning_;
    void present_recovery_catalogue_warning();
    std::optional<RequestKey> firmware_owner_,platform_dialog_key_;
    std::unique_ptr<FolderImport> folder_import_;
    struct PendingSettings {RequestKey key;Bytes bytes;AdminSink sink;uint64_t due;};
    std::optional<PendingSettings> pending_settings_;
    uint32_t next_request_=1;static constexpr uint32_t host_session_=0x7ffffffe;
    bool machine_permitted_=false;
    bool stopping_=false,disposed_=false,hardware_ready_=false,services_ready_=false,recovery_readable_=false;
    bool sdk_image_valid_at_boot_=false;
    uint32_t input_generation_=0;
    size_t frozen_remaining_=0;
    uint64_t turns_=0,measure_generation_=0,last_tick_=0,last_core_tick_=0,cleanup_retry_at_=0;
    // Set whenever the core ran an event; lifetimes only change then, so synchronize_lifetimes() skips idle turns.
    bool lifetime_dirty_=true;
    uint64_t last_input_poll_=0,last_input_health_=0,max_input_poll_gap_=0;
    uint64_t max_event_us_=0,max_effect_us_=0,max_lifetime_us_=0,max_input_us_=0,max_render_us_=0;
    ControlScheme control_scheme_=ControlScheme::none;
    std::optional<GestureConfiguration> gesture_configuration_;
    std::unique_ptr<GesturePreferenceEditor> gesture_editor_;
    std::unique_ptr<GesturePreferenceSave> gesture_save_;
    std::string gesture_settings_status_="Gesture preferences unavailable";
    bool gesture_testing_=false;
    std::optional<RecognizedPress> gesture_test_result_;
    std::optional<U32> gesture_test_screen_;
    FavoriteConfiguration favorite_configuration_;
    std::unique_ptr<FavoritePreferenceEditor> favorite_editor_;
    std::unique_ptr<FavoritePreferenceSave> favorite_save_;
    std::string favorite_settings_status_="Favorite preferences unavailable";
    ProbePreferenceOwner probe_preference_owner_;
    struct ArchiveState {
        std::shared_ptr<ProbeCardArchive> document;
        std::string owner,identity,report,warning;
        std::vector<ProbeRecord> rows;
        JsonValue visible=JsonValue::Array{};
        U32 session=0,run=0;
        uint64_t generation=0,timestamp=0;
        bool active=false,pending=false,busy=false;
    } archive_;
    uint64_t archive_generation_=0;
    void archive_observe(const MachineSnapshot&);
    void archive_turn(uint64_t);
    ProbePreferences probe_settings_;
    std::string probe_settings_identity_;
    void probe_settings_select(const MachineSnapshot&);
    void probe_settings_turn(uint64_t);
    Status probe_settings_write(const SettingWrite&);
    // Workers decode four documents at a time. The scheduler alone merges
    // validated choices after checking the active interface.
    PreferenceTargetCatalogue preference_targets_;
    std::string preference_targets_revision_,preference_targets_status_="Open an editor to load destinations";
    size_t preference_targets_index_=0;
    std::optional<std::vector<std::string>> preference_target_paths_;  // YAML documents of the interface
    bool preference_targets_busy_=false,preference_targets_complete_=false;
    RuntimeSnapshot last_snapshot_;ThemeTokens base_theme_;std::string active_theme_id_;Viewport active_viewport_;
    std::shared_ptr<const RenderFrame> pending_frame_;
    size_t pending_asset_count_=0;
    bool pending_asset_repaint_=false, pending_asset_metrics_=false;
    std::vector<std::shared_ptr<AssetCache::Entry>> arriving_assets_;
    void paint_arrivals();
    // One storage operation per pinned asset; repeated frames share its read.
    std::map<std::string,uint64_t> asset_read_frames_;
    TaskHandle_t scheduler_task_=nullptr;
    static size_t event_bytes(const Event&);
    static size_t effect_bytes(const Effect&);
    bool enqueue(Event,bool terminal=true);
    RequestKey key();
    void diagnostic(const ScError&,const char*);
    BootHealth boot_health() const;
    template<class E, class Payload, class Matches>
    void remove_replaced(Matches matches) {
        for (auto it = effects_.begin(); it != effects_.end();) {
            auto* service = std::get_if<E>(&it->value);
            auto* payload = service ? std::get_if<Payload>(service) : nullptr;
            if (payload && matches(*payload)) {
                effect_payload_bytes_ -= it->cost;
                it = effects_.erase(it);
            } else ++it;
        }
    }
    template<class E> void add_effects(Result<std::vector<E>> result,const char* operation){
        if(!result.ok){diagnostic(result.error,operation);return;}
        for(auto& effect:result.value){
            // Coalesce only replaceable visuals and telemetry from the same
            // immutable screen or machine session. Preserve every other effect.
            if constexpr (std::is_same_v<E, CoreEffect>) {
                if (auto* render = std::get_if<Render>(&effect))
                    remove_replaced<CoreEffect, Render>([&](const Render& previous) {
                        return previous.frame().screen_instance_id == render->frame().screen_instance_id;
                    });
            }
            if constexpr (std::is_same_v<E, MachineEffect>) {
                if (auto* snapshot = std::get_if<SnapshotChanged>(&effect))
                    remove_replaced<MachineEffect, SnapshotChanged>([&](const SnapshotChanged& previous) {
                        return previous.snapshot.session_id == snapshot->snapshot.session_id;
                    });
            }
            effects_.emplace_back(std::move(effect));
            effect_payload_bytes_ += effects_.back().cost;
        }
        // Configured service ceilings bound the journal: at most 128 admitted
        // events, 64 effects per machine/core turn plus package inspection wave.
        // Never throw away effects after a service has committed its state.
        if(effects_.size()>16384||effect_payload_bytes_>1536*1024){queue_failed_.store(true);diagnostic(sc_error("resource_limit","Effect admission invariant exceeded"),operation);}

    }
    template<class E> void event(E data){enqueue(Event{std::move(data)});}
    void dispatch(Event);
    void settings_boot(const std::string& nvs_ssid,const std::string& nvs_password);
    void settings_write(const SettingWrite&);
    JsonValue gesture_settings_view() const;
    Status gesture_settings_write(const SettingWrite&);
    void gesture_settings_turn(uint64_t now);
    JsonValue favorite_settings_view() const;
    Status favorite_settings_write(const SettingWrite&);
    void favorite_settings_turn(uint64_t now);
    void preference_targets_turn(uint64_t now);
    void preference_targets_view(JsonValue::Object&) const;
    Status validate_preference_target(const GestureAction&) const;
    Status apply_gesture_preferences(const GestureConfiguration&);
    void settings_apply(const std::string& key,bool boot=false);
    bool publish_root(const char* root,JsonValue value,std::vector<SettingRejection> rejected={});
    void host_services_turn(uint64_t now);
    void persist_settings();
    // Firmware staged from the SD card over the debug console (sd_firmware.cpp).
    std::string sd_ota_command(const std::vector<std::string> &args);
    void sd_ota_status(const std::string &text);
    std::mutex sd_ota_mutex_;std::string sd_ota_status_="idle";std::atomic<bool> sd_ota_running_{false};std::unique_ptr<FirmwareTrust> sd_ota_trust_;
    void persist_wifi_preferences();
    void apply_wifi();
    void dispatch_core(CoreEvent,bool from_editor=false,std::optional<U32> screen={},std::optional<U32> plugin={});
    void route(CoreEffect);void route(MachineEffect);void route(PluginEffect);
    void machine_request(Service,RequestKey,const MachineIntent&,std::optional<uint32_t> plugin_session={},const Origin* source_origin=nullptr,bool direct_activation=false);
    void machine_done(const MachineRequestCompleted&);
    void host_response(RequestKey,Result<JsonValue>,std::optional<DeliveryState> state={});
    void plugin_start(const CorePluginRequest&);
    void plugin_completed(const RequestCompleted&);
    void read_plugin(const ReadPluginAsset&);
    bool trusted_plugin(const std::string& package,const std::string& plugin,const std::string& digest)const;
    // Reads of interface files by plain path (plan Task 1.5). prepare_read runs on the scheduler and
    // refuses invalid paths. On the worker, read_document handles plain data.
    // read_interface adds metadata for consumers that need a verified digest.
    struct InterfaceRead {std::string interface_id,path;};
    static bool is_bundled_screen_context(std::string_view path);
    std::optional<InterfaceRead> prepare_read(const std::string& interface_id,const std::string& path,ScError& refused)const;
    Status read_document(const InterfaceRead&, size_t limit, Bytes& out, const Operation*, std::string* digest = nullptr) const;
    Status read_interface(const InterfaceRead&, size_t limit, FileInfo& out, const Operation*) const;
    Audio::Reader sound_reader(const AssetReference&)const;
    void frame(std::shared_ptr<const RenderFrame>);
    void inspect_asset(AssetReference,uint64_t);
    void begin_recovery(bool retry_storage_mount=false);
    void recovery_shell(const std::string&);
    void interface_chooser(std::size_t selected = 0, const std::string &message = {}, double scroll = 0,
                           const std::function<void()> &return_to_recovery = {});
    void interface_details(std::size_t selected, double scroll, const std::string &message,
                           const std::function<void()> &return_to_recovery);
    std::optional<std::size_t> interface_index(std::string_view id) const;
    Status select_interface_owned(RequestKey,const std::string&,bool authorized,AdminSink,bool internal);
    bool interface_chooser_visible_=false;
    std::optional<std::string> interface_entry_screen_;
    std::optional<U32> entry_start_session_;
    // Resolves a theme ancestry by path within the interface.
    Result<ThemeTokens> package_theme(const std::string& interface_id,const std::optional<std::string>& theme,
                                      const std::shared_ptr<Operation>&);
    void synchronize_lifetimes();
    uint64_t core_tick_due_at() const;
    void cancel(RequestKey);
    void start_pump();
    bool storage_work(std::shared_ptr<Operation>,std::function<void()>,std::function<void()> allocation_failure={});
    void admit_storage();
    void complete_admin_work(RequestKey,const std::string&,const AdminSink&,const Status&,const std::shared_ptr<Operation>&);
    Status admin_work(RequestKey,std::string,AdminSink,std::function<Status(const std::shared_ptr<Operation>&)>);
    Status reserve_admin(RequestKey);
    // ---- Content-read bookkeeping (content_background.cpp) ----
    // The rule for which loaded documents are decoded as themes and the per-screen-change latency trace.
    ThemeReadLedger theme_reads_;
    ReadDurations read_durations_;
    ConsoleInputOrigins input_origins_;
    ScreenChangeTrace screen_trace_{[](const char* stage,uint64_t duration_us,uint64_t request_id){debug_record(stage,duration_us,request_id);}};
    void run_background_work();
    // ---- Compiled screen packs (screen_packs.cpp) ----
    void start_screen_packs();
    void stop_screen_packs();
    void screen_packs_interface(const std::string& interface_id, const std::optional<std::string>& theme,
                                const std::string& entry_screen);
    /** Runs on the storage worker: the read through ScreenSource (`legacy` is the YAML route). */
    void load_screen_content(const ReadContent& read, const std::shared_ptr<Operation>& operation, std::function<void()> legacy);
    void screen_packs_turn(uint64_t now);
    /** Console `storage status`, `compile PATH`, `checked clear`; empty when `args` is none of them. */
    std::string screen_packs_command(const std::vector<std::string>& args);
    std::string compiler_status_fields() const;
    Status install_update_system_files(const std::string& image_path, const Operation* operation);
    /** "Recheck all screens": forgets the checked set and starts a deep rotation. */
    Status recheck_all_screens();
    /** Tags the content reads among `effects` as caused by console input `input_request_id` (see screen_change_trace.hpp). */
    void attribute_reads_to_input(const std::vector<CoreEffect>& effects, uint64_t input_request_id);
    void note_read_requested(const ReadContent&);
    void note_content_dispatched(const CoreEvent&,const Result<std::vector<CoreEffect>>&,uint64_t started_us);
    JsonValue background_snapshot()const;
public:
    Application();
    ~Application();
    Status initialize();
    void turn();
    /** Sleeps until a task or interrupt notifies the scheduler, or until the next input, tick or deadline is due. */
    void wait_for_work();
    void shutdown();
    // Host administration API, never reachable from guest ABI or screen actions.
    Status select_interface(RequestKey,const std::string& family,bool authorized,AdminSink);
    Status save_configuration(RequestKey,Bytes,bool authorized,AdminSink);
    Status provision_network(RequestKey,std::string ssid,std::string password,bool authorized,AdminSink);
    Status begin_firmware_import(RequestKey,FirmwareApproval,std::string provisioned_key,bool authorized,AdminSink);
    Status firmware_chunk(RequestKey,Bytes,AdminSink);
    Status finish_firmware_import(RequestKey,AdminSink);
    Status activate_firmware(RequestKey,bool authorized,AdminSink);
    Status abort_firmware_import(RequestKey control,RequestKey transaction,AdminSink);
    Status navigate(smoothie_control::ContentPath,AdminSink);
    // Administration calls and result draining belong to the app_main scheduler
    // task. Callers on other tasks must enqueue their own host command first.
    Result<RetiredMachineOutcomes> take_retired_machine_outcomes();
    Result<JsonValue> resource_snapshot();
    Status safe_reboot_decision(bool authorized);
    Status deep_sleep_decision(bool authorized);
    bool shutdown_requested()const{return stopping_;}
    bool services_initialized()const{return services_ready_;}
};
}
