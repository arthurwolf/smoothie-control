# Components shared by every target. The ESP32-S3 additionally has PSRAM, native USB (TinyUSB composite device) and the
# ST77916 round panel driver; the ESP32-C6 has none of them (its panel and touch drivers are in this component).
set(sc_requires sc_contracts sc_core heap pthread spi_flash esp_timer esp_lcd esp_driver_gpio esp_driver_i2c
    esp_driver_usb_serial_jtag esp_driver_spi esp_driver_ledc esp_driver_sdspi esp_driver_uart esp_driver_i2s esp_adc fatfs sdmmc
    nvs_flash wear_levelling esp_wifi esp_netif esp_event esp_http_client esp_websocket_client
    app_update esp_app_format mbedtls http_parser lwip lvgl)
if(IDF_TARGET STREQUAL "esp32s3")
    list(APPEND sc_requires esp_psram usb espressif__tinyusb esp_lcd_st77916)
endif()
idf_component_register(
    SRC_DIRS board display input storage transport audio update system
    INCLUDE_DIRS include
    REQUIRES ${sc_requires})
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
    target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)
    if(IDF_TARGET STREQUAL "esp32s3")
        idf_component_get_property(tusb_lib espressif__tinyusb COMPONENT_LIB)
        target_include_directories(${tusb_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/include")
    endif()
    if(CONFIG_SC_HOT_PATH_OPTIMIZE)
        # The image stays -Os (composite USB plus dual OTA slots); only code that runs per strip or per scene is -O2.
        # Source options come after the component's -Os, so they win. Sources of other components need
        # TARGET_DIRECTORY, otherwise the property is silently set in this directory and never reaches their target.
        # -O2 enables flow-sensitive diagnostics that -Os does not report; keep them visible but not fatal.
        set(sc_hot_options -O2 -Wno-error=maybe-uninitialized -Wno-error=array-bounds -Wno-error=stringop-overflow)
        file(GLOB sc_display_sources "${CMAKE_CURRENT_LIST_DIR}/display/*.cpp")
        set_property(SOURCE ${sc_display_sources} APPEND PROPERTY COMPILE_OPTIONS ${sc_hot_options})

        idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
        get_target_property(lvgl_sources ${lvgl_lib} SOURCES)
        set(lvgl_hot_pattern "/src/draw/sw/|/src/draw/lv_draw[a-z_]*\\.c$|/src/core/lv_refr\\.c$|/src/font/lv_font_fmt_txt\\.c$|/src/misc/(lv_area|lv_color|lv_math)\\.c$|/src/stdlib/builtin/lv_string_builtin\\.c$")
        set(lvgl_hot_sources "")
        foreach(lvgl_source IN LISTS lvgl_sources)
            if(lvgl_source MATCHES "${lvgl_hot_pattern}")
                list(APPEND lvgl_hot_sources "${lvgl_source}")
            endif()
        endforeach()
        if(lvgl_hot_sources)
            set_property(SOURCE ${lvgl_hot_sources} TARGET_DIRECTORY ${lvgl_lib} APPEND PROPERTY COMPILE_OPTIONS ${sc_hot_options})
        else()
            message(WARNING "SC_HOT_PATH_OPTIMIZE: no LVGL drawing sources matched; LVGL stays -Os")
        endif()

        idf_component_get_property(core_lib sc_core COMPONENT_LIB)
        get_target_property(core_sources ${core_lib} SOURCES)
        set(core_hot_sources "")
        foreach(core_source IN LISTS core_sources)
            if(core_source MATCHES "/(layout|scene_cache|draw_eval|draw_geometry|draw_decoder|runtime|invalidation|part_style|theme|template|decorations)\\.cpp$")
                list(APPEND core_hot_sources "${core_source}")
            endif()
        endforeach()
        if(core_hot_sources)
            set_property(SOURCE ${core_hot_sources} TARGET_DIRECTORY ${core_lib} APPEND PROPERTY COMPILE_OPTIONS ${sc_hot_options})
        endif()
    endif()
endif()
# Demo screens, interface sets, fonts and icons are not linked into the image: they are read from the SD card.
