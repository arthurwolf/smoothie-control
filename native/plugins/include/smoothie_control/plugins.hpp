#pragma once
#include <smoothie_control/contracts.hpp>
#include <atomic>
#include <functional>
#include <string>
namespace smoothie_control {
/** Fixed portable factory. Bind an engine before load. Dispatch is serial and performs no guest calls. */
Result<std::unique_ptr<PluginService>> create_plugin_service(const PluginConfig& config);
struct PluginCapabilitySnapshot {
 std::vector<std::string> declared,host,user,machine;
 bool active=true;U32 revision=0;
};
struct PluginDiagnostics {U32 rejected_admissions=0,late_callbacks=0;std::size_t pending_high_water=0,event_high_water=0,bytes_high_water=0;};
Result<PluginDiagnostics> plugin_diagnostics(PluginService&);
struct PluginHostContext {std::string locale,theme_id;Viewport viewport;};
Result<void> set_plugin_context(PluginService&,U32 session_id,const PluginHostContext&);
/** Platform-owned buffer is immutable/manifest-verified before entering this boundary. */
struct PluginAssetCompletion {
 RequestKey key;Result<Bytes> result;bool integrity_verified=false,trusted=false;
 std::string package_id;enum class Delivery{push,pull};Delivery delivery=Delivery::push;
};
struct WamrOptions {
 // The arena remains alive until the engine and every executing instance have retired.
 void* runtime_arena=nullptr;U32 runtime_arena_bytes=0;
 bool allow_cooperative_trusted=false;
 std::function<void(PluginEvent)> enqueue;
 std::function<std::uint64_t()> now_ms;
 // Optional bounded nonthrowing sink; diagnostics never become requests.
 std::function<void(U32 session_id,U32 level,const std::string& text,U32 dropped)> log;
};
class PluginEngine {
 public:
 virtual ~PluginEngine()=default;
 virtual bool hard_interruption_supported() const noexcept=0;
 /** Execute at most the configured work budget on the dedicated firmware execution task. */
 virtual void pump()=0;
 /** False means execution still owns memory; caller must retain the engine. */
 virtual bool dispose() noexcept=0;
};
/** WAMR 2.4.4 interpreter: Linux host qualified; ESP-IDF/device fit remains unqualified. */
Result<std::shared_ptr<PluginEngine>> bind_wamr_engine(PluginService& service,const WamrOptions& options);
Result<void> set_plugin_capabilities(PluginService& service,U32 session_id,const PluginCapabilitySnapshot& snapshot);
/** Asset completion is queued through service ownership; never call from a guest import. */
Result<std::vector<PluginEffect>> complete_plugin_asset(PluginService& service,const PluginAssetCompletion& completion,std::uint64_t now_ms);
}
