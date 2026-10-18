cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(smoothie_control_platform_tests)
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
# LVGL 9.2.2 has no Kconfig entry for the memfs drive letter.
target_compile_definitions(${lvgl_lib} PUBLIC LV_USE_FS_MEMFS=1 LV_FS_MEMFS_LETTER=77)
