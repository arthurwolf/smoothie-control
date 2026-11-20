#pragma once
#include <cstddef>
#include <esp_err.h>
using spi_device_handle_t=void*;
inline constexpr int SPI3_HOST=3;
inline constexpr int SPI2_HOST=2;
struct spi_device_interface_config_t { int clock_speed_hz=0,mode=0,spics_io_num=0,queue_size=0; };
struct spi_transaction_t { size_t length=0; const void* tx_buffer=nullptr; };
esp_err_t spi_bus_add_device(int,const spi_device_interface_config_t*,spi_device_handle_t*);
esp_err_t spi_bus_remove_device(spi_device_handle_t);
esp_err_t spi_device_polling_transmit(spi_device_handle_t,spi_transaction_t*);
