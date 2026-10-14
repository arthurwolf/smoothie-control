#pragma once
#include <sc_platform/renderer.hpp>
#include <sc_platform/input.hpp>
#include <sc_platform/audio.hpp>
#include <sc_platform/transport.hpp>
#include <sc_platform/authorization.hpp>
#include <sc_platform/configuration.hpp>
#include <sc_platform/content_update.hpp>
#include <sc_platform/firmware_update.hpp>
#include <sc_platform/update_trust.hpp>
#include <sc_platform/download.hpp>
#include <smoothie_control/core.hpp>
#include <smoothie_control/machine.hpp>
#include <smoothie_control/plugins.hpp>
#include <set>
#include <type_traits>
namespace smoothie_control::platform {
struct AdminResult {RequestKey key;std::string operation;Result<JsonValue> result;};
using AdminSink=std::function<void(AdminResult)>;
using RetiredMachineOutcomes=std::vector<std::pair<RequestKey,MachineRequestCompleted>>;
class Application {
    struct EditorInput {InputEvent input;std::optional<U32> screen,plugin;};
    struct AdminFinished {AdminSink sink;AdminResult result;};
    struct PluginAssetReady {PluginAssetCompletion completion;};
    struct AssetReady {AssetReference reference;std::string digest;Bytes bytes;Status status;uint64_t frame_revision;};
    struct ImportFinished {RequestKey key;Result<PackageBegin> result;AdminSink sink;};
    struct RecoveryListReady {Status status;std::vector<Selection> records;};
    struct RecoveryReady {RequestKey key;Selection record;Result<PackageManifest> manifest;Bytes bytes;};
    struct ActivationReady {ActivationCompleted completed;Status status;ThemeTokens theme;};
    using Event=std::variant<EditorInput,CoreEvent,MachineEvent,PluginEvent,PackageEvent,PluginAssetReady,AssetReady,ImportFinished,AdminFinished,RecoveryListReady,RecoveryReady,ActivationReady>;
    using Effect=std::variant<CoreEffect,MachineEffect,PluginEffect,PackageEffect>;
    enum class Service {core,machine,plugin,package};
    struct Link {Service parent;RequestKey parent_key,child_key;Origin origin;HostGrantRef grant;bool retired=false;};
    struct PluginRecord {std::string revision,plugin_id;uint32_t session=0;bool loaded=false,retired=false;std::optional<CorePluginRequest> pending_start;};
    struct DialogLink {RequestKey child_key;std::optional<RequestKey> modal_key;std::string dialog_id;};
    Board board_;Diagnostics diagnostics_;RevisionStore store_;Settings settings_;
    Executor storage_worker_,transport_worker_,audio_worker_,plugin_worker_,update_worker_;
    Network network_;AssetCache assets_;Renderer renderer_;Power power_;Inputs inputs_;Audio audio_;FirmwareUpdate firmware_;
    std::unique_ptr<SignedFirmwareTrust> firmware_trust_;
    Authorization authorization_;HostConfiguration configuration_;bool configuration_valid_=false;
    BoundedQueue<Event> incoming_;std::deque<Event> events_;std::deque<Effect> effects_;size_t effect_payload_bytes_=0;
    struct StorageWork {std::shared_ptr<Operation> operation;std::function<void()> call,allocation_failure;};
    std::deque<StorageWork> pending_storage_;
    std::unique_ptr<Runtime> runtime_;std::unique_ptr<MachineService> machine_;
    std::unique_ptr<PluginService> plugins_;std::unique_ptr<PackageCoordinator> packages_;
    std::unique_ptr<Transport> transport_;
    std::shared_ptr<PluginEngine> engine_;
    std::unique_ptr<uint8_t,DmaDelete> engine_arena_;
    std::atomic<bool> pump_pending_{false},queue_failed_{false};
    std::map<RequestKey,Link> machine_links_,core_links_;
    std::map<RequestKey,CorePluginRequest> load_starts_;std::set<RequestKey> pending_core_plugins_;
    std::map<U32,std::vector<std::string>> plugin_grants_;
    struct RetiredOutcome {RequestKey parent_key;MachineRequestCompleted completion;};
    std::vector<RetiredOutcome> retired_outcomes_;
    std::map<uint32_t,PluginRecord> plugin_scopes_;
    std::map<std::string,PluginRecord> plugin_records_;
    std::map<RequestKey,std::string> candidates_;
    std::map<RequestKey,uint64_t> candidate_deadlines_;
    std::map<RequestKey,std::shared_ptr<Operation>> publications_;
    std::optional<RequestKey> committed_publication_,uncertain_publication_;
    uint64_t package_timeout_ms_=30000;
    std::set<RequestKey> pending_admin_operations_;
    std::map<RequestKey,Selection> recovering_;
    std::map<std::string,PackageManifest> manifests_;
    std::map<RequestKey,DialogLink> plugin_dialogs_;
    std::map<RequestKey,Service> sounds_;std::map<RequestKey,AdminSink> admin_activations_,admin_core_;
    std::map<std::string,size_t> revision_pins_;
    std::set<std::string> failed_assets_;
    std::vector<Selection> recovery_candidates_;
    std::optional<RequestKey> recovery_key_,firmware_owner_,platform_dialog_key_;
    std::unique_ptr<ContentImport> importer_;
    struct PendingSettings {RequestKey key;Bytes bytes;AdminSink sink;uint64_t due;};
    std::optional<PendingSettings> pending_settings_;
    uint32_t next_request_=1;static constexpr uint32_t host_session_=0x7ffffffe;
    bool machine_permitted_=false;
    bool stopping_=false,disposed_=false,hardware_ready_=false,services_ready_=false,recovery_readable_=false;
    uint32_t input_generation_=0;
    size_t frozen_remaining_=0;
    uint64_t turns_=0,measure_generation_=0,last_tick_=0,cleanup_retry_at_=0;
    RuntimeSnapshot last_snapshot_;ThemeTokens base_theme_;std::string active_theme_id_;Viewport active_viewport_;
    std::optional<RenderFrame> pending_frame_;
    size_t pending_asset_count_=0;
    TaskHandle_t scheduler_task_=nullptr;
    static size_t event_bytes(const Event&);
    static size_t effect_bytes(const Effect&);
    bool enqueue(Event,bool terminal=true);
    RequestKey key();
    void diagnostic(const ScError&,const char*);
    template<class E> void add_effects(Result<std::vector<E>> result,const char* operation){
        if(!result.ok){diagnostic(result.error,operation);return;}
        for(auto& effect:result.value){
            // Only replaceable visual/telemetry effects are coalesced, and only
            // within the same immutable screen or machine session identity.
            if constexpr(std::is_same_v<E,CoreEffect>){if(auto render=std::get_if<Render>(&effect)){
                for(auto i=effects_.begin();i!=effects_.end();)if(auto core=std::get_if<CoreEffect>(&*i);core&&std::holds_alternative<Render>(*core)&&std::get<Render>(*core).frame.screen_instance_id==render->frame.screen_instance_id){effect_payload_bytes_-=std::min(effect_payload_bytes_,effect_bytes(*i));i=effects_.erase(i);}else ++i;
            }}
            if constexpr(std::is_same_v<E,MachineEffect>){if(auto snapshot=std::get_if<SnapshotChanged>(&effect)){
                for(auto i=effects_.begin();i!=effects_.end();)if(auto machine=std::get_if<MachineEffect>(&*i);machine&&std::holds_alternative<SnapshotChanged>(*machine)&&std::get<SnapshotChanged>(*machine).snapshot.session_id==snapshot->snapshot.session_id){effect_payload_bytes_-=std::min(effect_payload_bytes_,effect_bytes(*i));i=effects_.erase(i);}else ++i;
            }}
            effects_.emplace_back(std::move(effect));effect_payload_bytes_+=effect_bytes(effects_.back());
        }
        // Configured service ceilings bound the journal: at most 128 admitted
        // events, 64 effects per machine/core turn plus package inspection wave.
        // Never throw away effects after a service has committed its state.
        if(effects_.size()>16384||effect_payload_bytes_>1536*1024){queue_failed_.store(true);diagnostic(sc_error("resource_limit","Effect admission invariant exceeded"),operation);}

    }
    template<class E> void event(E data){enqueue(Event{std::move(data)});}
    void dispatch(Event);
    void dispatch_core(CoreEvent,bool from_editor=false,std::optional<U32> screen={},std::optional<U32> plugin={});
    void route(CoreEffect);void route(MachineEffect);void route(PluginEffect);void route(PackageEffect);
    void machine_request(Service,RequestKey,const MachineIntent&,std::optional<uint32_t> plugin_session={},const Origin* source_origin=nullptr);
    void machine_done(const MachineRequestCompleted&);
    void host_response(RequestKey,Result<JsonValue>,std::optional<DeliveryState> state={});
    void plugin_start(const CorePluginRequest&);
    void plugin_completed(const RequestCompleted&);
    void read_plugin(const ReadPluginAsset&);
    bool trusted_plugin(const std::string& package,const std::string& plugin,const std::string& digest)const;
    std::optional<FileRecord> file_record(const AssetReference&)const;
    void frame(RenderFrame);
    void inspect_asset(AssetReference,uint64_t);
    void recover_next();
    void begin_recovery();
    void recovery_shell(const std::string&);
    void adoption_ready(ActivationReady);
    Result<ThemeTokens> package_theme(const std::string&,const PackageManifest&,const std::shared_ptr<Operation>&);
    void activated(const ActivationCompleted&);
    void synchronize_lifetimes();
    void cancel(RequestKey);
    void start_pump();
    bool storage_work(std::shared_ptr<Operation>,std::function<void()>,std::function<void()> allocation_failure={});
    void admit_storage();
    Status admin_work(RequestKey,std::string,AdminSink,std::function<Status(const std::shared_ptr<Operation>&)>);
    Status reserve_admin(RequestKey);
public:
    Application();
    ~Application();
    Status initialize();
    void turn();
    void shutdown();
    // Host administration API, never reachable from guest ABI or screen actions.
    Status begin_content_import(RequestKey,std::string revision,uint64_t bytes,std::string source,bool authorized,AdminSink);
    Status import_chunk(RequestKey,const ContentPath&,uint64_t,Bytes,bool last,AdminSink);
    Status finish_content_import(RequestKey,AdminSink);
    Status download_content(ContentDownload,AdminSink);
    Status save_configuration(RequestKey,Bytes,bool authorized,AdminSink);
    Status provision_network(RequestKey,std::string ssid,std::string password,bool authorized,AdminSink);
    Status begin_firmware_import(RequestKey,FirmwareApproval,std::string provisioned_key,bool authorized,AdminSink);
    Status firmware_chunk(RequestKey,Bytes,AdminSink);
    Status finish_firmware_import(RequestKey,AdminSink);
    Status activate_firmware(RequestKey,bool authorized,AdminSink);
    Status abort_firmware_import(RequestKey control,RequestKey transaction,AdminSink);
    Status navigate(ContentPath,AdminSink);
    // Administration calls and result draining belong to the app_main scheduler
    // task. Callers on other tasks must enqueue their own host command first.
    Result<RetiredMachineOutcomes> take_retired_machine_outcomes();
    Result<JsonValue> resource_snapshot();
    Status abort_content_import(RequestKey control,RequestKey transaction,AdminSink);
    Status safe_reboot_decision(bool authorized);
    Status deep_sleep_decision(bool authorized);
    bool shutdown_requested()const{return stopping_;}
    bool services_initialized()const{return services_ready_;}
};
}
