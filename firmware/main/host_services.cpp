// Host-owned state roots `settings`, `network` and `live`: config.yaml persistence, applying
// settings to the hardware services, and pushing Wi-Fi and internet status to the core.
// Everything here runs on the scheduler turn except the jobs it submits to the storage and
// network workers.
#include "composition.hpp"
#include <esp_log.h>

namespace smoothie_control::platform {
namespace {
constexpr const char *wifi_record_key = "wifi_panel";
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
            (*object)["wifi_persistence_error"] = wifi_preferences_error_;
            (*object)["storage_recheck_available"] = static_cast<bool>(packs_);
            (*object)["gestures"]=gesture_settings_view();
            (*object)["favorites"]=favorite_settings_view();
            if(archive_.document)(*object)["probe_archive"]=JsonValue::Object{
                {"generation",double(archive_.generation)},{"warning",archive_.warning},{"rows",archive_.visible}};
            const auto& prefs=*probe_settings_.selected();
            (*object)["probe"]=JsonValue::Object{{"owner",prefs.loaded?prefs.owner:prefs.retry?"retry:"+prefs.owner:""},
                {"status",prefs.status},{"retry",prefs.retry},{"values",prefs.values}};
            JsonValue::Object entries;size_t index=0;
            // Only usable folders get a "Use" button; unusable ones are listed by the recovery chooser with their error.
            for(const auto& item:interfaces_)if(item.valid())entries[std::to_string(index++)]=JsonValue::Object{
                {"id",item.interface_id},{"title",item.info.title},{"description",item.info.description}};
            JsonValue::Object catalogue{{"count",double(index)},{"entries",std::move(entries)}};
            if(runtime_) {
                const auto active=runtime_->get_snapshot().interface_id;
                if(active) catalogue["active"]=*active;
            }
            if(!loading_interface_.empty()) catalogue["loading"]=loading_interface_;
            if(!interface_selection_error_.empty()) catalogue["error"]=interface_selection_error_;
            (*object)["interfaces"]=std::move(catalogue);
        }
    }
    // Non-terminal push: a full queue defers the publication instead of tripping the fatal overflow latch.
    return incoming_.push(Event{CoreEvent{now_ms(), HostRootChanged{root, std::move(value), std::move(rejected)}}}, false);
}

