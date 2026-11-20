cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../components/sc_contracts" "${CMAKE_CURRENT_LIST_DIR}/../../components/sc_core")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(smoothie_control_platform_tests)
# Match the size-focused diagnostic firmware when measuring decoder stack use.
target_compile_options(__idf_sc_core PRIVATE -Os -Wno-error=misleading-indentation)
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
# LVGL 9.2.2 has no Kconfig entry for the memfs drive letter.
target_compile_definitions(${lvgl_lib} PUBLIC LV_USE_FS_MEMFS=1 LV_FS_MEMFS_LETTER=77)
