idf_build_get_property(idf_path IDF_PATH)
if(IDF_TARGET STREQUAL "esp32s3")
    idf_component_register(SRCS "${CMAKE_CURRENT_LIST_DIR}/bootloader_start.c" REQUIRES bootloader bootloader_support)
    target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../recovery/include")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        SC_IDF_BOOTLOADER_START="${idf_path}/components/bootloader/subproject/main/bootloader_start.c")
else()
    # Recovery is S3-only; preserve the vendor bootloader for the shared C6.
    idf_component_register(SRCS "${idf_path}/components/bootloader/subproject/main/bootloader_start.c"
        REQUIRES bootloader bootloader_support)
endif()
idf_build_get_property(scripts BOOTLOADER_LINKER_SCRIPT)
target_linker_script(${COMPONENT_LIB} INTERFACE "${scripts}")
