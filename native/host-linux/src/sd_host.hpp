// SD-card mode of the Linux host: the same installation layout the ESP32 reads (documentation/interface-installation.md),
// served from a plain directory. Reuses the platform classes the firmware uses (ContentFiles, InterfaceCatalogue,
// SettingsStore) so interface discovery, selection and settings behave identically. No ESP-IDF, no display code.
#pragma once
#include "sc_platform/content_files.hpp"
#include "sc_platform/interface_catalogue.hpp"
#include "sc_platform/settings_store.hpp"
#include "pi_network.hpp"
#include "machine_profile.hpp"
#include <smoothie_control/core.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace smoothie_control::linux_host {
struct InterfaceStart { std::string interface_id; ContentPath entry_screen; ThemeTokens theme; };

class SdHost {
public:
    // sd_root holds data/screens/src/<folder>/...; state_dir keeps config.yaml and the remembered interface.
    // base_theme_file is the platform default theme the package theme extends.
    bool open(const std::string& sd_root, const std::string& state_dir, const std::string& base_theme_file, std::string& error);
    // Rescans data/screens/src (after an install or removal).
    void rescan();
    const std::vector<platform::InterfaceEntry>& interfaces() const { return interfaces_; }
    // Interface ids to try, in boot order (stored choice first, then every other valid one).
    std::vector<std::string> candidates() const;
    // Reads package.yaml and resolves the theme chain of an interface; the theme is the same one the ESP32 builds.
    Result<InterfaceStart> load(const std::string& interface_id) const;
    // Reads a file of an interface (own folder or shared/ library). False when missing or invalid.
    bool read(const std::string& interface_id, const std::string& path, Bytes& out) const;

    // Authoritative "settings" root published to the engine: registry values, the interface list, and the
    // gestures/favorites views.
    JsonValue settings_root(const std::string& active) const;
    std::optional<JsonValue> network_root() const;
    JsonValue program_library_root() const;
    std::string program_library_path() const;
    Result<std::optional<SavedMachineProfile>> machine_profile() const;
    Result<SavedMachineProfile> save_machine_profile(const std::string& document);
    bool poll_network();
    struct WriteResult {
        std::vector<SettingRejection> rejected;
        std::optional<std::string> switch_to;
        bool network_changed = false;
    };
    // Applies a SettingWrite effect. `interface.select` persists the choice and asks for a switch.
    WriteResult write(const SettingWrite& write);

private:
    std::string sd_root_, state_dir_;
    ThemeTokens base_theme_;
    std::unique_ptr<platform::ContentFiles> files_;
    std::vector<platform::InterfaceEntry> interfaces_;
    platform::SettingsStore settings_;
    std::optional<std::string> stored_;
    std::unique_ptr<PiNetwork> pi_network_;
    std::chrono::steady_clock::time_point next_network_status_;
    bool simulated_wifi_ = false;
    bool simulated_scan_ = false;
    std::string simulated_connection_, simulated_error_;
    WriteResult write_simulated_wifi(const SettingWrite& write);
    void persist_settings() const;
    void persist_selection(const std::string& id) const;
};
}
