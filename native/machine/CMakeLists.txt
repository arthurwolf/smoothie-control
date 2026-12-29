set(SC_MACHINE_SOURCES
  src/machine_service.cpp src/machine_config.cpp src/connection_state.cpp
  src/request_policy.cpp src/capabilities.cpp src/command_arbiter.cpp
  src/delivery_state.cpp src/host_observation.cpp src/telemetry_store.cpp src/polling_scheduler.cpp
  src/units.cpp src/probing.cpp src/probe_measurement.cpp src/probe_scan.cpp src/probe_bore.cpp src/probe_touch.cpp src/probe_write.cpp src/probe_path.cpp src/probe_run.cpp src/probe_history.cpp src/probe_session.cpp src/probe_channel.cpp src/jobs.cpp src/board_paths.cpp src/diagnostics.cpp
  src/protocol/profile_registry.cpp src/protocol/line_decoder.cpp
  src/protocol/response_assembler.cpp src/protocol/numeric_fields.cpp
  src/protocol/gcode_serializer.cpp src/protocol/smoothieware_v1.cpp
  src/protocol/smoothieware_v2.cpp src/protocol/supported_operations.cpp)
if(COMMAND idf_component_register)
  idf_component_register(SRCS ${SC_MACHINE_SOURCES} INCLUDE_DIRS "include" PRIV_INCLUDE_DIRS "src" REQUIRES sc_contracts)
  target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
else()
  add_library(sc_machine STATIC ${SC_MACHINE_SOURCES})
  target_compile_features(sc_machine PUBLIC cxx_std_17)
  target_include_directories(sc_machine PUBLIC include PRIVATE src)
  target_link_libraries(sc_machine PUBLIC sc_contracts)
  option(SC_MACHINE_BUILD_TESTS "Build portable machine regression executable" OFF)
  if(SC_MACHINE_BUILD_TESTS)
    enable_testing()
    add_executable(sc_machine_tests tests/machine_tests.cpp tests/intent_parity.cpp tests/telemetry_parity.cpp)
    target_compile_features(sc_machine_tests PRIVATE cxx_std_17)
    target_include_directories(sc_machine_tests PRIVATE src)
    target_link_libraries(sc_machine_tests PRIVATE sc_machine)
    add_test(NAME sc_machine_regressions COMMAND sc_machine_tests)
    add_executable(sc_machine_parity_trace tests/parity_trace.cpp ../core/src/json_text.cpp
      ../core/src/content_encode.cpp ../core/src/typed_validation.cpp
      ../core/src/content.cpp ../core/src/content_decode.cpp)
    target_include_directories(sc_machine_parity_trace PRIVATE src ../core/include ../core/src)
    target_compile_options(sc_machine_parity_trace PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(sc_machine_parity_trace PRIVATE -Wl,--gc-sections)
    target_link_libraries(sc_machine_parity_trace PRIVATE sc_machine)
    add_test(NAME sc_machine_shared_fixture COMMAND sc_machine_parity_trace "${CMAKE_CURRENT_SOURCE_DIR}/../../contracts/fixtures/machine-parity-v0.1.json")
  endif()
endif()
