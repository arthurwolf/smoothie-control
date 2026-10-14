idf_component_register(
    SRC_DIRS board display input storage transport audio update system
    INCLUDE_DIRS include
    REQUIRES sc_contracts sc_core heap pthread spi_flash esp_timer esp_lcd esp_driver_gpio esp_driver_i2c
        esp_driver_spi esp_driver_ledc esp_driver_sdspi esp_psram esp_driver_uart esp_driver_i2s esp_adc fatfs sdmmc
        nvs_flash esp_wifi esp_netif esp_event esp_http_client esp_websocket_client
        app_update mbedtls http_parser lwip lvgl esp_lcd_st77916)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
endif()
