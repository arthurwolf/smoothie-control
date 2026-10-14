#include "internal.h"
#define SC_ARENA_BYTES (SC_MAX_JSON*4u)
#define SC_ALLOCATIONS 32u
static uint8_t arena[SC_ARENA_BYTES] __attribute__((aligned(8)));
typedef struct {uint32_t offset,size;} allocation;
static allocation allocations[SC_ALLOCATIONS];
typedef struct {uint32_t id;sc_callback completion;uint8_t reserved;} pending;
static pending requests[SC_MAX_PENDING];
static sc_owned_bytes initialization,capability_bytes;
static int capabilities_active=1;static uint32_t last_sequence=0;
static sc_event_handler event_handler;
static void* event_context;
static int running=0,in_callback=0;
static int span(uint32_t ptr,uint32_t len){uint64_t size=(uint64_t)__builtin_wasm_memory_size(0)*65536u;return ptr!=0&&len!=0&&len<=SC_MAX_JSON&&(uint64_t)ptr<=size&&(uint64_t)len<=size-ptr;}

static sc_delivery mode=SC_PUSH;
static uint32_t event_budget=8;
SC_EXPORT("sc_abi_version") int32_t sc_abi_version(void){return SC_ABI_VERSION;}
SC_EXPORT("sc_alloc") uint32_t sc_alloc(uint32_t size){
 if(!size||size>SC_MAX_JSON)return 0;uint32_t slot=SC_ALLOCATIONS;
 for(uint32_t n=0;n<SC_ALLOCATIONS;n++)if(!allocations[n].size){slot=n;break;}if(slot==SC_ALLOCATIONS)return 0;
 uint32_t candidate=0;
 for(uint32_t attempt=0;attempt<=SC_ALLOCATIONS;attempt++){
  candidate=(candidate+7u)&~7u;if(candidate>SC_ARENA_BYTES||size>SC_ARENA_BYTES-candidate)return 0;int collision=0;
  for(uint32_t n=0;n<SC_ALLOCATIONS;n++){allocation a=allocations[n];if(a.size&&candidate<a.offset+a.size&&a.offset<candidate+size){candidate=a.offset+a.size;collision=1;break;}}
  if(!collision){allocations[slot]=(allocation){candidate,size};return (uint32_t)(uintptr_t)(arena+candidate);}
 }
 return 0;
}
SC_EXPORT("sc_free") void sc_free(uint32_t ptr,uint32_t size){for(uint32_t n=0;n<SC_ALLOCATIONS;n++)if(allocations[n].size==size&&(uint32_t)(uintptr_t)(arena+allocations[n].offset)==ptr){allocations[n].size=0;return;}}
void sc_release_bytes(sc_owned_bytes bytes){if(bytes.data)sc_free((uint32_t)(uintptr_t)bytes.data,bytes.len);}
void sc_release_result(sc_result* result){if(!result)return;sc_release_bytes(result->envelope);result->envelope=(sc_owned_bytes){0,0};}
void sc_set_event_handler(sc_event_handler handler,void* context){event_handler=handler;event_context=context;}
sc_json sc_initialization(void){return (sc_json){initialization.data,initialization.len};}
int sc_has_capability(sc_text capability){sc_token token;if(!capabilities_active)return 0;if(capability_bytes.data)return sc_json_has_string((sc_json){capability_bytes.data,capability_bytes.len},capability);if(!initialization.data||!sc_json_field(sc_initialization(),"capabilities",&token))return 0;return sc_json_has_string((sc_json){initialization.data+token.start,token.end-token.start},capability);}
void sc_cancel_pending(int32_t reason){for(uint32_t n=0;n<SC_MAX_PENDING;n++){if(!requests[n].id)continue;pending p=requests[n];requests[n]=(pending){0};if(p.completion.callback)p.completion.callback(p.completion.context,(sc_result){p.id,reason,{0,0}});}}
int32_t sc_log(uint32_t level,sc_text text){if(level>4||text.len>1024||!sc_utf8((const uint8_t*)text.data,text.len))return SC_INVALID;return sc_host_log(level,(uint32_t)(uintptr_t)text.data,text.len);}
int32_t sc_request(sc_text operation,sc_json payload,sc_callback completion){
 if(!running)return SC_RETIRED;if(sc_validate_json(payload)<0||operation.len>64||!operation.len)return SC_INVALID;uint32_t payload_start=0;while(payload_start<payload.len&&(payload.data[payload_start]==' '||payload.data[payload_start]=='\t'||payload.data[payload_start]=='\r'||payload.data[payload_start]=='\n'))payload_start++;if(payload_start==payload.len||payload.data[payload_start]!='{')return SC_INVALID;
 static const char* allowed[]={"scene.present","navigation.request","dialog.open","dialog.close","state.get","state.set","machine.request","sound.play","asset.read","lifecycle.finish"};int known=0;
 for(uint32_t n=0;n<10;n++){uint32_t len=sc_cstrlen(allowed[n]);if(len!=operation.len)continue;uint32_t j=0;while(j<len&&operation.data[j]==allowed[n][j])j++;if(j==len)known=1;}if(!known)return SC_UNSUPPORTED;
 uint32_t slot=SC_MAX_PENDING;for(uint32_t n=0;n<SC_MAX_PENDING;n++)if(!requests[n].id&&!requests[n].reserved){slot=n;break;}if(slot==SC_MAX_PENDING)return SC_EXHAUSTED;
 const char* prefix="{\"abi_version\":1,\"request_id\":0,\"operation\":\"";const char* middle="\",\"payload\":";
 uint32_t before=sc_cstrlen(prefix),mid=sc_cstrlen(middle);if(payload.len>SC_MAX_JSON-before-mid-operation.len-1)return SC_EXHAUSTED;
 uint32_t length=before+operation.len+mid+payload.len+1,ptr=sc_alloc(length);if(!ptr)return SC_EXHAUSTED;uint8_t* bytes=(uint8_t*)(uintptr_t)ptr;uint32_t at=0;
 sc_copy(bytes+at,(const uint8_t*)prefix,before);at+=before;sc_copy(bytes+at,(const uint8_t*)operation.data,operation.len);at+=operation.len;sc_copy(bytes+at,(const uint8_t*)middle,mid);at+=mid;sc_copy(bytes+at,payload.data,payload.len);at+=payload.len;bytes[at]='}';
 requests[slot].reserved=1;int32_t accepted=sc_host_request(ptr,length);sc_free(ptr,length);requests[slot].reserved=0;
 if(accepted>0){requests[slot].id=(uint32_t)accepted;requests[slot].completion=completion;}return accepted;
}
SC_EXPORT("sc_init") int32_t sc_init(uint32_t ptr,uint32_t len){
 if(running||initialization.data||!ptr||!len||len>SC_MAX_JSON)return SC_INVALID_STATE;sc_json input={(const uint8_t*)(uintptr_t)ptr,len};if(!span(ptr,len)||sc_validate_json(input)<0)return SC_INVALID;
 sc_token token;uint32_t version;if(!sc_json_field(input,"abi_version",&token)||!sc_json_u32(input,token,&version)||version!=1)return SC_UNSUPPORTED;
 if(!sc_json_field(input,"delivery_mode",&token))return SC_INVALID;
 if(sc_json_string_equals(input,token,(sc_text){"push",4}))mode=SC_PUSH;else if(sc_json_string_equals(input,token,(sc_text){"pull",4}))mode=SC_PULL;else return SC_INVALID;
 if(sc_json_field(input,"limits",&token)){sc_json limits={input.data+token.start,token.end-token.start};sc_token budget;uint32_t count;if(sc_json_field(limits,"calls_per_turn",&budget)&&sc_json_u32(limits,budget,&count)&&count)event_budget=count>32?32:count;}
 uint32_t copy=sc_alloc(len);if(!copy)return SC_EXHAUSTED;sc_copy((uint8_t*)(uintptr_t)copy,input.data,len);initialization=(sc_owned_bytes){(uint8_t*)(uintptr_t)copy,len};running=1;
 in_callback=1;int32_t status=sc_application_init(sc_initialization());in_callback=0;if(status!=0){running=0;sc_cancel_pending(SC_RETIRED);sc_release_bytes(initialization);initialization=(sc_owned_bytes){0,0};return status<0?status:SC_INVALID;}return 0;
}
static int32_t receive(sc_json input){
 if(sc_validate_json(input)<0)return SC_INVALID;sc_token token;uint32_t id,version;
 if(!sc_json_field(input,"abi_version",&token)||!sc_json_u32(input,token,&version)||version!=1)return SC_UNSUPPORTED;
 if(!sc_json_field(input,"request_id",&token)||!sc_json_u32(input,token,&id)||id>0x7fffffff)return SC_IDENTITY;
 if(id){sc_token ok;if(!sc_json_field(input,"ok",&ok)||(ok.kind!='t'&&ok.kind!='f'))return SC_INVALID;int success=ok.kind=='t';sc_token result,error;if(sc_json_field(input,"result",&result)!=success||sc_json_field(input,"error",&error)==success)return SC_INVALID;const char* const keys[]={"abi_version","request_id","ok",success?"result":"error"};if(!sc_json_fields(input,keys,4))return SC_INVALID;if(!success){sc_json failure={input.data+error.start,error.end-error.start};sc_token code,message,retryable;if(error.kind!='{'||!sc_json_field(failure,"code",&code)||code.kind!='"'||!sc_json_field(failure,"message",&message)||message.kind!='"'||!sc_json_field(failure,"retryable",&retryable)||(retryable.kind!='t'&&retryable.kind!='f'))return SC_INVALID;}}
 else if(!sc_json_field(input,"event",&token)||token.kind!='"'||!sc_json_field(input,"payload",&token)||!sc_json_field(input,"sequence",&token))return SC_INVALID;
 if(!id){const char* const keys[]={"abi_version","request_id","event","sequence","payload"};uint32_t sequence;if(!sc_json_fields(input,keys,5)||!sc_json_field(input,"sequence",&token)||!sc_json_u32(input,token,&sequence)||sequence<=last_sequence)return SC_IDENTITY;last_sequence=sequence;
  sc_json_field(input,"event",&token);if(sc_json_string_equals(input,token,(sc_text){"capabilities_changed",20})){
   sc_token payload_token,caps,enabled;if(!sc_json_field(input,"payload",&payload_token))return SC_INVALID;sc_json payload={input.data+payload_token.start,payload_token.end-payload_token.start};if(!sc_json_field(payload,"capabilities",&caps)||caps.kind!='['||!sc_json_field(payload,"active",&enabled)||(enabled.kind!='t'&&enabled.kind!='f'))return SC_INVALID;
   uint32_t length=caps.end-caps.start,ptr=sc_alloc(length);if(!ptr)return SC_EXHAUSTED;sc_copy((uint8_t*)(uintptr_t)ptr,payload.data+caps.start,length);sc_release_bytes(capability_bytes);capability_bytes=(sc_owned_bytes){(uint8_t*)(uintptr_t)ptr,length};capabilities_active=enabled.kind=='t';
  }
 }
 uint32_t copy=sc_alloc(input.len);if(!copy)return SC_EXHAUSTED;sc_copy((uint8_t*)(uintptr_t)copy,input.data,input.len);sc_owned_bytes owned={(uint8_t*)(uintptr_t)copy,input.len};
 if(id){for(uint32_t n=0;n<SC_MAX_PENDING;n++)if(requests[n].id==id){pending p=requests[n];requests[n]=(pending){0};if(p.completion.callback)p.completion.callback(p.completion.context,(sc_result){id,0,owned});else sc_release_bytes(owned);return 0;}sc_release_bytes(owned);return SC_IDENTITY;}
 if(event_handler)event_handler(event_context,owned);else sc_release_bytes(owned);return 0;
}
SC_EXPORT("sc_on_event") int32_t sc_on_event(uint32_t ptr,uint32_t len){
 if(!running||in_callback)return SC_INVALID_STATE;in_callback=1;int32_t status=0;
 if(mode==SC_PUSH){if(!span(ptr,len))status=SC_INVALID;else status=receive((sc_json){(const uint8_t*)(uintptr_t)ptr,len});}
 else if(ptr||len)status=SC_INVALID;
 else for(uint32_t n=0;n<event_budget;n++){
  int32_t length=sc_host_read_event(0,0);if(length<=0){status=length;break;}if((uint32_t)length>SC_MAX_JSON){status=SC_EXHAUSTED;break;}uint32_t buffer=sc_alloc((uint32_t)length);if(!buffer){status=SC_EXHAUSTED;break;}
  int32_t read=sc_host_read_event(buffer,(uint32_t)length);if(read>0)status=receive((sc_json){(const uint8_t*)(uintptr_t)buffer,(uint32_t)read});else status=read;sc_free(buffer,(uint32_t)length);if(status<0)break;
 }
 in_callback=0;return status;
}
SC_EXPORT("sc_shutdown") int32_t sc_shutdown(void){if(in_callback)return SC_INVALID_STATE;in_callback=1;if(!running&&!initialization.data){in_callback=0;return 0;}running=0;sc_cancel_pending(SC_RETIRED);int32_t status=sc_application_shutdown();sc_release_bytes(initialization);initialization=(sc_owned_bytes){0,0};sc_release_bytes(capability_bytes);capability_bytes=(sc_owned_bytes){0,0};capabilities_active=0;event_handler=0;event_context=0;in_callback=0;return status<=0?status:SC_INVALID;}

