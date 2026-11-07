#include <smoothie_control/core.hpp>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
int run_manifest_encode_cases(){
 PackageManifest input;input.package_id="fixture";input.package_version="1.2";input.entry_screen="home.yaml";input.theme="theme.yaml";input.required_capabilities={"storage.read"};
 input.files={{"home.yaml",123,std::string(64,'0'),"application/yaml"},{"theme.yaml",45,std::string(64,'1'),"application/yaml"},{"plugin.wasm",9,std::string(64,'2'),"application/wasm"}};
 PluginDeclaration plugin;plugin.id="fixture-plugin";plugin.wasm_path="plugin.wasm";plugin.permissions={};plugin.limits={{"max_memory_pages",32}};input.plugins.push_back(plugin);
 const auto encoded=encode_manifest(input,Limits{});if(!encoded.ok){std::cerr<<"FAIL native manifest encode: "<<encoded.error.code<<": "<<encoded.error.message<<"\n";return 1;}
 const auto decoded=decode_manifest(encoded.value,Limits{});if(!decoded.ok||decoded.value.package_id!=input.package_id||decoded.value.package_version!=input.package_version||decoded.value.entry_screen!=input.entry_screen||decoded.value.theme!=input.theme||decoded.value.files.size()!=input.files.size()||decoded.value.required_capabilities!=input.required_capabilities||decoded.value.plugins.size()!=1||decoded.value.plugins[0].permissions!=input.plugins[0].permissions||decoded.value.plugins[0].limits!=input.plugins[0].limits){std::cerr<<"FAIL native manifest encode roundtrip\n";return 1;}
 std::cout<<"Native manifest encode cases: 1 passed, 0 failed\n";return 0;
}
