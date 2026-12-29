#pragma once
#include "base.hpp"
#include "wifi_preferences.hpp"
#include <map>
#include <string_view>
namespace smoothie_control::platform {
// Typed registry plus the flat dotted-key YAML subset of /sd/config.yaml.
// Pure logic: no file or network access, so the host tests exercise it as is.
// All members are internally synchronized (set on the scheduler turn,
// serialize on the storage worker).
struct SettingSpec {
    enum class Type { boolean, integer, text, input_availability };
    const char* key;
    Type type;
    double min, max; // integer value range, or text byte length range
    JsonValue fallback;
};
class SettingsStore {
    mutable std::mutex mutex_;
    struct Setting {
        JsonValue value;
        bool written = false;  // set by a file or panel edit, never by seeding
    };
    // Only the constructor inserts keys. All views refer to static registry literals.
    std::map<std::string_view, Setting> values_;
    std::map<std::string, std::string> unknown_; // unrecognised keys, verbatim value text, kept on rewrite
    // A panel edit changes effective Wi-Fi values, not the card's copy.
    // The keys below are borrowed from values_, never from a caller.
    std::map<std::string_view, Setting> card_wifi_;
    uint64_t revision_ = 0;
    bool assign_locked(std::string_view key, const JsonValue& value, bool panel_only);
public:
    static constexpr size_t max_file_bytes = 16384;
    static const std::vector<SettingSpec>& registry();
    static Status validate(const std::string& key, const JsonValue& value);
    SettingsStore();
    // Parse file text; known keys that fail validation keep their default.
    // Returns the number of rejected or malformed lines.
    unsigned load(std::string_view text);
    // Seed a default from another source (not written to the file).
    void seed(const std::string& key, const JsonValue& value);
    Status set(const std::string& key, const JsonValue& value, bool& changed);
    // Panel Wi-Fi preferences have their own persistence record. Explicit
    // provisioning instead replaces the card's SSID and password together.
    Status set_panel_wifi(const std::string& key, const JsonValue& value, bool& changed);
    Status provision_wifi(const std::string& ssid, const std::string& password);
    JsonValue get(const std::string& key) const;
    WifiPreferences wifi_preferences() const;
    bool is_explicit(const std::string& key) const;
    std::string serialize() const;
    // Nested object (display.brightness -> {"display":{"brightness":..}}) plus "available".
    JsonValue snapshot(bool available) const;
    // "key=value" lines for the read-only debug console; the password is redacted.
    std::vector<std::string> dump() const;
    uint64_t revision() const;
};
} // namespace smoothie_control::platform
