#pragma once
#include "content_files.hpp"

namespace smoothie_control::platform {

// Content writes can arrive on the storage or USB worker. Publish only
// revision numbers here. The scheduler owns the images and destination list.
class InterfaceChanges {
public:
    void select(ContentRoot root, std::string folder) {
        std::lock_guard<std::mutex> lock(mutex_);
        root_ = root;
        folder_ = std::move(folder);
        changed_both();
    }

    void note(const ChangeEvent& event) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (root_ == ContentRoot::builtin || event.path.root != root_) return;
        auto path = std::string_view(event.path.relative);
        if (event.kind == ChangeKind::volume_reset || path.empty() || equal(path, "data") ||
            equal(path, "data/screens") || equal(path, "data/screens/src")) {
            changed_both();
            return;
        }
        constexpr auto prefix = content_layout::kSourcePrefix;
        if (!equal(path.substr(0, prefix.size()), prefix)) return;
        path.remove_prefix(prefix.size());
        const auto slash = path.find('/');
        const auto folder = path.substr(0, slash);
        if (!equal(folder, folder_) && !equal(folder, "shared")) return;
        // A rename may move a whole tree. A new empty directory on its own
        // changes neither a screen choice nor an image.
        if (event.kind == ChangeKind::directory_created) return;
        if (slash == path.npos || event.kind == ChangeKind::directory_removed ||
            event.kind == ChangeKind::renamed_from || event.kind == ChangeKind::renamed_to) {
            changed_both();
            return;
        }
        const auto dot = path.rfind('.');
        if (dot != path.npos && (equal(path.substr(dot), ".yaml") || equal(path.substr(dot), ".yml")))
            ++destinations_;
        else
            ++assets_;
    }

    uint32_t assets() const { return assets_.load(); }
    uint32_t destinations() const { return destinations_.load(); }

private:
    // FAT permits a host to edit a screen through a different ASCII case.
    static bool equal(std::string_view a, std::string_view b) {
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : int(c); };
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(),
            [&](char x, char y) { return lower(x) == lower(y); });
    }
    void changed_both() { ++assets_; ++destinations_; }
    std::mutex mutex_;
    ContentRoot root_ = ContentRoot::builtin;
    std::string folder_;
    std::atomic<uint32_t> assets_{0}, destinations_{0};
};
}
