idf_component_register(SRCS app_main.cpp composition.cpp editor_service.cpp plugin_bridge.cpp content_background.cpp screen_packs.cpp host_services.cpp sd_firmware.cpp gesture_settings.cpp favorite_settings.cpp probe_settings.cpp probe_archive.cpp preference_targets.cpp INCLUDE_DIRS .
    REQUIRES sc_platform sc_core sc_plugins sc_machine sc_contracts)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
    target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)
    # Emulation only: flash the read-only SD overlay (tools/pack_emulated_content.py) into the "content" partition.
    if(CONFIG_SC_BOARD_EMULATED AND DEFINED ENV{SC_EMULATED_CONTENT_IMAGE})
        esptool_py_flash_to_partition(flash "content" "$ENV{SC_EMULATED_CONTENT_IMAGE}")
    endif()
endif()
