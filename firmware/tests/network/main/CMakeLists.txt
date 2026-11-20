idf_component_register(SRCS network.test.cpp
    ../../../components/sc_platform/transport/emulated_network.cpp
    ../../../components/sc_platform/transport/network.cpp
    ../../../components/sc_platform/transport/http_get.cpp
    ../../../components/sc_platform/system/executor.cpp
    ../../../components/sc_platform/system/allocation.cpp
    INCLUDE_DIRS ../../../components/sc_platform/include ../../../../contracts/native/include
    REQUIRES esp_timer esp_wifi esp_netif esp_event esp_eth esp_http_client mbedtls pthread)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
endif()
