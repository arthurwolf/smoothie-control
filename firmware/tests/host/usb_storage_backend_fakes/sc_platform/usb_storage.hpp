#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "sc_platform/usb_storage_blocks.hpp"

struct sdmmc_card_t { struct { unsigned sector_size=512; unsigned capacity=16; } csd; };
namespace smoothie_control::platform {
struct Status {
    std::string code,message;
    bool ok()const{return code.empty();}
    static Status failure(const char* code,const char* message){return {code,message};}
};
enum class StorageState { absent, ready };
struct Volume {
    std::mutex mutex_;
    sdmmc_card_t* card_=nullptr;
    bool usb_sd_owned_=false,usb_flash_owned_=false;
    StorageState state_=StorageState::ready;
    unsigned mount_generation_=0;
    std::function<void()> reset_listener_;
    std::function<bool()> busy_probe_;
    bool flash_mounted_=false;
};
inline Status idf_status(int result,const char* message){return result==0?Status{}:Status{"idf_error",message};}
Status usb_storage_claim(uint8_t,bool);
Status usb_storage_claim_mode(uint8_t,bool,usb_blocks::HostMode);
}
