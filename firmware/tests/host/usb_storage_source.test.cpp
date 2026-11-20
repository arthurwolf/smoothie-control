#include "sc_platform/usb_storage.hpp"
#include "sc_platform/content_files.hpp"
#include "sc_platform/storage.hpp"
#include "sc_platform/usb_storage_mount_policy.hpp"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <unistd.h>
#include <string>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
namespace {
Volume* ownership_store=nullptr;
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
// This fixture exercises the real Volume teardown guard; hardware FAT
// handoff and wear-levelling failures require the target backend qualification.
Status usb_storage_initialize(Volume& store){ownership_store=&store;return {};}
Status usb_storage_claim(uint8_t lun,bool host){
    if(!ownership_store || lun>1)return {"storage_unavailable","Test volume absent"};
    std::lock_guard<std::mutex> lock(ownership_store->mutex_);
    if(lun==0)ownership_store->usb_sd_owned_=host;
    else ownership_store->usb_flash_owned_=host;
    return {};
}
}
int main(){
    test_erased_partition_scan();
    test_mount_policy();
    BoardProfile profile;Board board(profile);Volume store(board);
    // The interface flash partition is a plain folder read through ContentFiles (plan Task 1.11).
    char flash_template[]="host-output/usb-flash-XXXXXX"; // usb_storage.sh creates host-output
    const char* flash_dir=mkdtemp(flash_template);assert(flash_dir);
    const std::string flash_root(flash_dir);
    {std::ofstream(flash_root+"/package.yaml")<<"manifest";std::ofstream(flash_root+"/edited.yaml")<<"new";}
    store.set_flash_path(flash_root);
    {
        auto files=make_content_files(store);
        std::vector<uint8_t> bytes;
        assert(files->read({ContentRoot::flash,"edited.yaml"},100,bytes).ok());
        assert((bytes==std::vector<uint8_t>{'n','e','w'}));
        assert(!files->read({ContentRoot::flash,"absent.yaml"},100,bytes).ok());
        assert(files->read({ContentRoot::flash,"../package.yaml"},100,bytes).code=="content_path_invalid");
        assert(!files->read({ContentRoot::flash,"edited.yaml"},1,bytes).ok());
        assert(usb_storage_initialize(store).ok());
        // While the USB host owns the flash volume the firmware must not read it.
        assert(usb_storage_claim(1,true).ok());
        assert(files->read({ContentRoot::flash,"edited.yaml"},100,bytes).code=="storage_busy");
        assert(usb_storage_claim(1,false).ok());
        assert(files->read({ContentRoot::flash,"package.yaml"},100,bytes).ok());
        assert((bytes==std::vector<uint8_t>{'m','a','n','i','f','e','s','t'}));
    }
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
    std::remove((flash_root+"/package.yaml").c_str());std::remove((flash_root+"/edited.yaml").c_str());rmdir(flash_dir);
    std::cout<<"USB flash folder reads, path rule, host ownership and unmount guard passed\n";
}
