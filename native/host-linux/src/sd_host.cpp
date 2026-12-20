#include "sd_host.hpp"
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

bool SdHost::open(const std::string& sd_root, const std::string& state_dir, const std::string& base_theme_file, std::string& error) {
    sd_root_ = sd_root; state_dir_ = state_dir;
    struct stat info {};
    if (::stat((sd_root + "/data/screens/src").c_str(), &info) != 0 || !S_ISDIR(info.st_mode)) {
        error = "no data/screens/src folder under " + sd_root; return false;
    }
    ::mkdir(state_dir.c_str(), 0755);
    Bytes theme_bytes;
    if (!slurp(base_theme_file, theme_bytes)) { error = "base theme unreadable: " + base_theme_file; return false; }
    auto theme = decode_theme(theme_bytes, Limits{}, base_theme_file);
    if (!theme.ok) { error = "base theme: " + theme.error.message; return false; }
    base_theme_ = std::move(theme.value);
    files_ = std::make_unique<ContentFiles>(sd_root, "");
    Bytes config;
    if (slurp(state_dir + "/config.yaml", config)) settings_.load(std::string(config.begin(), config.end()));
    const auto* target = std::getenv("SC_HOST_TARGET");
    const auto* emulated = std::getenv("SC_HOST_EMULATED");
    const bool pi = target && std::string(target) == "pi";
    simulated_wifi_ = pi && emulated && std::string(emulated) == "1";
    if (pi) {
        pi_network_ = std::make_unique<PiNetwork>();
        if (!simulated_wifi_ && !settings_.wifi_preferences().enabled) pi_network_->start("radio-off");
    }
    Bytes connection;
    if (simulated_wifi_ && slurp(state_dir + "/simulated-wifi", connection)) {
        std::string name(connection.begin(), connection.end());
        if (demo_network(name)) simulated_connection_ = std::move(name);
    }
    Bytes selection;
    if (slurp(state_dir + "/interface", selection)) {
        std::string text(selection.begin(), selection.end());
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) text.pop_back();
        stored_ = decode_interface_selection(text);
    }
    rescan();
    return true;
}

void SdHost::rescan() {
    interfaces_.clear();
    InterfaceCatalogue().scan(*files_, interfaces_);
}

Result<std::optional<SavedMachineProfile>> SdHost::machine_profile() const {
    using ProfileResult = Result<std::optional<SavedMachineProfile>>;
    const auto path = state_dir_ + "/machine.yaml";
    // Validate the opened file. Nonblocking open also handles a FIFO replacing the profile.
    const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) {
        if (errno == ENOENT) return ProfileResult::success(std::nullopt);
        return ProfileResult::failure(sc_error("machine_profile_unreadable", "Could not open controller profile"));
    }
    struct stat status{};
    if (::fstat(fd, &status) != 0 || !S_ISREG(status.st_mode)) {
        ::close(fd);
        return ProfileResult::failure(sc_error("machine_profile_unreadable", "Controller profile is not a regular file"));
    }
    auto* file = ::fdopen(fd, "rb");
    if (!file) {
        ::close(fd);
        return ProfileResult::failure(sc_error("machine_profile_unreadable", "Could not read controller profile"));
    }
    uint8_t buffer[4097];
    const auto size = std::fread(buffer, 1, sizeof buffer, file);
    const bool complete = std::feof(file) && !std::ferror(file);
    std::fclose(file);
    if (!complete)
        return ProfileResult::failure(sc_error("machine_profile_unreadable", "Controller profile exceeds 4096 bytes or could not be read"));
    const Bytes bytes(buffer, buffer + size);
    auto config = decode_machine_profile(bytes);
    if (!config.ok) return ProfileResult::failure(config.error);
    return ProfileResult::success(std::move(config.value));
}

