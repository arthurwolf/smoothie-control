#pragma once
#include "board.hpp"
#include <sdmmc_cmd.h>
namespace smoothie_control::platform {
// IDF's C host callback lacks a context pointer. A checked singleton registry is
// owned explicitly by RevisionStore and unregistered after FAT/host teardown.
class SdSelect {
    Board& board_;
    spi_device_handle_t clocks_=nullptr;
    static SdSelect* registered_;
    std::mutex mutex_;
    Status idle_clocks(size_t bytes);
public:
    explicit SdSelect(Board& board):board_(board){}
    ~SdSelect(){retain_until_detached([this]{return shutdown();});}
    Status initialize();
    Status shutdown();
    static esp_err_t transaction(int slot,sdmmc_command_t* command);
};
}
