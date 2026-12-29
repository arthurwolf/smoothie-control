// InterfaceCatalogue: interfaces as plain folders under data/screens/src/ (plan Task 1.4).
// Reads only package.yaml (metadata), interface.yaml and the entry screen's existence: no hashes,
// no screen decoding. Screens are checked when they are compiled or opened.
#include "sc_platform/interface_catalogue.hpp"
#include <smoothie_control/core.hpp>
#include <smoothie_control/interface_settings.hpp>
#include <algorithm>

namespace smoothie_control::platform {
namespace {
constexpr size_t kMetadataLimit = 262144;
constexpr size_t kInterfaceYamlLimit = 4096;

std::string source_path(std::string_view folder, std::string_view below = {}) {
    std::string out(content_layout::kSourcePrefix);
    out.append(folder);
    if (!below.empty()) out.append("/").append(below);
    return out;
}
Status read_interface_yaml(const ContentFiles& files, ContentRoot root, const std::string& folder, InterfaceFolderInfo& out) {
    std::vector<uint8_t> bytes;
    auto status = files.read({root, source_path(folder, "interface.yaml")}, kInterfaceYamlLimit, bytes);
    if (!status.ok()) return Status::failure("interface_metadata_missing", "interface.yaml: " + status.message);
    // Same decoder as the browser (both cores): id must equal the folder name.
    auto decoded = decode_interface_metadata(bytes, folder, Limits{});
    if (!decoded.ok) return Status::failure("interface_metadata_invalid", "interface.yaml: " + decoded.error.message);
    out = {std::move(decoded.value.id), std::move(decoded.value.title), std::move(decoded.value.description)};
    return {};
}

bool file_present(const ContentFiles& files, const std::optional<ContentPath>& path) {
    bool directory = false;
    return path && files.is_directory(*path, directory).ok() && !directory;
}

std::string_view parent_prefix(std::string_view path) {
    const auto slash = path.rfind('/');
    return slash == path.npos ? std::string_view{} : path.substr(0, slash + 1);
}

Status check_required(const ContentFiles& files, const InterfaceEntry& entry) {
    const auto& required = entry.metadata.required_content;
    std::vector<std::string_view> names;
    // Keep manifest order for errors. Runs of siblings in the shipped
    // packages (e.g. probing and icons) need only one directory read each.
    for (size_t begin = 0, end; begin < required.size(); begin = end) {
        const auto prefix = parent_prefix(required[begin]);
        end = begin + 1;
        while (end < required.size() && parent_prefix(required[end]) == prefix) ++end;
        if (end - begin >= 4) {
            auto directory = interface_content_path(entry.interface_id, required[begin]);
            if (directory) {
                directory->relative.resize(directory->relative.rfind('/'));
                names.clear();
                names.reserve(end - begin);
                for (auto i = begin; i < end; ++i)
                    names.push_back(std::string_view(required[i]).substr(prefix.size()));
                std::sort(names.begin(), names.end());
                if (files.contains_files(*directory, names)) continue;
            }
        }
        for (auto i = begin; i < end; ++i) {
            if (!file_present(files, interface_content_path(entry.interface_id, required[i])))
                return Status::failure("required_content_missing", "Required content " + required[i] + " not found");
        }
    }
    return {};
}
}  // namespace

bool valid_interface_folder(std::string_view folder) {
    return content_layout::interface_folder(folder);
}
std::string interface_id_for(ContentRoot root, std::string_view folder) {
    return std::string(content_root_name(root)) + ":" + std::string(folder);
}
std::optional<std::pair<ContentRoot, std::string>> parse_interface_id(std::string_view id) {
    const auto colon = id.find(':');
    if (colon == std::string_view::npos) return std::nullopt;
    const auto root_name = id.substr(0, colon);
    const auto folder = id.substr(colon + 1);
    if (!valid_interface_folder(folder)) return std::nullopt;
    for (auto root : {ContentRoot::sd, ContentRoot::flash, ContentRoot::builtin})
        if (root_name == content_root_name(root)) return std::make_pair(root, std::string(folder));
    return std::nullopt;
}
std::string encode_interface_selection(std::string_view interface_id) { return "v2:" + std::string(interface_id); }
std::optional<std::string> decode_interface_selection(std::string_view stored) {
    if (stored.substr(0, 3) != "v2:") return std::nullopt;
    const auto id = stored.substr(3);
    if (!parse_interface_id(id)) return std::nullopt;
    return std::string(id);
}
std::string choose_interface(const std::vector<InterfaceEntry>& entries, const std::optional<std::string>& stored) {
    if (stored)
        for (const auto& entry : entries)
            if (entry.valid() && entry.interface_id == *stored) return entry.interface_id;
    if (stored && *stored == kBuiltinInterfaceId) return kBuiltinInterfaceId;
    for (auto root : {ContentRoot::sd, ContentRoot::flash})
        for (const auto& entry : entries)
            if (entry.valid() && entry.root == root) return entry.interface_id;
    return kBuiltinInterfaceId;
}

std::optional<ContentPath> interface_content_path(std::string_view interface_id, std::string_view path) {
    const auto parsed = parse_interface_id(interface_id);
    if (!parsed || parsed->first == ContentRoot::builtin || !check_content_relative(path).ok()) return std::nullopt;
    constexpr std::string_view shared = "shared/";
    std::string relative(content_layout::kSourcePrefix);
    if (path.substr(0, shared.size()) == shared) {
        if (path.size() == shared.size()) return std::nullopt;
        relative.append(path);
    } else relative.append(parsed->second).append("/").append(path);
    return ContentPath{parsed->first, std::move(relative)};
}
std::vector<std::string> boot_candidates(const std::vector<InterfaceEntry>& entries, const std::optional<std::string>& stored,
                                         bool pending_switch, bool builtin_available) {
    std::vector<std::string> out;
    const auto valid = [&](const std::string& id) {
        if (id == kBuiltinInterfaceId) return builtin_available;
        return std::any_of(entries.begin(), entries.end(), [&](const auto& e) { return e.valid() && e.interface_id == id; });
    };
    if (stored && valid(*stored)) out.push_back(*stored);
    if (pending_switch) return out;
    for (auto root : {ContentRoot::sd, ContentRoot::flash})
        for (const auto& entry : entries)
            if (entry.valid() && entry.root == root && (!stored || entry.interface_id != *stored)) out.push_back(entry.interface_id);
    if (builtin_available && (!stored || *stored != kBuiltinInterfaceId)) out.push_back(kBuiltinInterfaceId);
    return out;
}

InterfaceEntry InterfaceCatalogue::inspect(const ContentFiles& files, ContentRoot root, const std::string& folder) const {
    InterfaceEntry entry;
    entry.root = root;
    entry.folder = folder;
    entry.interface_id = interface_id_for(root, folder);
    entry.info.id = folder;
    entry.info.title = folder;
    if (!valid_interface_folder(folder)) {
        entry.error = Status::failure("interface_folder_invalid", "Folder names start with a-z and use up to 48 of a-z, 0-9, '_' or '-'");
        return entry;
    }
    {
        std::vector<uint8_t> bytes;
        auto status = files.read({root, source_path(folder, "package.yaml")}, kMetadataLimit, bytes);
        if (!status.ok()) {
            entry.error = Status::failure("package_metadata_missing", "package.yaml: " + status.message);
            return entry;
        }
        auto metadata = decode_package_metadata(bytes, Limits{});
        if (!metadata.ok) {
            entry.error = Status::failure("package_metadata_invalid", "package.yaml: " + metadata.error.message);
            return entry;
        }
        entry.metadata = std::move(metadata.value);
    }
    auto status = read_interface_yaml(files, root, folder, entry.info);
    if (!status.ok()) {
        entry.error = status;
        return entry;
    }
    if (!file_present(files, interface_content_path(entry.interface_id, entry.metadata.entry_screen)))
        entry.error = Status::failure("entry_screen_missing", "Entry screen " + entry.metadata.entry_screen + " not found");
    else
        entry.error = check_required(files, entry);
    return entry;
}

Status InterfaceCatalogue::scan(const ContentFiles& files, std::vector<InterfaceEntry>& out) const {
    out.clear();
    Status result;
    const std::string src(content_layout::kSourcePrefix.substr(0, content_layout::kSourcePrefix.size() - 1));
    for (auto root : {ContentRoot::sd, ContentRoot::flash}) {
        std::vector<DirectoryEntry> listing;
        const auto listed = files.list({root, src}, kMaxEntriesPerRoot, listing);
        if (!listed.ok()) {
            // A missing tree or an absent root simply contributes nothing; other errors are reported.
            if (listed.code != "content_not_found" && listed.code != "content_root_unavailable" &&
                listed.code != "storage_unavailable" && result.ok())
                result = listed;
            continue;
        }
        for (const auto& item : listing) {
            if (!item.is_directory || item.name.empty() || item.name[0] == '.' || item.name == "shared") continue;
            if (out.size() >= kMaxInterfaces)
                return Status::failure("interface_limit", "At most 64 interface folders are supported");
            auto entry = inspect(files, root, item.name);
            // Startup needs declarations, theme and entry screen. Release the
            // validation-only paths before examining another package.
            std::vector<std::string>().swap(entry.metadata.required_content);
            out.push_back(std::move(entry));
        }
    }
    return result;
}
}  // namespace smoothie_control::platform