Result<SavedMachineProfile> SdHost::save_machine_profile(const std::string& document) {
    using ProfileResult = Result<SavedMachineProfile>;
    if (document.size() > 4096)
        return ProfileResult::failure(sc_error("invalid_machine_profile", "Controller profile exceeds 4096 bytes"));
    auto candidate = decode_machine_profile(Bytes(document.begin(), document.end()));
    if (!candidate.ok) return candidate;
    auto existing = machine_profile();
    if (!existing.ok) return ProfileResult::failure(existing.error);

    const int directory = ::open(state_dir_.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    if (directory < 0)
        return ProfileResult::failure(sc_error("machine_profile_write_failed", "Could not open controller profile directory"));
    auto staging = state_dir_ + "/.machine-profile-XXXXXX";
    const int fd = ::mkostemp(staging.data(), O_CLOEXEC);
    if (fd < 0) {
        ::close(directory);
        return ProfileResult::failure(sc_error("machine_profile_write_failed", "Could not stage controller profile"));
    }
    const auto filename = staging.substr(staging.rfind('/') + 1);
    std::size_t written = 0;
    while (written < document.size()) {
        const auto count = ::write(fd, document.data() + written, document.size() - written);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) break;
        written += static_cast<std::size_t>(count);
    }
    const bool synced = written == document.size() && ::fsync(fd) == 0;
    const bool closed = ::close(fd) == 0;
    const bool published = synced && closed &&
        ::renameat(directory, filename.c_str(), directory, "machine.yaml") == 0;
    if (!published) ::unlinkat(directory, filename.c_str(), 0);
    const bool durable = published && ::fsync(directory) == 0;
    ::close(directory);
    if (!published)
        return ProfileResult::failure(sc_error("machine_profile_write_failed", "Could not save controller profile"));
    if (!durable)
        return ProfileResult::failure(sc_error("machine_profile_durability_unknown", "Controller profile was written, but its durability is unknown"));
    return candidate;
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

Result<InterfaceStart> SdHost::load(const std::string& interface_id) const {
    const InterfaceEntry* entry = nullptr;
    for (const auto& item : interfaces_) if (item.valid() && item.interface_id == interface_id) entry = &item;
    if (!entry) return Result<InterfaceStart>::failure(sc_error("interface_unknown", "No valid interface " + interface_id));
    InterfaceStart start{interface_id, entry->metadata.entry_screen, {}};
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

JsonValue SdHost::settings_root(const std::string& active) const {
    JsonValue root = settings_.snapshot(true);
    if (auto* object = std::get_if<JsonValue::Object>(&root.data)) {
        (*object)["wifi_persistence_error"] = std::string();
        JsonValue::Object entries; size_t index = 0;
        for (const auto& item : interfaces_)   // only usable folders are offered, as on the panel
            if (item.valid()) entries[std::to_string(index++)] = JsonValue::Object{{"id", item.interface_id}, {"title", item.info.title}, {"description", item.info.description}};
        (*object)["interfaces"] = JsonValue::Object{{"active", active}, {"count", double(index)}, {"entries", std::move(entries)}};
    }
    return root;
}

void SdHost::persist_settings() const { spill(state_dir_ + "/config.yaml", settings_.serialize()); }
void SdHost::persist_selection(const std::string& id) const { spill(state_dir_ + "/interface", encode_interface_selection(id) + "\n"); }

std::optional<JsonValue> SdHost::network_root() const {
    if (pi_network_ && !simulated_wifi_) {
        auto snapshot = pi_network_->snapshot();
        if (!settings_.wifi_preferences().enabled)
            std::get<JsonValue::Object>(snapshot.data)["state"] = "off";
        return snapshot;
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
        {"simulated", true}, {"state", std::string(state)}, {"error", simulated_error_},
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

bool SdHost::poll_network() {
    if (!pi_network_) return false;
    const bool changed = pi_network_->poll();
    const auto now = std::chrono::steady_clock::now();
    if (now >= next_network_status_ && pi_network_->start("status"))
        next_network_status_ = now + std::chrono::seconds(5);
    return changed;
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

SdHost::WriteResult SdHost::write(const SettingWrite& request) {
    if (simulated_wifi_ && (request.key == "network.scan" || request.key == "network.connect" ||
                            request.key == "network.disconnect")) return write_simulated_wifi(request);
    WriteResult result;
    if (pi_network_) {
        std::string operation;
        JsonValue::Object parameters;
        if (request.key == "pi_login.password") {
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
            result.network_changed = pi_network_->start(std::move(operation), std::move(parameters));
            if (!result.network_changed) result.rejected.push_back({request.key, "network_busy"});
            return result;
        }
    }
    if (request.key == "interface.select") {
        const auto* id = std::get_if<std::string>(&request.value.data);
        const bool known = id && std::any_of(interfaces_.begin(), interfaces_.end(), [&](const InterfaceEntry& e) { return e.valid() && e.interface_id == *id; });
        if (!known) { result.rejected.push_back({request.key, "invalid_setting_value"}); return result; }
        stored_ = *id; persist_selection(*id); result.switch_to = *id;
        return result;
    }
    if (pi_network_ && !simulated_wifi_ && request.key == "wifi.enabled") {
        if (const auto* enabled = std::get_if<bool>(&request.value.data)) {
            if (!pi_network_->start(*enabled ? "radio-on" : "radio-off")) {
                result.rejected.push_back({request.key, "network_busy"});
                return result;
            }
        }
    }
    bool changed = false;
    const auto status = settings_.set(request.key, request.value, changed);
    if (!status.ok()) result.rejected.push_back({request.key, status.code});
    else if (changed) {
        persist_settings();
        if (pi_network_ && request.key.compare(0, 5, "wifi.") == 0) {
            simulated_error_.clear();
            result.network_changed = true;
        }
    }
    return result;
}
}
