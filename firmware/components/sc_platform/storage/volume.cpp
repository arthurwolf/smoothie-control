#include "sc_platform/storage.hpp"
#include "sc_platform/content_files.hpp"
#include "sc_platform/emulated_sd.hpp"
#include <cerrno>
#include <driver/sdspi_host.h>
#include <esp_vfs_fat.h>
#include <mbedtls/sha256.h>
#include <sdkconfig.h>
#if CONFIG_SC_BOARD_WS_349_BAR
#include <driver/sdmmc_host.h>
#endif
#include <sys/stat.h>
namespace smoothie_control::platform {
namespace {
Status storage_error(const char *operation) {
    const int code = errno;
    return Status::failure(code == EROFS                     ? "storage_read_only"
                           : code == ENODEV || code == ENXIO ? "storage_removed"
                           : code == ENOSPC                  ? "storage_full"
                           : code == ENOENT                  ? "storage_path_missing"
                                                             : "storage_io_error",
                           std::string(operation) + ": " + std::to_string(code));
}
std::string hex(const uint8_t *bytes, size_t n) {
    static const char alphabet[] = "0123456789abcdef";
    std::string s;
    s.reserve(n * 2);
    for (size_t i = 0; i < n; ++i) {
        s += alphabet[bytes[i] >> 4];
        s += alphabet[bytes[i] & 15];
    }
    return s;
}
} // namespace
std::string sha256_hex(const uint8_t *p, size_t n) {
    uint8_t d[32]{};
    if (mbedtls_sha256(p, n, d, 0) != 0)
        return {};
    return hex(d, 32);
}
Status Volume::note(Status status) const {
    std::optional<StorageState> next;
    if (status.code == "storage_read_only")
        next = StorageState::read_only;
    if (status.code == "storage_removed")
        next = StorageState::removed;
    if (status.code == "storage_io_error")
        next = StorageState::failed;
    if (next && state_.exchange(*next) != *next)
        ++mount_generation_;
    return status;
}
Status Volume::io_failure(const char *operation) const {
    return note(storage_error(operation));
}
Status Volume::mount_volume() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == StorageState::ready)
        return {};
    if (!board_.ready())
        return Status::failure("board_unavailable", "Validated initialized buses required before SD mount");
    if (card_)
        return Status::failure("storage_busy",
                               "Explicit safe unmount required before remounting a retained card handle");
    if (board_.profile().sd != Presence::present)
        return Status::failure("storage_unavailable", "SD absent or unknown");
    state_ = StorageState::mounting;
#if CONFIG_SC_BOARD_EMULATED
    {
        auto s = emulated_sd_mount(mount_path_.c_str());
        state_ = s.ok() ? StorageState::ready : StorageState::failed;
        if (s.ok()) {
            emulated_mounted_ = true;
            ++mount_generation_;
        }
        return s;
    }
#endif
#if CONFIG_SC_BOARD_WS_349_BAR
    if (board_.profile().sd_transport == SdTransport::sdmmc_1bit) {
        sdmmc_host_t host = SDMMC_HOST_DEFAULT();
        sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
        slot.width = 1;
        slot.clk = gpio_num_t(board_.profile().sd_clock);
        slot.cmd = gpio_num_t(board_.profile().sd_cmd);
        slot.d0 = gpio_num_t(board_.profile().sd_d0);
        esp_vfs_fat_sdmmc_mount_config_t config{};
        config.format_if_mount_failed = false;
        config.max_files = 12;
        config.allocation_unit_size = 16384;
        auto result = idf_status(esp_vfs_fat_sdmmc_mount(mount_path_.c_str(), &host, &slot, &config, &card_), "SDMMC mount");
        state_ = result.ok() ? StorageState::ready : StorageState::failed;
        if (result.ok()) ++mount_generation_;
        return result;
    }
