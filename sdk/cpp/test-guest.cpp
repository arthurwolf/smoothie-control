/* Compile and execute C++ move-only result ownership against the same C ABI. */
#include "include/smoothie_control_plugin.hpp"
using namespace smoothie_control::guest;
static uint32_t completions,failures,retired,invalid_results;
class FixtureReceiver final:public Receiver {
 void completed(Result result) noexcept override {
  completions++;
  if(result.status()<0){failures++;retired++;}
  else if(!result.is_success()){sc_error_view error;failures++;if(result.error(error)<0)invalid_results++;}
 }
};
static FixtureReceiver receiver;
#define TEXT(value) ((sc_text){value,sizeof(value)-1})
#define JSON(value) ((sc_json){(const uint8_t*)value,sizeof(value)-1})
extern "C" int32_t sc_application_init(sc_json) {
 if(Operations::state_get(TEXT("fixture"),receiver)<=0) return -10;
 if(Operations::state_set(TEXT("fixture"),JSON("42"),receiver)<=0) return -10;
 if(Operations::back(receiver)<=0) return -10;
 if(Operations::dialog_open(JSON("{\"id\":\"fixture\",\"text\":\"Fixture\",\"choices\":[{\"id\":\"ok\",\"label\":\"OK\"}],\"cancelable\":true}"),receiver)<=0) return -10;
 if(Operations::dialog_close(TEXT("fixture"),nullptr,receiver)<=0) return -10;
 if(Operations::machine_request(JSON("{\"kind\":\"refresh_status\"}"),receiver)<=0) return -10;
 if(Operations::sound_tone(440,20,receiver)<=0) return -10;
 if(Operations::asset_read(TEXT("assets/fixture.txt"),5,8,SC_ASSET_UTF8,receiver)<=0) return -10;
 if(Operations::scene_present(JSON("{\"schema_version\":\"0.1\",\"id\":\"fixture\",\"root\":{\"id\":\"root\",\"kind\":\"container\"}}"),receiver)<=0) return -10;
 return Operations::finish(nullptr,receiver)>0?0:-10;
}
extern "C" int32_t sc_application_shutdown(void) { return 0; }
extern "C" SC_EXPORT("fixture_completions") uint32_t fixture_completions(void) { return completions; }
extern "C" SC_EXPORT("fixture_failures") uint32_t fixture_failures(void) { return failures; }
extern "C" SC_EXPORT("fixture_retired") uint32_t fixture_retired(void) { return retired; }
extern "C" SC_EXPORT("fixture_invalid_results") uint32_t fixture_invalid_results(void) { return invalid_results; }
extern "C" SC_EXPORT("fixture_has_state") int32_t fixture_has_state(void) { return Operations::has_capability(TEXT("state")); }
