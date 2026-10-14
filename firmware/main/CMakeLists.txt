idf_component_register(SRCS app_main.cpp composition.cpp INCLUDE_DIRS .
    REQUIRES sc_platform sc_core sc_plugins sc_machine sc_contracts)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
endif()
