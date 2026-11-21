#include "registry_binary.hpp"
#include <smoothie_control/component_registry.bin.inc>
#include <smoothie_control/screen_compiler.hpp>
// The component library compiled into this binary: the SCRG registry generated from contracts/components/**/*.yaml
// (plan Task 2.1). Kinds are decoded on first use and shared between decodes through the registry's bounded cache.
// The JSON include (component_registry.inc) is no longer compiled into the core; it remains the oracle of the
// registry_binary qualification cases. native/wasm/build.sh excludes this file: the browser registers its own registry.
namespace smoothie_control {
RegistryBytes generated_component_registry_bytes(){return {component_registry_binary::kBytes,component_registry_binary::kByteCount};}
const ComponentRegistry& generated_component_registry(){
 static const BinaryComponentRegistry registry(component_registry_binary::kBytes,component_registry_binary::kByteCount,RegistryCacheLimits{});
 return registry;}
std::string_view generated_component_registry_sha256(){return component_registry_binary::kRegistrySha256;}
std::string_view generated_component_registry_binary_sha256(){return component_registry_binary::kBinarySha256;}
std::array<std::uint8_t,32> generated_registry_sha256_bytes(){
 const std::string_view hex=component_registry_binary::kBinarySha256;std::array<std::uint8_t,32> out{};
 auto nibble=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0;};
 for(std::size_t k=0;k<32&&2*k+1<hex.size();k++)out[k]=std::uint8_t(nibble(hex[2*k])<<4|nibble(hex[2*k+1]));
 return out;}
}
