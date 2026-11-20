#pragma once
#include <sdmmc_cmd.h>
#include <driver/gpio.h>
struct sdspi_device_config_t {int host_id;gpio_num_t gpio_cs;};
#define SDSPI_HOST_DEFAULT() sdmmc_host_t{}
#define SDSPI_DEVICE_CONFIG_DEFAULT() sdspi_device_config_t{}
#define SDSPI_SLOT_NO_CS (-1)
esp_err_t sdspi_host_do_transaction(int,sdmmc_command_t*);
