#include "sc_platform/usb_storage.hpp"
#include "sc_platform/builtin_demo.hpp"
#include <cassert>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
namespace {
bool flash_available=true;
RevisionStore* ownership_store=nullptr;
std::map<std::string,std::vector<uint8_t>> flash_files{{"package.yaml",{'m','a','n','i','f','e','s','t'}},{"edited.yaml",{'n','e','w'}}};
}
namespace smoothie_control::platform {
Status Board::initialize(bool){ready_=true;return {};}
Status Board::shutdown(){ready_=false;return {};}
Status SdSelect::initialize(){return {};}
Status SdSelect::shutdown(){return {};}
esp_err_t SdSelect::transaction(int,sdmmc_command_t*){return ESP_OK;}
// This fixture exercises the real RevisionStore teardown guard; hardware FAT
// handoff and wear-levelling failures require the target backend qualification.
Status usb_storage_initialize(RevisionStore& store){ownership_store=&store;return {};}
Status usb_storage_claim(uint8_t lun,bool host){
    if(!ownership_store || lun>1)return {"storage_unavailable","Test volume absent"};
    std::lock_guard<std::mutex> lock(ownership_store->mutex_);
    if(lun==0)ownership_store->usb_sd_owned_=host;
    else ownership_store->usb_flash_owned_=host;
    return {};
}
Status usb_storage_flash_read(const std::string& path,size_t limit,std::vector<uint8_t>& out){
    if(!flash_available)return {"storage_unavailable","Test host ownership"};
    auto file=flash_files.find(path);if(file==flash_files.end())return {"storage_path_missing","Test missing member"};
    if(file->second.size()>limit)return {"resource_limit","Test bound"};
    out=file->second;return {};
}
Status usb_storage_flash_index(size_t limit,std::vector<std::string>& out){
    if(!flash_available)return {"storage_unavailable","Test host ownership"};
    if(flash_files.size()>limit)return {"resource_limit","Test bound"};
    out.clear();for(const auto& file:flash_files)out.push_back(file.first);return {};
}
}
int main(){
    BoardProfile profile;Board board(profile);RevisionStore store(board);
    auto preferred=store.internal_demo();assert(preferred && preferred->revision==usb_flash_revision);
    assert(preferred->manifest_digest==sha256_hex(flash_files["package.yaml"].data(),8));
    assert(store.select_verified(*preferred).ok());
    std::vector<std::string> paths;assert(store.index(preferred->revision,10,paths).ok());assert(paths.size()==2);
    FileInfo file;assert(store.inspect(preferred->revision,"edited.yaml",100,true,file).ok());
    assert(file.document==flash_files["edited.yaml"] && file.sha256==sha256_hex(file.document.data(),file.document.size()));
    assert(!store.inspect(preferred->revision,"absent.yaml",100,true,file).ok());
    assert(!store.inspect(preferred->revision,"../package.yaml",100,true,file).ok());
    flash_files["package.yaml"].push_back('!');assert(!store.select_verified(*preferred).ok());
    auto embedded=store.embedded_demo();assert(embedded && embedded->revision==builtin_revision());
    assert(store.inspect(embedded->revision,"package.yaml",262144,true,file).ok());
    assert(file.sha256==embedded->manifest_digest && file.document!=flash_files["package.yaml"]);
    flash_available=false;
    assert(!store.inspect(preferred->revision,"package.yaml",262144,true,file).ok());
    assert(store.internal_demo()->revision==embedded->revision);
    assert(store.select_verified(*embedded).ok());
    assert(usb_storage_initialize(store).ok());
    const auto identity=store.identity();
    assert(usb_storage_claim(1,true).ok());
    assert(store.unmount().code=="storage_busy");
    assert(store.identity()==identity);
    assert(usb_storage_claim(1,false).ok());
    assert(usb_storage_claim(0,true).ok());
    assert(store.unmount().code=="storage_busy");
    assert(store.identity()==identity);
    assert(usb_storage_claim(0,false).ok());
    assert(store.unmount().ok());
    std::cout<<"USB flash manifest, inventory, member digest, and embedded recovery source consistency passed\n";
}
