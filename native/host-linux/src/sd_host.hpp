// SD-card mode of the Linux host: the same installation layout the ESP32 reads (documentation/interface-installation.md),
// served from a plain directory. Reuses the platform classes the firmware uses (ContentFiles, InterfaceCatalogue,
// SettingsStore) so interface discovery, selection and settings behave identically. No ESP-IDF, no display code.
#pragma once
#include "sc_platform/content_files.hpp"
#include "sc_platform/interface_catalogue.hpp"
#include "sc_platform/settings_store.hpp"
#include "pi_network.hpp"
#include "pi_profile_store.hpp"
#include "pi_settings_record.hpp"
#include "pi_favorites.hpp"
#include "pi_gestures.hpp"
#include "pi_keyboard_config.hpp"
#include "pi_touch_config.hpp"
#include "wifi_forget_confirmation.hpp"
#include <smoothie_control/core.hpp>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace smoothie_control::linux_host {
struct InterfaceStart { std::string interface_id; ContentPath entry_screen; ThemeTokens theme; };

class SdHost {
public:
    explicit SdHost(PiNetwork::Request network_request = {});
    // sd_root holds data/screens/src/<folder>/...; state_dir keeps config.yaml and the remembered interface.
    // base_theme_file is the platform default theme the package theme extends.
    const std::string& content_root() const { return sd_root_; }
    bool open(const std::string& sd_root, const std::string& state_dir, const std::string& base_theme_file, std::string& error);
    // Rescans data/screens/src (after an install or removal).
    void rescan();
    struct ScreenCheck {
        std::string message;
        std::uint64_t generation;
        std::optional<PiRecordDirectory::Identity> root;
        std::vector<platform::InterfaceEntry> entries;
        bool complete = false;
    };
    std::future<ScreenCheck> recheck_screens(const ScreenSourceManifest& sources) const;
    std::string apply_screen_check(ScreenCheck check, const std::string& active);
    const std::vector<platform::InterfaceEntry>& interfaces() const { return interfaces_; }
    bool matches_interface_row(const SettingWrite& write) const;
    // Interface ids to try, in boot order (stored choice first, then every other valid one).
    std::vector<std::string> candidates() const;
    // Reads package.yaml and resolves the theme chain of an interface; the theme is the same one the ESP32 builds.
    Result<InterfaceStart> load(const std::string& interface_id) const;
    // Reads a file of an interface (own folder or shared/ library). False when missing or invalid.
    bool read(const std::string& interface_id, const std::string& path, Bytes& out) const;
    bool read_sound(const std::string& interface_id, const std::string& path, Bytes& out) const;
    bool sound_enabled() const;
    double sound_volume() const;
    std::optional<int> saved_brightness() const;
    int screen_timeout_seconds() const;

    // Authoritative "settings" root published to the engine: registry values, the interface list, and the
    // gestures/favorites views.
    void load_shortcuts(const std::string& id) {
        favorites_.load(state_dir_, id);
        gestures_.load(state_dir_, id);
    }
    PiGestures& gestures() { return gestures_; }
    bool poll_favorites(const ScreenSourceManifest& sources, bool editing) {
        return favorites_.poll(sd_root_, sources, editing);
    }
    const PiFavorites& favorites() const { return favorites_; }
    void probe_view(JsonValue view) { probe_view_ = std::move(view); }
    JsonValue settings_root(const std::string& active) const;
    std::optional<JsonValue> network_root() const;
    JsonValue program_library_root() const;
    std::string program_library_path() const;
    const std::string& settings_directory() const { return state_dir_; }
    Result<std::optional<SavedMachineProfile>> machine_profile();
    Result<void> verify_saved_machine_profile() const { return profiles_.verify_saved(state_dir_); }
    Result<SavedMachineProfile> save_machine_profile(const std::string& document);
    Result<std::optional<std::string>> keyboard_layout();
    Result<std::string> save_keyboard_layout(const std::string& layout);
    Result<std::optional<TouchIdentity>> touch_identity();
    Result<TouchIdentity> save_touch_identity(const TouchIdentity& identity, bool replace_invalid = false);
    struct NetworkUpdate { bool network_changed = false; bool settings_changed = false; };
    NetworkUpdate poll_network();
    bool network_change_pending() const { return pi_network_ && pi_network_->change_pending(); }
    bool retire_network_confirmation();
    struct WriteResult {
        std::vector<SettingRejection> rejected;
        std::optional<std::string> switch_to;
        bool network_changed = false;
    };
    // Applies a SettingWrite effect. `interface.select` persists the choice and asks for a switch.
    using PrepareInterface = std::function<bool(const InterfaceStart&)>;
    WriteResult write(const SettingWrite& write, double now = 0, const PrepareInterface& prepare = {});

private:
    Result<InterfaceStart> resolve_interface(const std::string& id, bool chooser) const;
    std::string sd_root_, state_dir_;
    std::optional<JsonValue> probe_view_;
    PiProfileStore profiles_;
    ThemeTokens base_theme_;
    std::unique_ptr<platform::ContentFiles> files_;
    std::vector<platform::InterfaceEntry> interfaces_;
    std::uint64_t catalogue_generation_ = 0;
    platform::SettingsStore settings_;
    PiFavorites favorites_;
    PiGestures gestures_;
    PiKeyboardConfig keyboard_;
    PiTouchConfig touch_config_;
    PiSettingsRecord settings_record_{platform::SettingsStore::max_file_bytes};
    bool settings_writable_ = true;
    bool settings_durability_unknown_ = false;
    bool selection_writable_ = true;
    std::optional<Bytes> reviewed_selection_;
    std::optional<PiRecordDirectory::Identity> selection_directory_;
    bool first_boot_ = false;
    std::string settings_persistence_error_;
    std::optional<std::string> stored_;
    std::unique_ptr<PiNetwork> pi_network_;
    PiNetwork::Request network_request_;
    std::chrono::steady_clock::time_point next_network_status_;
    WifiForgetConfirmation wifi_forget_confirmation_;
    std::uint64_t wifi_credentials_revision_ = 0;
    std::optional<std::uint64_t> forget_credentials_revision_;
    bool simulated_wifi_ = false;
    bool simulated_scan_ = false;
    std::string simulated_connection_, simulated_error_, simulated_forget_status_;
    WriteResult write_simulated_wifi(const SettingWrite& write);
    std::string clear_forgotten_wifi(std::uint64_t expected_revision);
};
}
