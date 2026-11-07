#include "sc_platform/usb_storage.hpp"
#include "sc_platform/builtin_demo.hpp"
#include "sc_platform/usb_storage_mount_policy.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
namespace {
bool flash_available=true;
RevisionStore* ownership_store=nullptr;
std::map<std::string,std::vector<uint8_t>> flash_files{{"package.yaml",{'m','a','n','i','f','e','s','t'}},{"edited.yaml",{'n','e','w'}}};
void test_erased_partition_scan() {
    using usb_storage_mount_policy::erased_scan_chunk_bytes;
    using usb_storage_mount_policy::partition_is_erased;

    std::vector<uint8_t> partition(erased_scan_chunk_bytes * 2 + 17, 0xff);
    std::vector<size_t> read_sizes;
    auto read = [&](size_t offset, uint8_t* output, size_t count) {
        read_sizes.push_back(count);
        std::memcpy(output, partition.data() + offset, count);
        return true;
    };
    assert(partition_is_erased(partition.size(), read));
    assert(read_sizes == (std::vector<size_t>{4096, 4096, 17}));

    partition[erased_scan_chunk_bytes + 3] = 0;
    read_sizes.clear();
    assert(!partition_is_erased(partition.size(), read));
    assert(read_sizes == (std::vector<size_t>{4096, 4096}));

    read_sizes.clear();
    auto read_failure = [&](size_t offset, uint8_t* output, size_t count) {
        read_sizes.push_back(count);
        if (offset != 0)
            return false;
        std::memcpy(output, partition.data() + offset, count);
        return true;
    };
    assert(!partition_is_erased(partition.size(), read_failure));
    assert(read_sizes == (std::vector<size_t>{4096, 4096}));
}

void test_mount_policy() {
    using usb_storage_mount_policy::mount_existing_or_format_pristine;

    unsigned scans = 0;
    unsigned prefix_reads = 0;
    std::vector<bool> format_attempts;
    auto existing = mount_existing_or_format_pristine(0,
        [&] { ++prefix_reads; return false; },
        [&] { ++scans; return true; },
        [&](bool format) { format_attempts.push_back(format); return 0; });
    assert(existing.result == 0 && !existing.freshly_formatted);
    assert(prefix_reads == 1 && scans == 0 && format_attempts == std::vector<bool>{false});

    format_attempts.clear();
    auto blank = mount_existing_or_format_pristine(0,
        [&] { ++prefix_reads; return true; },
        [&] { ++scans; return true; },
        [&](bool format) { format_attempts.push_back(format); return format ? 0 : 1; });
    assert(blank.result == 0 && blank.freshly_formatted);
    assert(prefix_reads == 2 && scans == 1 && format_attempts == std::vector<bool>{true});

    format_attempts.clear();
    auto damaged = mount_existing_or_format_pristine(0,
        [&] { ++prefix_reads; return true; },
        [&] { ++scans; return false; },
        [&](bool format) { format_attempts.push_back(format); return format ? 2 : 1; });
    assert(damaged.result == 1 && !damaged.freshly_formatted);
    assert(prefix_reads == 3 && scans == 2 && format_attempts == std::vector<bool>{false});

    format_attempts.clear();
    auto format_failed = mount_existing_or_format_pristine(0,
        [&] { ++prefix_reads; return true; },
        [&] { ++scans; return true; },
        [&](bool format) { format_attempts.push_back(format); return format ? 3 : 1; });
    assert(format_failed.result == 3 && !format_failed.freshly_formatted);
    assert(prefix_reads == 4 && scans == 3 && format_attempts == std::vector<bool>{true});

    format_attempts.clear();
    auto prefix_read_failed = mount_existing_or_format_pristine(0,
        [&] { ++prefix_reads; return false; },
        [&] { ++scans; return true; },
        [&](bool format) { format_attempts.push_back(format); return 1; });
    assert(prefix_read_failed.result == 1 && !prefix_read_failed.freshly_formatted);
    assert(prefix_reads == 5 && scans == 3 && format_attempts == std::vector<bool>{false});
}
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
    test_erased_partition_scan();
    test_mount_policy();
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
