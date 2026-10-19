cmake_minimum_required(VERSION 3.16)
set(IDF_TARGET esp32s3)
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
if(SC_BUILD_PROFILE STREQUAL "latency")
    if(NOT DEFINED SDKCONFIG_DEFAULTS AND DEFINED ENV{SDKCONFIG_DEFAULTS})
        set(SDKCONFIG_DEFAULTS "$ENV{SDKCONFIG_DEFAULTS}")
    endif()
    if(NOT DEFINED SDKCONFIG_DEFAULTS)
        set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")
    endif()
    list(APPEND SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.latency.defaults")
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
