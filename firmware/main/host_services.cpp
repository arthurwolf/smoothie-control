// Host-owned state roots `settings`, `network` and `live`: config.yaml persistence, applying
// settings to the hardware services, and pushing Wi-Fi and internet status to the core.
// Everything here runs on the scheduler turn except the jobs it submits to the storage and
// network workers.
#include "composition.hpp"
#include <esp_log.h>

namespace smoothie_control::platform {
namespace {
constexpr const char *config_file = "config.yaml";
constexpr uint64_t wifi_boot_delay_ms = 15000;   // radio start is a large current step: let USB, display and SD come up first
constexpr uint64_t wifi_debounce_ms = 1500;       // typing a password must not become a reconnect storm
constexpr uint64_t settings_retry_ms = 30000;     // SD absent or busy: try the write again later
constexpr uint64_t host_services_period_ms = 100; // status snapshots copy the scan list, so not every turn
// Enabling sound from a panel when the host configuration left the volume at 0 would stay silent.
constexpr double default_sound_volume = 0.6;
bool as_bool(const JsonValue &value) {
    const auto *flag = std::get_if<bool>(&value.data);
    return flag && *flag;
}
double as_number(const JsonValue &value) {
    const auto *number = std::get_if<double>(&value.data);
    return number ? *number : 0;
}
std::string as_text(const JsonValue &value) {
    const auto *text = std::get_if<std::string>(&value.data);
    return text ? *text : std::string();
}
} // namespace

bool Application::publish_root(const char *root, JsonValue value, std::vector<SettingRejection> rejected) {
    if(std::string(root)=="settings") {
        auto* object=std::get_if<JsonValue::Object>(&value.data);
        if(object){
            (*object)["gestures"]=gesture_settings_view();
            (*object)["favorites"]=favorite_settings_view();
            JsonValue::Object entries;size_t index=0;
            for(const auto& item:interface_catalogue_)entries[std::to_string(index++)]=JsonValue::Object{{"id",item.id},{"title",item.title},{"description",item.description}};
            (*object)["interfaces"]=JsonValue::Object{{"count",double(index)},{"entries",std::move(entries)}};
        }
    }
    // Non-terminal push: a full queue defers the publication instead of tripping the fatal overflow latch.
    return incoming_.push(Event{CoreEvent{now_ms(), HostRootChanged{root, std::move(value), std::move(rejected)}}}, false);
}

void Application::settings_boot(const std::string &nvs_ssid, const std::string &nvs_password) {
    host_settings_.seed("display.brightness", double(configuration_.power.brightness_percent));
    host_settings_.seed("display.timeout_s", double(configuration_.power.idle_dim_ms / 1000));
    host_settings_.seed("sound.enabled", configuration_.sound_enabled);
    std::vector<uint8_t> bytes;
    const auto read = store_.read_root_file(config_file, SettingsStore::max_file_bytes, bytes);
    if (read.ok()) {
        const auto rejected = host_settings_.load(std::string(bytes.begin(), bytes.end()));
        settings_available_ = true;
        if (rejected)
            ESP_LOGW("sc_settings", "config.yaml: %u line(s) ignored", rejected);
    } else {
        // A missing file on a ready card is normal (first boot); anything else means no usable SD.
        settings_available_ = read.code == "storage_path_missing";
        if (!settings_available_)
            ESP_LOGW("sc_settings", "config.yaml unavailable: %s", read.code.c_str());
    }
    // The NVS station record only bootstraps Wi-Fi when config.yaml does not name a network.
    if (!host_settings_.is_explicit("wifi.ssid") && !nvs_ssid.empty()) {
        host_settings_.seed("wifi.ssid", nvs_ssid);
        host_settings_.seed("wifi.password", nvs_password);
    }
    for (const auto &spec : SettingsStore::registry())
        if (host_settings_.is_explicit(spec.key))
            settings_apply(spec.key, true);
    // 0 means nothing pending. The radio stays off at boot unless a network is configured; a scan or the user
    // enabling Wi-Fi starts it later. Starting it unconditionally at boot coincided with the board dropping off USB.
    wifi_apply_due_ = as_text(host_settings_.get("wifi.ssid")).empty() ? 0 : now_ms() + wifi_boot_delay_ms;
    settings_publish_pending_ = true;
}

void Application::settings_apply(const std::string &key, bool boot) {
    const auto now = now_ms();
    if (key == "display.brightness" || key == "display.timeout_s") {
        // Only keys the user set override the host configuration, so a configured idle timeout beyond the
        // registry range is not clobbered by a default.
        auto policy = configuration_.power;
        if (host_settings_.is_explicit("display.brightness"))
            policy.brightness_percent = unsigned(as_number(host_settings_.get("display.brightness")));
        if (host_settings_.is_explicit("display.timeout_s"))
            policy.idle_dim_ms = uint64_t(as_number(host_settings_.get("display.timeout_s"))) * 1000;
        policy.dim_percent = std::min(policy.dim_percent, policy.brightness_percent);
        if (hardware_ready_) {
            const auto status = power_.apply(policy);
            if (!status.ok())
                ESP_LOGW("sc_settings", "display setting not applied: %s", status.code.c_str());
        }
        configuration_.power = policy;
    } else if (key == "sound.enabled") {
        configuration_.sound_enabled = as_bool(host_settings_.get(key));
        if (configuration_.sound_enabled && configuration_.sound_volume <= 0)
            configuration_.sound_volume = default_sound_volume;
        // The visible theme refines this on the next frame.
        audio_.preferences(configuration_.sound_enabled, configuration_.sound_volume);
    } else if (key == "live.enabled") {
        if (online_)
            online_->live_enabled(as_bool(host_settings_.get(key)));
    } else if (key.compare(0, 5, "wifi.") == 0 || key == "network.hostname") {
        if (!boot)
            wifi_apply_due_ = now + wifi_debounce_ms;
    }
}

void Application::settings_write(const SettingWrite &write) {
    std::vector<SettingRejection> rejected;
    if (write.key.compare(0,9,"gestures.")==0) {
        const auto status=gesture_settings_write(write);
        if(!status.ok())rejected.push_back({write.key,status.code});
    } else if (write.key.compare(0,10,"favorites.")==0) {
        const auto status=favorite_settings_write(write);
        if(!status.ok())rejected.push_back({write.key,status.code});
    } else if (write.key == "interface.select") {
        // Scheduler-owned command: never persist it as configuration or replace the live screen early.
        const auto* family=std::get_if<std::string>(&write.value.data);
        if(!family)rejected.push_back({write.key,"invalid_setting_value"});
        else {
            const auto status=select_interface_owned(key(),*family,true,[this](AdminResult result){
                std::vector<SettingRejection> failures;
                if(!result.result.ok)failures.push_back({"interface.select",result.result.error.code});
                if(!publish_root("settings",host_settings_.snapshot(settings_available_),failures))settings_publish_pending_=true;
            },true);
            if(!status.ok())rejected.push_back({write.key,status.code});
        }
    } else if (write.key == "network.scan") {
        // Command key, not a stored setting: the authoritative reply below reverts the optimistic value.
        if (as_bool(write.value)) {
            const auto status = network_.scan();
            if (status.code == "network_off" && as_bool(host_settings_.get("wifi.enabled"))) {
                // Radio not started yet (deferred at boot): start it, then scan once it is up.
                scan_after_start_.store(true);
                wifi_apply_due_ = now_ms() + 1;
            } else if (!status.ok())
                rejected.push_back({write.key, status.code});
        }
    } else {
        bool changed = false;
        const auto status = host_settings_.set(write.key, write.value, changed);
        if (!status.ok()) {
            ESP_LOGW("sc_settings", "setting_rejected %s: %s", write.key.c_str(), status.code.c_str());
            rejected.push_back({write.key, status.code});
        } else if (changed) {
            settings_dirty_ = true;
            settings_apply(write.key);
        }
    }
    // Always reply with the authoritative object so a rejected optimistic write is reverted.
    if (!publish_root("settings", host_settings_.snapshot(settings_available_), rejected))
        settings_publish_pending_ = true;
}

void Application::persist_settings() {
    settings_dirty_ = false;
    settings_persisting_.store(true);
    const auto request = key();
    auto op = std::make_shared<Operation>(OperationId{request.session_id, request.request_id}, now_ms() + 30000);
    const auto failed = [this] {
        settings_persist_result_.store(2);
        settings_persisting_.store(false);
    };
    if (!storage_work(
            op,
            [this, failed] {
                const auto text = host_settings_.serialize();
                const auto status = store_.write_root_file(config_file, reinterpret_cast<const uint8_t *>(text.data()), text.size());
                if (!status.ok()) {
                    ESP_LOGW("sc_settings", "config.yaml write failed: %s", status.code.c_str());
                    failed();
                    return;
                }
                settings_persist_result_.store(1);
                settings_persisting_.store(false);
            },
            failed)) {
        settings_persisting_.store(false);
        settings_dirty_ = true;
    }
}

void Application::apply_wifi() {
    struct Plan {
        bool enabled;
        std::string ssid, password, hostname;
    } plan{as_bool(host_settings_.get("wifi.enabled")), as_text(host_settings_.get("wifi.ssid")),
           as_text(host_settings_.get("wifi.password")), as_text(host_settings_.get("network.hostname"))};
    wifi_job_busy_.store(true);
    const auto request = key();
    auto op = std::make_shared<Operation>(OperationId{request.session_id, request.request_id}, now_ms() + 60000);
    const auto done = [this] { wifi_job_busy_.store(false); };
    if (!network_worker_.submit(
            op,
            [this, plan, done] {
                network_.set_hostname(plan.hostname);
                const auto status = plan.enabled ? network_.reconfigure(plan.ssid, plan.password) : network_.shutdown();
                if (!status.ok())
                    ESP_LOGW("sc_network", "Wi-Fi %s failed: %s", plan.enabled ? "start" : "stop", status.code.c_str());
                if (status.ok() && plan.enabled && scan_after_start_.exchange(false))
                    network_.scan();
                done();
            },
            done)) {
        wifi_job_busy_.store(false);
        wifi_apply_due_ = now_ms() + 1000;
    }
}

void Application::host_services_turn(uint64_t now) {
    if (stopping_ || !services_ready_ || now - last_host_services_ < host_services_period_ms)
        return;
    last_host_services_ = now;
    preference_targets_turn(now);
    gesture_settings_turn(now);
    favorite_settings_turn(now);
    if (settings_changed_externally_.exchange(false)) {
        settings_dirty_ = true;
        settings_publish_pending_ = true;
        wifi_apply_due_ = now + wifi_debounce_ms;
    }
    if (const auto result = settings_persist_result_.exchange(0)) {
        const bool ok = result == 1;
        if (ok != settings_available_)
            settings_publish_pending_ = true;
        settings_available_ = ok;
        if (!ok)
            settings_retry_at_ = now + settings_retry_ms;
    }
    if (settings_dirty_ && !settings_persisting_.load() && now >= settings_retry_at_ && storage_worker_.available())
        persist_settings();
    if (settings_publish_pending_ &&
        publish_root("settings", host_settings_.snapshot(settings_available_)))
        settings_publish_pending_ = false;
    if (wifi_apply_due_ && now >= wifi_apply_due_ && hardware_ready_ && !wifi_job_busy_.load() &&
        network_worker_.available()) {
        wifi_apply_due_ = 0;
        apply_wifi();
    }
    network_.tick(now);
    if (network_.take_dirty())
        network_publish_pending_ = true;
    if (online_) {
        online_->tick(now);
        if (online_->take_live_dirty())
            live_publish_pending_ = true;
    }
    if (network_publish_pending_ && publish_root("network", network_root(network_.status())))
        network_publish_pending_ = false;
    if (live_publish_pending_ && online_ && publish_root("live", live_root(online_->live())))
        live_publish_pending_ = false;
}
} // namespace smoothie_control::platform
