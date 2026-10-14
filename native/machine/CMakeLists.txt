set(SC_MACHINE_SOURCES
  src/machine_service.cpp src/machine_config.cpp src/connection_state.cpp
  src/request_policy.cpp src/capabilities.cpp src/command_arbiter.cpp
  src/delivery_state.cpp src/telemetry_store.cpp src/polling_scheduler.cpp
  src/units.cpp src/jobs.cpp src/board_paths.cpp src/diagnostics.cpp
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
    add_executable(sc_machine_tests tests/machine_tests.cpp)
    target_compile_features(sc_machine_tests PRIVATE cxx_std_17)
    target_include_directories(sc_machine_tests PRIVATE src)
    target_link_libraries(sc_machine_tests PRIVATE sc_machine)
    add_test(NAME sc_machine_regressions COMMAND sc_machine_tests)
  endif()
endif()
