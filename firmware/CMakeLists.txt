cmake_minimum_required(VERSION 3.16)
# Chip target: esp32s3 (round Waveshare ESP32-S3-Touch-LCD-1.85, default) or esp32c6 (square Waveshare
# ESP32-C6-Touch-AMOLED-2.16). Select with -DSC_TARGET=esp32c6; each target has its own build directory and sdkconfig.
set(SC_TARGET "esp32s3" CACHE STRING "Chip target: esp32s3 or esp32c6")
set_property(CACHE SC_TARGET PROPERTY STRINGS esp32s3 esp32c6)
if(NOT SC_TARGET STREQUAL "esp32s3" AND NOT SC_TARGET STREQUAL "esp32c6")
    message(FATAL_ERROR "SC_TARGET must be esp32s3 or esp32c6, not '${SC_TARGET}'")
endif()
set(IDF_TARGET ${SC_TARGET})
# IDF derives component names from directory basenames. Task-owned symlinks
# register the canonical libraries under frozen sc_* names without source copies.
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/components/sc_contracts"
    "${CMAKE_CURRENT_LIST_DIR}/components/sc_core"
    "${CMAKE_CURRENT_LIST_DIR}/components/sc_plugins"
    "${CMAKE_CURRENT_LIST_DIR}/components/sc_machine")
# Build profile: "latency" (default) stacks sdkconfig.latency.defaults on top of the defaults the caller passed
# (or sdkconfig.defaults); "debug" keeps the defaults unchanged. Later files override earlier ones.
set(SC_BUILD_PROFILE "latency" CACHE STRING "Build profile: latency or debug")
set_property(CACHE SC_BUILD_PROFILE PROPERTY STRINGS latency debug)
if(NOT SC_BUILD_PROFILE STREQUAL "latency" AND NOT SC_BUILD_PROFILE STREQUAL "debug")
    message(FATAL_ERROR "SC_BUILD_PROFILE must be latency or debug, not '${SC_BUILD_PROFILE}'")
endif()
# Defaults stack, later files override earlier ones: caller's defaults (or sdkconfig.defaults), the per-target keys,
# then in the latency profile the latency keys and the per-target latency keys.
if(NOT DEFINED SDKCONFIG_DEFAULTS AND DEFINED ENV{SDKCONFIG_DEFAULTS})
    set(SDKCONFIG_DEFAULTS "$ENV{SDKCONFIG_DEFAULTS}")
endif()
# Order: shared defaults, per-target keys, then the caller's variant file (emulator, debug, size) so it still wins.
set(SC_BASE_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")
set(SC_TARGET_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.${SC_TARGET}.defaults")
if(DEFINED SDKCONFIG_DEFAULTS)
    get_filename_component(SC_CALLER_DEFAULTS "${SDKCONFIG_DEFAULTS}" REALPATH)
    get_filename_component(SC_BASE_REAL "${SC_BASE_DEFAULTS}" REALPATH)
endif()
if(NOT DEFINED SDKCONFIG_DEFAULTS OR "${SC_CALLER_DEFAULTS}" STREQUAL "${SC_BASE_REAL}")
    set(SDKCONFIG_DEFAULTS "${SC_BASE_DEFAULTS};${SC_TARGET_DEFAULTS}")
else()
    # A variant file (emulator, debug, size) is the shared defaults plus extra keys; it comes last so those keys win.
    set(SDKCONFIG_DEFAULTS "${SC_BASE_DEFAULTS};${SC_TARGET_DEFAULTS};${SDKCONFIG_DEFAULTS}")
endif()
if(SC_BUILD_PROFILE STREQUAL "latency")
    list(APPEND SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.latency.defaults")
    if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.latency.${SC_TARGET}.defaults")
        list(APPEND SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.latency.${SC_TARGET}.defaults")
    endif()
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# IDF serializes build properties into its isolated requirements script; cache
# variables are not inherited there. Supply the reviewed external source once
# at the composition root so canonical native components see the same path.
if(NOT DEFINED WAMR_ROOT AND DEFINED ENV{WAMR_ROOT})
    set(WAMR_ROOT "$ENV{WAMR_ROOT}")
endif()
if(NOT DEFINED WAMR_ROOT OR NOT EXISTS "${WAMR_ROOT}/build-scripts/runtime_lib.cmake")
    message(FATAL_ERROR "Supply reviewed WAMR-2.4.4 sources through WAMR_ROOT")
endif()
idf_build_set_property(WAMR_ROOT "${WAMR_ROOT}")
project(smoothie_control_panel)
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
# LVGL 9.2.2 has no Kconfig entry for the memfs drive letter. Export the same
# configuration to LVGL and its consumers so SD-backed font loading uses M:.
target_compile_definitions(${lvgl_lib} PUBLIC LV_USE_FS_MEMFS=1 LV_FS_MEMFS_LETTER=77)

# The portable core uses compact statement formatting, also accepted by its
# host qualification. Keep this stylistic warning visible without making it
# fatal in the ESP-IDF consumer; type/switch/return diagnostics remain errors.
target_compile_options(__idf_sc_core PRIVATE -Wno-error=misleading-indentation)
