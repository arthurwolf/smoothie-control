#include "wamr_internal.hpp"
#include <cstring>
namespace smoothie_control::plugins {
bool range(wasm_module_inst_t instance,U32 ptr,U32 length){
 if(!instance)return false;
 auto memory=wasm_runtime_get_memory(instance,0);
 if(!memory||wasm_memory_get_shared(memory))return false;
 auto pages=wasm_memory_get_cur_page_count(memory),page_size=wasm_memory_get_bytes_per_page(memory);
 if(page_size&&pages>std::numeric_limits<std::uint64_t>::max()/page_size)return false;
 std::uint64_t size=std::uint64_t(pages)*page_size;return ptr<=size&&length<=size-ptr&&wasm_runtime_validate_app_addr(instance,ptr,length);
}
Result<Bytes> copy_guest(wasm_module_inst_t instance,U32 ptr,U32 length,std::size_t maximum){
 if(length>maximum)return Result<Bytes>::failure(sc_error("resource_exhausted","Guest copy budget"));
 if(!range(instance,ptr,length))return Result<Bytes>::failure(sc_error("invalid_pointer","Guest memory bounds"));
 Bytes bytes(length);if(length){auto native=wasm_runtime_addr_app_to_native(instance,ptr);if(!native)return Result<Bytes>::failure(sc_error("invalid_pointer","Guest address unavailable"));std::memcpy(bytes.data(),native,length);}return Result<Bytes>::success(std::move(bytes));
}
bool write_guest(wasm_module_inst_t instance,U32 ptr,const Bytes& bytes){if(bytes.size()>0xffffffff||!range(instance,ptr,U32(bytes.size())))return false;if(bytes.empty())return true;auto native=wasm_runtime_addr_app_to_native(instance,ptr);if(!native)return false;std::memcpy(native,bytes.data(),bytes.size());return true;}
}
