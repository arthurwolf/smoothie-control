#include "registry_json.hpp"
#include "components.hpp"
namespace smoothie_control::detail {
ComponentLookup component_from_json_value(std::string_view kind,JsonValue value){
 const std::string name(kind);
 if(auto problem=component_definition_problem(name,value))return {nullptr,std::move(*problem)};
 return {std::make_shared<const ComponentDefinition>(std::move(value)),{}};}
ComponentLookup component_from_json_text(std::string_view kind,std::string_view json){
 const std::string name(kind);
 // Same order of checks (and messages) as the expander always used: name, JSON syntax, then the definition rules.
 if(!is_component_kind_name(name))return {nullptr,"kind "+name+" is invalid or reserved"};
 auto parsed=parse_json_text(std::string(json));
 if(!parsed.ok)return {nullptr,name+": "+parsed.error.message};
 return component_from_json_value(kind,std::move(parsed.value));}
JsonComponentRegistry::JsonComponentRegistry(const JsonValue::Object& components){
 for(const auto& [kind,definition]:components)kinds_.emplace(kind,component_from_json_value(kind,definition));}
bool JsonComponentRegistry::contains(std::string_view kind) const{return kinds_.find(kind)!=kinds_.end();}
ComponentLookup JsonComponentRegistry::lookup(std::string_view kind) const{
 const auto found=kinds_.find(kind);
 return found==kinds_.end()?ComponentLookup{}:found->second;}
}
