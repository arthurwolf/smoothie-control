#pragma once
#include "board.hpp"
#include "sd_select.hpp"
#include <nvs.h>
#include <sdmmc_cmd.h>
#include <map>
namespace smoothie_control::platform {
namespace usb_blocks { enum class HostMode; }
class ContentFiles;
enum class ContentRoot : uint8_t;
enum class StorageState { absent, mounting, ready, read_only, failed, removed };
// One file read in full with its SHA256 (interface reads, audio, the legacy screen cache).
struct FileInfo { std::string path, sha256; uint64_t bytes=0; std::vector<uint8_t> document; };
class Settings {
    nvs_handle_t ordinary_=0, secrets_=0;
public:
    ~Settings();
    void shutdown();
    Status initialize();
    Status read(const std::string& key, std::vector<uint8_t>& bytes, bool secret=false);
    Status write(const std::string& key, const std::vector<uint8_t>& bytes, bool secret=false);
    // Compare and mutate on the serialized settings worker; callers must not
    // interleave another settings operation between the comparison and commit.
    Status erase_if_equal(const std::string& key, const std::vector<uint8_t>& expected, bool secret=false);
    Status replace_if_equal(const std::string& key, const std::vector<uint8_t>& expected,
                            const std::vector<uint8_t>& replacement, bool secret=false);
};
// Owns the SD mount (and USB handoff of SD/interface flash). Reads and writes of content go
// through ContentFiles (make_content_files); the embedded interface is read by builtin_content.hpp.
class Volume {
    friend Status usb_storage_initialize(Volume&);
    friend Status usb_storage_claim(uint8_t,bool);
    friend Status usb_storage_claim_mode(uint8_t,bool,usb_blocks::HostMode);
    friend Status usb_storage_shutdown();
    Board& board_;
    const std::string mount_path_;
    sdmmc_card_t* card_=nullptr;
    bool emulated_mounted_=false;  // SC_BOARD_EMULATED: host-served directory instead of an SD card
    std::unique_ptr<SdSelect> select_;
    mutable std::atomic<StorageState> state_{StorageState::absent};
    mutable std::atomic<uint64_t> mount_generation_{0};
    mutable std::mutex mutex_;
    bool usb_sd_owned_=false,usb_flash_owned_=false;
    Status note(Status)const;
    Status io_failure(const char*)const;
    std::string flash_path_="/flash";
    bool flash_mounted_=false;  // set by usb_storage_initialize; /flash is absent without USB composite
    std::function<void()> reset_listener_;
    std::function<bool()> busy_probe_;
    Status mount_volume();
    Status unmount_volume();
    void mark_removed();
public:
    static constexpr const char* root="/sd";
    // The firmware uses root; isolated filesystem qualification supplies its
    // own absolute mount point without changing the process root or host data.
    explicit Volume(Board& b,std::string mount_path=root):board_(b),mount_path_(std::move(mount_path)){}
    ~Volume(){reset_listener_={};busy_probe_={};retain_until_detached([this]{return unmount();});}
    Status mount();
    // Refuses with storage_busy while busy_probe reports open content write sessions.
    Status unmount();
    StorageState state() const {return state_.load();}
    const std::string& mount_path() const {return mount_path_;}
    // ContentFiles hooks (plan Task 1.3): reset_listener runs after every mount generation
    // change, outside the volume lock; busy_probe blocks unmount during write sessions.
    void set_content_hooks(std::function<void()> reset_listener,std::function<bool()> busy_probe)
        {reset_listener_=std::move(reset_listener);busy_probe_=std::move(busy_probe);}
    // Host tests: a plain directory acting as the mounted interface-flash root.
    void set_flash_path(std::string path){std::lock_guard<std::mutex> lock(mutex_);flash_path_=std::move(path);flash_mounted_=true;}
    // Runs work with the SD mount path (or the interface-flash mount path) while USB handoff
    // and unmount are excluded. Write access requires a ready (not read-only) SD.
    Status with_root(bool write,const std::function<Status(const std::string&)>& work);
    Status with_flash_root(bool write,const std::function<Status(const std::string&)>& work);
    // Physical SD card identity from its CID register (card-swap detection without card-detect pins).
    Status volume_serial(ContentRoot root,uint32_t& out);
    uint64_t identity() const {return mount_generation_.load();}
    // The callback must not re-enter this store. USB handoff and unmount wait
    // until it returns; its argument identifies the protected mount generation.
    Status with_readable_sd(const std::function<Status(uint64_t)>& read);
    // The callback may write only within this mount and must not re-enter the
    // store. The root and generation remain valid until the callback returns.
    Status with_writable_sd(const std::function<Status(const std::string&,uint64_t)>& write);
    // Small single-file settings at the SD root (config.yaml). The name is one simple lowercase
    // file name. Writes go through ContentFiles::write_atomic; a complete name.tmp left by an
    // interrupted legacy replace is read when the main file is absent.
    Status read_root_file(const std::string& name,size_t limit,std::vector<uint8_t>& out);
    // Card removal: invalidates the mount generation and notifies ContentFiles.
    void removed();
};
std::string sha256_hex(const uint8_t* bytes,size_t count);
// Production ContentFiles over this volume: SD and interface-flash roots, volume serial,
// volume_reset events on mount changes, unmount refused during open write sessions.
std::unique_ptr<ContentFiles> make_content_files(Volume& volume);
}
