#pragma once

#include <smoothie_control/core.hpp>
#include <functional>
#include <future>
#include "network_observation_freshness.hpp"

namespace smoothie_control::linux_host {
// Uses the fixed privileged network helper, never an executable selected by screen content.
JsonValue::Object network_helper_request(const std::string& operation, const JsonValue::Object& parameters);

class PiNetwork {
public:
    using Request = std::function<JsonValue::Object(const std::string&, const JsonValue::Object&)>;
    explicit PiNetwork(Request request = {});
    bool start(std::string operation, JsonValue::Object parameters = {});
    bool poll();
    bool change_pending() const {
        const auto& active = queued_ ? queued_->operation : operation_;
        return !active.empty() && active != "status" && active != "login-status" && active != "scan";
    }
    JsonValue snapshot() const;
    std::optional<bool> take_forget_result();
    void set_forget_status(std::string status);

private:
    struct Command { std::string operation; JsonValue::Object parameters; };
    std::string operation_;
    std::future<JsonValue::Object> request_;
    std::optional<Command> queued_;
    JsonValue::Object status_, networks_;
    std::string error_, status_error_, scan_error_, ethernet_error_, login_error_, login_status_error_;
    std::string forget_status_;
    std::optional<bool> forget_result_;
    NetworkObservationFreshness freshness_;
    NetworkObservationFreshness login_freshness_;
    Request request_handler_;
    bool login_refresh_due_ = false;
    bool observation_stale_ = true;
    bool login_observation_stale_ = true;
};
}
