#include "sd_host.hpp"
#include "pi_screen_check.hpp"
#include "pi_interface_offer.hpp"
#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <filesystem>
#include <fcntl.h>
#include <iterator>
#include <memory>
#include <set>
#include <sstream>
#include <thread>
#include <sys/stat.h>
#include <unistd.h>

namespace smoothie_control::linux_host {
using namespace platform;
namespace {
constexpr size_t kReadLimit = 16u << 20;
struct DemoNetwork { const char* name; double signal; bool secured; };
constexpr DemoNetwork demo_networks[] = {
    {"Workshop Guest", -42, false},
    {"Workshop Secure", -54, true},
    {"Panel Test Lab", -67, true},
};

const DemoNetwork* demo_network(const std::string& name) {
    for (const auto& network : demo_networks) {
        if (name == network.name) return &network;
    }
    return nullptr;
}

bool slurp(const std::string& path, Bytes& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}
// Write-then-rename so a power cut never leaves a half-written state file.
bool spill(const std::string& path, const std::string& text) {
    const std::string tmp = path + ".tmp";
    { std::ofstream out(tmp, std::ios::binary | std::ios::trunc); if (!out) return false; out << text; if (!out) return false; }
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}
}

SdHost::SdHost(PiNetwork::Request network_request) : network_request_(std::move(network_request)) {}

bool SdHost::open(const std::string& sd_root, const std::string& state_dir, const std::string& base_theme_file, std::string& error) {
    sd_root_ = sd_root; state_dir_ = state_dir;
    profiles_ = PiProfileStore{};
    auto files = std::make_unique<ContentFiles>(sd_root, "");
    bool directory_present = false;
    if (!files->is_directory({ContentRoot::sd, "data/screens/src"}, directory_present).ok() ||
        !directory_present) {
        error = "no data/screens/src folder under " + sd_root; return false;
    }
    ::mkdir(state_dir.c_str(), 0755);
    Bytes theme_bytes;
    if (!slurp(base_theme_file, theme_bytes)) { error = "base theme unreadable: " + base_theme_file; return false; }
    auto theme = decode_theme(theme_bytes, Limits{}, base_theme_file);
    if (!theme.ok) { error = "base theme: " + theme.error.message; return false; }
    base_theme_ = std::move(theme.value);
    files_ = std::move(files);
    settings_writable_ = settings_record_.load(state_dir_);
    settings_durability_unknown_ = false;
    if (settings_writable_ && settings_record_.bytes()) {
        const auto& bytes = *settings_record_.bytes();
        const std::string config(bytes.begin(), bytes.end());
        platform::SettingsStore validated;
        if (validated.load(config) != 0) settings_writable_ = false;
        else settings_.load(config);
    }
    settings_persistence_error_ = settings_writable_ ? "" : "Settings could not be read safely; the existing file was preserved.";
    const auto* target = std::getenv("SC_HOST_TARGET");
    const auto* emulated = std::getenv("SC_HOST_EMULATED");
    const bool pi = target && std::string(target) == "pi";
    simulated_wifi_ = pi && emulated && std::string(emulated) == "1";
    if (pi) {
        pi_network_ = std::make_unique<PiNetwork>(network_request_);
        if (!simulated_wifi_ && settings_writable_ && settings_.is_explicit("wifi.enabled"))
            pi_network_->start(settings_.wifi_preferences().enabled ? "radio-on" : "radio-off");
    }
    Bytes connection;
    if (simulated_wifi_ && slurp(state_dir + "/simulated-wifi", connection)) {
        std::string name(connection.begin(), connection.end());
        if (demo_network(name)) simulated_connection_ = std::move(name);
    }
    stored_.reset();
    first_boot_ = false;
    PiRecordDirectory directory(state_dir);
    selection_directory_ = directory.identity();
    reviewed_selection_.reset();
    selection_writable_ = selection_directory_ && directory.read("interface", reviewed_selection_);
    if (selection_writable_ && reviewed_selection_) {
        std::string selection(reviewed_selection_->begin(), reviewed_selection_->end());
        first_boot_ = pi && selection == "pi:choose-interface\n";
        while (!selection.empty() && (selection.back() == '\n' || selection.back() == '\r')) selection.pop_back();
        if (first_boot_) stored_ = "sd:demo";
        else stored_ = decode_interface_selection(selection);
        selection_writable_ = stored_.has_value();
    }
    rescan();
    return true;
}

void SdHost::rescan() {
    ++catalogue_generation_;
    interfaces_.clear();
    InterfaceCatalogue().scan(*files_, interfaces_);
}

Result<std::optional<SavedMachineProfile>> SdHost::machine_profile() {
    return profiles_.read(state_dir_);
}

Result<std::optional<std::string>> SdHost::keyboard_layout() {
    return keyboard_.load(state_dir_);
}

Result<std::string> SdHost::save_keyboard_layout(const std::string& layout) {
    return keyboard_.save(state_dir_, layout);
}

Result<std::optional<TouchIdentity>> SdHost::touch_identity() {
    return touch_config_.load(state_dir_);
}

Result<TouchIdentity> SdHost::save_touch_identity(const TouchIdentity& identity, bool replace_invalid) {
    return touch_config_.save(state_dir_, identity, replace_invalid);
}

Result<SavedMachineProfile> SdHost::save_machine_profile(const std::string& document) {
    return profiles_.save(state_dir_, document);
}

std::vector<std::string> SdHost::candidates() const {
    return boot_candidates(interfaces_, stored_, false, false);
}

std::string SdHost::program_library_path() const {
    return (std::filesystem::path(state_dir_).parent_path() / "programs").string();
}

JsonValue SdHost::program_library_root() const {
    namespace fs = std::filesystem;
    using Object = JsonValue::Object;
    constexpr std::size_t entry_limit = 64;
    constexpr std::size_t scan_limit = 4096;
    const auto library = program_library_path();
    const int directory_fd = ::open(library.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    auto* raw_directory = directory_fd >= 0 ? ::fdopendir(directory_fd) : nullptr;
    if (!raw_directory && directory_fd >= 0) ::close(directory_fd);
    const auto close_directory = [](DIR* directory) { ::closedir(directory); };
    const std::unique_ptr<DIR, decltype(close_directory)> directory(raw_directory, close_directory);
    std::map<std::string, double> files;
    std::size_t scanned = 0;
    bool truncated = false;
    bool available = bool(directory);
    while (directory) {
        errno = 0;
        const auto* entry = ::readdir(directory.get());
        if (!entry) {
            available = errno == 0;
            break;
        }
        if (++scanned > scan_limit) { truncated = true; break; }
        const std::string name(entry->d_name);
        if (name.empty() || name.front() == '.' ||
            std::any_of(name.begin(), name.end(), [](unsigned char byte) { return byte < 32 || byte == 127; }))
            continue;
        auto extension = fs::path(name).extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (extension != ".gcode" && extension != ".gco" && extension != ".nc" && extension != ".tap") continue;
        struct stat metadata{};
        if (::fstatat(directory_fd, name.c_str(), &metadata, AT_SYMLINK_NOFOLLOW) != 0 ||
            !S_ISREG(metadata.st_mode) || metadata.st_size <= 0)
            continue;
        files.emplace(name, static_cast<double>(metadata.st_size));
        if (files.size() > entry_limit) {
            files.erase(std::prev(files.end()));
            truncated = true;
        }
    }
    JsonValue::Array programs;
    Object bytes_by_name;
    for (const auto& [name, size] : files) {
        programs.emplace_back(Object{{"key", name}, {"text", name},
                                     {"value", Object{{"bytes", size}}}});
        bytes_by_name.emplace(name, size);
    }
    return Object{{"program_library", Object{{"available", available},
                   {"truncated", truncated}, {"entries", std::move(programs)},
                   {"bytes_by_name", std::move(bytes_by_name)}}}};
}

bool SdHost::read(const std::string& interface_id, const std::string& path, Bytes& out) const {
    const auto where = interface_content_path(interface_id, path);
    return where && files_->read(*where, kReadLimit, out).ok();
}

bool SdHost::read_sound(const std::string& interface_id, const std::string& path, Bytes& out) const {
    const auto where = interface_content_path(interface_id, path);
    // Ten seconds of 48 kHz stereo PCM16 needs 1,920,000 bytes before WAV headers.
    return where && files_->read(*where, 2u << 20, out).ok();
}

bool SdHost::sound_enabled() const {
    const auto value = settings_.get("sound.enabled");
    const auto* enabled = std::get_if<bool>(&value.data);
    return enabled && *enabled;
}

double SdHost::sound_volume() const {
    const auto value = settings_.get("sound.volume_percent");
    const auto* percent = std::get_if<double>(&value.data);
    return percent ? std::clamp(*percent / 100.0, 0.0, 1.0) : 1.0;
}

int SdHost::screen_timeout_seconds() const {
    if (!settings_writable_) return 0;
    const auto value = settings_.get("display.timeout_s");
    const auto* seconds = std::get_if<double>(&value.data);
    return seconds && *seconds >= 1 && *seconds <= 3600 ? static_cast<int>(*seconds) : 0;
}

std::optional<int> SdHost::saved_brightness() const {
    if (!settings_writable_ || !settings_.is_explicit("display.brightness")) return {};
    const auto value = settings_.get("display.brightness");
    const auto* level = std::get_if<double>(&value.data);
    if (!level || !(*level >= 5 && *level <= 100)) return {};
    return static_cast<int>(*level);
}

Result<InterfaceStart> SdHost::load(const std::string& interface_id) const {
    return resolve_interface(interface_id, first_boot_);
}

Result<InterfaceStart> SdHost::resolve_interface(const std::string& interface_id, bool chooser) const {
    const InterfaceEntry* entry = nullptr;
    for (const auto& item : interfaces_) if (item.valid() && item.interface_id == interface_id) entry = &item;
    if (!entry) return Result<InterfaceStart>::failure(sc_error("interface_unknown", "No valid interface " + interface_id));
    InterfaceStart start{interface_id, entry->metadata.entry_screen, {}};
    // The factory marker is replaced by the normal selection, even for Demo.
    if (chooser) start.entry_screen = "shared/device-v1/responsive/pi-first-boot.yaml";
    ThemeResolutionConfig config;
    config.base = base_theme_;
    std::set<std::string> seen;
    auto path = entry->metadata.theme;
    while (path) {   // the package theme and its `extends` ancestry, read from the interface folder (finite, acyclic)
        if (!seen.insert(*path).second || seen.size() > 8) return Result<InterfaceStart>::failure(sc_error("theme_cycle", "Package theme ancestry exceeds finite acyclic bound"));
        Bytes document;
        if (!read(interface_id, *path, document)) return Result<InterfaceStart>::failure(sc_error("theme_missing", "Cannot read theme " + *path));
        auto decoded = decode_theme(document, config.limits, *path);
        if (!decoded.ok) return Result<InterfaceStart>::failure(decoded.error);
        if (!config.package_theme) config.package_theme = decoded.value; else config.parents[*path] = decoded.value;
        path = decoded.value.extends;
    }
    auto resolved = resolve_theme(config);
    if (!resolved.diagnostics.empty()) return Result<InterfaceStart>::failure(resolved.diagnostics.front());
    start.theme = std::move(resolved.tokens);
    return Result<InterfaceStart>::success(std::move(start));
}

std::future<SdHost::ScreenCheck> SdHost::recheck_screens(const ScreenSourceManifest& sources) const {
    // The operator may have copied a pack since boot. Never access files_,
    // the display, or mutable settings from the detached storage worker.
    std::packaged_task<ScreenCheck()> check([root = sd_root_, sources, generation = catalogue_generation_] {
        ScreenCheck result;
        result.generation = generation;
        PiRecordDirectory volume(root);
        result.root = volume.identity();
        result.message = check_packaged_screens(root, sources);
        if (!result.root) return result;
        ContentFiles files(root, "");
        result.complete = InterfaceCatalogue().scan(files, result.entries).ok() &&
                          PiRecordDirectory(root).identity() == result.root;
        return result;
    });
    auto result = check.get_future();
    std::thread(std::move(check)).detach();
    return result;
}

std::string SdHost::apply_screen_check(ScreenCheck check, const std::string& active) {
    if (check.generation != catalogue_generation_)
        return "Interface selection changed. Check storage again.";
    if (!check.complete || !check.root || PiRecordDirectory(sd_root_).identity() != check.root)
        return "Storage changed or the scan failed. The interface list was kept.";
    std::size_t usable = 0;
    bool found = false;
    for (const auto& entry : check.entries) {
        if (!entry.valid()) continue;
        ++usable;
        if (entry.interface_id == active) found = true;
    }
    if (!found)
        return "Current interface missing or invalid. The interface list was kept.";
    const auto invalid = check.entries.size() - usable;
    interfaces_ = std::move(check.entries);
    ++catalogue_generation_;
    const auto count = std::to_string(usable) + (usable == 1 ? " interface" : " interfaces");
    return count + (invalid ? ", " + std::to_string(invalid) + " invalid" : "") + ". " + check.message;
}

bool SdHost::matches_interface_row(const SettingWrite& write) const {
    const auto* id = std::get_if<std::string>(&write.value.data);
    if (!id || write.key != "interface.select" || !write.origin || !write.origin->node_id) return false;
    std::size_t row = 0;
    for (const auto& entry : interfaces_) {
        if (!entry.valid()) continue;
        if (entry.interface_id == *id)
            return *write.origin->node_id == "shared_interface_" + std::to_string(row);
        ++row;
    }
    return false;
}

JsonValue SdHost::settings_root(const std::string& active) const {
    JsonValue root = settings_.snapshot(true);
    if (auto* object = std::get_if<JsonValue::Object>(&root.data)) {
        (*object)["wifi_persistence_error"] = settings_persistence_error_;
        if (probe_view_) (*object)["probe"] = *probe_view_;
        (*object)["host_config_valid"] = settings_writable_;
        if (!active.empty() && favorites_.owner() == active) {
            (*object)["favorites"] = favorites_.view();
            (*object)["gestures"] = gestures_.view(favorites_.targets());
        }
        JsonValue::Object entries;
        std::size_t index = 0;
        bool additional = false;
        for (const auto& item : interfaces_) {
            if (!item.valid()) continue;
            entries[std::to_string(index++)] = JsonValue::Object{{"id", item.interface_id},
                {"title", item.info.title}, {"description", item.info.description}};
            if (item.interface_id != "sd:cnc" && item.interface_id != "sd:printer" &&
                item.interface_id != "sd:laser" && item.interface_id != "sd:demo") additional = true;
        }
        (*object)["interfaces"] = JsonValue::Object{{"active", active}, {"count", double(index)},
            {"additional", additional}, {"entries", std::move(entries)}};
    }
    return root;
}

std::optional<JsonValue> SdHost::network_root() const {
    if (pi_network_ && !simulated_wifi_) {
        auto root = pi_network_->snapshot();
        auto& object = std::get<JsonValue::Object>(root.data);
        object["can_forget_wifi"] = true;
        object["confirm_forget_wifi"] = wifi_forget_confirmation_.active(
            settings_.wifi_preferences().ssid, std::chrono::steady_clock::now());
        return root;
    }
    if (!simulated_wifi_) return std::nullopt;
    const auto wifi = settings_.wifi_preferences();
    const auto* active = wifi.enabled ? demo_network(simulated_connection_) : nullptr;
    JsonValue::Object networks;
    if (wifi.enabled && simulated_scan_) {
        size_t index = 0;
        for (const auto& network : demo_networks) {
            networks.emplace(std::to_string(index++), JsonValue::Object{
                {"ssid", std::string(network.name)}, {"secure", network.secured}, {"rssi", network.signal}});
        }
    }
    const auto state = !wifi.enabled ? "off" : !simulated_error_.empty() ? "failed"
        : active ? "connected" : wifi.ssid.empty() ? "no_credentials" : "disconnected";
    JsonValue::Object result{
        {"simulated", true}, {"observation_stale", false}, {"state", std::string(state)}, {"error", simulated_error_},
        {"can_forget_wifi", true}, {"confirm_forget_wifi", wifi_forget_confirmation_.active(
            wifi.ssid, std::chrono::steady_clock::now())},
        {"forget_applying", false}, {"forget_status", simulated_forget_status_},
        {"ssid", active ? std::string(active->name) : std::string("-")},
        {"rssi", active ? active->signal : 0.0}, {"scanning", false},
        {"scan_error", simulated_scan_ && !wifi.enabled ? std::string("Wi-Fi is off") : std::string()},
        {"networks", std::move(networks)}
    };
    auto transport = pi_network_->snapshot();
    auto& link_status = std::get<JsonValue::Object>(transport.data);
    for (const auto* key : {"ethernet", "internet", "login"}) {
        if (auto value = link_status.find(key); value != link_status.end()) result[key] = std::move(value->second);
    }
    return result;
}

SdHost::NetworkUpdate SdHost::poll_network() {
    if (!pi_network_) return {};
    NetworkUpdate update{pi_network_->poll(), false};
    if (const auto outcome = pi_network_->take_forget_result()) {
        if (*outcome && forget_credentials_revision_) {
            pi_network_->set_forget_status("Saved connection removed. " + clear_forgotten_wifi(*forget_credentials_revision_));
            update.settings_changed = true;
        }
        forget_credentials_revision_.reset();
        update.network_changed = true;
    }
    const auto now = std::chrono::steady_clock::now();
    if (wifi_forget_confirmation_.expire(now)) update.network_changed = true;
    if (now >= next_network_status_) {
        pi_network_->start("status");
        next_network_status_ = now + std::chrono::seconds(5);
    }
    return update;
}

std::string SdHost::clear_forgotten_wifi(std::uint64_t expected_revision) {
    if (wifi_credentials_revision_ != expected_revision)
        return "Newly edited Wi-Fi details were kept.";
    if (!settings_writable_)
        return "Entered Wi-Fi details could not be cleared because settings are unavailable.";
    platform::SettingsStore candidate;
    if (candidate.load(settings_.serialize()) != 0)
        return "Entered Wi-Fi details could not be cleared because settings are invalid.";
    bool changed = false;
    if (!candidate.set("wifi.ssid", std::string(), changed).ok() ||
        !candidate.set("wifi.password", std::string(), changed).ok())
        return "Entered Wi-Fi details could not be cleared.";
    const auto saved = settings_record_.save(state_dir_, candidate.serialize());
    if (saved == Publication::failed) {
        settings_persistence_error_ = "Could not clear Wi-Fi details. Check Pi storage.";
        return "Entered Wi-Fi details could not be cleared. Check Pi storage.";
    }
    bool applied = false;
    settings_.set("wifi.ssid", std::string(), applied);
    settings_.set("wifi.password", std::string(), applied);
    ++wifi_credentials_revision_;
    if (saved == Publication::uncertain) {
        settings_durability_unknown_ = true;
        settings_persistence_error_ = "Wi-Fi details were cleared, but persistence after power loss is uncertain.";
        return "Details were cleared, but persistence after power loss is uncertain.";
    }
    settings_durability_unknown_ = false;
    settings_persistence_error_.clear();
    return "Entered Wi-Fi details cleared.";
}

bool SdHost::retire_network_confirmation() {
    return wifi_forget_confirmation_.retire();
}

SdHost::WriteResult SdHost::write_simulated_wifi(const SettingWrite& request) {
    WriteResult result;
    const auto* enabled = std::get_if<bool>(&request.value.data);
    if (!enabled || !*enabled) return result;
    result.network_changed = true;
    const auto wifi = settings_.wifi_preferences();
    if (request.key == "network.scan") {
        simulated_scan_ = true;
        return result;
    }

    simulated_error_.clear();
    std::string selection;
    if (request.key == "network.connect") {
        const auto* network = demo_network(wifi.ssid);
        if (!wifi.enabled) simulated_error_ = "Wi-Fi is off";
        else if (!network) simulated_error_ = "Select a simulated network first";
        else if (network->secured && wifi.password.empty()) simulated_error_ = "Enter the simulated password: smoothie-test";
        else if (network->secured && wifi.password != "smoothie-test") simulated_error_ = "Wrong password. Simulated password: smoothie-test";
        else selection = wifi.ssid;
    }
    if (simulated_error_.empty()) {
        if (spill(state_dir_ + "/simulated-wifi", selection)) simulated_connection_ = std::move(selection);
        else simulated_error_ = "Could not save simulated Wi-Fi selection";
    }
    return result;
}

SdHost::WriteResult SdHost::write(const SettingWrite& request, double now, const PrepareInterface& prepare) {
    if (request.key.compare(0, 9, "gestures.") == 0) {
        WriteResult result;
        const auto status = gestures_.write(state_dir_, request, favorites_.targets(), now);
        if (!status.ok()) result.rejected.push_back({request.key, status.code});
        return result;
    }
    if (request.key.compare(0, 10, "favorites.") == 0) {
        WriteResult result;
        const auto status = favorites_.write(state_dir_, request);
        if (!status.ok()) result.rejected.push_back({request.key, status.code});
        return result;
    }
    const bool reset_confirmation = request.key != "network.forget" &&
        (request.key.compare(0, 5, "wifi.") == 0 || request.key == "network.connect" ||
         request.key == "network.disconnect" || request.key == "network.scan" || request.key == "network.test");
    const bool retired = reset_confirmation && retire_network_confirmation();
    if (simulated_wifi_ && (request.key == "network.scan" || request.key == "network.connect" ||
                            request.key == "network.disconnect")) {
        auto result = write_simulated_wifi(request);
        result.network_changed = result.network_changed || retired;
        return result;
    }
    WriteResult result;
    result.network_changed = retired;
    if (pi_network_ && request.key == "network.hostname") {
        result.rejected.push_back({request.key, "pi_hostname_use_setup"});
        return result;
    }
    if (pi_network_) {
        std::string operation;
        JsonValue::Object parameters;
        if (request.key == "network.forget") {
            const auto* requested = std::get_if<bool>(&request.value.data);
            const auto ssid = settings_.wifi_preferences().ssid;
            if (!requested || !*requested || ssid.empty() || !request.origin ||
                !request.origin->screen_instance_id) {
                result.rejected.push_back({request.key, "network_forget_unavailable"});
                return result;
            }
            const auto now = std::chrono::steady_clock::now();
            const auto screen = *request.origin->screen_instance_id;
            if (!wifi_forget_confirmation_.activate(ssid, request.origin->session_id, screen, now)) {
                result.network_changed = true;
                return result;
            }
            if (simulated_wifi_) {
                simulated_forget_status_.clear();
                if (simulated_connection_ != ssid) simulated_error_ = "No saved simulated connection matches this network";
                else if (!spill(state_dir_ + "/simulated-wifi", "")) simulated_error_ = "Could not remove simulated connection";
                else {
                    simulated_connection_.clear();
                    simulated_error_.clear();
                    simulated_forget_status_ = "Simulated connection removed. " + clear_forgotten_wifi(wifi_credentials_revision_);
                }
                result.network_changed = true;
                return result;
            }
            operation = "forget";
            parameters["ssid"] = ssid;
        } else if (request.key == "pi_login.password") {
            operation = "login-enable";
            parameters["password"] = request.value;
        } else if (request.key == "pi_login.disable") {
            operation = "login-disable";
        } else if (request.key == "ethernet.mode") {
            if (simulated_wifi_) {
                result.rejected.push_back({request.key, "physical_ethernet_required"});
                return result;
            }
            operation = "ethernet";
            parameters["mode"] = request.value;
        } else if (request.key == "network.scan" || request.key == "network.connect" ||
                   request.key == "network.disconnect" || request.key == "network.test") {
            const auto* enabled = std::get_if<bool>(&request.value.data);
            if (!enabled || !*enabled) return result;
            operation = request.key.substr(8);
            if (operation == "connect" || operation == "scan") {
                const auto wifi = settings_.wifi_preferences();
                if (!wifi.enabled) {
                    result.rejected.push_back({request.key, "network_off"});
                    return result;
                }
                if (operation == "connect") parameters = {{"ssid", wifi.ssid}, {"password", wifi.password}};
            }
        }
        if (!operation.empty()) {
            const bool started = pi_network_->start(std::move(operation), std::move(parameters));
            result.network_changed = started || result.network_changed;
            if (started && request.key == "network.forget") forget_credentials_revision_ = wifi_credentials_revision_;
            if (!started) {
                result.rejected.push_back({request.key, "network_busy"});
                if (request.key == "network.forget") result.network_changed = true;
            }
            return result;
        }
    }
    if (request.key == "interface.select") {
        const auto* id = std::get_if<std::string>(&request.value.data);
        if (!id) { result.rejected.push_back({request.key, "invalid_setting_value"}); return result; }
        if (!selection_writable_) {
            settings_persistence_error_ = "The existing interface selection could not be read safely and was preserved.";
            result.rejected.push_back({request.key, "settings_invalid_preserved"});
            return result;
        }
        // Reinspect the one folder the operator saw. A complete rescan here
        // would block activation on unrelated packs and could reorder rows.
        const auto reviewed = std::find_if(interfaces_.begin(), interfaces_.end(), [&](const auto& entry) {
            return entry.valid() && entry.interface_id == *id;
        });
        if (reviewed == interfaces_.end()) {
            result.rejected.push_back({request.key, "interface_changed"});
            return result;
        }
        const auto actual = InterfaceCatalogue().inspect(*files_, reviewed->root, reviewed->folder);
        if (!same_interface_offer(*reviewed, actual)) {
            result.rejected.push_back({request.key, "interface_changed"});
            return result;
        }
        ++catalogue_generation_;
        const auto target = resolve_interface(*id, false);
        if (!target.ok || !prepare || !prepare(target.value)) {
            result.rejected.push_back({request.key, "invalid_setting_value"});
            return result;
        }
        PiRecordDirectory directory(state_dir_);
        std::optional<Bytes> current;
        if (directory.identity() != selection_directory_ || !directory.lock() ||
            !directory.read("interface", current) || current != reviewed_selection_) {
            result.rejected.push_back({request.key, "selection_changed_or_busy"});
            return result;
        }
        const auto document = encode_interface_selection(*id) + "\n";
        const Bytes bytes(document.begin(), document.end());
        const auto saved = publish_pi_record(directory.fd(), "interface", bytes);
        if (saved == Publication::failed) {
            settings_persistence_error_ = "Could not save interface selection. Check Pi storage.";
            result.rejected.push_back({request.key, "settings_write_failed"});
            return result;
        }
        if (!directory.read("interface", current) || current != bytes ||
            PiRecordDirectory(state_dir_).identity() != selection_directory_) {
            selection_writable_ = false;
            result.rejected.push_back({request.key, "selection_readback_failed"});
            return result;
        }
        reviewed_selection_ = std::move(current);
        if (saved == Publication::uncertain) {
            settings_persistence_error_ = "The interface selection was written, but persistence after power loss is uncertain.";
            result.rejected.push_back({request.key, "settings_durability_unknown"});
            return result;
        }
        first_boot_ = false;
        stored_ = *id;
        if (settings_writable_) settings_persistence_error_.clear();
        result.switch_to = *id;
        return result;
    }
    if (!settings_writable_) {
        result.rejected.push_back({request.key, "settings_invalid_preserved"});
        return result;
    }
    platform::SettingsStore candidate;
    candidate.load(settings_.serialize());
    bool changed = false;
    const auto status = candidate.set(request.key, request.value, changed);
    if (!status.ok()) { result.rejected.push_back({request.key, status.code}); return result; }
    if (request.key == "wifi.ssid" || request.key == "wifi.password") {
        ++wifi_credentials_revision_;
        simulated_forget_status_.clear();
        if (pi_network_) pi_network_->set_forget_status("");
        result.network_changed = true;
    }
    if (changed || settings_durability_unknown_) {
        const auto saved = settings_record_.save(state_dir_, candidate.serialize());
        if (saved == Publication::failed) {
            settings_persistence_error_ = "Could not save settings. Check Pi storage.";
            result.rejected.push_back({request.key, "settings_write_failed"});
            return result;
        }
        bool applied = false;
        settings_.set(request.key, request.value, applied);
        if (saved == Publication::uncertain) {
            settings_durability_unknown_ = true;
            settings_persistence_error_ = "Settings were written, but persistence after power loss is uncertain.";
            result.rejected.push_back({request.key, "settings_durability_unknown"});
            return result;
        } else {
            settings_durability_unknown_ = false;
            settings_persistence_error_.clear();
        }
        if (pi_network_ && request.key.compare(0, 5, "wifi.") == 0) {
            simulated_error_.clear();
            result.network_changed = true;
        }
    }
    if (pi_network_ && !simulated_wifi_ && request.key == "wifi.enabled") {
        const auto enabled = std::get<bool>(request.value.data);
        if (!pi_network_->start(enabled ? "radio-on" : "radio-off")) {
            result.rejected.push_back({request.key, "network_busy"});
            result.network_changed = true;
            return result;
        }
        result.network_changed = true;
    }
    return result;
}
}