int sc_result_is_success(const sc_result* result){if(!result||result->status<0)return 0;sc_json envelope={result->envelope.data,result->envelope.len};sc_token ok;return sc_json_field(envelope,"ok",&ok)&&ok.kind=='t';}
int32_t sc_result_value(const sc_result* result,sc_json* value){if(!value||!sc_result_is_success(result))return SC_INVALID;sc_json envelope={result->envelope.data,result->envelope.len};sc_token token;if(!sc_json_field(envelope,"result",&token))return SC_INVALID;*value=(sc_json){envelope.data+token.start,token.end-token.start};return 0;}
int32_t sc_result_error(const sc_result* result,sc_error_view* error){
 if(!result||!error||result->status<0||sc_result_is_success(result))return SC_INVALID;sc_json envelope={result->envelope.data,result->envelope.len};sc_token token;if(!sc_json_field(envelope,"error",&token)||token.kind!='{')return SC_INVALID;sc_json object={envelope.data+token.start,token.end-token.start};sc_token code,message,retryable;
 if(!sc_json_field(object,"code",&code)||code.kind!='"'||!sc_json_field(object,"message",&message)||message.kind!='"'||!sc_json_field(object,"retryable",&retryable)||(retryable.kind!='t'&&retryable.kind!='f'))return SC_INVALID;
 error->code=(sc_json){object.data+code.start,code.end-code.start};error->message=(sc_json){object.data+message.start,message.end-message.start};error->retryable=retryable.kind=='t';error->details=(sc_json){0,0};if(sc_json_field(object,"details",&token))error->details=(sc_json){object.data+token.start,token.end-token.start};return 0;
}
