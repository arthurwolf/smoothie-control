idf_component_register(SRCS platform_primitives.test.cpp
    ../../../components/sc_platform/system/allocation.cpp
    ../../../components/sc_platform/system/executor.cpp
    ../../../components/sc_platform/transport/endpoint.cpp
    INCLUDE_DIRS ../../../components/sc_platform/include
        ../../../../contracts/native/include
    REQUIRES unity esp_timer heap pthread esp_psram http_parser lwip)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
endif()
