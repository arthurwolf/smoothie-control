#include "pi_pack_install.hpp"
#include "pi_screen_check.hpp"
#include "sc_platform/interface_catalogue.hpp"
#include <smoothie_control/core.hpp>
#include <smoothie_control/interface_settings.hpp>
#include <algorithm>
#include <chrono>
#include <dirent.h>
#include <map>
#include <sys/syscall.h>
#include <thread>

namespace smoothie_control::linux_host {
namespace {
constexpr std::size_t max_files = 2048, max_pack = 64u << 20, max_member = 16u << 20;
constexpr unsigned max_depth = 12;

struct Folder {
    int fd;
    Folder(int parent, const char* name)
        : fd(::openat(parent, name, O_DIRECTORY | O_RDONLY | O_CLOEXEC | O_NOFOLLOW)) {}
    ~Folder() { if (fd >= 0) ::close(fd); }
    Folder(const Folder&) = delete;
    Folder& operator=(const Folder&) = delete;
    bool identity(PiRecordDirectory::Identity& result) const {
        struct stat info{};
        if (fd < 0 || ::fstat(fd, &info)) return false;
        result = {info.st_dev, info.st_ino};
        return true;
    }
};

bool list(int parent, std::size_t limit, std::vector<std::string>& names) {
    const int fd = ::openat(parent, ".", O_DIRECTORY | O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    DIR* dir = ::fdopendir(fd);
    if (!dir) { ::close(fd); return false; }
    struct Close { DIR* dir; ~Close() { ::closedir(dir); } } close{dir};
    for (;;) {
        errno = 0;
        const auto* item = ::readdir(dir);
        if (!item) break;
        std::string name(item->d_name);
        if (name == "." || name == "..") continue;
        if (names.size() >= limit) return false;
        names.push_back(std::move(name));
    }
    if (errno) return false;
    std::sort(names.begin(), names.end());
    return true;
}

struct Inspection {
    PiPackOffer offer;
    const std::atomic_bool& canceled;
    std::size_t members = 0;
    std::map<std::string, std::string> files;
    Bytes index;
    bool publishing = false;

    bool same_member(const struct stat& before, int parent, const std::string& name) const {
        struct stat after{};
        return !::fstatat(parent, name.c_str(), &after, AT_SYMLINK_NOFOLLOW) &&
               before.st_dev == after.st_dev && before.st_ino == after.st_ino &&
               before.st_size == after.st_size && before.st_mode == after.st_mode &&
               before.st_ctim.tv_sec == after.st_ctim.tv_sec &&
               before.st_ctim.tv_nsec == after.st_ctim.tv_nsec;
    }

    bool walk(int parent, const std::string& prefix, unsigned depth) {
        std::vector<std::string> names;
        if (depth > max_depth || !list(parent, max_files - members, names) || names.empty()) return false;
        members += names.size();
        for (const auto& name : names) {
            if (canceled.load() || name.front() == '.') return false;
            const auto path = prefix + name;
            const auto normalized = normalize_content_path(path);
            if (!normalized.ok || normalized.value != path || path.size() > 400) return false;
            struct stat info{};
            if (::fstatat(parent, name.c_str(), &info, AT_SYMLINK_NOFOLLOW) ||
                info.st_dev != offer.volume.first) return false;
            if (S_ISDIR(info.st_mode)) {
                Folder child(parent, name.c_str());
                if (child.fd < 0 || !walk(child.fd, path + "/", depth + 1) ||
                    !same_member(info, parent, name)) return false;
                continue;
            }
            if (!S_ISREG(info.st_mode) || info.st_nlink != 1 || info.st_size <= 0 ||
                std::uint64_t(info.st_size) > std::min(max_member, max_pack - offer.bytes)) return false;
            std::optional<Bytes> data;
            if (!PiRecordDirectory::read_at(parent, name.c_str(), data,
                    std::min(max_member, max_pack - offer.bytes)) || !data) return false;
            if (name.size() >= 5) {
                auto extension = name.substr(name.size() - 5);
                for (auto& ch : extension) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
                if (extension == ".wasm") return false;
            }
            if (publishing) {
                const int file = ::openat(parent, name.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
                if (file < 0) return false;
                struct stat opened{};
                const bool durable = !::fstat(file, &opened) && S_ISREG(opened.st_mode) &&
                    opened.st_dev == info.st_dev && opened.st_ino == info.st_ino && !::fsync(file);
                ::close(file);
                if (!durable) return false;
            }
            if (!same_member(info, parent, name)) return false;
            offer.bytes += data->size();
            ++offer.files;

            index.insert(index.end(), path.begin(), path.end());
            index.push_back(0);
            const auto digest = screen_source_sha256(*data);
            files.emplace(path, digest);
            index.insert(index.end(), digest.begin(), digest.end());
        }
        return !publishing || ::fsync(parent) == 0;
    }
};

PiPackResult reject(std::string message) { return {std::move(message), {}, false}; }

bool named_folder(int parent, const std::string& name, PiRecordDirectory::Identity expected) {
    struct stat value{};
    return !::fstatat(parent, name.c_str(), &value, AT_SYMLINK_NOFOLLOW) && S_ISDIR(value.st_mode) &&
           value.st_dev == expected.first && value.st_ino == expected.second;
}
} // namespace

bool PiPackOffer::same(const PiPackOffer& b) const {
    return folder == b.folder && version == b.version && digest == b.digest && volume == b.volume &&
           data == b.data && screens == b.screens && incoming == b.incoming && source == b.source &&
           pack == b.pack && files == b.files && bytes == b.bytes;
}

PiPackResult inspect_pi_pack(const std::string& root, const std::optional<PiPackOffer>& confirmed,
                             const std::atomic_bool& canceled) {
    PiRecordDirectory volume(root);
    Folder data(volume.fd(), "data"), screens(data.fd, "screens");
    Folder incoming(screens.fd, "incoming"), source(screens.fd, "src");
    Inspection scan{{}, canceled, 0, {}, {}, confirmed.has_value()};
    auto& offer = scan.offer;
    const auto identity = volume.identity();
    if (!identity || !data.identity(offer.data) || !screens.identity(offer.screens) ||
        !source.identity(offer.source) || offer.data.first != identity->first ||
        offer.screens.first != identity->first) return reject("Screen storage unavailable.");
    offer.volume = *identity;
    std::vector<std::string> items;
    if (!incoming.identity(offer.incoming) || !list(incoming.fd, 1, items) || items.size() != 1)
        return reject("Put one interface folder in data/screens/incoming.");
    offer.folder = items.front();
    if (!platform::valid_interface_folder(offer.folder) || offer.folder == "shared")
        return reject("Invalid interface folder name.");
    const auto* name = offer.folder.c_str();
    Folder pack(incoming.fd, name);
    if (!pack.identity(offer.pack) || offer.pack.first != identity->first ||
        offer.incoming.first != identity->first || offer.source.first != identity->first)
        return reject("Use a folder on the panel data volume.");
    struct stat existing{};
    if (!::fstatat(source.fd, name, &existing, AT_SYMLINK_NOFOLLOW) || errno != ENOENT)
        return reject("That interface already exists. Use a different folder and interface ID.");
    std::vector<std::string> installed;
    if (!list(source.fd, platform::InterfaceCatalogue::kMaxEntriesPerRoot - 1, installed) ||
        static_cast<std::size_t>(std::count_if(installed.begin(), installed.end(), [](const auto& id) {
            return id.front() != '.' && id != "shared";
        })) >= platform::InterfaceCatalogue::kMaxInterfaces)
        return reject("No room in the interface list.");
    struct stat original{};
    if (::fstat(pack.fd, &original) || !scan.walk(pack.fd, "", 0))
        return reject("Could not verify pack files. Check sizes, links and storage.");
    offer.digest = screen_source_sha256(scan.index);
    const auto member = [&](const std::string& path, std::size_t maximum) -> std::optional<Bytes> {
        const auto digest = scan.files.find(path);
        if (digest == scan.files.end()) return {};
        return checked_screen_source(pack.fd, path, digest->second, maximum);
    };
    const auto metadata = member("interface.yaml", 4096);
    const auto package = member("package.yaml", Limits{}.max_document_bytes);
    if (!metadata || !package || !decode_interface_metadata(*metadata, offer.folder, Limits{}).ok)
        return reject("Check interface.yaml and package.yaml.");
    const auto decoded = decode_package_metadata(*package, Limits{});
    if (!decoded.ok || !decoded.value.plugins.empty()) return reject("Use a valid interface without plugins.");
    const auto& declaration = decoded.value;
    offer.version = declaration.package_version;
    if (offer.version.empty() || offer.version.size() > 128)
        return reject("Check package_version in package.yaml.");
    const auto home = member(declaration.entry_screen, Limits{}.max_document_bytes);
    if (!home) return reject("The entry screen is missing.");
    const auto entry = decode_screen(*home, Limits{}, declaration.entry_screen, &generated_component_registry());
    if (!entry.ok) return reject("The entry screen is invalid.");
    for (const auto& action : entry.value.on_enter) {
        using Kind = Action::Kind;
        if (action.kind == Kind::set_setting || action.kind == Kind::machine_request ||
            action.kind == Kind::run_plugin || action.kind == Kind::play_sound ||
            action.kind == Kind::show_dialog)
            return reject("The home screen must wait for operator input before acting.");
    }
    if (declaration.frame)
        return reject("Use a screen-specific frame for this interface.");
    if (declaration.theme) {
        const auto theme = member(*declaration.theme, Limits{}.max_document_bytes);
        if (!theme || !decode_theme(*theme, Limits{}, *declaration.theme).ok)
            return reject("The package theme is missing or invalid.");
    }
    platform::ContentFiles installed_files(root, "");
    for (const auto& required : declaration.required_content) {
        if (canceled.load()) return reject("Review canceled.");
        if (required.compare(0, 7, "shared/") == 0) {
            const auto path = platform::interface_content_path("sd:" + offer.folder, required);
            bool directory = false;
            if (!path || !installed_files.is_directory(*path, directory).ok() || directory)
                return reject("Required shared screen or asset missing.");
        } else if (!scan.files.count(required)) return reject("Required pack file missing.");
    }
    if (!scan.same_member(original, incoming.fd, offer.folder))
        return reject("The incoming folder changed. Review it again.");
    if (!confirmed) return {"Review the interface before installing.", offer, false};
    const auto still_mounted = [&] {
        return PiRecordDirectory(root).identity() == identity &&
               named_folder(volume.fd(), "data", offer.data) && named_folder(data.fd, "screens", offer.screens) &&
               named_folder(screens.fd, "incoming", offer.incoming) && named_folder(screens.fd, "src", offer.source);
    };
    if (!confirmed->same(offer) || canceled.load() || !volume.lock() || !still_mounted() ||
        !named_folder(incoming.fd, offer.folder, offer.pack))
        return reject("Pack or storage changed. Review it again.");
    // Publication cannot replace an existing directory, even if it appeared
    // after review. The previous pack and selection are never write targets.
#ifdef SYS_renameat2
    constexpr unsigned no_replace = 1;
    if (canceled.load() || ::syscall(SYS_renameat2, incoming.fd, name, source.fd, name, no_replace))
        return reject("Install declined. Check the incoming folder and available space.");
    const bool source_synced = !::fsync(source.fd);
    const bool incoming_synced = !::fsync(incoming.fd);
    if (!source_synced || !incoming_synced || !still_mounted() || !named_folder(source.fd, offer.folder, offer.pack))
        return {"Install unconfirmed. Recheck all screens before retrying.", {}, true};
    return {"Installed " + offer.folder + ". Recheck all screens to refresh the list.", {}, true};
#else
    return reject("This system cannot install without replacing existing files.");
#endif
}

void PiPackInstall::presented(U32 runtime, const RenderFrame& frame, Clock::time_point now) {
    if (!offer_ || runtime != owner_ || frame.screen_instance_id != screen_) return;
    for (const auto& node : frame.nodes) {
        if (node.id != "pi_pack_status" || !node.text || node.clip.width <= 0 || node.clip.height <= 0)
            continue;
        if (node.text->find(offer_->digest.substr(0, 12)) != std::string::npos)
            activation_.presented(now);
    }
}

void PiPackInstall::retire() {
    activation_ = {};
    if (canceled_) canceled_->store(true);
    offer_.reset();
    message_.clear();
    owner_ = screen_ = 0;
}

bool PiPackInstall::begin(const std::string& root, U32 runtime, U32 screen, bool install,
                          Clock::time_point activated) {
    if (pending() || !screen || (install && (!offer_ || !owns(runtime, screen)))) return false;
    if (install && (!fresh(reviewed_, activated, Clock::now()) || !activation_.consume(activated))) {
        retire();
        message_ = "Review expired. Check the incoming interface again.";
        return true;
    }
    auto approved = install ? offer_ : std::nullopt;
    retire();
    owner_ = runtime;
    screen_ = screen;
    installing_ = install;
    try {
        canceled_ = std::make_shared<std::atomic_bool>(false);
        std::packaged_task<PiPackResult()> task([root, approved, cancel = canceled_] {
            return inspect_pi_pack(root, approved, *cancel);
        });
        auto result = task.get_future();
        std::thread(std::move(task)).detach();
        task_ = std::move(result);
        message_ = install ? "Installing interface…" : "Checking incoming interface…";
    } catch (...) {
        message_ = "Could not start the storage check.";
    }
    return true;
}

bool PiPackInstall::poll() {
    if (offer_ && Clock::now() - reviewed_ >= std::chrono::seconds(60)) {
        retire();
        message_ = "Review expired. Check the incoming interface again.";
        return true;
    }
    if (!pending() || task_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    try {
        auto result = task_.get();
        if (canceled_->load()) {
            if (installing_) message_ = "Install interrupted. Recheck all screens before retrying.";
        } else {
            message_ = std::move(result.message);
            offer_ = std::move(result.offer);
            if (offer_) reviewed_ = Clock::now();
        }
    } catch (...) {
        message_ = "Storage check failed. Recheck all screens.";
    }
    return true;
}

JsonValue PiPackInstall::state() const {
    JsonValue::Object result{{"busy", pending()}, {"ready", reviewing()}, {"message", message_}};
    if (offer_) {
        result["id"] = offer_->folder;
        result["version"] = offer_->version;
        result["files"] = double(offer_->files);
        result["bytes"] = double(offer_->bytes);
        result["digest"] = offer_->digest.substr(0, 12);
    }
    return result;
}
} // namespace smoothie_control::linux_host
