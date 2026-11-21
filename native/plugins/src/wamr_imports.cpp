#include "wamr_internal.hpp"
#include <smoothie_control/plugin_abi.hpp>
namespace smoothie_control::plugins {
namespace {
WamrInstance* owner(wasm_exec_env_t environment){auto instance=wasm_runtime_get_module_inst(environment);return static_cast<WamrInstance*>(wasm_runtime_get_custom_data(instance));}
I32 request(wasm_exec_env_t environment,U32 ptr,U32 length){
 auto* i=owner(environment);if(!i||i->stop_requested)return -8;if(!i->accept_imports)return -6;
 auto bytes=copy_guest(i->instance,ptr,length,i->limits.json_bytes);if(!bytes.ok)return abi_status(bytes.error);auto decoded=decode_request(bytes.value,i->limits);if(!decoded.ok)return abi_status(decoded.error);
 // Syntax and canonical screen checks happen before an ID is locally accepted.
 Scope scope;scope.session_id=i->session_id;scope.plugin_id="guest";scope.package_id="pinned";scope.interface_id="pinned";
 auto routed=route_operation(decoded.value,{i->session_id,1},scope,i->limits);
 if(!routed.ok&&decoded.value.operation!="dialog.close")return abi_status(routed.error);
 if(decoded.value.operation=="dialog.close"&&(!fields(decoded.value.payload,{"dialog_id","result"},{"dialog_id"})||!text(field(decoded.value.payload,"dialog_id"))))return -1;
 U32 id;
 {std::lock_guard<std::mutex> lock(i->mutex);auto admitted=authorize(decoded.value,i->capabilities);if(!admitted.ok)return abi_status(admitted.error);if(i->pending.size()>=i->limits.pending_requests||bytes.value.size()>i->limits.queue_bytes-i->pending_bytes-i->event_bytes)return -5;if(!i->next_request||i->next_request>0x7fffffff)return -7;id=i->next_request++;i->pending.emplace(id,bytes.value.size());i->pending_bytes+=bytes.value.size();}
 decoded.value.request_id=id;
 // enqueue contract is nonthrowing and bounded. Guest code never calls another service here.
 i->options.enqueue({i->options.now_ms(),PluginGuestRequest{i->session_id,std::move(decoded.value)}});return I32(id);
}
I32 read_event(wasm_exec_env_t environment,U32 ptr,U32 capacity){
 auto* i=owner(environment);if(!i||i->stop_requested)return -8;if(!i->accept_imports)return -6;
 std::lock_guard<std::mutex> lock(i->mutex);if(ptr==0&&capacity==0)return i->events.empty()?0:I32(i->events.front().size());if(!i->pull)return -6;if(!range(i->instance,ptr,capacity))return -1;if(i->events.empty())return 0;auto& bytes=i->events.front();if(capacity<bytes.size())return -2;if(!write_guest(i->instance,ptr,bytes))return -1;auto size=I32(bytes.size());i->event_bytes-=bytes.size();i->events.pop_front();return size;
}
I32 log(wasm_exec_env_t environment,U32 level,U32 ptr,U32 length){
 auto* i=owner(environment);if(!i||i->stop_requested)return -8;if(!i->accept_imports)return -6;if(level>4)return -1;if(length>1024)return -5;
 auto copied=copy_guest(i->instance,ptr,length,1024);if(!copied.ok)return abi_status(copied.error);std::string value(copied.value.begin(),copied.value.end());if(!utf8(value))return -1;
 auto now=i->options.now_ms();if(now-i->log_epoch>=1000){i->log_epoch=now;i->logs=0;}if(i->logs>=20){if(i->dropped_logs<0x7fffffff)++i->dropped_logs;return -5;}++i->logs;
 if(i->options.log)i->options.log(i->session_id,level,value,i->dropped_logs);
 i->dropped_logs=0;
 return 0;
}
double now_ms(wasm_exec_env_t environment){auto* i=owner(environment);return i?double(i->options.now_ms()):0.0;}
// C engine callbacks must never unwind through WAMR's native call frames.
template<class Function>I32 guarded_import(Function&& function){
#if defined(__cpp_exceptions)
 try{return function();}catch(...){return -10;}
#else
 return function();
#endif
}
I32 request_boundary(wasm_exec_env_t env,U32 ptr,U32 length){return guarded_import([&]{return request(env,ptr,length);});}
I32 event_boundary(wasm_exec_env_t env,U32 ptr,U32 length){return guarded_import([&]{return read_event(env,ptr,length);});}
I32 log_boundary(wasm_exec_env_t env,U32 level,U32 ptr,U32 length){return guarded_import([&]{return log(env,level,ptr,length);});}
double time_boundary(wasm_exec_env_t env){
#if defined(__cpp_exceptions)
 try{return now_ms(env);}catch(...){if(auto* instance=owner(env))instance->stop_requested=true;return std::numeric_limits<double>::quiet_NaN();}
#else
 return now_ms(env);
#endif
}
NativeSymbol symbols[]={
 {"host_request",reinterpret_cast<void*>(request_boundary),plugin_abi::host_request_signature,nullptr},
 {"host_read_event",reinterpret_cast<void*>(event_boundary),plugin_abi::host_read_event_signature,nullptr},
 {"host_log",reinterpret_cast<void*>(log_boundary),plugin_abi::host_log_signature,nullptr},
 {"host_now_ms",reinterpret_cast<void*>(time_boundary),plugin_abi::host_now_ms_signature,nullptr}
};
}
NativeSymbol* native_symbols(){return symbols;}
U32 native_symbol_count(){return U32(sizeof(symbols)/sizeof(symbols[0]));}
}
