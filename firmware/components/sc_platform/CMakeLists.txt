idf_component_register(
    SRC_DIRS board display input storage transport audio update system
    INCLUDE_DIRS include
    REQUIRES sc_contracts sc_core heap pthread spi_flash esp_timer esp_lcd esp_driver_gpio esp_driver_i2c
        esp_driver_usb_serial_jtag esp_driver_spi esp_driver_ledc esp_driver_sdspi esp_psram esp_driver_uart esp_driver_i2s esp_adc fatfs sdmmc
        nvs_flash wear_levelling esp_wifi esp_netif esp_event esp_http_client esp_websocket_client
        usb espressif__tinyusb app_update esp_app_format mbedtls http_parser lwip lvgl esp_lcd_st77916)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
    target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)
    idf_component_get_property(tusb_lib espressif__tinyusb COMPONENT_LIB)
    target_include_directories(${tusb_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/include")
endif()
# Demo screens, interface sets, fonts and icons are not linked into the image: they are read from the SD card.
