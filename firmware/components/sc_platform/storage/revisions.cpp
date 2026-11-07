#include "sc_platform/import_identity.hpp"
#include "sc_platform/storage.hpp"
#include "sc_platform/file_metadata.hpp"
#include "sc_platform/builtin_demo.hpp"
#if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
#include "sc_platform/usb_storage.hpp"
#endif
#include <cctype>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <driver/sdspi_host.h>
#include <esp_vfs_fat.h>
#include "sc_platform/emulated_sd.hpp"
#include <fcntl.h>
#include <ff.h>
#include <mbedtls/sha256.h>
#include <sdkconfig.h>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
namespace smoothie_control::platform {
namespace {
// The mounted target backend is FAT VFS, which cannot represent symlinks.
// Host POSIX qualification must retain no-follow semantics for link rejection.
int member_stat(const char *path, struct stat *result) {
#ifdef ESP_PLATFORM
    return stat(path, result);
#else
    return lstat(path, result);
#endif
}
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
Status durable_file(const std::string &path, const uint8_t *bytes, size_t size) {
    OwnedFile f{fopen(path.c_str(), "wb")};
    if (!f)
        return storage_error("open record");
    bool ok = (!size || fwrite(bytes, 1, size, f) == size) && fflush(f) == 0 && fsync(fileno(f)) == 0;
    if (f.close() != 0)
        ok = false;
    return ok ? Status{} : storage_error("flush record");
}
bool bundled_revision(const std::string& revision) {
    return revision.size()>10 && revision.compare(0,10,"interface-")==0;
}
bool shared_member(const std::string& path) { return path.compare(0,7,"shared/")==0; }
bool protected_revision(const std::string& revision) {
    return (!revision.empty() && revision==builtin_revision())
#if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
        || revision==usb_flash_revision
#endif
        ;
}
// Bundled interface packages live at <sd>/interfaces/<family> (user-visible SD layout);
// every other revision is a host-imported package under <sd>/revisions/<name>.
std::string revision_base(const std::string &mount, const std::string &revision) {
    static const std::string prefix = "interface-";
    if (revision.size() > prefix.size() && revision.compare(0, prefix.size(), prefix) == 0)
        return mount + "/interfaces/" + revision.substr(prefix.size());
    return mount + "/revisions/" + revision;
}
bool revision_name(const std::string &s) {
    if (s.empty() || s.size() > 64)
        return false;
    for (unsigned char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_'))
            return false;
    return true;
}
Status fat_identity(const std::string &name, std::string &folded) {
    folded.clear();
    for (size_t i = 0; i < name.size();) {
        const auto first = static_cast<uint8_t>(name[i++]);
        uint32_t point = first;
        unsigned count = 0;
        if (first >= 0xf0) {
            point = first & 7;
            count = 3;
            if (first > 0xf4)
                return {"content_path_invalid", "Invalid UTF-8"};
        } else if (first >= 0xe0) {
            point = first & 15;
            count = 2;
        } else if (first >= 0xc2) {
            point = first & 31;
            count = 1;
        } else if (first >= 0x80)
            return {"content_path_invalid", "Invalid UTF-8"};
        if (i + count > name.size())
            return {"content_path_invalid", "Truncated UTF-8"};
        for (unsigned j = 0; j < count; ++j) {
            auto byte = static_cast<uint8_t>(name[i++]);
            if ((byte & 0xc0) != 0x80)
                return {"content_path_invalid", "Invalid UTF-8 continuation"};
            point = (point << 6) | (byte & 63);
        }
        if ((count == 1 && point < 128) || (count == 2 && point < 2048) || (count == 3 && point < 65536) ||
            point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff))
            return {"content_path_invalid", "Non-scalar or overlong UTF-8"};
        auto upper = ff_wtoupper(point);
        for (unsigned shift = 0; shift < 32; shift += 8)
            folded.push_back(char(upper >> shift));
    }
    return {};
}
Status exact_component(const std::string &parent, const std::string &name) {
    DIR *directory = opendir(parent.c_str());
    if (!directory)
        return storage_error("exact-case parent open");
    bool found = false;
    size_t count = 0;
    while (auto *entry = readdir(directory)) {
        if (++count > 8192)
            break;
        if (name == entry->d_name) {
            found = true;
            break;
        }
    }
    closedir(directory);
    return found ? Status{}
                 : Status::failure("content_case_mismatch", "Physical component does not match contract spelling");
}
Status mkdirs(const std::string &path) {
    for (size_t i = 1; i <= path.size(); ++i) {
        if (i < path.size() && path[i] != '/')
            continue;
        const auto part = path.substr(0, i);
        if (mkdir(part.c_str(), 0755) != 0 && errno != EEXIST)
            return storage_error("mkdir");
        struct stat st{};
        if (member_stat(part.c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
            return Status::failure("storage_path_invalid", "Non-directory parent");
    }
    return {};
}
} // namespace
std::string sha256_hex(const uint8_t *p, size_t n) {
    uint8_t d[32]{};
    if (mbedtls_sha256(p, n, d, 0) != 0)
        return {};
    return hex(d, 32);
}
Status RevisionStore::note(Status status) const {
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
Status RevisionStore::io_failure(const char *operation) const {
    return note(storage_error(operation));
}
Status RevisionStore::mount() {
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
Status RevisionStore::unmount() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (usb_sd_owned_ || usb_flash_owned_)
        return {"storage_busy","USB host owns storage; reclaim both volumes before unmount"};
    if (std::any_of(pins_.begin(),pins_.end(),[](const auto& pin){return pin.first!=builtin_revision()
#if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
        && pin.first!=usb_flash_revision
#endif
        ;}))
        return Status::failure("storage_busy", "Live revision handles prevent unmount");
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
void RevisionStore::removed() {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = StorageState::removed;
    ++mount_generation_;
}
Status RevisionStore::check_relative(const std::string &path) const {
    if (path.empty() || path.size() > 512 || path.front() == '/' || path.back() == '/')
        return Status::failure("content_path_invalid", "Invalid relative path");
    size_t start = 0;
    for (size_t i = 0; i <= path.size(); ++i) {
        if (i < path.size() &&
            (path[i] == '\\' || path[i] == '\0' || path[i] == ':' || path[i] == '?' || path[i] == '#'))
            return Status::failure("content_path_invalid", "Forbidden path byte");
        if (i < path.size() && path[i] != '/')
            continue;
        auto segment = path.substr(start, i - start);
        if (segment.empty() || segment == "." || segment == ".." || segment.back() == ' ' || segment.back() == '.')
            return Status::failure("content_path_invalid", "Traversal or empty segment");
        start = i + 1;
    }
    for (unsigned char c : path)
        if (c < 32 || c == 127 || c == '*' || c == '"' || c == '<' || c == '>' || c == '|')
            return {"content_path_invalid", "Unsupported FAT filename byte"};
    std::string identity;
    return fat_identity(path, identity);
}
Status RevisionStore::resolve(const std::string &revision, const std::string &path, std::string &out) const {
    if (state_ != StorageState::ready && state_ != StorageState::read_only)
        return Status::failure("storage_unavailable", "SD not ready");
    if (!revision_name(revision))
        return Status::failure("revision_invalid", "Revision identifier");
    auto s = check_relative(path);
    if (!s.ok())
        return s;
    if (bundled_revision(revision) && shared_member(path)) {
        static const std::string prefix="shared/device-v1/";
        static const std::string gestures="shared/gestures-v1/";
        // Reserve the namespace: no fallback to a package-local shadow or another library version.
        const bool device_member = path.compare(0,prefix.size(),prefix)==0 &&
                                   path.find('/',prefix.size())!=std::string::npos;
        const bool gesture_member = path.compare(0,gestures.size(),gestures)==0 &&
                                    path.size()>gestures.size();
        if(!device_member && !gesture_member)
            return {"content_path_invalid","Expected shared/device-v1/<geometry>/<member> or shared/gestures-v1/<member>"};
        out=mount_path_+"/"+path;
    } else out = revision_base(mount_path_, revision) + "/" + path;
    for (size_t i = mount_path_.size() + 1; i <= out.size(); ++i) {
        if (i < out.size() && out[i] != '/')
            continue;
        const auto component = out.substr(0, i);
        const auto separator = component.find_last_of('/');
        auto exact = exact_component(component.substr(0, separator), component.substr(separator + 1));
        if (!exact.ok())
            return note(std::move(exact));
        struct stat st{};
        if (member_stat(component.c_str(), &st) != 0)
            return io_failure("stat path");
        if (S_ISLNK(st.st_mode))
            return Status::failure("content_symlink_rejected", "Links are not package members");
    }
    return {};
}
Status RevisionStore::pin(const std::string &revision) {
    std::lock_guard<std::mutex> lock(mutex_);
    #if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
    const bool flash_revision=revision==usb_flash_revision;
    if ((flash_revision && usb_flash_owned_) || (revision!=builtin_revision() && !flash_revision && usb_sd_owned_))
#else
    if (revision!=builtin_revision() && usb_sd_owned_)
#endif
        return {"storage_busy","Volume is owned by USB host"};
    std::string path;
    #if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
    std::vector<uint8_t> manifest;
    auto s=revision==usb_flash_revision?usb_storage_flash_read("package.yaml",262144,manifest):
        revision==builtin_revision() && builtin_file("package.yaml")?Status{}:resolve(revision,"package.yaml",path);
#else
    auto s = revision==builtin_revision() && builtin_file("package.yaml") ? Status{} : resolve(revision, "package.yaml", path);
#endif
    if (!s.ok())
        return s;
    if (pins_.size() >= 32 && pins_.find(revision) == pins_.end())
        return Status::failure("resource_limit", "Pinned revisions");
    ++pins_[revision];
    return {};
}
void RevisionStore::release(const std::string &revision) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto i = pins_.find(revision);
    if (i != pins_.end() && !--i->second)
        pins_.erase(i);
}
Status RevisionStore::read(const std::string &revision, const std::string &path, size_t limit,
                           std::vector<uint8_t> &out, const Operation *operation) {
    FileInfo info;
    auto s = inspect(revision, path, limit, true, info, operation);
    if (s.ok())
        out = std::move(info.document);
    return s;
}
Status RevisionStore::inspect(const std::string &revision, const std::string &path, size_t limit, bool document,
                              FileInfo &out, const Operation *operation) {
    std::lock_guard<std::mutex> lock(mutex_);
#if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
    if(revision==usb_flash_revision) {
        auto valid=check_relative(path);if(!valid.ok())return valid;
        if(operation&&(operation->cancelled()||operation->expired()))return {"cancelled","Flash package read retired"};
        std::vector<uint8_t> bytes;auto result=usb_storage_flash_read(path,limit,bytes);
        if(!result.ok())return result;
        out={path,sha256_hex(bytes.data(),bytes.size()),bytes.size(),{}};
        if(document)out.document=std::move(bytes);
        return {};
    }
#endif
    if(revision==builtin_revision() && !revision.empty()) {
        auto valid=check_relative(path);
        if(!valid.ok())return valid;
        const auto* member=builtin_file(path.c_str());
        if(!member)return {"storage_path_missing","Internal package member not found"};
        if(member->bytes>limit)return {"resource_limit","Internal package member bound"};
        if(operation&&(operation->cancelled()||operation->expired()))return {"cancelled","Internal package read retired"};

        Bytes decoded(member->bytes);
        if(!builtin_unpack(*member,decoded.data(),decoded.size()))
            return {"content_decode_failed","Internal package decompression"};
        out={};out.path=path;out.bytes=member->bytes;out.sha256=sha256_hex(decoded.data(),decoded.size());
        if(out.sha256!=member->sha256)return {"content_digest_mismatch","Internal flash member integrity"};
        if(document)out.document=std::move(decoded);
        return {};
    }
    std::string physical;
    auto s = resolve(revision, path, physical);
    if (!s.ok())
        return s;
    struct stat before{};
    if (stat(physical.c_str(), &before) != 0)
        return io_failure("file stat");
    if (!S_ISREG(before.st_mode) || before.st_size < 0 || uint64_t(before.st_size) > limit)
        return Status::failure("resource_limit", "File bound/type");
    OwnedFile f{fopen(physical.c_str(), "rb")};
    if (!f)
        return io_failure("file open");
    mbedtls_sha256_context hash;
    mbedtls_sha256_init(&hash);
    ScopeExit release_hash([&] { mbedtls_sha256_free(&hash); });
    if (mbedtls_sha256_starts(&hash, 0) != 0) {
        f.close();
        return {"hash_failed", "SHA256 initialization"};
    }
    std::array<uint8_t, 4096> buffer;
    out = {path, {}, 0, {}};
    if (document)
        out.document.reserve(before.st_size);
    while (out.bytes < uint64_t(before.st_size)) {
        if (operation && (operation->cancelled() || operation->expired())) {
            s = {"cancelled", "Storage operation cancelled or expired"};
            break;
        }
        size_t n = fread(buffer.data(), 1, std::min<uint64_t>(buffer.size(), before.st_size - out.bytes), f);
        if (!n) {
            s = Status::failure("content_truncated", "Read ended before declared file length");
            break;
        }
        if (mbedtls_sha256_update(&hash, buffer.data(), n) != 0) {
            s = Status::failure("hash_failed", "SHA256 update");
            break;
        }
        out.bytes += n;
        if (document)
            out.document.insert(out.document.end(), buffer.begin(), buffer.begin() + n);
    }
    if (s.ok() && (fgetc(f) != EOF || ferror(f)))
        s = Status::failure("content_changed", "File grew or read failed");
    uint8_t digest[32]{};
    if (s.ok() && mbedtls_sha256_finish(&hash, digest) != 0)
        s = Status::failure("hash_failed", "SHA256 finish");
    const bool media_error = ferror(f);
    struct stat after{},path_after{};
    if (s.ok() &&
        (fstat(fileno(f), &after) != 0 || stat(physical.c_str(), &path_after) != 0 ||
         !unchanged_file_metadata(before,after,path_after)))
        s = {"content_changed", "File metadata changed during read"};
    f.close();
    if (media_error) {
        state_ = StorageState::failed;
        ++mount_generation_;
    }
    if (!s.ok()) {
        out.document.clear();
        return s;
    }
    out.sha256 = hex(digest, 32);
    return {};
}
Status RevisionStore::index(const std::string &revision, size_t max_files, std::vector<std::string> &paths) {
    std::lock_guard<std::mutex> lock(mutex_);
#if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
    if(revision==usb_flash_revision)return usb_storage_flash_index(max_files,paths);
#endif
    if(revision==builtin_revision() && !revision.empty()) {
        size_t count=0;const auto* files=builtin_files(count);
        if(count>max_files)return {"resource_limit","Internal package inventory bound"};
        paths.clear();for(size_t i=0;i<count;++i)paths.emplace_back(files[i].path);
        return {};
    }
    if (!revision_name(revision) || (state_ != StorageState::ready && state_ != StorageState::read_only))
        return Status::failure("storage_unavailable", "Index requires mounted revision");
    std::vector<std::string> pending{""};
    std::set<std::string> folded;
    paths.clear();
    const auto base = revision_base(mount_path_, revision);
    while (!pending.empty()) {
        auto relative = std::move(pending.back());
        pending.pop_back();
        DIR *dir = opendir((base + "/" + relative).c_str());
        if (!dir)
            return io_failure("directory open");
        ScopeExit release_directory([&] { closedir(dir); });
        Status s;
        while (auto *entry = readdir(dir)) {
            std::string name = entry->d_name;
            if (name == "." || name == "..")
                continue;
            auto path = relative.empty() ? name : relative + "/" + name;
            s = check_relative(path);
            if (!s.ok())
                break;
            if (path == ".staging") {
                s = {"revision_incomplete", "Revision still has staging marker"};
                break;
            }
            std::string lower;
            s = fat_identity(path, lower);
            if (!s.ok())
                break;
            if (!folded.insert(lower).second) {
                s = Status::failure("content_case_collision", path);
                break;
            }
            if (folded.size() > max_files) {
                s = Status::failure("resource_limit", "Package index entries");
                break;
            }
            struct stat st{};
            if (member_stat((base + "/" + path).c_str(), &st) != 0) {
                s = io_failure("index stat");
                break;
            }
            if (S_ISLNK(st.st_mode)) {
                s = Status::failure("content_symlink_rejected", path);
                break;
            }
            if (S_ISDIR(st.st_mode)) {
                if (std::count(path.begin(), path.end(), '/') >= 32) {
                    s = Status::failure("resource_limit", "Directory depth");
                    break;
                }
                pending.push_back(path);
            } else if (S_ISREG(st.st_mode))
                paths.push_back(path);
            else {
                s = Status::failure("content_file_type", path);
                break;
            }
        }
        if (!s.ok())
            return s;
    }
    return {};
}
Status RevisionStore::index(const std::string& revision,size_t max_files,std::vector<std::string>& paths,
                            const std::vector<FileInfo>& declared) {
    auto result=index(revision,max_files,paths);
    if(!result.ok() || !bundled_revision(revision))return result;
    std::set<std::string> identities;
    for(const auto& path:paths) {
        if(shared_member(path))return {"content_inventory_mismatch","Bundled package shadows SD shared namespace"};
        std::string folded;result=fat_identity(path,folded);if(!result.ok())return result;
        identities.insert(folded);
    }
    for(const auto& member:declared) {
        if(!shared_member(member.path))continue;
        if(paths.size()>=max_files)return {"resource_limit","Shared package inventory entries"};
        std::string folded;result=fat_identity(member.path,folded);if(!result.ok())return result;
        if(!identities.insert(folded).second)return {"content_case_collision",member.path};
        FileInfo actual;result=inspect(revision,member.path,member.bytes,false,actual);
        if(!result.ok())return result;
        if(actual.bytes!=member.bytes || actual.sha256!=member.sha256)
            return {"integrity_mismatch","Shared dependency length/digest mismatch"};
        paths.push_back(member.path);
    }
    return {};
}
Status RevisionStore::begin_stage(const std::string &revision, uint64_t expected) {
    if(protected_revision(revision)||bundled_revision(revision))return {"revision_immutable","Bundled/internal package cannot be mutated by import"};
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != StorageState::ready || !revision_name(revision))
        return Status::failure("storage_unavailable", "Stage requires writable mounted SD");
    uint64_t total = 0, free = 0;
#if CONFIG_SC_BOARD_EMULATED
    const auto available = emulated_sd_space(total, free) ? ESP_OK : ESP_FAIL;
#else
    const auto available = esp_vfs_fat_info(mount_path_.c_str(), &total, &free);
#endif
    if (available != ESP_OK)
        return available == ESP_FAIL ? io_failure("free space") : idf_status(available, "FAT volume information");
    if (expected > free)
        return Status::failure("storage_full", "Candidate exceeds available space");
    auto base = mount_path_ + "/revisions";
    auto s = mkdirs(base);
    if (!s.ok())
        return note(std::move(s));
    if (mkdir((base + "/" + revision).c_str(), 0755) != 0)
        return errno == EEXIST ? Status::failure("revision_exists", "Never overwrite immutable revision")
                               : io_failure("stage directory");
    return note(durable_file(base + "/" + revision + "/.staging", nullptr, 0));
}
Status RevisionStore::write_chunk(const std::string &revision, const std::string &path, uint64_t offset,
                                  const uint8_t *bytes, size_t n, bool last) {
    if(protected_revision(revision)||bundled_revision(revision))return {"revision_immutable","Bundled/internal package cannot be mutated by import"};
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != StorageState::ready || !revision_name(revision) || revision == active_revision_ ||
        pins_.count(revision))
        return Status::failure("revision_immutable", "Cannot write selected/pinned revision");
    auto s = check_relative(path);
    if (!s.ok())
        return s;
    if (path[0] == '.' || path.find("/.") != std::string::npos)
        return Status::failure("content_path_reserved", "Reserved metadata path");
    const auto base = mount_path_ + "/revisions/" + revision;
    struct stat marker{};
    if (stat((base + "/.staging").c_str(), &marker) != 0)
        return Status::failure("revision_sealed", "Missing staging marker");
    auto physical = base + "/" + path;
    auto slash = physical.find_last_of('/');
    s = mkdirs(physical.substr(0, slash));
    if (!s.ok())
        return note(std::move(s));
    int fd = open(physical.c_str(), offset ? O_RDWR : (O_WRONLY | O_CREAT | O_EXCL), 0644);
    if (fd < 0)
        return io_failure("staging file open");
    OwnedFile f{fdopen(fd, offset ? "r+b" : "wb")};
    if (!f) {
        close(fd);
        return io_failure("staging stream open");
    }
    if (fseek(f, 0, SEEK_END) != 0 || uint64_t(ftell(f)) != offset) {
        f.close();
        return Status::failure("content_offset_mismatch", "Import must append contiguous bytes");
    }
    bool ok = !n || fwrite(bytes, 1, n, f) == n;
    if (last)
        ok = ok && fflush(f) == 0 && fsync(fileno(f)) == 0;
    if (f.close() != 0)
        ok = false;
    return ok ? Status{} : io_failure("staging write");
}
Status RevisionStore::seal(const std::string &revision) {
    if(protected_revision(revision)||bundled_revision(revision))return {"revision_immutable","Bundled/internal package cannot be mutated by import"};
    std::lock_guard<std::mutex> lock(mutex_);
    if (!revision_name(revision) || state_ != StorageState::ready)
        return Status::failure("storage_unavailable", "Seal revision");
    auto path = mount_path_ + "/revisions/" + revision + "/.staging";
    return unlink(path.c_str()) == 0 ? Status{} : io_failure("seal revision");
}
Status RevisionStore::record_import(const std::string &revision, const std::string &source, const std::string &digest) {
    if(protected_revision(revision)||bundled_revision(revision))return {"revision_immutable","Bundled/internal package cannot be mutated by import"};
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != StorageState::ready || !revision_name(revision) || !valid_import_source_identity(source) ||
        digest.size() != 64)
        return {"content_provenance_invalid", "Writable storage and credential-free bounded import identity required"};
    const auto directory = mount_path_ + "/sc-platform/imports";
    auto status = mkdirs(directory);
    if (!status.ok())
        return note(std::move(status));
    const auto prefix = std::string("SCIMPORT1\n") + revision + "\n" + digest + "\n" + source + "\n";
    const auto record = prefix + sha256_hex(reinterpret_cast<const uint8_t *>(prefix.data()), prefix.size()) + "\n";
    const auto path = directory + "/" + revision + ".record";
    struct stat existing{};
    if (stat(path.c_str(), &existing) != 0) {
        if (errno != ENOENT)
            return io_failure("provenance stat");
        status = durable_file(path, reinterpret_cast<const uint8_t *>(record.data()), record.size());
        if (!status.ok())
            return note(std::move(status));
    }
    // An interrupted finalization may retry the identical record. A differing
    // identity is rejected by exact readback, never overwritten.
    OwnedFile file{fopen(path.c_str(), "rb")};
    if (!file)
        return io_failure("provenance readback");
    std::array<char, 2560> bytes{};
    const auto count = fread(bytes.data(), 1, bytes.size(), file);
    const bool good = !ferror(file) && count == record.size();
    file.close();
    return good && std::string(bytes.data(), count) == record
               ? Status{}
               : Status::failure("content_provenance_readback_failed", "Import identity did not survive readback");
}
// Records are text with a checksum over the exact prefix; no native struct layout on disk.
static std::string encode_selection(const Selection &s) {
    auto prefix =
        std::string("SCSEL1\n") + std::to_string(s.generation) + "\n" + s.revision + "\n" + s.manifest_digest + "\n";
    return prefix + sha256_hex(reinterpret_cast<const uint8_t *>(prefix.data()), prefix.size()) + "\n";
}
static bool decode_selection(const std::string &data, Selection &out) {
    std::vector<std::string> lines;
    size_t start = 0;
    for (size_t i = 0; i < data.size(); ++i)
        if (data[i] == '\n') {
            lines.push_back(data.substr(start, i - start));
            start = i + 1;
        }
    if (lines.size() != 5 || start != data.size() || lines[0] != "SCSEL1" || !revision_name(lines[2]) ||
        lines[3].size() != 64)
        return false;
    if (lines[1].empty() || lines[1].size() > 20)
        return false;
    uint64_t generation = 0;
    for (char c : lines[1]) {
        if (c < '0' || c > '9' || generation > (UINT64_MAX - (c - '0')) / 10)
            return false;
        generation = generation * 10 + c - '0';
    }
    if (!generation)
        return false;
    for (char c : lines[3])
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
    auto prefix = data.substr(0, data.size() - 65);
    if (sha256_hex(reinterpret_cast<const uint8_t *>(prefix.data()), prefix.size()) != lines[4])
        return false;
    out = {generation, lines[2], lines[3]};
    return true;
}
static bool root_file_name(const std::string &name) {
    if (name.empty() || name.size() > 32 || name[0] == '.')
        return false;
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
    });
}
Status RevisionStore::read_root_file(const std::string &name, size_t limit, std::vector<uint8_t> &out) {
    std::lock_guard<std::mutex> lock(mutex_);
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
        f.close();
        if (!complete)
            return Status::failure("content_truncated", "Root file ended early");
        return {};
    }
    return Status::failure("storage_path_missing", "Root file absent");
}
Status RevisionStore::write_root_file(const std::string &name, const uint8_t *bytes, size_t size) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!root_file_name(name) || size > 65536)
        return Status::failure("storage_path_invalid", "Root file name or size");
    if (usb_sd_owned_)
        return {"storage_busy", "Volume is owned by USB host"};
    if (state_ != StorageState::ready)
        return Status::failure("storage_unavailable", "Root file write requires writable mounted SD");
    const auto path = mount_path_ + "/" + name, pending = path + ".tmp";
    auto s = durable_file(pending, bytes, size);
    if (!s.ok()) {
        unlink(pending.c_str());
        return note(std::move(s));
    }
    // FAT rename cannot replace on every VFS version: retry after removing the
    // old file. A crash in that gap leaves the complete .tmp for read_root_file.
    if (rename(pending.c_str(), path.c_str()) != 0 && (unlink(path.c_str()) != 0 || rename(pending.c_str(), path.c_str()) != 0))
        return io_failure("root file replace");
    return {};
}
Status RevisionStore::recovery(std::vector<Selection> &out) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ != StorageState::ready && state_ != StorageState::read_only)
            return {"storage_unavailable", "Recovery requires mounted storage"};
    }
    out.clear();
    for (int slot = 0; slot < 2; ++slot) {
        auto path = mount_path_ + "/selection." + std::to_string(slot);
        OwnedFile f{fopen(path.c_str(), "rb")};
        if (!f) {
            if (errno == ENOENT)
                continue;
            return io_failure("selection record open");
        }
        std::array<char, 512> bytes{};
        auto n = fread(bytes.data(), 1, bytes.size(), f);
        bool read_failed = ferror(f);
        bool good = !read_failed && n < bytes.size();
        f.close();
        if (read_failed)
            return io_failure("selection record read");
        Selection s;
        if (good && decode_selection(std::string(bytes.data(), n), s))
            out.push_back(std::move(s));
    }
    std::sort(out.begin(), out.end(), [](const auto &a, const auto &b) { return a.generation > b.generation; });
    return out.empty()
               ? Status::failure("content_selection_missing", "No valid selection record; explicit recovery required")
               : Status{};
}
Status RevisionStore::publication(const std::string &revision, const std::string &digest, Selection &out,
                                  Operation &operation) {
    if(protected_revision(revision))return {"revision_immutable","Internal fallback is not an SD publication"};
    if (digest.size() != 64 || !revision_name(revision))
        return Status::failure("publication_invalid", "Record fields");
    FileInfo manifest;
    auto s = inspect(revision, "package.yaml", 262144, false, manifest);
    if (!s.ok())
        return s;
    if (manifest.sha256 != digest)
        return Status::failure("manifest_digest_mismatch", "Publication readback");
    std::vector<Selection> records;
    auto recovered = recovery(records);
    if (!recovered.ok() && recovered.code != "content_selection_missing")
        return recovered;
    uint64_t gen = records.empty() ? 1 : records.front().generation + 1;
    if (!gen)
        return Status::failure("generation_exhausted", "Selection generation cannot wrap");
    out = {gen, revision, digest};
    const auto bytes = encode_selection(out);
    if (!operation.begin_commit())
        return {"cancelled", "Publication retired before its durable commit boundary"};
    s = durable_file(mount_path_ + "/selection." + std::to_string(gen % 2),
                     reinterpret_cast<const uint8_t *>(bytes.data()), bytes.size());
    // Once writing starts, an I/O failure cannot prove that the selection was
    // not persisted. Recovery must inspect both records before another claim.
    if (!s.ok()) {
        note(std::move(s));
        return {"publication_outcome_unknown", "Selection write failed after the commit boundary; recover records"};
    }
    std::vector<Selection> verify;
    s = recovery(verify);
    if (!s.ok())
        return {"publication_outcome_unknown",
                "Selection readback unavailable after the commit boundary; recover records"};
    for (const auto &r : verify)
        if (r.generation == gen && r.revision == revision && r.manifest_digest == digest)
            return {};
    return {"publication_outcome_unknown", "Candidate selection not established by readback; recover records"};
}
Status RevisionStore::select_verified(const Selection &s, const std::function<Status()>& persist) {
    std::lock_guard<std::mutex> lock(mutex_);
#if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
    if(s.revision==usb_flash_revision) {
        std::vector<uint8_t> bytes;auto result=usb_storage_flash_read("package.yaml",262144,bytes);
        if(!result.ok())return result;
        if(s.generation!=0 || s.manifest_digest!=sha256_hex(bytes.data(),bytes.size()))return {"manifest_digest_mismatch","Flash selection must match mounted manifest"};
        active_revision_=s.revision;return {};
    }
#endif
    if(s.revision==builtin_revision() && !s.revision.empty()) {
        const auto* manifest=builtin_file("package.yaml");
        if(!manifest||s.generation!=0||s.manifest_digest!=manifest->sha256)
            return {"manifest_digest_mismatch","Internal selection must match embedded manifest"};
        active_revision_=s.revision;return {};
    }
    if ((state_ != StorageState::ready && state_ != StorageState::read_only) || !revision_name(s.revision))
        return Status::failure("storage_unavailable", "Selection requires verified revision");
    // Allocate before persistence; publishing the selected name after a successful save cannot fail.
    auto selected_revision=s.revision;
    if (persist) { const auto saved=persist(); if(!saved.ok())return saved; }
    active_revision_.swap(selected_revision);
    return {};
}
std::optional<Selection> RevisionStore::internal_demo() const {
#if defined(ESP_PLATFORM) || defined(SC_FLASH_STORAGE_TEST)
    std::vector<uint8_t> bytes;
    if(usb_storage_flash_read("package.yaml",262144,bytes).ok())return Selection{0,usb_flash_revision,sha256_hex(bytes.data(),bytes.size())};
#endif
    return embedded_demo();
}
std::optional<Selection> RevisionStore::embedded_demo() const {
    const auto* manifest=builtin_file("package.yaml");
    if(!manifest)return {};
    return Selection{0,builtin_revision(),manifest->sha256};
}


} // namespace smoothie_control::platform
