if(SC_RECOVERY_FIXTURE)
    # Deliberately faulty OTA test image; never provision this as factory rescue.
    idf_component_register(SRCS "../tests/fault_fixture.cpp" "../../components/sc_platform/system/recovery_boot.cpp"
        INCLUDE_DIRS "../include" "../../components/sc_platform/include"
        REQUIRES app_update nvs_flash esp_timer esp_system)
else()
    idf_component_register(SRCS "rescue.c" INCLUDE_DIRS "../include"
        REQUIRES app_update nvs_flash esp_driver_usb_serial_jtag esp_timer mbedtls bootloader_support esp_system usb)
endif()
