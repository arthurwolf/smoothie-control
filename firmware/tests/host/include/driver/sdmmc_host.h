#pragma once
#include <driver/gpio.h>
#include <sdmmc_cmd.h>
struct sdmmc_slot_config_t { int width; gpio_num_t clk, cmd, d0; };
#define SDMMC_HOST_DEFAULT() sdmmc_host_t{}
#define SDMMC_SLOT_CONFIG_DEFAULT() sdmmc_slot_config_t{}
