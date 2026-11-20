#pragma once
#include "internal.hpp"
// Component registries backed by JSON: the browser's register_registry argument (native/wasm), the qualification
// registries and the JSON oracle of the binary registry tests. Each kind is validated by the same rules as the binary
// registry (detail::component_definition_problem), so both report identical "Registry: ..." problems.
namespace smoothie_control::detail {
/** Parses and validates one kind's runtime JSON text. */
ComponentLookup component_from_json_text(std::string_view kind,std::string_view json);
/** Validates one kind's already parsed definition. */
ComponentLookup component_from_json_value(std::string_view kind,JsonValue value);

/** Registry over `{kind: definition}` values. Every kind is validated once at construction; lookups never mutate. */
class JsonComponentRegistry final : public ComponentRegistry {
public:
 explicit JsonComponentRegistry(const JsonValue::Object& components);
 bool contains(std::string_view kind) const override;
 ComponentLookup lookup(std::string_view kind) const override;
 std::size_t count() const override{return kinds_.size();}
private:
 std::map<std::string,ComponentLookup,std::less<>> kinds_;
};
}
