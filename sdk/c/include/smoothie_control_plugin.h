#ifndef SMOOTHIE_CONTROL_PLUGIN_H
#define SMOOTHIE_CONTROL_PLUGIN_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SC_ABI_VERSION 1
#define SC_MAX_JSON 65536u
#define SC_MAX_PENDING 32u
#define SC_MAX_DEPTH 24u
#define SC_IMPORT(name) __attribute__((import_module("smoothie_control_v1"),import_name(name)))
#define SC_EXPORT(name) __attribute__((export_name(name)))
enum sc_status {SC_INVALID=-1,SC_BUFFER_SMALL=-2,SC_UNSUPPORTED=-3,SC_DENIED=-4,SC_EXHAUSTED=-5,SC_INVALID_STATE=-6,SC_IDENTITY=-7,SC_RETIRED=-8,SC_UNAVAILABLE=-9,SC_INTERNAL=-10};
SC_IMPORT("host_request") int32_t sc_host_request(uint32_t ptr,uint32_t len);
SC_IMPORT("host_read_event") int32_t sc_host_read_event(uint32_t ptr,uint32_t capacity);
SC_IMPORT("host_log") int32_t sc_host_log(uint32_t level,uint32_t ptr,uint32_t len);
SC_IMPORT("host_now_ms") double sc_host_now_ms(void);
typedef struct {const uint8_t* data;uint32_t len;} sc_json;
typedef struct {uint8_t* data;uint32_t len;} sc_owned_bytes;
/** status=0 carries the complete terminal envelope (including ok/error); negative is a local terminal SDK error. */
typedef struct {uint32_t request_id;int32_t status;sc_owned_bytes envelope;} sc_result;
/** Borrowed JSON slices remain valid only while their sc_result owner is alive. */
typedef struct {sc_json code,message,details;int retryable;} sc_error_view;
int sc_result_is_success(const sc_result* result);
int32_t sc_result_value(const sc_result* result,sc_json* value);
int32_t sc_result_error(const sc_result* result,sc_error_view* error);
typedef void (*sc_completion)(void* context,sc_result result);
typedef void (*sc_event_handler)(void* context,sc_owned_bytes envelope);
typedef struct {const char* data;uint32_t len;} sc_text;
typedef struct {sc_completion callback;void* context;} sc_callback;
typedef enum {SC_PUSH=0,SC_PULL=1} sc_delivery;
typedef enum {SC_NAVIGATE_PUSH=0,SC_NAVIGATE_REPLACE=1} sc_navigation_mode;
typedef enum {SC_ASSET_BYTES=0,SC_ASSET_UTF8=1} sc_asset_encoding;
/** All sc_json parameters are complete canonical JSON values, validated before submission. */
int32_t sc_scene_present(sc_json screen,sc_callback callback);
int32_t sc_navigation_request(sc_text target,sc_navigation_mode mode,sc_callback callback);
int32_t sc_navigation_back(sc_callback callback);
int32_t sc_dialog_open(sc_json dialog,sc_callback callback);
int32_t sc_dialog_close(sc_text dialog_id,const sc_json* result,sc_callback callback);
int32_t sc_state_get(sc_text key,sc_callback callback);
int32_t sc_state_set(sc_text key,sc_json value,sc_callback callback);
int32_t sc_machine_request(sc_json canonical_intent,sc_callback callback);
int32_t sc_sound_asset(sc_text path,sc_callback callback);
int32_t sc_sound_tone(double frequency_hz,uint32_t duration_ms,sc_callback callback);
int32_t sc_asset_read(sc_text path,uint32_t offset,uint32_t length,sc_asset_encoding encoding,sc_callback callback);
int32_t sc_lifecycle_finish(const sc_json* result,sc_callback callback);
int32_t sc_request(sc_text operation,sc_json payload,sc_callback callback);
int32_t sc_log(uint32_t level,sc_text message);
/** Callback takes ownership of the envelope; release it once, including unsolicited event envelopes. */
void sc_release_bytes(sc_owned_bytes bytes);
void sc_release_result(sc_result* result);
void sc_set_event_handler(sc_event_handler handler,void* context);
sc_json sc_initialization(void);
int sc_has_capability(sc_text capability);
void sc_cancel_pending(int32_t reason);
/** Strict bounded JSON/UTF-8 validation shared by SDK operations and export entrypoints. */
int32_t sc_validate_json(sc_json value);
SC_EXPORT("sc_abi_version") int32_t sc_abi_version(void);
SC_EXPORT("sc_alloc") uint32_t sc_alloc(uint32_t size);
SC_EXPORT("sc_free") void sc_free(uint32_t ptr,uint32_t size);
SC_EXPORT("sc_init") int32_t sc_init(uint32_t ptr,uint32_t len);
SC_EXPORT("sc_on_event") int32_t sc_on_event(uint32_t ptr,uint32_t len);
SC_EXPORT("sc_shutdown") int32_t sc_shutdown(void);
/** Application supplies these hooks; default weak definitions are absent to avoid accidental empty plugins. */
int32_t sc_application_init(sc_json initialization);
int32_t sc_application_shutdown(void);
#ifdef __cplusplus
}
#endif
#endif
