#include "sc_platform/settings_store.hpp"
#include "smoothie_control/input_availability.hpp"
#include <cmath>
#include <cstdlib>
#include <iterator>
namespace smoothie_control::platform {
namespace {
using T = SettingSpec::Type;
bool key_syntax(const std::string& key) {
    if (key.empty() || key.size() > 48)
        return false;
    bool segment_start = true;
    for (const char c : key) {
        if (segment_start) {
            if (c < 'a' || c > 'z')
                return false;
            segment_start = false;
        } else if (c == '.')
            segment_start = true;
        else if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
            return false;
    }
    return !segment_start;
}
bool has_control(const std::string& text) {
    return std::any_of(text.begin(), text.end(), [](char c) { return uint8_t(c) < 0x20 || c == 0x7f; });
}
bool hostname_valid(const std::string& name) {
    if (name.empty() || name.front() == '-' || name.back() == '-')
        return false;
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-';
    });
}
std::string_view trim(std::string_view text) {
    size_t a = 0, b = text.size();
    while (a < b && (text[a] == ' ' || text[a] == '\t'))
        ++a;
    while (b > a && (text[b - 1] == ' ' || text[b - 1] == '\t' || text[b - 1] == '\r'))
        --b;
    return text.substr(a, b - a);
}
struct Scalar {
    bool ok = false, quoted = false;
    std::string text;
};
// One YAML scalar: "double quoted" (only \\ and \" escapes) or a bare token.
// A trailing " # comment" is dropped.
Scalar scalar_of(std::string_view value) {
    Scalar out;
    if (value.empty())
        return out;
    if (value[0] == '"') {
        size_t i = 1;
        for (; i < value.size(); ++i) {
            if (value[i] == '"')
                break;
            if (value[i] == '\\') {
                if (++i == value.size() || (value[i] != '\\' && value[i] != '"'))
                    return out;
            }
            out.text += value[i];
        }
        if (i == value.size())
            return out;
        const auto rest = trim(value.substr(i + 1));
        out.ok = rest.empty() || rest[0] == '#';
        out.quoted = true;
        return out;
    }
    auto end = value.find(" #");
    out.text = trim(value.substr(0, end));
    out.ok = !out.text.empty();
    return out;
}
std::string quote(const std::string& text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\')
            out += '\\';
        out += c;
    }
    out.push_back('"');
    return out;
}
std::string number_text(double value) {
    char buffer[32];
    snprintf(buffer, sizeof buffer, "%lld", static_cast<long long>(value));
    return buffer;
}
const SettingSpec* find_spec(const std::string& key) {
    for (const auto& spec : SettingsStore::registry())
        if (key == spec.key)
            return &spec;
    return nullptr;
}
// Bare token or quoted text to the typed value; nullopt when not of that type.
std::optional<JsonValue> typed(const SettingSpec& spec, const Scalar& scalar) {
    if (spec.type == T::text || spec.type == T::input_availability)
        return JsonValue(scalar.text);
    if (scalar.quoted)
        return std::nullopt;
    if (spec.type == T::boolean) {
        if (scalar.text == "true")
            return JsonValue(true);
        if (scalar.text == "false")
            return JsonValue(false);
        return std::nullopt;
    }
    char* end = nullptr;
    const auto number = strtol(scalar.text.c_str(), &end, 10);
    if (scalar.text.empty() || end != scalar.text.data() + scalar.text.size() || scalar.text.size() > 9)
        return std::nullopt;
    return JsonValue(double(number));
}
} // namespace
const std::vector<SettingSpec>& SettingsStore::registry() {
    static const auto specs = [] {
      std::vector<SettingSpec> entries = {
        {"display.brightness", T::integer, 5, 100, 100},
        {"display.timeout_s", T::integer, 0, 3600, 0},
        {"display.reduced_motion", T::boolean, 0, 0, false},
        {"sound.enabled", T::boolean, 0, 0, false},
        {"sound.volume_percent", T::integer, 0, 100, 100},
        {"wifi.enabled", T::boolean, 0, 0, true},
        {"wifi.ssid", T::text, 0, 32, ""},
        {"wifi.password", T::text, 0, 64, ""},
        {"network.hostname", T::text, 1, 32, "smoothie-control"},
        {"live.enabled", T::boolean, 0, 0, true},
        {"usb.mtp_name", T::text, 0, 40, ""},  // USB product / MTP device name; read at boot, empty keeps the default
      };
      entries.reserve(entries.size() + std::size(input_availability));
      for (const auto& input : input_availability)
          entries.push_back({input.setting, T::input_availability, 0, 0, "auto"});
      return entries;
    }();
    return specs;
}
Status SettingsStore::validate(const std::string& key, const JsonValue& value) {
    const auto* spec = find_spec(key);
    if (!spec)
        return Status::failure("setting_unknown", "Unknown setting " + key);
    if (spec->type == T::boolean) {
        if (!std::holds_alternative<bool>(value.data))
            return Status::failure("setting_invalid", key + " must be true or false");
    } else if (spec->type == T::integer) {
        const auto* number = std::get_if<double>(&value.data);
        if (!number || !std::isfinite(*number) || *number != std::floor(*number) || *number < spec->min || *number > spec->max)
            return Status::failure("setting_out_of_range", key + " must be an integer from " + number_text(spec->min) + " to " + number_text(spec->max));
    } else if (spec->type == T::input_availability) {
        const auto* text = std::get_if<std::string>(&value.data);
        if (!text || !valid_input_availability(*text))
            return Status::failure("setting_invalid", key + " must be auto, available or unavailable");
    } else {
        const auto* text = std::get_if<std::string>(&value.data);
        if (!text || text->size() < spec->min || text->size() > spec->max || has_control(*text))
            return Status::failure("setting_invalid", key + " length or characters");
        if (key == "network.hostname" && !hostname_valid(*text))
            return Status::failure("setting_invalid", "Hostname uses letters, digits and inner hyphens");
    }
    return {};
}
SettingsStore::SettingsStore() {
    for (const auto& spec : registry())
        values_.emplace(spec.key, Setting{spec.fallback});
}
unsigned SettingsStore::load(std::string_view text) {
    std::lock_guard<std::mutex> lock(mutex_);
    unsigned rejected = 0;
    size_t pos = 0;
    while (pos <= text.size()) {
        auto end = text.find('\n', pos);
        if (end == std::string::npos)
            end = text.size();
        const auto line = trim(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty() || line[0] == '#')
            continue;
        const auto colon = line.find(':');
        const std::string key(colon == std::string_view::npos ? std::string_view{} : trim(line.substr(0, colon)));
        const auto scalar = colon == std::string::npos ? Scalar() : scalar_of(trim(line.substr(colon + 1)));
        if (!key_syntax(key) || !scalar.ok) {
            ++rejected;
            continue;
        }
        const auto* spec = find_spec(key);
        if (!spec) {
            if (unknown_.size() < 64 || unknown_.count(key))
                unknown_[key] = scalar.quoted ? quote(scalar.text) : scalar.text;
            continue;
        }
        auto value = typed(*spec, scalar);
        if (!value || !validate(key, *value).ok()) {
            ++rejected;
            continue;
        }
        card_wifi_.erase(key);
        values_.at(key) = Setting{std::move(*value), true};
    }
    ++revision_;
    return rejected;
}
void SettingsStore::seed(const std::string& key, const JsonValue& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto found = values_.find(key);
    if (found != values_.end() && !found->second.written && validate(key, value).ok())
        found->second.value = value;
}
bool SettingsStore::assign_locked(std::string_view key, const JsonValue& value, bool panel_only) {
    auto entry = values_.find(key);
    auto& setting = entry->second;
    if (panel_only) card_wifi_.try_emplace(entry->first, setting);
    const bool removed_overlay = !panel_only && card_wifi_.erase(key);
    if (!removed_overlay && setting.written && setting.value == value) return false;
    setting = Setting{value, true};
    ++revision_;
    return true;
}
Status SettingsStore::set(const std::string& key, const JsonValue& value, bool& changed) {
    changed = false;
    if (auto status = validate(key, value); !status.ok()) return status;
    std::lock_guard<std::mutex> lock(mutex_);
    changed = assign_locked(key, value, false);
    return {};
}
Status SettingsStore::set_panel_wifi(const std::string& key, const JsonValue& value, bool& changed) {
    changed = false;
    if (key.compare(0, 5, "wifi.") != 0) return Status::failure("setting_unknown", "Expected a Wi-Fi preference");
    if (auto status = validate(key, value); !status.ok()) return status;
    std::lock_guard<std::mutex> lock(mutex_);
    changed = assign_locked(key, value, true);
    return {};
}
Status SettingsStore::provision_wifi(const std::string& ssid, const std::string& password) {
    const JsonValue name(ssid), secret(password);
    if (auto status = validate("wifi.ssid", name); !status.ok()) return status;
    if (auto status = validate("wifi.password", secret); !status.ok()) return status;
    std::lock_guard<std::mutex> lock(mutex_);
    assign_locked("wifi.ssid", name, false);
    assign_locked("wifi.password", secret, false);
    return {};
}
JsonValue SettingsStore::get(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto found = values_.find(key);
    return found == values_.end() ? JsonValue() : found->second.value;
}
WifiPreferences SettingsStore::wifi_preferences() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return {std::get<bool>(values_.at("wifi.enabled").value.data), std::get<std::string>(values_.at("wifi.ssid").value.data),
            std::get<std::string>(values_.at("wifi.password").value.data)};
}
bool SettingsStore::is_explicit(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto found = values_.find(key);
    return found != values_.end() && found->second.written;
}
uint64_t SettingsStore::revision() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return revision_;
}
std::string SettingsStore::serialize() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string out = "# Smoothie Control settings\n# Edited on the panel or by hand. The Wi-Fi password is stored here in plain text.\n";
    for (const auto& spec : registry()) {
        const auto card = card_wifi_.find(spec.key);
        const auto& setting = card == card_wifi_.end() ? values_.at(spec.key) : card->second;
        if (!setting.written)
            continue;
        const auto& value = setting.value;
        out.append(spec.key).append(": ");
        if (spec.type == T::boolean)
            out += std::get<bool>(value.data) ? "true" : "false";
        else if (spec.type == T::integer)
            out += number_text(std::get<double>(value.data));
        else
            out += quote(std::get<std::string>(value.data));
        out += '\n';
    }
    for (const auto& item : unknown_)
        out.append(item.first).append(": ").append(item.second).push_back('\n');
    return out;
}
JsonValue SettingsStore::snapshot(bool available) const {
    std::lock_guard<std::mutex> lock(mutex_);
    JsonValue::Object root;
    for (const auto& item : values_) {
        const auto dot = item.first.find('.');
        auto& group = root[std::string(item.first.substr(0, dot))];
        if (!std::holds_alternative<JsonValue::Object>(group.data))
            group = JsonValue(JsonValue::Object{});
        std::get<JsonValue::Object>(group.data)[std::string(item.first.substr(dot + 1))] = item.second.value;
    }
    root["available"] = available;
    return root;
}
std::vector<std::string> SettingsStore::dump() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> lines;
    lines.reserve(values_.size());
    for (const auto& spec : registry()) {
        const auto& setting = values_.at(spec.key);
        const auto& value = setting.value;
        std::string text = spec.type == T::boolean ? (std::get<bool>(value.data) ? "true" : "false")
                         : spec.type == T::integer ? number_text(std::get<double>(value.data))
                         : std::string_view(spec.key) == "wifi.password" ? "<" + std::to_string(std::get<std::string>(value.data).size()) + " chars>"
                         : std::get<std::string>(value.data);
        lines.push_back(std::string(spec.key) + "=" + text + (setting.written ? "" : " (default)"));
    }
    return lines;
}
} // namespace smoothie_control::platform
