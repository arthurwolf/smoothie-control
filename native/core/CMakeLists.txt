# Source split (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md Task 3.3, checked with
# qualification/source_split.sh): SC_COMPILER_SOURCES is closed under linking (YAML decode, component expansion,
# validation, pack codec, compiler) and does not contain the layout/scene engine. SC_CORE_RUNTIME_SOURCES is everything the
# runtime links today, still including the YAML decoder (the runtime decodes YAML until packs are wired in, Phase 4).
# SC_CORE_SOURCES (both) is what the firmware, the Wasm engine and the qualification build, unchanged until Task 6.6.
set(SC_COMPILER_ONLY_SOURCES src/screen_compiler.cpp src/screen_customization.cpp)
set(SC_CORE_RUNTIME_SOURCES src/content.cpp src/content_decode.cpp src/content_encode.cpp src/typed_validation.cpp src/bindings.cpp src/binding_functions.cpp src/formatting.cpp src/layout.cpp src/decorations.cpp src/invalidation.cpp src/scene_cache.cpp src/input.cpp src/gesture_configuration.cpp src/runtime.cpp src/screen_ai_edit.cpp src/change_triggers.cpp src/change_trigger_decode.cpp src/navigation_graph.cpp src/definition_cache.cpp src/theme.cpp src/sha256.cpp src/draw_geometry.cpp src/draw_decoder.cpp src/draw_eval.cpp src/svg_parser.cpp src/part_style.cpp src/components.cpp src/template.cpp src/json_text.cpp src/generated_registry.cpp src/registry_binary.cpp src/screen_pack.cpp src/registry_json.cpp src/interface_metadata.cpp)
set(SC_CORE_SOURCES ${SC_CORE_RUNTIME_SOURCES} ${SC_COMPILER_ONLY_SOURCES})
# The compiler takes its registry from the caller; the CLI adds SC_GENERATED_REGISTRY_SOURCES (the embedded registry).
set(SC_GENERATED_REGISTRY_SOURCES src/generated_registry.cpp src/registry_binary.cpp)
set(SC_COMPILER_SOURCES src/screen_compiler.cpp src/screen_customization.cpp src/screen_pack.cpp src/content.cpp src/content_decode.cpp src/content_encode.cpp src/change_trigger_decode.cpp src/typed_validation.cpp src/bindings.cpp src/binding_functions.cpp src/formatting.cpp src/gesture_configuration.cpp src/theme.cpp src/sha256.cpp src/draw_geometry.cpp src/draw_decoder.cpp src/svg_parser.cpp src/components.cpp src/template.cpp src/json_text.cpp)
if(COMMAND idf_component_register)
  idf_component_register(SRCS ${SC_CORE_SOURCES} INCLUDE_DIRS "include" PRIV_INCLUDE_DIRS "src" REQUIRES sc_contracts)
  target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
  if(CONFIG_SC_DEBUG_TRACE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE SC_ENGINE_DISPATCH_PROFILE=1)
  endif()
  # Keep drawing and expression math identical across native and WebAssembly hosts.
  target_compile_options(${COMPONENT_LIB} PRIVATE -ffp-contract=off -fstack-usage)
  # The S3 runtime translation unit can exceed the Xtensa L32R literal reach.
  # Let the assembler place pools within large functions; the portable engine
  # and its floating-point settings remain unchanged on every host.
  if(CONFIG_IDF_TARGET_ESP32S3)
    set_property(SOURCE src/runtime.cpp APPEND PROPERTY COMPILE_OPTIONS -mauto-litpools)
  endif()
else()
  add_library(sc_core ${SC_CORE_SOURCES})
  target_include_directories(sc_core PUBLIC include PRIVATE src)
  target_link_libraries(sc_core PUBLIC sc_contracts)
  target_compile_features(sc_core PUBLIC cxx_std_17)
  target_compile_options(sc_core PRIVATE -ffp-contract=off)
  foreach(library sc_compiler sc_core_runtime)
    if(library STREQUAL sc_compiler)
      add_library(${library} ${SC_COMPILER_SOURCES})
    else()
      add_library(${library} ${SC_CORE_RUNTIME_SOURCES})
    endif()
    target_include_directories(${library} PUBLIC include PRIVATE src)
    target_link_libraries(${library} PUBLIC sc_contracts)
    target_compile_features(${library} PUBLIC cxx_std_17)
    target_compile_options(${library} PRIVATE -ffp-contract=off)
  endforeach()
endif()
