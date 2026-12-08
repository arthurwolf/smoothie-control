#pragma once
#include <smoothie_control/plugins.hpp>
#include <smoothie_control/plugin_abi.hpp>
#include <deque>
#include <set>
#include <mutex>
#include <limits>
#include <new>
#include <utility>
namespace smoothie_control::plugins {
/** Translate exceptions only on toolchains that enable them; exception-disabled OOM is a platform fault. */
template<class T,class Function> Result<T> guarded_result(Function&& function,bool* exception=nullptr){
#if defined(__cpp_exceptions)
 try{return function();}catch(const std::bad_alloc&){if(exception)*exception=true;return Result<T>::failure(sc_error("resource_exhausted","Native plugin allocation failed"));}catch(...){if(exception)*exception=true;return Result<T>::failure(sc_error("internal_error","Native plugin boundary failed"));}
#else
 return function();
#endif
}
struct Budgets {
 std::size_t module_bytes=524288,memory_pages=32,stack_bytes=32768,json_bytes=plugin_abi::max_json,queue_depth=32,pending_requests=plugin_abi::max_pending,queue_bytes=262144,json_depth=plugin_abi::max_depth,scene_nodes=256,handles=128,asset_bytes=1024,calls_per_turn=8;
 std::uint64_t deadline_ms=1000;
};
Result<Budgets> budgets(const PluginConfig&);
Result<Budgets> intersect_declared_limits(const Budgets&,const std::map<std::string,double>&);
Result<JsonValue> decode_json(const Bytes&,const Budgets&);
Result<Bytes> encode_json(const JsonValue&,const Budgets&);
Result<Bytes> request_bytes(const GuestRequest&,const Budgets&);
bool valid_grants(const PluginCapabilitySnapshot&);
bool valid_capabilities(const std::vector<std::string>&);
Result<GuestRequest> decode_request(const Bytes&,const Budgets&);
Result<JsonValue> asset_result(const Bytes&,double offset,bool text);
std::string delivery_name(DeliveryState);
/** plugin: the plugin ABI rules. system_tool: the audited screen compiler imports and exports (Task 6.2). */
enum class ModuleProfile{plugin,system_tool};
Result<void> inspect_module(const Bytes&,const Budgets&,ModuleProfile profile=ModuleProfile::plugin);
I32 abi_status(const ScError&);
bool utf8(const std::string&);
const JsonValue* field(const JsonValue&,const std::string&);
std::optional<std::string> text(const JsonValue*);
std::optional<double> number(const JsonValue*);
bool fields(const JsonValue&,std::initializer_list<const char*> allowed,std::initializer_list<const char*> required);
Result<void> authorize(const GuestRequest&,const PluginCapabilitySnapshot&);
struct Scope {U32 session_id=0;std::string plugin_id,package_id,interface_id;std::set<std::string> dialogs,used_dialogs;std::uint64_t scene_revision=0;};
struct Route {std::vector<PluginEffect> effects;std::optional<JsonValue> finish;std::optional<std::string> opened_dialog,closed_dialog;bool scene=false;};
Result<Route> route_operation(const GuestRequest&,RequestKey,const Scope&,const Budgets&);
struct EngineLoad {U32 session_id=0;RequestKey key;Bytes bytes;Budgets limits;PluginCapabilitySnapshot grants;bool pull=false,trusted=false;};
struct EngineCall {U32 session_id=0;RequestKey key;std::string method;std::optional<JsonValue> envelope;};
class Engine : public PluginEngine {
 public:
 virtual Result<void> load(EngineLoad)=0;
 virtual Result<void> call(EngineCall)=0;
 virtual void grants(U32,const PluginCapabilitySnapshot&)=0;
 virtual bool terminate(U32)=0;
};
class Service;
Service* owned_service(PluginService&);
Result<std::shared_ptr<Engine>> make_wamr_engine(const WamrOptions&);
Result<void> bind_engine(Service&,std::shared_ptr<Engine>);
Result<void> update_grants(Service&,U32,const PluginCapabilitySnapshot&);
Result<std::vector<PluginEffect>> complete_asset(Service&,const PluginAssetCompletion&,std::uint64_t);
}
