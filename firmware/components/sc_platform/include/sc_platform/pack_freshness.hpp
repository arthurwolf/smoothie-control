#pragma once
#include "sc_platform/checked_set.hpp"
#include <smoothie_control/screen_pack.hpp>

namespace smoothie_control::platform::pack_freshness {
// The foreground loader and background checker must admit the same packs.
inline constexpr size_t kMaxPackBytes = 1u << 20;

inline bool matches_request(const PackHeader& header, const std::string& source, const std::string& target,
                            const std::array<uint8_t, 32>& registry) {
    return header.source_path == source && header.target == target && header.registry_sha256 == registry;
}

inline bool format_line_matches(const Bytes& bytes, const std::string& expected) {
    auto end = bytes.size();
    while (end && (bytes[end - 1] == '\n' || bytes[end - 1] == '\r' || bytes[end - 1] == ' ')) --end;
    return end == expected.size() && std::equal(expected.begin(), expected.end(), bytes.begin());
}

inline bool format_matches(ContentStore& store, CheckedSet& checked, ContentRoot root,
                           uint64_t generation, const std::string& expected) {
    return checked.verify_format(root, generation, expected, [&] {
        Bytes bytes;
        return store.read({root, std::string(content_layout::kCompiledPrefix) + "FORMAT"}, 256, bytes).ok() &&
               format_line_matches(bytes, expected);
    });
}

inline bool same_stamp(const FileStamp& file, const PackStamp& pack) {
    return file.size == pack.size && file.mtime == pack.mtime;
}

// Only after checking the hashes. Reuse the parsed paths and digests rather
// than keeping a second dependency list alive while assembling the pack.
inline Bytes restamp_verified(const Bytes& pack, PackHeader& header, const FileStamp& source,
                              const std::vector<FileStamp>& stamps) {
    if (stamps.size() != header.dependencies.size()) return {};
    for (size_t i = 0; i < stamps.size(); ++i) {
        auto& stamp = header.dependencies[i].stamp;
        stamp.size = stamps[i].size;
        stamp.mtime = stamps[i].mtime;
    }
    return restamp_pack(pack, PackStamp{source.size, source.mtime, header.source.sha256}, header.dependencies);
}

inline std::vector<uint64_t> dependency_keys(ContentRoot root, const PackHeader& header) {
    std::vector<uint64_t> keys;
    keys.reserve(header.dependencies.size());
    for (const auto& dependency : header.dependencies)
        keys.push_back(CheckedSet::key(root, dependency.path));
    return keys;
}
}  // namespace smoothie_control::platform::pack_freshness
