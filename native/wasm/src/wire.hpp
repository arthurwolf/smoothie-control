#pragma once
// Wire format of the browser boundary: JSON text whose shapes are the TypeScript contract types in
// packages/contracts. Only the Wasm host target links this; the firmware core (sc_core) never does.
#include <smoothie_control/core.hpp>
#include <optional>
#include <string>

namespace smoothie_control::wire {
using Object = JsonValue::Object;
using Array = JsonValue::Array;

/** Serialize like JSON.stringify: ECMAScript number text, UTF-8 passthrough, control characters escaped. */
std::string write_json(const JsonValue& value);

/** TS `ScError`: `retryable` always present, optional fields and `details` only when set. */
JsonValue error_json(const ScError& error);
JsonValue failure_json(const ScError& error);
JsonValue success_json(JsonValue value);
template<class T, class Encode> JsonValue result_json(const Result<T>& result, Encode encode) {
    if (!result.ok) return failure_json(result.error);
    return success_json(encode(result.value));
}

/** Decoding helpers for request arguments; missing or mistyped members fall back to the empty value. */
const JsonValue* member(const JsonValue& value, const std::string& key);
std::string string_member(const JsonValue& value, const std::string& key, const std::string& fallback = "");
std::optional<double> number_member(const JsonValue& value, const std::string& key);
bool bool_member(const JsonValue& value, const std::string& key, bool fallback = false);

/** Byte arguments travel as {"$bytes": "<base64>"}; the wrapper encodes Uint8Array this way. */
Bytes bytes_value(const JsonValue& value);
JsonValue bytes_json(const Bytes& bytes);

/** TS `Limits` record to the native struct; absent members keep the native defaults. */
Limits limits_value(const JsonValue& value);
JsonValue limits_json(const Limits& limits);

/** Optional members are omitted, never null, matching the TS objects. */
inline void put_optional(Object& object, const std::string& key, const std::optional<std::string>& value) {
    if (value) object[key] = *value;
}
inline void put_optional(Object& object, const std::string& key, const std::optional<double>& value) {
    if (value) object[key] = *value;
}
}
