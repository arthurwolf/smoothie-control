// NativeCompilerBackend (plan Task 4.2): the screen compiler linked into the firmware.
#include "sc_platform/compile_service.hpp"

namespace smoothie_control::platform {
CompileResult NativeCompilerBackend::compile(const CompileInput& input) {
    CompileInput filled = input;
    if (!filled.registry) filled.registry = &generated_component_registry();
    if (!filled.registry_sha256) filled.registry_sha256 = generated_registry_sha256_bytes();
    return compile_source(filled);
}
}  // namespace smoothie_control::platform
