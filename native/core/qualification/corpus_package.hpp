#pragma once
#include <smoothie_control/interface_settings.hpp>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace corpus {
using namespace smoothie_control;
namespace fs = std::filesystem;

inline Bytes read_document(const fs::path& file) {
    std::ifstream input(file, std::ios::binary);
    if (!input) throw std::runtime_error("Missing content: " + file.string());
    return {std::istreambuf_iterator<char>(input), {}};
}

template<class T> T checked(Result<T> result) {
    if (!result.ok) throw std::runtime_error(result.error.code + ": " + result.error.message);
    return std::move(result.value);
}

struct Package {
    fs::path folder;
    std::string family;
    PackageMetadata manifest;
    ThemeTokens theme;
    std::map<std::string, fs::path> screens;

    explicit Package(const fs::path& directory)
        : folder(directory), family(folder.filename().string()),
          manifest(checked(decode_package_metadata(read_document(folder/"package.yaml"), Limits{}))),
          theme(checked(decode_theme(read_document(folder/manifest.theme.value_or("theme.yaml")), Limits{}))) {
        checked(decode_interface_metadata(read_document(folder/"interface.yaml"), family, Limits{}));
        const auto library = folder.parent_path().parent_path()/"shared-screens";
        for (const auto& entry : fs::recursive_directory_iterator(folder)) {
            const auto path = entry.path().lexically_relative(folder).generic_string();
            if (entry.is_regular_file() && entry.path().extension()==".yaml" &&
                path!="package.yaml" && path!="interface.yaml" && path!=manifest.theme &&
                path!=manifest.frame) screens.emplace(path,entry.path());
        }
        // The build supplies common library roots from the same policy as the browser.
        for (const auto& entry : fs::recursive_directory_iterator(library)) {
            const auto path = entry.path().lexically_relative(library).generic_string();
            if (!entry.is_regular_file() || entry.path().extension()!=".yaml") continue;
            const auto key = "shared/"+path;
            if (common(path) || std::find(manifest.required_content.begin(),manifest.required_content.end(),key)!=manifest.required_content.end())
                screens.emplace(key,entry.path());
        }
        if (!screens.count(manifest.entry_screen)) throw std::runtime_error("Missing entry in "+family);
    }

    static bool common(const std::string& path) {
        static constexpr const char* roots[] = {
#include "common_roots.inc"
        };
        for (const auto* prefix : roots) if (path.rfind(prefix,0)==0) return true;
        return false;
    }

    // Only the engine decides whether an alias, a frame or a theme requires another read.
    std::vector<CoreEffect> resolve(Runtime& runtime, std::uint64_t& now, std::vector<CoreEffect> effects) const {
        std::set<std::string> seen;
        for (;;) {
            const auto next = std::find_if(effects.begin(),effects.end(),[](const auto& effect) {
                return std::holds_alternative<ReadContent>(effect);
            });
            if (next==effects.end()) return effects;
            const auto request = std::get<ReadContent>(*next);
            const auto& path = request.path;
            if (!seen.insert(path).second || seen.size()>32)
                throw std::runtime_error("Cyclic content read: "+path);
            if (checked(normalize_content_path(path))!=path)
                throw std::runtime_error("Noncanonical read: "+path);
            const auto member = screens.find(path);
            if (member==screens.end() && !request.theme && path!=manifest.frame)
                throw std::runtime_error("Undeclared content: "+family+"/"+path);
            auto data = read_document(member==screens.end()?folder/path:member->second);
            if (data.size()>request.max_bytes) throw std::runtime_error("Oversized content: "+path);
            effects = checked(runtime.dispatch(CoreEvent{++now, ContentLoaded{request.key,path,std::move(data)}}));
        }
    }
};
}