#endif
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = kSdSpiHost;
    host.max_freq_khz = CONFIG_SC_SD_SPI_KHZ;
    sdspi_device_config_t device = SDSPI_DEVICE_CONFIG_DEFAULT();
    device.host_id = kSdSpiHost;
    if (board_.profile().sd_cs.domain == PinDomain::expander) {
        select_ = std::make_unique<SdSelect>(board_);
        auto s = select_->initialize();
        if (!s.ok()) {
            state_ = StorageState::failed;
            select_.reset();
            return s;
        }
        device.gpio_cs = SDSPI_SLOT_NO_CS;
        host.do_transaction = &SdSelect::transaction;
    } else
        device.gpio_cs = gpio_num_t(board_.profile().sd_cs.number);
    esp_vfs_fat_sdmmc_mount_config_t c{};
    c.format_if_mount_failed = false;
    c.max_files = 12;
    c.allocation_unit_size = 16384;
    auto s = idf_status(esp_vfs_fat_sdspi_mount(mount_path_.c_str(), &host, &device, &c, &card_), "SD mount");
    state_ = s.ok() ? StorageState::ready : StorageState::failed;
    if (s.ok())
        ++mount_generation_;
    else
        select_.reset();
    return s;
}
// Public lifecycle: every generation change is reported to the content-change hook after the
// volume lock is released, so ContentFiles listeners may read the volume again.
Status Volume::mount() {
    const auto before = identity();
    auto status = mount_volume();
    if (identity() != before && reset_listener_) reset_listener_();
    return status;
}
Status Volume::unmount() {
    if (busy_probe_ && busy_probe_())
        return Status::failure("storage_busy", "Content write session open");
    const auto before = identity();
    auto status = unmount_volume();
    if (identity() != before && reset_listener_) reset_listener_();
    return status;
}
void Volume::removed() {
    mark_removed();
    if (reset_listener_) reset_listener_();
}
Status Volume::with_root(bool write, const std::function<Status(const std::string&)>& work) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (usb_sd_owned_) return {"storage_busy", "Volume is owned by USB host"};
    if (state_ != StorageState::ready && (write || state_ != StorageState::read_only))
        return {"storage_unavailable", write ? "SD not writable by firmware" : "SD not available to firmware"};
    return note(work(mount_path_));
}
Status Volume::with_flash_root(bool write, const std::function<Status(const std::string&)>& work) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (usb_flash_owned_) return {"storage_busy", "Interface flash is owned by USB host"};
    if (!flash_mounted_) return {"content_root_unavailable", "Interface flash is not mounted"};
    (void)write;
    return work(flash_path_);
}
std::unique_ptr<ContentFiles> make_content_files(Volume& volume) {
    auto files = std::make_unique<ContentFiles>(
        [&volume](ContentRoot root, bool write, const std::function<Status(const std::string&)>& work) -> Status {
            if (root == ContentRoot::sd) return volume.with_root(write, work);
            if (root == ContentRoot::flash) return volume.with_flash_root(write, work);
            return Status::failure("content_root_unavailable", "Builtin content is served by the pack loader");
        },
        [&volume](ContentRoot root, uint32_t& out) -> Status { return volume.volume_serial(root, out); });
    ContentFiles* raw = files.get();
    volume.set_content_hooks([raw] { raw->notify_volume_reset(ContentRoot::sd); }, [raw] { return raw->open_sessions() > 0; });
    files->set_destroy_hook([&volume] { volume.set_content_hooks({}, {}); });
    return files;
}
Status Volume::volume_serial(ContentRoot root, uint32_t& out) {
    std::lock_guard<std::mutex> lock(mutex_);
    out = 0;
    if (root != ContentRoot::sd) return Status::failure("content_root_unavailable", "Only the SD volume serial is tracked");
    if (state_ != StorageState::ready && state_ != StorageState::read_only)
        return {"storage_unavailable", "SD not available to firmware"};
#if defined(ESP_PLATFORM) && !CONFIG_SC_BOARD_EMULATED
    if (!card_) return {"storage_unavailable", "SD card handle missing"};
    // The CID product serial identifies the physical card (read at every mount, SPI or SDMMC).
    out = uint32_t(card_->cid.serial) ^ (uint32_t(card_->cid.mfg_id) << 24) ^ uint32_t(card_->cid.oem_id);
#else
    // Host and emulated boards have no FAT boot sector: the mount generation stands in for it.
    out = uint32_t(mount_generation_.load());
#endif
    return {};
}
Status Volume::with_readable_sd(const std::function<Status(uint64_t)>& read) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (usb_sd_owned_ || (state_ != StorageState::ready && state_ != StorageState::read_only))
        return {"storage_unavailable", "SD not available to firmware"};
    return read(mount_generation_.load());
}
Status Volume::with_writable_sd(const std::function<Status(const std::string&,uint64_t)>& write) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (usb_sd_owned_ || state_ != StorageState::ready)
        return {"storage_unavailable", "SD not writable by firmware"};
    return note(write(mount_path_,mount_generation_.load()));
}
Status Volume::unmount_volume() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (usb_sd_owned_ || usb_flash_owned_)
        return {"storage_busy","USB host owns storage; reclaim both volumes before unmount"};
    if (emulated_mounted_) {
#if CONFIG_SC_BOARD_EMULATED
        emulated_sd_unmount(mount_path_.c_str());
#endif
        emulated_mounted_ = false;
    }
    if (card_) {
        auto s = idf_status(esp_vfs_fat_sdcard_unmount(mount_path_.c_str(), card_), "SD unmount");
        if (!s.ok())
            return s;
        card_ = nullptr;
    }
    if (select_) {
        auto s = select_->shutdown();
        if (!s.ok())
            return s;
        select_.reset();
    }
    state_ = StorageState::absent;
    ++mount_generation_;
    return {};
}
void Volume::mark_removed() {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = StorageState::removed;
    ++mount_generation_;
}
static bool root_file_name(const std::string &name) {
    if (name.empty() || name.size() > 32 || name[0] == '.')
        return false;
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
    });
}
Status Volume::read_root_file(const std::string &name, size_t limit, std::vector<uint8_t> &out) {
    std::lock_guard<std::mutex> lock(mutex_);
    out.clear();
    if (!root_file_name(name))
        return Status::failure("storage_path_invalid", "Root file name");
    if (usb_sd_owned_)
        return {"storage_busy", "Volume is owned by USB host"};
    if (state_ != StorageState::ready)
        return Status::failure("storage_unavailable", "SD not ready");
    const auto base = mount_path_ + "/" + name;
    for (const auto &path : {base, base + ".tmp"}) {
        struct stat st{};
        if (stat(path.c_str(), &st) != 0) {
            if (errno == ENOENT)
                continue;
            return io_failure("root file stat");
        }
        if (!S_ISREG(st.st_mode) || st.st_size < 0 || uint64_t(st.st_size) > limit)
            return Status::failure("resource_limit", "Root file bound/type");
        OwnedFile f{fopen(path.c_str(), "rb")};
        if (!f)
            return io_failure("root file open");
        out.assign(size_t(st.st_size), 0);
        const bool complete = !st.st_size || fread(out.data(), 1, out.size(), f) == out.size();
        const bool media_error = ferror(f);
        f.close();
        if (media_error) {
            out.clear();
            state_ = StorageState::failed;
            ++mount_generation_;
            return Status::failure("storage_io_error", "Root file stream read failed");
        }
        if (!complete) {
            out.clear();
            return Status::failure("content_truncated", "Root file ended early");
        }
        return {};
    }
    return Status::failure("storage_path_missing", "Root file absent");
}
} // namespace smoothie_control::platform
