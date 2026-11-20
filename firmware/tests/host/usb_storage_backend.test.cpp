#include "usb_storage_backend_fakes/fake_sdk.hpp"
#include "../../components/sc_platform/storage/usb_storage.cpp"
#include <cassert>
#include <iostream>
using namespace smoothie_control::platform;
void assert_initialized(Status status){
#if CONFIG_SC_DIAG_USB_SD_ONLY
    assert(status.code=="usb_storage_unavailable");
#else
    assert(status.ok());
#endif
}
void flash_mount_policy(){
    sdmmc_card_t card;Volume store;store.card_=&card;
    fake_disk::flash.fill(0xff);fake_disk::sd.fill(0x35);
    const auto flash_before=fake_disk::flash,sd_before=fake_disk::sd;
    fake_disk::flash_format_required=true;
#if CONFIG_SC_DIAG_USB_SD_ONLY
    assert(usb_storage_initialize(store).code=="usb_storage_unavailable");
    assert(fake_disk::flash_format_attempts.empty());
    assert(fake_disk::flash_partition_queries==0 && fake_disk::flash_partition_reads==0);
    assert(fake_disk::flash_formats==0 && builtin_file_queries==0 && builtin_theme_queries==0);
    assert(fake_disk::flash==flash_before);
    assert(usb_storage_info().find("/flash=absent")!=std::string::npos);
    assert(usb_storage_info().find("sd_reason=ready")!=std::string::npos);
    assert(usb_storage_claim_mode(0,true,usb_blocks::HostMode::read_only).ok());
    uint8_t read[4]{};assert(usb_storage_read(0,0,0,read,4)==4 && read[0]==0x35);
    assert(fake_disk::sd==sd_before && fake_disk::sd_writes==0);
#else
    (void)flash_before;(void)sd_before;
    assert(usb_storage_initialize(store).ok());
    assert(fake_disk::flash_format_attempts==std::vector<bool>{true});
    assert(fake_disk::flash_formats==1 && builtin_file_queries==1 && builtin_theme_queries==1);
#endif
    assert(usb_storage_shutdown().ok());
    fake_disk::flash_format_required=false;
    const auto failed_flash_before=fake_disk::flash;
    for(bool missing:{false,true}){
        fake_disk::flash_format_attempts.clear();fake_disk::flash_partition_present=!missing;
        fake_disk::flash_mount_error=37;
        const auto failed=usb_storage_initialize(store);
#if CONFIG_SC_DIAG_USB_SD_ONLY
        assert(failed.code=="usb_storage_unavailable");
        assert(fake_disk::flash_format_attempts.empty());
        assert(fake_disk::flash_partition_queries==0 && fake_disk::flash_partition_reads==0);
#else
        assert(failed.code==(missing?"usb_storage_unavailable":"idf_error"));
#endif
        assert(usb_storage_info().find("sd_reason=ready")!=std::string::npos);
        assert(usb_storage_info().find("/flash=absent")!=std::string::npos);
        assert(usb_storage_claim_mode(0,true,usb_blocks::HostMode::read_only).ok());
        uint8_t read[4]{};assert(usb_storage_read(0,0,0,read,4)==4 && read[0]==0x35);
        assert(fake_disk::sd==sd_before && fake_disk::flash==failed_flash_before);
#if CONFIG_SC_DIAG_USB_SD_ONLY
        assert(fake_disk::flash_formats==0 && builtin_file_queries==0 && builtin_theme_queries==0);
#endif
        assert(usb_storage_shutdown().ok());
    }
    fake_disk::flash_partition_present=true;fake_disk::flash_mount_error=ESP_OK;
    fake_disk::flash.fill(0);fake_disk::flash_format_attempts.clear();fake_disk::flash_formats=0;
    builtin_file_queries=builtin_theme_queries=0;fake_disk::sd_reads=0;
    fake_disk::flash_partition_queries=fake_disk::flash_partition_reads=0;
}
int main(){
    flash_mount_policy();
    {
        Volume missing;
#if CONFIG_SC_DIAG_USB_SD_ONLY
        assert(usb_storage_initialize(missing).code=="usb_storage_unavailable");
#else
        assert(usb_storage_initialize(missing).ok());
#endif
        assert(usb_storage_info().find("sd_reason=no_mounted_card")!=std::string::npos);
#if !CONFIG_SC_DIAG_USB_SD_ONLY
        assert(usb_storage_info().find("/flash=application")!=std::string::npos);
#endif
        assert(usb_storage_shutdown().ok());
    }
    {
        sdmmc_card_t card;Volume unreadable;unreadable.card_=&card;
        fake_disk::sd_free_space_fails=true;
        assert_initialized(usb_storage_initialize(unreadable));
        assert(usb_storage_info().find("sd_reason=fat_lookup_failed")!=std::string::npos);
#if !CONFIG_SC_DIAG_USB_SD_ONLY
        assert(usb_storage_info().find("/flash=application")!=std::string::npos);
#endif
        assert(usb_storage_shutdown().ok());
        fake_disk::sd_free_space_fails=false;
    }
    {
        sdmmc_card_t card;Volume unsupported;unsupported.card_=&card;
        card.csd.sector_size=1024;
        assert_initialized(usb_storage_initialize(unsupported));
        assert(usb_storage_info().find("sd_reason=unsupported_geometry")!=std::string::npos);
        assert(usb_storage_shutdown().ok());
    }
    {
        sdmmc_card_t card;Volume unregistered;unregistered.card_=&card;
        fake_disk::sd_drive=0xff;
        assert_initialized(usb_storage_initialize(unregistered));
        assert(usb_storage_info().find("sd_reason=drive_unregistered")!=std::string::npos);
        assert(usb_storage_shutdown().ok());
        fake_disk::sd_drive=0;
    }
    sdmmc_card_t card;Volume store;store.card_=&card;
    fake_disk::sd.fill(0x35);
    assert_initialized(usb_storage_initialize(store));
    assert(usb_storage_info().find("sd_reason=ready")!=std::string::npos);
    fake_disk::mount_fails=true;
    assert(!usb_storage_claim_mode(0,true,usb_blocks::HostMode::read_only).ok());
    assert(!usb_storage_ready(0) && !store.usb_sd_owned_);
    fake_disk::mount_fails=false;
    assert(usb_storage_claim_mode(0,true,usb_blocks::HostMode::read_only).ok());
    assert(usb_storage_ready(0) && !usb_storage_writable(0));
    uint8_t bytes[4]={1,2,3,4},read[4]={};
    assert(usb_storage_read(0,0,0,read,4)==4 && read[0]==0x35);
    const auto reads=fake_disk::sd_reads;
    assert(usb_storage_write(0,0,0,bytes,4)==-1);
    assert(fake_disk::sd_reads==reads && fake_disk::sd_writes==0);
    for(auto value:fake_disk::sd)assert(value==0x35);
    assert(!usb_storage_claim(0,true).ok());
    assert(usb_storage_eject(0,false) && usb_storage_eject(0,true));
    assert(usb_storage_ready(0) && !usb_storage_writable(0));
    assert(usb_storage_write(0,0,0,bytes,4)==-1 && fake_disk::sd_writes==0);
    assert(usb_storage_claim(0,false).ok());
    assert(usb_storage_claim(0,true).ok() && usb_storage_writable(0));
    assert(usb_storage_write(0,0,0,bytes,4)==4 && fake_disk::sd_writes==1);
    assert(fake_disk::sd[0]==1 && fake_disk::sd[4]==0x35);
    assert(usb_storage_shutdown().ok());
#if CONFIG_SC_DIAG_USB_SD_ONLY
    assert(fake_disk::flash_partition_queries==0 && fake_disk::flash_partition_reads==0);
    assert(fake_disk::flash_format_attempts.empty());
    assert(builtin_file_queries==0 && builtin_theme_queries==0);
#endif
    std::cout<<"USB real storage backend read-only handoff and reload passed\n";
}
