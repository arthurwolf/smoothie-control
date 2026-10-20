#pragma once
#include "board.hpp"
#include "sd_select.hpp"
#include <nvs.h>
#include <sdmmc_cmd.h>
#include <map>
namespace smoothie_control::platform {
enum class StorageState { absent, mounting, ready, read_only, failed, removed };
struct FileInfo { std::string path, sha256; uint64_t bytes=0; std::vector<uint8_t> document; };
struct InterfaceInfo { std::string id,title,description,manifest_digest; };
struct Selection { uint64_t generation=0; std::string revision, manifest_digest; };
class Settings {
    nvs_handle_t ordinary_=0, secrets_=0;
public:
    ~Settings();
    void shutdown();
    Status initialize();
    Status read(const std::string& key, std::vector<uint8_t>& bytes, bool secret=false);
    Status write(const std::string& key, const std::vector<uint8_t>& bytes, bool secret=false);
};
class RevisionStore {
    friend Status usb_storage_initialize(RevisionStore&);
    friend Status usb_storage_claim(uint8_t,bool);
    friend Status usb_storage_shutdown();
    Board& board_;
    const std::string mount_path_;
    sdmmc_card_t* card_=nullptr;
    bool emulated_mounted_=false;  // SC_BOARD_EMULATED: host-served directory instead of an SD card
    std::unique_ptr<SdSelect> select_;
    mutable std::atomic<StorageState> state_{StorageState::absent};
    mutable std::atomic<uint64_t> mount_generation_{0};
    std::map<std::string,size_t> pins_;
    mutable std::mutex mutex_;
    std::string active_revision_;
    bool usb_sd_owned_=false,usb_flash_owned_=false;
    Status check_relative(const std::string&) const;
    Status note(Status)const;
    Status io_failure(const char*)const;
    Status resolve(const std::string& revision,const std::string& path,std::string& physical) const;
public:
    static constexpr const char* root="/sd";
    // Own the mount-point spelling for the lifetime of all open revisions.
    // The firmware uses root; isolated filesystem qualification supplies its
    // own absolute mount point without changing the process root or host data.
    explicit RevisionStore(Board& b,std::string mount_path=root):board_(b),mount_path_(std::move(mount_path)){}
    ~RevisionStore(){retain_until_detached([this]{return unmount();});}
    Status mount();
    Status unmount();
    StorageState state() const {return state_.load();}
    uint64_t identity() const {return mount_generation_.load();}
    Status pin(const std::string& revision);
    void release(const std::string& revision);
    Status read(const std::string& revision,const std::string& path,size_t limit,std::vector<uint8_t>& out,const Operation* operation=nullptr);
    Status inspect(const std::string& revision,const std::string& path,size_t limit,bool document,FileInfo& out,const Operation* operation=nullptr);
    Status index(const std::string& revision,size_t max_files,std::vector<std::string>& paths);
    // Bundled packages expose only their hash-pinned declared shared dependencies.
    Status index(const std::string& revision,size_t max_files,std::vector<std::string>& paths,
                 const std::vector<FileInfo>& declared);
    Status begin_stage(const std::string& revision,uint64_t expected_bytes);
    Status write_chunk(const std::string& revision,const std::string& path,uint64_t offset,
                       const uint8_t* bytes,size_t count,bool last);
    Status seal(const std::string& revision);
    Status record_import(const std::string& revision,const std::string& source,const std::string& manifest_digest);
    Status publication(const std::string& revision,const std::string& manifest_digest,Selection& out,Operation& operation);
    Status recovery(std::vector<Selection>& out);
    Status interfaces(std::vector<InterfaceInfo>& out);
    // Small single-file settings at the SD root, outside every package
    // revision. The name is one simple lowercase file name. Write is atomic:
    // temp file, flush, rename; an interrupted replace leaves name.tmp, which
    // read_root_file falls back to when the main file is absent.
    Status read_root_file(const std::string& name,size_t limit,std::vector<uint8_t>& out);
    Status write_root_file(const std::string& name,const uint8_t* bytes,size_t size);
    std::optional<Selection> internal_demo() const;
    std::optional<Selection> embedded_demo() const;
    Status select_verified(const Selection& record, const std::function<Status()>& persist = {});
    std::string selected() const {std::lock_guard<std::mutex> lock(mutex_);return active_revision_;}
    void removed();
};
std::string sha256_hex(const uint8_t* bytes,size_t count);
}
