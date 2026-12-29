#pragma once

#include <fstream>
#include <map>
#include <string>
#include <string_view>

namespace smoothie_control::linux_host {

class ScreenSourceManifest {
public:
    static ScreenSourceManifest parse(std::string_view text) {
        ScreenSourceManifest manifest;
        constexpr std::string_view prefix = "data/screens/src/";
        while (!text.empty()) {
            const auto end = text.find('\n');
            if (end == std::string_view::npos) return {};
            const auto line = text.substr(0, end);
            text.remove_prefix(end + 1);
            if (line.size() <= 66 + prefix.size() || line.substr(64, 2) != "  " ||
                line.substr(0, 64).find_first_not_of("0123456789abcdef") != std::string_view::npos ||
                line.substr(66, prefix.size()) != prefix)
                return {};
            if (!manifest.entries_.emplace(line.substr(66), line.substr(0, 64)).second) return {};
        }
        return manifest;
    }

    static ScreenSourceManifest load(const char* path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        const auto size = file.tellg();
        if (size <= 0 || size > 1024 * 1024) return {};
        std::string text(static_cast<std::size_t>(size), '\0');
        if (!file.seekg(0) || !file.read(text.data(), text.size())) return {};
        return parse(text);
    }

    const auto& entries() const { return entries_; }

    bool matches(const std::string& path, std::string_view digest) const {
        const auto found = entries_.find(path);
        return found != entries_.end() && found->second == digest;
    }

private:
    std::map<std::string, std::string> entries_;
};

} // namespace smoothie_control::linux_host
