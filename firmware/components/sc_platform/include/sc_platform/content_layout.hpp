#pragma once
// Pure path rules of the SD content layout (docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.1):
//   data/screens/src/<P>.yaml          user-editable source (also .yml)
//   data/screens/compiled/<target>/<P>.scpk   disposable compiled pack for one target viewport
// No I/O here: ContentFiles, CheckedSet, the pack loader and the background checker share these helpers.
#include <optional>
#include <string>
#include <string_view>

namespace smoothie_control::platform::content_layout {
inline constexpr std::string_view kSourcePrefix = "data/screens/src/";
inline constexpr std::string_view kCompiledPrefix = "data/screens/compiled/";
inline constexpr std::string_view kCompiledDirectory = "data/screens/compiled";
inline constexpr std::string_view kPackExtension = ".scpk";

inline bool starts_with(std::string_view value, std::string_view prefix) {
    return value.size() >= prefix.size() && value.compare(0, prefix.size(), prefix) == 0;
}
inline bool ends_with(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size() && value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}
inline bool interface_folder(std::string_view folder) {
    if (folder.empty() || folder.size() > 48 || folder.front() < 'a' || folder.front() > 'z') return false;
    for (char c : folder)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    return true;
}

// The same names must be reserved by the writer, the sweeper and USB listings.
// Match the entire generated basename, never an arbitrary substring of user data.
inline constexpr std::string_view kTemporaryMarker = ".sc-tmp-";
inline bool decimal_suffix(std::string_view value, size_t max_digits) {
    if (value.empty() || value.size() > max_digits || value.front() == '0') return false;
    for (char c : value) if (c < '0' || c > '9') return false;
    return true;
}

inline bool temporary_name(std::string_view name) {
    if (name.empty() || name.front() != '.') return false;
    const auto at = name.rfind(kTemporaryMarker);
    if (at == std::string_view::npos || at < 2) return false;
    const auto counter = name.substr(at + kTemporaryMarker.size());
    return decimal_suffix(counter, 10) && (counter.size() < 10 || counter <= "4294967295");
}

// Only a root-level .trash-<interface>-<1..999> directory is import debris.
inline std::optional<std::string_view> replaced_folder(std::string_view name) {
    if (!starts_with(name, ".trash-")) return std::nullopt;
    name.remove_prefix(7);
    const auto dash = name.rfind('-');
    if (dash == std::string_view::npos || !decimal_suffix(name.substr(dash + 1), 3)) return std::nullopt;
    const auto folder = name.substr(0, dash);
    if (!interface_folder(folder)) return std::nullopt;
    return folder;
}

// Path below src/ ("cnc/home.yaml") for a root-relative source path, or nullopt.
inline std::optional<std::string> source_relative(std::string_view relative) {
    if (!starts_with(relative, kSourcePrefix) || relative.size() == kSourcePrefix.size()) return std::nullopt;
    return std::string(relative.substr(kSourcePrefix.size()));
}
inline bool is_yaml_name(std::string_view name) { return ends_with(name, ".yaml") || ends_with(name, ".yml"); }
// "cnc/home.yaml" -> "cnc/home" (extension dropped); non-YAML names are returned unchanged.
inline std::string_view without_yaml_extension(std::string_view below_src) {
    if (ends_with(below_src, ".yaml")) below_src.remove_suffix(5);
    else if (ends_with(below_src, ".yml")) below_src.remove_suffix(4);
    return below_src;
}
// Root-relative pack path for a path below src/ and a target key ("round-360").
// A YAML file maps to <name>.scpk; a directory maps to the directory of the same name.
inline std::string pack_relative(std::string_view target, std::string_view below_src) {
    const auto stem = without_yaml_extension(below_src);
    const bool pack = stem.size() != below_src.size();
    std::string out;
    out.reserve(kCompiledPrefix.size() + target.size() + 1 + stem.size() + (pack ? kPackExtension.size() : 0));
    out.append(kCompiledPrefix).append(target).push_back('/');
    out.append(stem);
    if (pack) out.append(kPackExtension);
    return out;
}
// For a root-relative path under compiled/<target>/, the path below src/ without extension
// ("cnc/home"), so callers can match either .yaml or .yml sources; nullopt otherwise.
inline std::optional<std::string> source_stem_for_pack(std::string_view relative) {
    if (!starts_with(relative, kCompiledPrefix)) return std::nullopt;
    const auto rest = relative.substr(kCompiledPrefix.size());
    const auto slash = rest.find('/');
    if (slash == std::string_view::npos || slash + 1 >= rest.size()) return std::nullopt;
    auto below = rest.substr(slash + 1);
    if (ends_with(below, kPackExtension)) below = below.substr(0, below.size() - kPackExtension.size());
    return std::string(below);
}
} // namespace smoothie_control::platform::content_layout
