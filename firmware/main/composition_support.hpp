#pragma once
#include "composition.hpp"

namespace smoothie_control::platform::composition_support {
inline ScError canonical(const Status &s) {
    return sc_error(s.code, s.message);
}
inline Result<JsonValue> json_result(const Status &s) {
    return s.ok() ? Result<JsonValue>::success(JsonValue{}) : Result<JsonValue>::failure(canonical(s));
}
inline OperationId operation_id(RequestKey key) {
    return {key.session_id, key.request_id};
}
#if !CONFIG_SC_SCREEN_AI_KILO_DIRECT
inline std::string screen_ai_endpoint_origin(const std::string& url) {
    if (url.compare(0, 8, "https://") != 0 || url.find_first_of("@?#\\ \t\r\n") != std::string::npos) return {};
    const auto end = url.find('/', 8);
    if (end == 8 || url.size() <= 8 || url.size() > 256) return {};
    auto origin = url.substr(0, end);
    for (auto& ch : origin) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    if (origin.size() > 4 && origin.compare(origin.size() - 4, 4, ":443") == 0) origin.resize(origin.size() - 4);
    return origin;
}
#endif

inline std::string dialog_choice(const JsonValue& reply) {
    const auto* object = std::get_if<JsonValue::Object>(&reply.data);
    if (!object) return {};
    const auto choice = object->find("choice");
    if (choice == object->end()) return {};
    const auto* key = std::get_if<std::string>(&choice->second.data);
    return key ? *key : std::string{};
}
template <class... T> struct Visitor : T... {
    using T::operator()...;
};
template <class... T> Visitor(T...) -> Visitor<T...>;
// The emulator serves uncached content over UART and compiles it in software.
// Local validation and revision-checked writes need a longer budget there.
#if CONFIG_SC_BOARD_EMULATED
constexpr uint64_t screen_ai_storage_budget_ms = 180000;
#else
constexpr uint64_t screen_ai_storage_budget_ms = 30000;
#endif
}
