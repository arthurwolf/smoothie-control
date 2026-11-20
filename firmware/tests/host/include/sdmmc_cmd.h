#pragma once
struct sdmmc_card_t {};struct sdmmc_command_t {int opcode=0;};
#include <esp_err.h>
struct sdmmc_host_t {int slot;int max_freq_khz;esp_err_t (*do_transaction)(int,sdmmc_command_t*);};
