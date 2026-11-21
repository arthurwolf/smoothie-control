#include "wamr_internal.hpp"
#include <smoothie_control/plugin_abi.hpp>
#include <algorithm>
namespace smoothie_control::plugins {
namespace {std::mutex runtime_mutex;bool runtime_owned=false;}
WamrInstance::~WamrInstance(){
 // A shared execution owner keeps this destructor unreachable while a call runs.
 if(environment)wasm_runtime_destroy_exec_env(environment);
 if(instance){wasm_runtime_set_custom_data(instance,nullptr);wasm_runtime_deinstantiate(instance);}
 if(module)wasm_runtime_unload(module);
}
class WamrEngine final:public Engine,public std::enable_shared_from_this<WamrEngine>{
 struct Work{std::optional<EngineLoad> load;std::optional<EngineCall> call;};
 WamrOptions options_;std::mutex mutex_;std::map<U32,std::shared_ptr<WamrInstance>> instances_;std::deque<Work> work_;U32 retired_through_=0;std::optional<std::pair<U32,PluginCapabilitySnapshot>> latest_grants_;std::optional<RequestKey> executing_key_;
 bool disposed_=false,owns_runtime_=false;std::atomic<bool> pumping_{false};
 public:
 explicit WamrEngine(WamrOptions options):options_(std::move(options)){}
 ~WamrEngine() override{dispose();if(owns_runtime_){std::lock_guard<std::mutex> lock(runtime_mutex);wasm_runtime_destroy();runtime_owned=false;}}
 Result<void> initialize(){
  if(!options_.runtime_arena||options_.runtime_arena_bytes<65536||!options_.enqueue||!options_.now_ms)return Result<void>::failure(sc_error("invalid_config","WAMR requires admitted arena and FIFO callbacks"));
  std::lock_guard<std::mutex> lock(runtime_mutex);if(runtime_owned)return Result<void>::failure(sc_error("unavailable","WAMR global runtime already owned"));
  RuntimeInitArgs args{};args.mem_alloc_type=Alloc_With_Pool;args.mem_alloc_option.pool.heap_buf=options_.runtime_arena;args.mem_alloc_option.pool.heap_size=options_.runtime_arena_bytes;args.running_mode=Mode_Interp;
  args.native_module_name=plugin_abi::import_module;args.native_symbols=native_symbols();args.n_native_symbols=native_symbol_count();
  if(!wasm_runtime_full_init(&args))return Result<void>::failure(sc_error("resource_exhausted","WAMR runtime arena admission failed"));
  runtime_owned=true;
  owns_runtime_=true;
  return Result<void>::success();
 }
 bool hard_interruption_supported()const noexcept override{return false;}
 Result<void> load(EngineLoad input)override{
  if(!input.trusted||!options_.allow_cooperative_trusted)return Result<void>::failure(sc_error("containment_unavailable","Explicit trusted cooperative-only policy required"));
  auto inspected=inspect_module(input.bytes,input.limits);if(!inspected.ok)return inspected;
  std::lock_guard<std::mutex> lock(mutex_);if(disposed_||!instances_.empty()||!work_.empty())return Result<void>::failure(sc_error("invalid_state","Native engine active/disposed"));work_.push_back({std::move(input),{}});return Result<void>::success();
 }
 Result<void> call(EngineCall input)override{
  std::lock_guard<std::mutex> lock(mutex_);if(disposed_)return Result<void>::failure(sc_error("disposed","WAMR engine disposed"));auto found=instances_.find(input.session_id);if(found==instances_.end()||found->second->stop_requested)return Result<void>::failure(sc_error("retired_session","WAMR instance retired"));if(work_.size()>=found->second->limits.queue_depth)return Result<void>::failure(sc_error("resource_exhausted","WAMR work queue"));work_.push_back({{},std::move(input)});return Result<void>::success();
 }
 void grants(U32 id,const PluginCapabilitySnapshot& grants)override{
  std::shared_ptr<WamrInstance> i;{std::lock_guard<std::mutex> lock(mutex_);latest_grants_=std::make_pair(id,grants);for(auto& work:work_)if(work.load&&work.load->session_id==id)work.load->grants=grants;auto found=instances_.find(id);if(found==instances_.end())return;i=found->second;}
  std::lock_guard<std::mutex> lock(i->mutex);if(grants.revision>i->capabilities.revision||(grants.revision==i->capabilities.revision&&!grants.active))i->capabilities=grants;
 }
 bool terminate(U32 id)override{
  std::lock_guard<std::mutex> lock(mutex_);retired_through_=std::max(retired_through_,id);work_.erase(std::remove_if(work_.begin(),work_.end(),[&](const Work& w){return w.load?w.load->session_id==id:w.call->session_id==id;}),work_.end());auto found=instances_.find(id);if(found==instances_.end())return true;found->second->stop_requested=true;if(found->second->executing)return false;instances_.erase(found);return true;
 }
 bool dispose()noexcept override{
  std::lock_guard<std::mutex> lock(mutex_);disposed_=true;work_.clear();bool released=true;
  for(auto it=instances_.begin();it!=instances_.end();){it->second->stop_requested=true;if(it->second->executing){released=false;++it;}else it=instances_.erase(it);}return released;
 }
 void pump()override{
  auto outcome=guarded_result<void>([&]{pump_owned();return Result<void>::success();});
  if(outcome.ok)return;
  auto key=executing_key_;executing_key_.reset();dispose();
  // A violated callback contract cannot unwind across the public pump boundary; the platform also owns deadlines.
  if(key)(void)guarded_result<void>([&]{options_.enqueue({options_.now_ms(),PluginExecutionTrapped{*key,outcome.error}});return Result<void>::success();});
 }
 void pump_owned(){
  auto execution_owner=shared_from_this();if(pumping_.exchange(true))return;struct Guard{std::atomic<bool>& active;~Guard(){active=false;}}guard{pumping_};
  // No engine or service lock is held across guest execution.
  std::size_t count=0,budget=8;
  for(;;){Work work;{std::lock_guard<std::mutex> lock(mutex_);if(disposed_||work_.empty()||count>=budget)return;work=std::move(work_.front());work_.pop_front();}++count;executing_key_=work.load?work.load->key:work.call->key;
   if(work.load){budget=std::min(budget,work.load->limits.calls_per_turn);load_now(std::move(*work.load));}else { {std::lock_guard<std::mutex> lock(mutex_);auto found=instances_.find(work.call->session_id);if(found!=instances_.end())budget=std::min(budget,found->second->limits.calls_per_turn);}execute(std::move(*work.call));}executing_key_.reset();
  }
 }
 private:
 void completion(RequestKey key,Result<JsonValue> result){options_.enqueue({options_.now_ms(),PluginExecutionFinished{key,std::move(result)}});}
 std::string safe_diagnostic(const char* diagnostic){std::string input=diagnostic?std::string(diagnostic).substr(0,512):std::string(),output;for(std::size_t n=0;n<input.size();){if(n+2<input.size()&&input[n]=='0'&&(input[n+1]=='x'||input[n+1]=='X')){auto end=n+2;while(end<input.size()&&((input[end]>='0'&&input[end]<='9')||(input[end]>='a'&&input[end]<='f')||(input[end]>='A'&&input[end]<='F')))++end;if(end>n+2){output+="[address]";n=end;continue;}}output+=input[n++];}return output.substr(0,512);}
 ScError trap(const std::shared_ptr<WamrInstance>& i,const char* fallback){auto diagnostic=wasm_runtime_get_exception(i->instance);ScError e=sc_error("guest_trap",fallback);if(diagnostic)e.details["engine_diagnostic"]=safe_diagnostic(diagnostic);return e;}
 bool invoke(const std::shared_ptr<WamrInstance>& i,const char* name,U32 argc,U32* cells){auto function=wasm_runtime_lookup_function(i->instance,name);return function&&wasm_runtime_call_wasm(i->environment,function,argc,cells);}
 void load_now(EngineLoad input){
  auto i=std::make_shared<WamrInstance>();i->session_id=input.session_id;i->limits=input.limits;i->capabilities=input.grants;i->pull=input.pull;i->options=options_;i->module_bytes=std::move(input.bytes);i->executing=true;struct ExecutionGuard{std::shared_ptr<WamrInstance> value;~ExecutionGuard(){value->accept_imports=false;value->executing=false;}}execution_guard{i};
  {std::lock_guard<std::mutex> lock(mutex_);if(disposed_||i->session_id<=retired_through_){completion(input.key,Result<JsonValue>::failure(sc_error("disposed","Engine retired during load")));return;}if(latest_grants_&&latest_grants_->first==i->session_id)i->capabilities=latest_grants_->second;instances_[i->session_id]=i;}
  char error[512]{};i->module=wasm_runtime_load(i->module_bytes.data(),U32(i->module_bytes.size()),error,sizeof(error));
  if(i->module)i->instance=wasm_runtime_instantiate(i->module,U32(i->limits.stack_bytes),0,error,sizeof(error));
  if(i->instance){wasm_runtime_set_custom_data(i->instance,i.get());i->environment=wasm_runtime_create_exec_env(i->instance,U32(i->limits.stack_bytes));}
  Result<JsonValue> result=Result<JsonValue>::success(nullptr);
  if(!i->module||!i->instance||!i->environment)result=Result<JsonValue>::failure(sc_error("engine_load_failed",safe_diagnostic(error)));
  else{U32 cells[2]{};if(!invoke(i,"sc_abi_version",0,cells))result=Result<JsonValue>::failure(trap(i,"ABI version trap"));else if(cells[0]!=1)result=Result<JsonValue>::failure(sc_error("unsupported_abi","Guest ABI version must be one"));}
  i->executing=false;if(!result.ok||i->stop_requested)terminate(i->session_id);completion(input.key,std::move(result));
 }
 void execute(EngineCall input){
  std::shared_ptr<WamrInstance> i;
  {std::lock_guard<std::mutex> lock(mutex_);auto found=instances_.find(input.session_id);if(found==instances_.end()){completion(input.key,Result<JsonValue>::failure(sc_error("retired_session","Instance retired")));return;}i=found->second;i->executing=true;}
  struct ExecutionGuard{std::shared_ptr<WamrInstance> value;~ExecutionGuard(){value->accept_imports=false;value->executing=false;}}execution_guard{i};
  Result<JsonValue> result=Result<JsonValue>::success(nullptr);U32 cells[2]{},allocation=0,size=0;bool allocated=false;
  if(i->stop_requested)result=Result<JsonValue>::failure(sc_error("cancelled","Guest stop requested"));
  else if(input.method=="sc_shutdown"){
   i->accept_imports=false;if(!invoke(i,"sc_shutdown",0,cells))result=Result<JsonValue>::failure(trap(i,"Guest shutdown trap"));else if(I32(cells[0])!=0)result=Result<JsonValue>::failure(sc_error(I32(cells[0])<0?"guest_error":"invalid_abi_status","Shutdown status"));
  }else if(input.envelope){
   auto encoded=encode_json(*input.envelope,i->limits);
   if(!encoded.ok)result=Result<JsonValue>::failure(encoded.error);
   else{
    if(input.method=="sc_on_event"){
     std::lock_guard<std::mutex> lock(i->mutex);if(auto id=number(field(*input.envelope,"request_id"));id&&*id>0){auto pending=i->pending.find(U32(*id));if(pending!=i->pending.end()){i->pending_bytes-=pending->second;i->pending.erase(pending);}}if(i->events.size()>=i->limits.queue_depth||encoded.value.size()>i->limits.queue_bytes-i->event_bytes-i->pending_bytes)result=Result<JsonValue>::failure(sc_error("resource_exhausted","Native event queue"));else{i->event_bytes+=encoded.value.size();i->events.push_back(encoded.value);}
    }
    if(result.ok&&input.method=="sc_on_event"&&i->pull){i->accept_imports=true;cells[0]=0;cells[1]=0;if(!invoke(i,"sc_on_event",2,cells))result=Result<JsonValue>::failure(trap(i,"Guest wake trap"));else{std::lock_guard<std::mutex> lock(i->mutex);if(!i->events.empty())result=Result<JsonValue>::failure(sc_error("invalid_state","Pull event wake returned without consuming its event"));}}
    else if(result.ok){
     Bytes bytes=encoded.value;if(input.method=="sc_on_event"){std::lock_guard<std::mutex> lock(i->mutex);bytes=std::move(i->events.front());i->event_bytes-=bytes.size();i->events.pop_front();}
     size=U32(bytes.size());cells[0]=size;
     if(!invoke(i,"sc_alloc",1,cells))result=Result<JsonValue>::failure(trap(i,"Guest allocation trap"));else if(!cells[0])result=Result<JsonValue>::failure(sc_error("resource_exhausted","Guest allocation failed"));else{
      allocation=cells[0];allocated=true;if(!write_guest(i->instance,allocation,bytes))result=Result<JsonValue>::failure(sc_error("invalid_pointer","Allocator returned invalid span"));else{i->accept_imports=true;cells[0]=allocation;cells[1]=size;if(!invoke(i,input.method.c_str(),2,cells))result=Result<JsonValue>::failure(trap(i,"Guest export trap"));}
     }
    }
    i->accept_imports=false;
    if(result.ok&&I32(cells[0])!=0)result=Result<JsonValue>::failure(sc_error(I32(cells[0])<0?"guest_error":"invalid_abi_status","Guest export returned failure"));
   }
  }else result=Result<JsonValue>::failure(sc_error("invalid_envelope","Missing export envelope"));
  i->accept_imports=false;
  if(allocated){U32 free_cells[2]={allocation,size};if(!range(i->instance,allocation,size)||!invoke(i,"sc_free",2,free_cells)){if(result.ok)result=Result<JsonValue>::failure(trap(i,"Guest free trap"));}}
  i->executing=false;if(i->stop_requested)terminate(i->session_id);completion(input.key,std::move(result));
 }
};
Result<std::shared_ptr<Engine>> make_wamr_engine(const WamrOptions& options){auto engine=std::make_shared<WamrEngine>(options);auto initialized=engine->initialize();if(!initialized.ok)return Result<std::shared_ptr<Engine>>::failure(initialized.error);return Result<std::shared_ptr<Engine>>::success(std::move(engine));}
}
