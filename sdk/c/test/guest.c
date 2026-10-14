/* Synthetic SDK wire fixture. Host captures requests; no machine or product interface is operated. */
#include "smoothie_control_plugin.h"
static uint32_t completions,failures,retired,invalid_results;
static void completed(void* context, sc_result result) {
 (void)context;completions++;
 if(result.status<0){failures++;retired++;}
 else if(!sc_result_is_success(&result)){sc_error_view error;failures++;if(sc_result_error(&result,&error)<0)invalid_results++;}
 sc_release_result(&result);
}
#define TEXT(value) ((sc_text){value,sizeof(value)-1})
#define JSON(value) ((sc_json){(const uint8_t*)value,sizeof(value)-1})
int32_t sc_application_init(sc_json initialization) {
  (void)initialization; sc_callback callback = {completed,0};
  if(sc_state_get(TEXT("fixture"),callback)<=0) return -10;
  if(sc_state_set(TEXT("fixture"),JSON("42"),callback)<=0) return -10;
  if(sc_navigation_back(callback)<=0) return -10;
  if(sc_dialog_open(JSON("{\"id\":\"fixture\",\"text\":\"Fixture\",\"choices\":[{\"id\":\"ok\",\"label\":\"OK\"}],\"cancelable\":true}"),callback)<=0) return -10;
  if(sc_dialog_close(TEXT("fixture"),0,callback)<=0) return -10;
  if(sc_machine_request(JSON("{\"kind\":\"refresh_status\"}"),callback)<=0) return -10;
  if(sc_sound_tone(440,20,callback)<=0) return -10;
  if(sc_asset_read(TEXT("assets/fixture.txt"),5,8,SC_ASSET_UTF8,callback)<=0) return -10;
  if(sc_scene_present(JSON("{\"schema_version\":\"0.1\",\"id\":\"fixture\",\"root\":{\"id\":\"root\",\"kind\":\"container\"}}"),callback)<=0) return -10;
  if(sc_lifecycle_finish(0,callback)<=0) return -10;
  return 0;
}
int32_t sc_application_shutdown(void) { return 0; }
SC_EXPORT("fixture_completions") uint32_t fixture_completions(void) { return completions; }
SC_EXPORT("fixture_failures") uint32_t fixture_failures(void) { return failures; }
SC_EXPORT("fixture_retired") uint32_t fixture_retired(void) { return retired; }
SC_EXPORT("fixture_invalid_results") uint32_t fixture_invalid_results(void) { return invalid_results; }
SC_EXPORT("fixture_has_state") int32_t fixture_has_state(void) { return sc_has_capability(TEXT("state")); }
