#include <smoothie_control/core.hpp>
#include <smoothie_control/component_registry.inc>
// Registry projection generated from contracts/components/**/*.yaml; kinds are parsed lazily by the expander.
namespace smoothie_control {
namespace {
class GeneratedRegistry final : public ComponentRegistry {
public:
 std::string_view find_json(std::string_view kind) const override{return component_registry::find_component_json(kind);}
 std::size_t count() const override{return component_registry::kComponentCount;}
};
}
const ComponentRegistry& generated_component_registry(){static const GeneratedRegistry registry;return registry;}
std::string_view generated_component_registry_sha256(){return component_registry::kRegistrySha256;}
}
