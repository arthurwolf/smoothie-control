idf_component_register(SRCS platform_primitives.test.cpp signed_approval.test.cpp headless_renderer.test.cpp screen_decode_stack.test.cpp probe_projection.test.cpp
    ../../../components/sc_platform/system/allocation.cpp
    ../../../components/sc_platform/system/lvgl_allocator.cpp
    ../../../components/sc_platform/system/boot_trace.cpp
    ../../../components/sc_platform/system/executor.cpp
    ../../../components/sc_platform/transport/endpoint.cpp
    ../../../components/sc_platform/update/trust.cpp
    ../../../components/sc_platform/display/raster.cpp
    ../../../components/sc_platform/display/draw_extensions.cpp
    ../../../components/sc_platform/display/render.cpp
    ../../../components/sc_platform/display/sd_fonts.cpp
    ../../../components/sc_platform/display/present.cpp
    ../../../components/sc_platform/display/editor.cpp
    ../../../components/sc_platform/display/entry_model.cpp
    ../../../components/sc_platform/display/dialog.cpp
    INCLUDE_DIRS ../../../components/sc_platform/include
        ../../../../contracts/native/include
    REQUIRES unity esp_timer heap pthread esp_psram http_parser lwip app_update mbedtls esp_driver_i2c esp_driver_spi esp_driver_gpio esp_lcd nvs_flash sdmmc lvgl sc_core
    WHOLE_ARCHIVE)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
    target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=lv_malloc")
endif()

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    # Embed one actual authored icon in the private test build, never a copied
    # or approximated product asset in the source tree.
    set(icon_source "${CMAKE_CURRENT_LIST_DIR}/../../../../demos/3d-printer/icons/home.png")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${icon_source}")
    file(READ "${icon_source}" icon_hex HEX)
    string(REGEX REPLACE "(..)" "0x\\1," icon_bytes "${icon_hex}")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/test_home_png.hpp" "static const uint8_t test_home_png[]={${icon_bytes}};\n")
    target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endif()

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(review "${CMAKE_CURRENT_LIST_DIR}/../../../../examples/shared-screens/machine-v1/probing/review.yaml")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${review}")
    file(READ "${review}" review_yaml)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/test_review.hpp" "static constexpr char review_yaml[]=R\"review(${review_yaml})review\";\n")
endif()
