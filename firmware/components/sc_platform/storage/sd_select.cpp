#include "sc_platform/sd_select.hpp"
#include <cstring>
#include <driver/sdspi_host.h>
namespace smoothie_control::platform {
SdSelect* SdSelect::registered_=nullptr;
Status SdSelect::initialize(){
    if(registered_)return Status::failure("sd_host_busy","Only one expander SD host may be registered");
    spi_device_interface_config_t config{};config.clock_speed_hz=400000;config.mode=0;config.spics_io_num=-1;config.queue_size=1;
    auto s=idf_status(spi_bus_add_device(kSdSpiHost,&config,&clocks_),"SD idle clock device");if(!s.ok())return s;
    s=board_.set_pin(board_.profile().sd_cs,false);if(!s.ok()){shutdown();return s;}
    registered_=this;return {};
}
Status SdSelect::idle_clocks(size_t bytes){
    std::array<uint8_t,10> idle;idle.fill(0xff);
    spi_transaction_t transaction{};transaction.length=std::min(bytes,idle.size())*8;transaction.tx_buffer=idle.data();
    return idf_status(spi_device_polling_transmit(clocks_,&transaction),"SD idle clocks");
}
esp_err_t SdSelect::transaction(int slot,sdmmc_command_t* command){
    auto* self=registered_;if(!self||!command)return ESP_ERR_INVALID_STATE;
    std::lock_guard<std::mutex> lock(self->mutex_);
    auto s=self->board_.set_pin(self->board_.profile().sd_cs,false);if(!s.ok())return ESP_FAIL;
    // SD startup requires >=74 clocks with CS high before CMD0.
    if(command->opcode==0){s=self->idle_clocks(10);if(!s.ok())return ESP_FAIL;}
    s=self->board_.set_pin(self->board_.profile().sd_cs,true);if(!s.ok())return ESP_FAIL;
    const esp_err_t result=sdspi_host_do_transaction(slot,command);
    const auto release=self->board_.set_pin(self->board_.profile().sd_cs,false);
    // Do not clock an SD card while its physical select state is uncertain.
    if(!release.ok())return result!=ESP_OK?result:ESP_FAIL;
    // A trailing high-CS byte releases MISO; the dedicated host cannot be shared
    // with another peripheral until this adapter is deinitialized.
    const auto clocks=self->idle_clocks(1);
    return result!=ESP_OK?result:(!clocks.ok()?ESP_FAIL:ESP_OK);
}
Status SdSelect::shutdown(){
    std::lock_guard<std::mutex> lock(mutex_);
    if(clocks_){auto s=idf_status(spi_bus_remove_device(clocks_),"SD clock device release");if(!s.ok())return s;clocks_=nullptr;}
    if(registered_==this)registered_=nullptr;
    return {};
}
}
