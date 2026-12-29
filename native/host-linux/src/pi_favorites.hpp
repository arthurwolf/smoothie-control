#pragma once

#include "pi_settings_record.hpp"
#include "screen_source_manifest.hpp"
#include "sc_platform/favorite_editor.hpp"
#include "sc_platform/preference_targets.hpp"
#include <future>

namespace smoothie_control::linux_host {

class PiFavorites {
    using Catalogue = platform::PreferenceTargetCatalogue;
    std::string interface_;
    PiSettingsRecord record_{16384};
    platform::FavoritePreferenceEditor editor_;
    FavoriteConfiguration saved_;
    std::future<Catalogue> pending_;
    std::optional<Catalogue> catalogue_;
    std::string status_;
    bool available_ = false;
public:
    void load(const std::string& directory, const std::string& interface);
    bool poll(const std::string& root, const ScreenSourceManifest& sources, bool editing);
    platform::Status write(const std::string& directory, const SettingWrite& write);
    JsonValue view() const;
    const platform::PreferenceTargetCatalogue* targets() const { return catalogue_ ? &*catalogue_ : nullptr; }
    const FavoriteConfiguration& saved() const { return saved_; }
    const std::string& owner() const { return interface_; }
};

} // namespace smoothie_control::linux_host
