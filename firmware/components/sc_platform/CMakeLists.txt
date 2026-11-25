# Components shared by every target. The ESP32-S3 additionally has PSRAM, native USB (TinyUSB composite device) and the
# ST77916 round panel driver; the ESP32-C6 has none of them (its panel and touch drivers are in this component).
set(sc_requires sc_contracts sc_core heap pthread spi_flash esp_partition esp_timer esp_lcd esp_driver_gpio esp_driver_i2c
    esp_driver_usb_serial_jtag esp_driver_spi esp_driver_ledc esp_driver_sdspi esp_driver_uart esp_driver_i2s esp_adc fatfs sdmmc
    nvs_flash wear_levelling esp_wifi esp_netif esp_event esp_eth esp_http_client esp_websocket_client esp_http_server
    app_update esp_app_format esp_rom mbedtls http_parser lwip lvgl)
if(IDF_TARGET STREQUAL "esp32s3")
    list(APPEND sc_requires esp_psram usb espressif__tinyusb esp_lcd_st77916 esp_driver_sdmmc)
endif()
idf_component_register(
    SRC_DIRS board display input storage transport audio update system
    EMBED_TXTFILES "web/console.html"
    INCLUDE_DIRS include
    REQUIRES ${sc_requires})
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../recovery/include")
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
    target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)
    if(CONFIG_SC_BOARD_EMULATED)
        # QEMU has no battery-backed clock. Seed UTC from this remote build so
        # normal certificate validity checks work without disabling verification.
        string(TIMESTAMP sc_emulator_epoch "%s" UTC)
        target_compile_definitions(${COMPONENT_LIB} PRIVATE SC_EMULATOR_BUILD_EPOCH=${sc_emulator_epoch})
    endif()
    if(SC_EMULATED_NO_SD)
        if(NOT CONFIG_SC_BOARD_EMULATED)
            message(FATAL_ERROR "SC_EMULATED_NO_SD requires the virtual board")
        endif()
        target_compile_definitions(${COMPONENT_LIB} PRIVATE SC_EMULATED_NO_SD=1)
    endif()
    if(IDF_TARGET STREQUAL "esp32c6" OR IDF_TARGET STREQUAL "esp32s3")
        # The authored demo remains available without an SD card. Compress S3
        # members independently so ordinary bounded file reads need no archive
        # extraction, writable filesystem, or full-package RAM allocation.
        get_filename_component(sc_repo_root "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
        if(IDF_TARGET STREQUAL "esp32c6")
            set(sc_demo_source "${sc_repo_root}/demos/c6-compact")
            set(sc_demo_options --compact-theme)
        else()
            set(sc_demo_source "${sc_repo_root}/demos/3d-printer")
            set(sc_demo_options --compress)
        endif()
        if(IDF_TARGET STREQUAL "esp32s3")
            # Plan Task 4.4: embed the demo screens and the system screens (firmware/content/system) as packs for this
            # board's own target. sc-compile is the host build of the same compiler sources (native/core/CMakeLists.txt
            # SC_COMPILER_SOURCES), built here with the build machine's g++; a board without a target key (the
            # unconfigured default) embeds no packs.
            set(sc_board_symbol "")
            foreach(sc_symbol WS_ORIGINAL_TOUCH WS_185B CROWPANEL_ADVANCE_50 WS_349_BAR WS_241_AMOLED EMULATED)
                if(CONFIG_SC_BOARD_${sc_symbol})
                    set(sc_board_symbol ${sc_symbol})
                endif()
            endforeach()
            set(sc_pack_target "")
            set(sc_board_options "")
            if(CONFIG_SC_EMULATED_SHORT_RECTANGLE)
                # Nested variant of the emulated board branch in profiles.cpp (640x172 instead of round 360).
                list(APPEND sc_board_options --option CONFIG_SC_EMULATED_SHORT_RECTANGLE)
            endif()
            if(sc_board_symbol)
                execute_process(
                    COMMAND python3 "${sc_repo_root}/firmware/tools/list_targets.py" --for-config ${sc_board_symbol}
                            ${sc_board_options}
                    OUTPUT_VARIABLE sc_pack_target OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE sc_targets_result)
                if(NOT sc_targets_result EQUAL 0)
                    message(FATAL_ERROR "list_targets.py failed for ${sc_board_symbol}")
                endif()
            endif()
            if(sc_pack_target)
                file(STRINGS "${sc_repo_root}/native/core/CMakeLists.txt" sc_compiler_lists
                     REGEX "^set\\((SC_COMPILER_SOURCES|SC_GENERATED_REGISTRY_SOURCES) ")
                set(sc_compiler_host_sources "")
                foreach(sc_line IN LISTS sc_compiler_lists)
                    string(REGEX REPLACE "^set\\([A-Z_]+ (.*)\\)$" "\\1" sc_line "${sc_line}")
                    separate_arguments(sc_line UNIX_COMMAND "${sc_line}")
                    foreach(sc_source IN LISTS sc_line)
                        list(APPEND sc_compiler_host_sources "${sc_repo_root}/native/core/${sc_source}")
                    endforeach()
                endforeach()
                set(sc_compiler "${CMAKE_BINARY_DIR}/sc-compile-host")
                execute_process(
                    COMMAND /usr/bin/g++ -std=c++17 -O1 -ffp-contract=off "-I${sc_repo_root}/contracts/native/include"
                            "-I${sc_repo_root}/native/core/include" "-I${sc_repo_root}/native/core/src"
                            "-DSC_BOARD_TARGETS=\"${sc_pack_target}\"" "${sc_repo_root}/tools/screen-compiler/main.cpp"
                            ${sc_compiler_host_sources} -o "${sc_compiler}"
                    RESULT_VARIABLE sc_compiler_result ERROR_VARIABLE sc_compiler_error)
                if(NOT sc_compiler_result EQUAL 0)
                    message(FATAL_ERROR "Building sc-compile for the embedded packs failed: ${sc_compiler_error}")
                endif()
                list(APPEND sc_demo_options --compiler "${sc_compiler}" --target ${sc_pack_target})
            endif()
        endif()
        execute_process(
            COMMAND python3 "${sc_repo_root}/firmware/tools/embed_demo.py" "${sc_demo_source}"
                    "${CMAKE_BINARY_DIR}/builtin_demo.generated.hpp" ${sc_demo_options}
            RESULT_VARIABLE sc_embed_result OUTPUT_VARIABLE sc_embed_output ERROR_VARIABLE sc_embed_error)
        if(NOT sc_embed_result EQUAL 0)
            message(FATAL_ERROR "embed_demo.py failed: ${sc_embed_error}")
        endif()
        message(STATUS "embed_demo.py: ${sc_embed_output}")
        target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_BINARY_DIR}")
        target_compile_definitions(${COMPONENT_LIB} PUBLIC SC_EMBEDDED_DEMO=1)
    endif()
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
        # The LVGL allocator hook runs for every object, style, draw task and layer buffer.
        list(APPEND sc_display_sources "${CMAKE_CURRENT_LIST_DIR}/system/lvgl_allocator.cpp")
        set_property(SOURCE ${sc_display_sources} APPEND PROPERTY COMPILE_OPTIONS ${sc_hot_options})

        idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
        get_target_property(lvgl_sources ${lvgl_lib} SOURCES)
        # Beyond the drawing code itself: text/UTF-8 iteration, font dispatch, style lookup, the allocator wrapper, the
        # image decoder front end and the image caches are all called per glyph, per draw task or per image.
        set(lvgl_hot_pattern "/src/draw/sw/|/src/draw/lv_draw[a-z_]*\\.c$|/src/draw/lv_image_decoder\\.c$|/src/core/lv_refr\\.c$|/src/font/(lv_font|lv_font_fmt_txt)\\.c$|/src/misc/(lv_area|lv_color|lv_math|lv_text|lv_style|lv_ll|lv_event)\\.c$|/src/misc/cache/|/src/stdlib/lv_mem\\.c$|/src/stdlib/builtin/lv_string_builtin\\.c$")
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
            if(core_source MATCHES "/(layout|scene_cache|draw_eval|draw_geometry|draw_decoder|runtime|invalidation|part_style|theme|template|decorations|bindings|binding_functions|formatting|components|content_decode)\\.cpp$")
                list(APPEND core_hot_sources "${core_source}")
            endif()
        endforeach()
        if(core_hot_sources)
            set_property(SOURCE ${core_hot_sources} TARGET_DIRECTORY ${core_lib} APPEND PROPERTY COMPILE_OPTIONS ${sc_hot_options})
        endif()
    endif()
endif()
# Demo screens, interface sets, fonts and icons are not linked into the image: they are read from the SD card.
