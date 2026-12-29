#include "pi_hostname.hpp"
#include "pi_network.hpp"
#include <exception>
#include <mutex>
#include <thread>
#include <utility>

namespace smoothie_control::linux_host {
namespace {
std::string unavailable(const std::string& operation) {
    if (operation == "zone-apply") return "Time zone change uncertain. Check again.";
    if (operation == "zone-status") return "Time zone could not be checked.";
    return operation == "hostname-apply" ?
        "Hostname outcome is uncertain; check again." : "Hostname status could not be checked.";
}

PiSystemObservation decode(const std::string& operation, JsonValue::Object response) {
    const auto* ok = std::get_if<bool>(&response["ok"].data);
    const auto* error = std::get_if<std::string>(&response["error"].data);
    if (ok && !*ok && error && !error->empty()) return {false, {}, {}, *error};
    if (ok && *ok) {
        const bool zone = operation.rfind("zone-", 0) == 0;
        const auto* value = std::get_if<JsonValue::Object>(&response[zone ? "zone" : "hostname"].data);
        if (value) {
            const auto active = value->find("active"), saved = value->find("saved");
            if (active != value->end() && saved != value->end()) {
                const auto* active_name = std::get_if<std::string>(&active->second.data);
                const auto* saved_name = std::get_if<std::string>(&saved->second.data);
                if (active_name && !active_name->empty() &&
                    (saved_name || (!zone && std::holds_alternative<std::nullptr_t>(saved->second.data)))) {
                    PiSystemObservation observation{true, *active_name,
                        saved_name ? std::optional<std::string>(*saved_name) : std::nullopt, {}};
                    const auto sync = value->find("synchronized");
                    if (zone && sync != value->end()) {
                        if (const auto* state = std::get_if<bool>(&sync->second.data))
                            observation.synchronized = *state;
                    }
                    return observation;
                }
            }
        }
    }
    return {false, {}, {}, unavailable(operation)};
}
}

struct PiSystemSettingWorker::Shared {
    std::mutex mutex;
    bool busy = false;
    std::optional<PiSystemObservation> result;
};

PiSystemSettingWorker::PiSystemSettingWorker(Request request, Field field)
    : shared_(std::make_shared<Shared>()), request_(request ? std::move(request) : Request{network_helper_request}), field_(field) {}

bool PiSystemSettingWorker::pending() const {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    return shared_->busy || shared_->result.has_value();
}

bool PiSystemSettingWorker::check() { return start(field_ == Field::zone ? "zone-status" : "hostname-status", {}); }
bool PiSystemSettingWorker::apply(std::string value) {
    if (field_ == Field::zone) return start("zone-apply", {{"zone", std::move(value)}});
    return start("hostname-apply", {{"hostname", std::move(value)}});
}

bool PiSystemSettingWorker::start(std::string operation, JsonValue::Object parameters) {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    if (shared_->busy) return false;
    shared_->busy = true;
    shared_->result.reset();
    try {
        std::thread([state = shared_, request = request_, operation = std::move(operation), parameters = std::move(parameters)] {
            PiSystemObservation result;
            try { result = decode(operation, request(operation, parameters)); }
            catch (...) { result.error = unavailable(operation); }
            std::lock_guard<std::mutex> guard(state->mutex);
            state->result = std::move(result);
            state->busy = false;
        }).detach();
    } catch (const std::exception&) {
        shared_->busy = false;
        return false;
    }
    return true;
}

std::optional<PiSystemObservation> PiSystemSettingWorker::take() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    return std::exchange(shared_->result, std::nullopt);
}
}
