#pragma once
#include "pi_record_write.hpp"
#include "screen_source_manifest.hpp"
#include "internal.hpp"

namespace smoothie_control::linux_host {

inline std::optional<Bytes> checked_screen_source(int root, const std::string& path, const std::string& digest,
                                                  std::size_t maximum = 16u << 20) {
    if (root < 0 || path.find('\0') != std::string::npos) return {};
    int parent = root;
    std::size_t start = 0;
    std::optional<Bytes> result;
    while (true) {
        const auto end = path.find('/', start);
        const auto name = path.substr(start, end - start);
        if (name.empty() || name == "." || name == "..") break;
        if (end == std::string::npos) {
            if (!PiRecordDirectory::read_at(parent, name.c_str(), result, maximum) ||
                !result || detail::sha256(*result) != digest) result.reset();
            break;
        }
        const int next = ::openat(parent, name.c_str(), O_DIRECTORY | O_NOFOLLOW | O_RDONLY | O_CLOEXEC);
        if (parent != root) ::close(parent);
        if (next < 0) return {};
        parent = next;
        start = end + 1;
    }
    if (parent != root) ::close(parent);
    return result;
}

inline std::string check_packaged_screens(const std::string& root, const ScreenSourceManifest& sources) {
    if (sources.entries().empty()) return "Screen manifest unavailable";
    PiRecordDirectory directory(root);
    if (directory.fd() < 0) return "Screen storage unavailable";
    std::size_t failed = 0;
    std::string first;
    for (const auto& [path, digest] : sources.entries()) {
        if (checked_screen_source(directory.fd(), path, digest)) continue;
        if (!failed++) first = path.substr(sizeof("data/screens/src/") - 1);
    }
    if (failed) return std::to_string(failed) + " missing, unreadable or changed. First: " + first;
    return std::to_string(sources.entries().size()) + " packaged files matched at last check";
}

} // namespace smoothie_control::linux_host
