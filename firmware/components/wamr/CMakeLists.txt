# PSRAM exists on the ESP32-S3 only; the ESP32-C6 (RISC-V) runs the interpreter from internal RAM when its arena fits.
if(IDF_TARGET STREQUAL "esp32s3")
    set(wamr_requires esp_timer esp_psram pthread)
    set(WAMR_BUILD_TARGET "XTENSA")
else()
    set(wamr_requires esp_timer pthread)
    set(WAMR_BUILD_TARGET "RISCV32")
endif()
# IDF dependency discovery evaluates manifests in script mode first. Upstream
# WAMR enables ASM/compiler probes, so defer it until real target construction.
if(CMAKE_BUILD_EARLY_EXPANSION)
    idf_component_register(REQUIRES ${wamr_requires})
    return()
endif()
# WAMR source is a separately supplied, reviewed dependency, never downloaded here.
if(NOT DEFINED WAMR_ROOT OR NOT EXISTS "${WAMR_ROOT}/build-scripts/runtime_lib.cmake")
    message(FATAL_ERROR "Supply reviewed WAMR-2.4.4 source through WAMR_ROOT; no implicit fetch")
endif()
set(WAMR_ROOT_DIR "${WAMR_ROOT}")
set(WAMR_BUILD_PLATFORM "esp-idf")
set(WAMR_BUILD_INTERP 1)
set(WAMR_BUILD_FAST_INTERP 0)
set(WAMR_BUILD_AOT 0)
set(WAMR_BUILD_JIT 0)
set(WAMR_BUILD_FAST_JIT 0)
set(WAMR_BUILD_LIBC_WASI 0)
set(WAMR_BUILD_LIBC_BUILTIN 0)
set(WAMR_BUILD_MULTI_MODULE 0)
set(WAMR_BUILD_SHARED_MEMORY 0)
set(WAMR_BUILD_LIB_PTHREAD 0)
set(WAMR_BUILD_THREAD_MGR 0)
set(WAMR_BUILD_SIMD 0)
set(WAMR_BUILD_GC 0)
include("${WAMR_ROOT}/build-scripts/runtime_lib.cmake")
idf_component_register(SRCS ${WAMR_RUNTIME_LIB_SOURCE}
    INCLUDE_DIRS "${WAMR_ROOT}/core/iwasm/include"
    PRIV_INCLUDE_DIRS "${WAMR_ROOT}/core/shared/platform/esp-idf"
    REQUIRES ${wamr_requires})
# The adapter must see the same interpreter feature contract as the engine.
# These public definitions travel through sc_plugins REQUIRES wamr.
target_compile_definitions(${COMPONENT_LIB} PUBLIC BH_PLATFORM_ESP_IDF=1
    WASM_ENABLE_INTERP=1 WASM_ENABLE_FAST_INTERP=0 WASM_ENABLE_AOT=0
    WASM_ENABLE_JIT=0 WASM_ENABLE_FAST_JIT=0 WASM_ENABLE_LIBC_WASI=0
    WASM_ENABLE_LIBC_BUILTIN=0 WASM_ENABLE_MULTI_MODULE=0
    WASM_ENABLE_SHARED_MEMORY=0 WASM_ENABLE_LIB_PTHREAD=0
    WASM_ENABLE_THREAD_MGR=0 WASM_ENABLE_SIMD=0 WASM_ENABLE_GC=0)
