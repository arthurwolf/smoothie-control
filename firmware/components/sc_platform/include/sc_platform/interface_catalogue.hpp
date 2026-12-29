#pragma once
// Interfaces as plain folders (docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.2, Task 1.4).
// An interface is data/screens/src/<folder>/ on the SD card or the interface flash, holding a
// metadata-only package.yaml and interface.yaml. Its id is "<root>:<folder>" (sd, flash, builtin).
// Selection is stored in NVS key "interface" as "v2:<interface_id>"; legacy "v1:" values are unset.
#include "sc_platform/content_files.hpp"
#include <smoothie_control/contracts.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace smoothie_control::platform {
struct InterfaceFolderInfo { std::string id, title, description; };
struct InterfaceEntry {
    std::string interface_id;  // "sd:cnc"
    ContentRoot root = ContentRoot::sd;
    std::string folder;        // "cnc"
    InterfaceFolderInfo info;
    PackageMetadata metadata;
    Status error;              // ok: selectable; otherwise listed with this error, never auto-selected
    bool valid() const { return error.ok(); }
};

class InterfaceCatalogue {
public:
    static constexpr size_t kMaxEntriesPerRoot = 256;
    static constexpr size_t kMaxInterfaces = 64;
    // Scans src/*/ in the SD then the flash root (unavailable roots are skipped). Entries are sorted
    // by root then folder name. Names starting with '.' and the reserved "shared" are ignored.
    // Validates required_content, then releases that list. Use inspect for
    // the full package metadata of a single interface.
    // Returns interface_limit when more than kMaxInterfaces folders exist (out keeps the first 64).
    Status scan(const ContentFiles& files, std::vector<InterfaceEntry>& out) const;
    // Reads and validates one folder (also used after an edit or upload of a single interface).
    InterfaceEntry inspect(const ContentFiles& files, ContentRoot root, const std::string& folder) const;
};

// Folder grammar = interface id grammar: [a-z][a-z0-9_-]{0,47}.
bool valid_interface_folder(std::string_view folder);
std::string interface_id_for(ContentRoot root, std::string_view folder);
// "sd:cnc" -> {sd, "cnc"}; nullopt for an unknown root or an invalid folder.
std::optional<std::pair<ContentRoot, std::string>> parse_interface_id(std::string_view id);

// Where a file of an interface lives: "shared/<rest>" -> src/shared/<rest> (the shared library),
// any other path -> src/<folder>/<path>. nullopt for a builtin or invalid id and an invalid path.
std::optional<ContentPath> interface_content_path(std::string_view interface_id, std::string_view path);

inline constexpr const char* kInterfaceSelectionKey = "interface";
// Present only while a newly chosen interface is unproven: holds "v2:<previous id>" (or "v2:" alone
// when nothing was selected before). Cleared once the new entry screen is displayed; a failed or
// timed-out first display restores the previous id and opens the chooser (plan §3.2).
inline constexpr const char* kInterfaceTrialKey = "interface_trial";
inline constexpr const char* kBuiltinInterfaceId = "builtin:demo";
std::string encode_interface_selection(std::string_view interface_id);
// nullopt for an empty, legacy ("v1:..." or bare revision) or malformed value.
std::optional<std::string> decode_interface_selection(std::string_view stored);
// Boot order: the stored id when it names a valid entry, else the first valid SD interface by
// folder name, else the first valid flash interface, else builtin:demo.
std::string choose_interface(const std::vector<InterfaceEntry>& entries, const std::optional<std::string>& stored);
// Ids to try at boot, in order. A pending switch tries only the stored id (failure reverts it).
// Otherwise: stored valid id, then every other valid SD interface, every valid flash interface,
// then builtin:demo when the firmware embeds it.
std::vector<std::string> boot_candidates(const std::vector<InterfaceEntry>& entries, const std::optional<std::string>& stored,
                                         bool pending_switch, bool builtin_available);
} // namespace smoothie_control::platform
