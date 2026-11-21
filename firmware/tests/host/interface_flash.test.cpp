#include "sc_platform/content_files.hpp"
#include "sc_platform/interface_flash.hpp"
#include "fake_sdk.hpp"
#include "sc_platform/storage.hpp"
#include "sc_platform/interface_flash_mount_policy.hpp"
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
void test_erased_partition_scan() {
    using interface_flash_mount_policy::erased_scan_chunk_bytes;
    using interface_flash_mount_policy::partition_is_erased;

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
    using interface_flash_mount_policy::mount_existing_or_format_pristine;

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
// The production mount over the simulated partition: pristine-only format, never a format of existing data.
void test_mount(Volume& store) {
#if CONFIG_SC_DIAG_USB_SD_ONLY
    fake_flash::partition.fill(0xff);
    assert(interface_flash_mount(store).code=="interface_flash_unavailable");
    assert(fake_flash::queries==0 && fake_flash::reads==0 && fake_flash::format_attempts.empty() && !store.flash_mounted());
    assert(interface_flash_info()=="flash=absent flash_reason=disabled_by_diagnostic");
#else
    fake_flash::present=false;
    assert(interface_flash_mount(store).code=="interface_flash_unavailable");
    assert(fake_flash::format_attempts.empty() && !store.flash_mounted());
    assert(interface_flash_info()=="flash=absent flash_reason=partition_missing");
    fake_flash::present=true;
    // Damaged (programmed but unmountable): reported, never formatted.
    fake_flash::partition.fill(0x5a);fake_flash::format_required=true;
    assert(!interface_flash_mount(store).ok());
    assert(fake_flash::format_attempts==std::vector<bool>{false} && fake_flash::formats==0 && !store.flash_mounted());
    // Completely erased: formatted once, blank (nothing seeded).
    fake_flash::partition.fill(0xff);fake_flash::format_attempts.clear();
    assert(interface_flash_mount(store).ok());
    assert(fake_flash::format_attempts==std::vector<bool>{true} && fake_flash::formats==1 && store.flash_mounted());
    assert(interface_flash_info()=="flash=mounted");
    assert(interface_flash_mount(store).ok() && fake_flash::format_attempts.size()==1);  // idempotent
    assert(interface_flash_unmount(store).ok() && fake_flash::unmounts==1 && !store.flash_mounted());
    // Existing filesystem: mounted as is.
    fake_flash::format_required=false;fake_flash::format_attempts.clear();
    assert(interface_flash_mount(store).ok());
    assert(fake_flash::format_attempts==std::vector<bool>{false} && fake_flash::formats==1);
    assert(interface_flash_unmount(store).ok() && !store.flash_mounted());
#endif
}
}
namespace smoothie_control::platform {
Status Board::initialize(bool){ready_=true;return {};}
Status Board::shutdown(){ready_=false;return {};}
Status SdSelect::initialize(){return {};}
Status SdSelect::shutdown(){return {};}
esp_err_t SdSelect::transaction(int,sdmmc_command_t*){return ESP_OK;}
}
int main(){
    test_erased_partition_scan();
    test_mount_policy();
    BoardProfile profile;Board board(profile);
    {Volume mount_store(board);test_mount(mount_store);}
#if CONFIG_SC_DIAG_USB_SD_ONLY
    std::cout<<"Interface flash stays closed under the SD-only diagnostic\n";
    return 0;
#endif
    Volume store(board);
    // The interface flash partition is a plain folder read through ContentFiles (plan Task 1.11).
    char flash_template[]="host-output/interface-flash-XXXXXX"; // interface_flash.sh creates host-output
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
        assert(files->read({ContentRoot::flash,"package.yaml"},100,bytes).ok());
        assert((bytes==std::vector<uint8_t>{'m','a','n','i','f','e','s','t'}));
        // Writes reach the flash root through ContentFiles only (MTP uses the same path).
        assert(files->write_atomic({ContentRoot::flash,"written.yaml"},std::vector<uint8_t>{'w'},ChangeOrigin::mtp).ok());
        assert(files->read({ContentRoot::flash,"written.yaml"},100,bytes).ok() && bytes==std::vector<uint8_t>{'w'});
        assert(files->remove({ContentRoot::flash,"written.yaml"},ChangeOrigin::mtp).ok());
        assert(store.flash_mounted());
        // An open write session blocks unmount; nothing can tear the volume down underneath it.
        ContentWriteSession session;
        assert(files->begin_write({ContentRoot::flash,"pending.yaml"},1,ChangeOrigin::mtp,session).ok());
        assert(store.unmount().code=="storage_busy");
        session.abort();
        uint64_t total=0,free=0;
        assert(content_root_space(store,ContentRoot::flash,total,free).ok() && total==(1ULL<<30) && free==(1ULL<<29));
    }
    assert(store.unmount().ok());
    std::remove((flash_root+"/package.yaml").c_str());std::remove((flash_root+"/edited.yaml").c_str());rmdir(flash_dir);
    std::cout<<"Interface flash policy, folder reads, path rule and unmount guard passed\n";
}