void Application::settings_boot(const std::string &nvs_ssid, const std::string &nvs_password) {
    network_.set_scan_submit([this](std::function<void()> work, std::function<void()> failed) {
        // Scans are internal worker operations, not addressable host requests.
        auto operation = std::make_shared<Operation>(OperationId{}, now_ms() + 60000);
        return network_worker_.submit(std::move(operation), std::move(work), std::move(failed));
    });
    host_settings_.seed("display.brightness", double(configuration_.power.brightness_percent));
    host_settings_.seed("display.timeout_s", double(configuration_.power.idle_dim_ms / 1000));
    host_settings_.seed("sound.enabled", configuration_.sound_enabled);
    std::vector<uint8_t> bytes;
    bool fallback = false;
    const auto generation = files_ ? files_->generation(ContentRoot::sd) : 0;
    const auto read = store_.read_root_file(CardSettings::filename, SettingsStore::max_file_bytes, bytes, &fallback);
    if (read.ok()) {
        const auto rejected = host_settings_.load(bytes.empty() ? std::string_view{} : std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
        card_settings_.remember(std::move(bytes), fallback, generation);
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
    // A panel-created record is one atomic unit and takes precedence over SD
    // and the older provisioning bootstrap. Never replace corrupt/future data.
    std::vector<uint8_t> wifi_record;
    auto wifi_status = settings_.read(wifi_record_key, wifi_record, true);
    WifiPreferences persisted;
    if (wifi_status.ok()) wifi_status = decode_wifi_preferences(wifi_record, persisted);
    if (wifi_status.ok()) {
        bool changed = false;
        host_settings_.set_panel_wifi("wifi.enabled", persisted.enabled, changed);
        host_settings_.set_panel_wifi("wifi.ssid", persisted.ssid, changed);
        host_settings_.set_panel_wifi("wifi.password", persisted.password, changed);
    } else if (wifi_status.code != "settings_not_found") {
        wifi_preferences_writable_ = false;
        wifi_preferences_error_ = "Saved Wi-Fi settings unreadable";
        bool changed = false;
        host_settings_.set_panel_wifi("wifi.enabled", false, changed);
        ESP_LOGW("sc_settings", "Wi-Fi record unavailable: %s", wifi_status.code.c_str());
    }
    for (const auto &spec : SettingsStore::registry())
        if (host_settings_.is_explicit(spec.key))
            settings_apply(spec.key, true);
    // 0 means nothing pending. The radio stays off at boot unless a network is configured; a scan or the user
    // enabling Wi-Fi starts it later. Starting it unconditionally at boot coincided with the board dropping off USB.
    wifi_startup_.changed(as_text(host_settings_.get("wifi.ssid")).empty() ? 0 : now_ms() + wifi_boot_delay_ms, false);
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
        if (!boot) {
            network_.cancel_scan();
            if (key.compare(0, 5, "wifi.") == 0) wifi_paused_ = false;
            wifi_startup_.changed(now + wifi_debounce_ms, false);
        }
    }
}

void Application::settings_write(const SettingWrite &write) {
    std::vector<SettingRejection> rejected;
    if(write.key=="probe.save"){
        const auto status=probe_settings_write(write);
        if(!status.ok())rejected.push_back({write.key,status.code});
    } else if (write.key.compare(0,9,"gestures.")==0) {
        const auto status=gesture_settings_write(write);
        if(!status.ok())rejected.push_back({write.key,status.code});
    } else if (write.key.compare(0,10,"favorites.")==0) {
        const auto status=favorite_settings_write(write);
        if(!status.ok())rejected.push_back({write.key,status.code});
    } else if (write.key == "interface.select") {
        // Scheduler-owned command: never persist it as configuration or replace the live screen early.
        interface_selection_error_.clear();
        const auto* family=std::get_if<std::string>(&write.value.data);
        if(!family)rejected.push_back({write.key,"invalid_setting_value"});
        else if(!loading_interface_.empty())rejected.push_back({write.key,"interface_busy"});
        else {
            loading_interface_=*family;
            for(const auto& entry:interfaces_)if(entry.interface_id==*family&&!entry.info.title.empty()){
                loading_interface_=entry.info.title;
                break;
            }
            const auto status=select_interface_owned(key(),*family,true,[this](AdminResult result){
                loading_interface_.clear();
                std::vector<SettingRejection> failures;
                if(!result.result.ok) {
                    interface_selection_error_=result.result.error.message;
                    failures.push_back({"interface.select",result.result.error.code});
                }
                if(!publish_root("settings",host_settings_.snapshot(settings_available_),failures))settings_publish_pending_=true;
            },true);
            if(!status.ok()) {
                loading_interface_.clear();
                interface_selection_error_="Could not start the interface switch. Try again.";
                rejected.push_back({write.key,status.code});
            }
        }
    } else if (write.key == "network.scan") {
        // Command key, not a stored setting: the authoritative reply below reverts the optimistic value.
        if (as_bool(write.value)) {
            if (!as_bool(host_settings_.get("wifi.enabled"))) {
                network_.scan(false);
                rejected.push_back({write.key, "network_off"});
            } else if (const auto status = network_.scan(); status.code == "network_off") {
                // Radio not started yet (deferred at boot): start it, then scan once it is up.
                wifi_startup_.changed(now_ms() + 1, true);
            } else if (!status.ok())
                rejected.push_back({write.key, status.code});
        }
    } else if (write.key == "network.connect" || write.key == "network.disconnect") {
        if (as_bool(write.value)) {
            if (!as_bool(host_settings_.get("wifi.enabled")))
                rejected.push_back({write.key, "network_off"});
            else if (write.key == "network.connect" && as_text(host_settings_.get("wifi.ssid")).empty())
                rejected.push_back({write.key, "network_no_credentials"});
            else {
                network_.cancel_scan();
                wifi_paused_ = write.key == "network.disconnect";
                wifi_startup_.changed(now_ms() + 1, false);
            }
        }
    } else if (write.key == "network.test") {
        if (as_bool(write.value)) {
            if (online_)
                online_->request_public_ip();
            else
                rejected.push_back({write.key, "internet_test_unavailable"});
        }
    } else if (write.key == "storage.recheck") {
        // Command key ("Recheck all screens", shared/device-v1/responsive/storage.yaml), never stored: forget the
        // checked screens and hash every source now, for files copied with preserved timestamps.
        if (as_bool(write.value)) {
            const auto status = recheck_all_screens();
            if (!status.ok())
                rejected.push_back({write.key, status.code});
        }
    } else if (write.key.compare(0, 5, "wifi.") == 0 && !wifi_preferences_writable_) {
        rejected.push_back({write.key, "wifi_record_unavailable"});
    } else {
        bool changed = false;
        const bool wifi_setting = write.key.compare(0, 5, "wifi.") == 0;
        const auto status = wifi_setting ? host_settings_.set_panel_wifi(write.key, write.value, changed)
                                         : host_settings_.set(write.key, write.value, changed);
        if (!status.ok()) {
            ESP_LOGW("sc_settings", "setting_rejected %s: %s", write.key.c_str(), status.code.c_str());
            rejected.push_back({write.key, status.code});
        } else {
            if (wifi_setting) wifi_preferences_dirty_ = true;
            if (changed) {
                // Panel Wi-Fi changes belong to their separate NVS record. Do not
                // rewrite an existing SD config just to change credentials.
                if (!wifi_setting) settings_dirty_ = true;
                else wifi_preferences_debounce_until_ = now_ms() + wifi_debounce_ms;
                settings_apply(write.key);
            }
        }
    }
    // Always reply with the authoritative object so a rejected optimistic write is reverted.
    if (!publish_root("settings", host_settings_.snapshot(settings_available_), rejected))
        settings_publish_pending_ = true;
}

void Application::persist_wifi_preferences() {
    std::vector<uint8_t> record;
    const auto encoded = encode_wifi_preferences(host_settings_.wifi_preferences(), record);
    if (!encoded.ok()) {
        wifi_preferences_error_ = "Wi-Fi settings invalid";
        wifi_preferences_dirty_ = false;
        settings_publish_pending_ = true;
        return;
    }
    wifi_preferences_dirty_ = false;
    wifi_save_ = SaveState::queued;
    const auto request = key();
    auto op = std::make_shared<Operation>(OperationId{request.session_id, request.request_id}, now_ms() + 30000);
    const auto failed = [this] { wifi_save_ = SaveState::retry; };
    if (!storage_work(op, [this, record = std::move(record), failed] {
            const auto status = settings_.write(wifi_record_key, record, true);
            if (!status.ok()) { failed(); return; }
            wifi_save_ = SaveState::saved;
        }, failed)) {
        wifi_save_ = SaveState::idle;
        wifi_preferences_dirty_ = true;
    }
}

void Application::persist_settings() {
    settings_dirty_ = false;
    card_save_ = SaveState::queued;
    const auto request = key();
    auto op = std::make_shared<Operation>(OperationId{request.session_id, request.request_id}, now_ms() + 30000);
    if (!storage_work(op, [this] {
            auto status = files_ ? card_settings_.save(*files_, host_settings_.serialize())
                                 : Status::failure("storage_unavailable", "No content storage");
            if (!status.ok()) {
                ESP_LOGW("sc_settings", "config.yaml write failed: %s", status.code.c_str());
                card_save_ = CardSettings::retryable(status) ? SaveState::retry : SaveState::rejected;
                return;
            }
            card_save_ = SaveState::saved;
        }, [this] { card_save_ = SaveState::rejected; })) {
        card_save_ = SaveState::idle;
        settings_dirty_ = true;
    }
}

void Application::apply_wifi() {
    struct Plan {
        bool enabled, paused, scan;
        std::string ssid, password, hostname;
    } plan{as_bool(host_settings_.get("wifi.enabled")), wifi_paused_, wifi_startup_.pending_scan(), as_text(host_settings_.get("wifi.ssid")),
           as_text(host_settings_.get("wifi.password")), as_text(host_settings_.get("network.hostname"))};
    // Keep the selected name in settings, but leave the station in scan-only
    // mode while a known secured network is waiting for its password.
    if (plan.enabled && !plan.paused && !plan.ssid.empty() && plan.password.empty()) {
        const auto status = network_.status();
        for (const auto &entry : status.networks) {
            if (entry.ssid == plan.ssid && entry.secure) {
                plan.ssid.clear();
                break;
            }
        }
    }
    const auto request = key();
    auto op = std::make_shared<Operation>(OperationId{request.session_id, request.request_id}, now_ms() + 60000);
    const auto attempt = wifi_startup_.submitted();
    const auto done = [this, attempt](WifiStartupRetry::Result result, std::string error) {
        std::lock_guard<std::mutex> lock(wifi_completion_mutex_);
        wifi_completion_ = WifiCompletion{attempt, result, std::move(error)};
    };
    if (!network_worker_.submit(
            op,
            [this, plan, done] {
                network_.set_hostname(plan.hostname);
                const auto status = !plan.enabled ? network_.shutdown() : plan.paused && plan.scan && !network_.radio_started()
                    ? network_.reconfigure("", "") : plan.paused && !network_.radio_started() ? network_.shutdown()
                    : plan.paused ? network_.disconnect() : network_.reconfigure(plan.ssid, plan.password);
                const auto result = WifiStartupRetry::classify(status.ok(), status.code, plan.enabled, plan.paused);
                if (!status.ok() && result != WifiStartupRetry::Result::success)
                    ESP_LOGW("sc_network", "Wi-Fi %s failed: %s", plan.enabled ? "start" : "stop", status.code.c_str());
                done(result, result == WifiStartupRetry::Result::success ? "" : "Wi-Fi operation failed: " + status.code);
            },
            [done] { done(WifiStartupRetry::Result::transient_failure, "Wi-Fi worker failed"); })) {
        wifi_apply_error_ = "Wi-Fi worker unavailable";
        network_publish_pending_ = true;
        wifi_startup_.completed(attempt, WifiStartupRetry::Result::transient_failure, now_ms());
    }
}

void Application::host_services_turn(uint64_t now) {
    if (stopping_ || !services_ready_ || now - last_host_services_ < host_services_period_ms)
        return;
    last_host_services_ = now;
    preference_targets_turn(now);
    gesture_settings_turn(now);
    favorite_settings_turn(now);
    probe_settings_turn(now);
    archive_turn(now);
    if (settings_changed_externally_.exchange(false)) {
        network_.cancel_scan();
        settings_dirty_ = true;
        if (wifi_preferences_writable_) wifi_preferences_dirty_ = true;
        wifi_preferences_debounce_until_ = now + wifi_debounce_ms;
        settings_publish_pending_ = true;
        wifi_startup_.changed(now + wifi_debounce_ms, false);
    }
    // Consume a completed save before admitting the next one. Only the
    // worker transitions a queued item to a final state.
    const auto wifi_result = wifi_save_.load();
    if (wifi_result != SaveState::queued && wifi_result != SaveState::idle) {
        wifi_save_ = SaveState::idle;
        const bool ok = wifi_result == SaveState::saved;
        if (ok != wifi_preferences_error_.empty()) settings_publish_pending_ = true;
        wifi_preferences_error_ = ok ? "" : "Wi-Fi settings could not be saved";
        if (!ok) {
            wifi_preferences_dirty_ = true;
            wifi_preferences_retry_at_ = now + settings_retry_ms;
        }
    }
    if (wifi_preferences_dirty_ && wifi_preferences_writable_ && wifi_save_ == SaveState::idle &&
        now >= wifi_preferences_retry_at_ && now >= wifi_preferences_debounce_until_ && storage_worker_.available())
        persist_wifi_preferences();
    const auto card_result = card_save_.load();
    if (card_result != SaveState::queued && card_result != SaveState::idle) {
        card_save_ = SaveState::idle;
        const bool ok = card_result == SaveState::saved;
        if (ok != settings_available_) settings_publish_pending_ = true;
        settings_available_ = ok;
        if (card_result == SaveState::retry) {
            settings_dirty_ = true;
            settings_retry_at_ = now + settings_retry_ms;
        }
    }
    if (settings_dirty_ && card_save_ == SaveState::idle && now >= settings_retry_at_ && storage_worker_.available())
        persist_settings();
    if (settings_publish_pending_ &&
        publish_root("settings", host_settings_.snapshot(settings_available_)))
        settings_publish_pending_ = false;
    {
        std::optional<WifiCompletion> completion;
        { std::lock_guard<std::mutex> lock(wifi_completion_mutex_); completion.swap(wifi_completion_); }
        if (completion) {
            if (wifi_startup_.current(completion->attempt)) {
                wifi_apply_error_ = std::move(completion->error);
                network_publish_pending_ = true;
            }
            wifi_startup_.completed(completion->attempt, completion->result, now);
        }
    }
    if (wifi_startup_.due(now) && hardware_ready_) {
        apply_wifi();
    }
    if (wifi_startup_.take_scan()) {
        if (as_bool(host_settings_.get("wifi.enabled")) && network_.radio_started())
            network_.scan();
        else {
            wifi_apply_error_ = "Wi-Fi stopped before scan";
            network_publish_pending_ = true;
        }
    }
    network_.tick(now);
    if (network_.take_dirty())
        network_publish_pending_ = true;
    if (online_) {
        online_->tick(now);
        if (online_->take_live_dirty())
            live_publish_pending_ = true;
    }
    if (network_publish_pending_) {
        auto status = network_.status();
        if (!wifi_apply_error_.empty()) status.error = wifi_apply_error_;
        if (publish_root("network", network_root(status))) network_publish_pending_ = false;
    }
    if (live_publish_pending_ && online_ && publish_root("live", live_root(online_->live())))
        live_publish_pending_ = false;
}
} // namespace smoothie_control::platform
