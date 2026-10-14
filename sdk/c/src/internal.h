#ifndef SC_SDK_INTERNAL_H
#define SC_SDK_INTERNAL_H
#include "smoothie_control_plugin.h"
typedef struct {uint32_t start,end;uint8_t kind;} sc_token;
int sc_json_fields(sc_json object,const char* const* allowed,uint32_t count);
int sc_json_field(sc_json object,const char* name,sc_token* token);
int sc_json_string_equals(sc_json value,sc_token token,sc_text expected);
int sc_json_u32(sc_json value,sc_token token,uint32_t* output);
int sc_utf8(const uint8_t* bytes,uint32_t len);
int sc_json_has_string(sc_json array,sc_text value);
int32_t sc_submit_fields(const char* operation,const char* first,sc_json value,const char* second,const sc_json* other,sc_callback callback);
uint32_t sc_cstrlen(const char* value);
void sc_copy(uint8_t* out,const uint8_t* in,uint32_t size);
#endif
