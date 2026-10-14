/* Native parser qualification only. wasm32 allocation and imports are tested in guest interoperability. */
#include "smoothie_control_plugin.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int valid(const char* text) { sc_json value = {(const uint8_t*)text, (uint32_t)strlen(text)}; return sc_validate_json(value) == 0; }
int main(void) {
  assert(valid("{\"text\":\"€ 🛠\",\"values\":[null,true,0.5]}"));
  assert(!valid("{\"x\":1,\"x\":2}"));
  assert(!valid("{\"x\":1,\"\\u0078\":2}"));
  assert(!valid("\"\\ud800\""));
  assert(!valid("9007199254740992"));
  assert(valid("9007199254740991"));
  assert(valid("5e-324"));
  assert(valid("1e-9999"));
  assert(!valid("1e9999"));
  assert(!valid("[1,]"));
  assert(!valid("true false"));
  assert(!valid("\"\xc0\xaf\""));
  puts("{\"type\":\"summary\",\"suite\":\"C SDK strict codec\",\"assertions\":12,\"result\":\"passed\"}");
  return 0;
}
