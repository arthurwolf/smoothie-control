#pragma once
// Wire forms of the runtime boundary: CoreEvent in, CoreEffect / RenderFrame / RuntimeSnapshot out, shaped like
// packages/contracts/src/{core,scene,input}.ts. Unsupported variants are reported, never guessed.
#include "wire.hpp"

namespace smoothie_control::wire {
Result<Viewport> viewport_value(const JsonValue& value);
JsonValue viewport_json(const Viewport& viewport);
Result<InputEvent> input_event_value(const JsonValue& value);
/** Decodes a TS CoreEvent. `limits` validates embedded theme tokens. */
Result<CoreEvent> core_event_value(const JsonValue& value, const Limits& limits, const ComponentRegistry* registry);
/** TS CoreEffect; render frames leave out `theme_tokens` (the wrapper reattaches the tokens it holds). */
Result<JsonValue> core_effect_json(const CoreEffect& effect);
JsonValue runtime_snapshot_json(const RuntimeSnapshot& snapshot);
JsonValue request_key_json(const RequestKey& key);
RequestKey request_key_value(const JsonValue* value);
Result<ScError> sc_error_value(const JsonValue* value);
}
