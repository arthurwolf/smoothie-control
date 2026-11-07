#include "sc_platform/usb_storage.hpp"
#include "sc_platform/builtin_demo.hpp"
#include "sc_platform/usb_storage_mount_policy.hpp"
#include "sc_platform/usb_storage_blocks.hpp"
#include <cerrno>
#include <dirent.h>
#include <esp_vfs_fat.h>
#include <esp_partition.h>
#include <wear_levelling.h>
#include <diskio_impl.h>
#include <diskio_sdmmc.h>
#include <diskio_wl.h>
#include <ff.h>
#include <sys/stat.h>
#include <cstring>
#include <limits>
namespace smoothie_control::platform {
namespace {
struct Volume { FATFS* fs=nullptr; std::string drive; bool host=false; bool available=false; uint32_t blocks=0; };
std::mutex guard;
RevisionStore* store=nullptr;
sdmmc_card_t* card=nullptr;
wl_handle_t flash=WL_INVALID_HANDLE;
Volume volumes[2];
Status failure(const char* message){return {"usb_storage_unavailable",message};}
bool remember(Volume& v,BYTE drive,uint32_t blocks) {
    if(drive==0xff || drive>9)return false;
    v.drive=std::string(1,char('0'+drive))+":";
    DWORD free_clusters=0;
    if(f_getfree(v.drive.c_str(),&free_clusters,&v.fs)!=FR_OK)return false;
    v.blocks=blocks;v.available=true;return true;
}
bool erased(const esp_partition_t* p) {
    return usb_storage_mount_policy::partition_is_erased(
        p->size, [p](size_t offset, uint8_t* bytes, size_t count) {
            return esp_partition_read(p, offset, bytes, count) == ESP_OK;
        });
}
bool erased_prefix(const esp_partition_t* p) {
    uint8_t bytes[512];
    if(p->size<sizeof(bytes) || esp_partition_read(p,0,bytes,sizeof(bytes))!=ESP_OK)return false;
    for(auto b:bytes)if(b!=0xff)return false;
    return true;
}
bool seed_file(const std::string& name,const uint8_t* bytes,size_t count) {
    std::string path="/flash/"+name;
    for(size_t i=7;i<path.size();++i)if(path[i]=='/') {
        if(mkdir(path.substr(0,i).c_str(),0755)!=0 && errno!=EEXIST)return false;
    }
    FILE* file=fopen(path.c_str(),"wb");if(!file)return false;
    bool ok=fwrite(bytes,1,count,file)==count && fflush(file)==0;
    return fclose(file)==0 && ok;
}
}
Status usb_storage_initialize(RevisionStore& revision_store) {
    std::lock_guard<std::mutex> storage_lock(revision_store.mutex_);
    std::lock_guard<std::mutex> lock(guard);
    if(store)return failure("Storage already initialized");
    store=&revision_store;card=revision_store.card_;
    if(card && card->csd.sector_size==512 && card->csd.capacity<=UINT32_MAX)
        remember(volumes[0],ff_diskio_get_pdrv_card(card),uint32_t(card->csd.capacity));
    const auto* partition=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_FAT,"interface");
    if(!partition)return failure("Interface FAT partition missing; SD remains independently available");
    esp_vfs_fat_mount_config_t config{};config.max_files=12;config.allocation_unit_size=4096;
    const auto mounted = usb_storage_mount_policy::mount_existing_or_format_pristine(
        ESP_OK, [&] { return erased_prefix(partition); }, [&] { return erased(partition); },
        [&](bool format_if_mount_failed) {
            config.format_if_mount_failed = format_if_mount_failed;
            return esp_vfs_fat_spiflash_mount_rw_wl("/flash", "interface", &config, &flash);
        });
    if(mounted.result!=ESP_OK)
        return idf_status(mounted.result,"Interface FAT mount (existing data never autoformatted)");
    // The image embeds no content any more (builtin_files() is empty on target): the flash volume is formatted blank and filled by the host.
    if(mounted.freshly_formatted) {
        size_t count=0;const auto* files=builtin_files(count);
        for(size_t i=0;i<count;++i)if(!seed_file(files[i].path,files[i].data,files[i].bytes))return failure("Default interface seeding failed");
        if(const auto* theme=builtin_default_theme())if(!seed_file("themes/material-dark.yaml",theme->data,theme->bytes))return failure("Default theme seeding failed");
    }
    if(!remember(volumes[1],ff_diskio_get_pdrv_wl(flash),uint32_t(wl_size(flash)/512)))return failure("Interface FAT drive unavailable");
    return {};
}
bool usb_storage_ready(uint8_t lun){std::lock_guard<std::mutex> lock(guard);return lun<2 && volumes[lun].available && volumes[lun].host;}
bool usb_storage_writable(uint8_t lun){return usb_storage_ready(lun);}
void usb_storage_capacity(uint8_t lun,uint32_t& blocks,uint16_t& block_size){std::lock_guard<std::mutex> lock(guard);blocks=lun<2?volumes[lun].blocks:0;block_size=512;}
Status usb_storage_claim(uint8_t lun,bool host) {
    if(!store || lun>=2)return failure("Unknown or uninitialized volume");
    // Same lock order as revision reads; no new pins can appear during handoff.
    std::lock_guard<std::mutex> storage_lock(store->mutex_);
    std::lock_guard<std::mutex> lock(guard);
    auto& v=volumes[lun];if(!v.available)return failure("Volume absent or failed");
    if(v.host==host)return {};
    if(host)for(const auto& pin:store->pins_)if(pin.first!=builtin_revision() && ((lun==1)==(pin.first==usb_flash_revision)))return {"storage_busy","Active content pins prevent USB ownership"};
    FRESULT result=f_mount(host?nullptr:v.fs,v.drive.c_str(),host?0:1);
    if(result!=FR_OK)return failure("FAT ownership transition failed");
    v.host=host;
    if(lun==0){store->usb_sd_owned_=host;store->state_=host?StorageState::absent:StorageState::ready;++store->mount_generation_;}
    else store->usb_flash_owned_=host;
    return {};
}
bool usb_storage_eject(uint8_t lun,bool load){return usb_storage_claim(lun,load).ok();}
int32_t usb_storage_read(uint8_t lun,uint32_t lba,uint32_t offset,void* buffer,uint32_t bytes) {
    std::lock_guard<std::mutex> lock(guard);uint64_t at=0;
    if(lun>=2 || !volumes[lun].host || !volumes[lun].available || (!buffer && bytes) || !usb_blocks::range(volumes[lun].blocks,lba,offset,bytes,at))return -1;
    auto* output=static_cast<uint8_t*>(buffer);uint8_t sector[512];uint32_t done=0;
    while(done<bytes){size_t within=at%512,n=std::min<size_t>(512-within,bytes-done);
        auto result=lun==0?sdmmc_read_sectors(card,sector,at/512,1):wl_read(flash,at-within,sector,512);
        if(result!=ESP_OK)return -1;
        memcpy(output+done,sector+within,n);done+=n;at+=n;
    }return int32_t(bytes);
}
int32_t usb_storage_write(uint8_t lun,uint32_t lba,uint32_t offset,const uint8_t* buffer,uint32_t bytes) {
    std::lock_guard<std::mutex> lock(guard);uint64_t at=0;
    if(lun>=2 || !volumes[lun].host || !volumes[lun].available || (!buffer && bytes) || !usb_blocks::range(volumes[lun].blocks,lba,offset,bytes,at))return -1;
    const size_t unit=lun==0?512:wl_sector_size(flash);
    return usb_blocks::write(volumes[lun].blocks,lba,offset,buffer,bytes,unit,
        [lun](uint64_t base,void* data,size_t size){return (lun==0?sdmmc_read_sectors(card,data,base/512,size/512):wl_read(flash,base,data,size))==ESP_OK;},
        [lun](uint64_t base,const void* data,size_t size){
            if(lun==0)return sdmmc_write_sectors(card,data,base/512,size/512)==ESP_OK;
            return wl_erase_range(flash,base,size)==ESP_OK && wl_write(flash,base,data,size)==ESP_OK;
        });
}
Status usb_storage_flash_read(const std::string& path,size_t limit,std::vector<uint8_t>& out) {
    std::lock_guard<std::mutex> lock(guard);
    if(!volumes[1].available || volumes[1].host)return failure("Interface flash not application-owned");
    FILE* file=fopen(("/flash/"+path).c_str(),"rb");if(!file)return {"storage_path_missing","Flash member missing"};
    struct stat info{};bool ok=fstat(fileno(file),&info)==0 && info.st_size>=0 && S_ISREG(info.st_mode) && uint64_t(info.st_size)<=limit;
    if(ok){out.resize(info.st_size);ok=fread(out.data(),1,out.size(),file)==out.size();}
    if(fclose(file)!=0)ok=false;
    return ok?Status{}:Status::failure("storage_io_error","Flash member read/type/size failed");
}
Status usb_storage_flash_index(size_t max_files,std::vector<std::string>& paths) {
    std::lock_guard<std::mutex> lock(guard);
    if(!volumes[1].available || volumes[1].host)return failure("Interface flash not application-owned");
    paths.clear();std::vector<std::string> pending{""};size_t entries=0;
    while(!pending.empty()) {
        const auto parent=pending.back();pending.pop_back();
        DIR* directory=opendir(("/flash/"+parent).c_str());if(!directory)return failure("Flash directory unavailable");
        bool ok=true;
        while(auto* entry=readdir(directory)) {
            if(!strcmp(entry->d_name,".") || !strcmp(entry->d_name,".."))continue;
            if(++entries>8192){ok=false;break;}
            const std::string path=parent.empty()?entry->d_name:parent+"/"+entry->d_name;
            struct stat info{};
            if(stat(("/flash/"+path).c_str(),&info)!=0){ok=false;break;}
            if(S_ISDIR(info.st_mode)) {
                if(std::count(path.begin(),path.end(),'/')>=32){ok=false;break;}
                pending.push_back(path);
            }else if(S_ISREG(info.st_mode)) {
                // Host default theme is separate from package inventory, just
                // as builtin_default_theme is separate from builtin_files.
                if(path=="themes/material-dark.yaml")continue;
                if(paths.size()>=max_files){ok=false;break;}
                paths.push_back(path);
            }else {ok=false;break;}
        }
        closedir(directory);
        if(!ok)return {"resource_limit","Flash inventory type/count/depth bound"};
    }
    std::sort(paths.begin(),paths.end());return {};
}
std::string usb_storage_info(){std::lock_guard<std::mutex> lock(guard);std::string result;for(unsigned i=0;i<2;++i){result+=i?" /flash=":"/sd=";result+=!volumes[i].available?"absent":volumes[i].host?"host":"application";}return result;}
Status usb_storage_shutdown(){
    if(!store)return {};
    // Keep handles alive if a failed host-to-application transition cannot be
    // completed. Never tear down a device underneath a pending host transfer.
    for(uint8_t lun=0;lun<2;++lun) {
        bool available=false;
        {std::lock_guard<std::mutex> lock(guard);available=volumes[lun].available;}
        if(!available)continue;
        auto result=usb_storage_claim(lun,false);
        if(!result.ok())return result;
    }
    std::lock_guard<std::mutex> storage_lock(store->mutex_);
    std::lock_guard<std::mutex> lock(guard);
    if(store->usb_sd_owned_ || store->usb_flash_owned_)
        return {"storage_busy","USB ownership changed during shutdown; retry before detaching"};
    if(flash!=WL_INVALID_HANDLE) {
        auto result=idf_status(esp_vfs_fat_spiflash_unmount_rw_wl("/flash",flash),"Interface FAT shutdown");
        if(!result.ok())return result;
        flash=WL_INVALID_HANDLE;
    }
    volumes[0]={};volumes[1]={};card=nullptr;store=nullptr;
    return {};
}
}
