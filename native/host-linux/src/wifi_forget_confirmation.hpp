#pragma once

#include <smoothie_control/contracts.hpp>
#include <chrono>
#include <optional>
#include <string>

namespace smoothie_control::linux_host {
// A confirmation authorizes one request from the same screen and network only.
class WifiForgetConfirmation {
public:
    using Clock = std::chrono::steady_clock;
    bool active(const std::string& ssid, Clock::time_point now) const {
        return pending_ && pending_->ssid == ssid && pending_->expires > now;
    }
    bool activate(const std::string& ssid, U32 session, U32 screen, Clock::time_point now) {
        if (active(ssid, now) && pending_->session == session && pending_->screen == screen) {
            pending_.reset();
            return true;
        }
        pending_ = Pending{ssid, session, screen, now + std::chrono::seconds(20)};
        return false;
    }
    bool retire() {
        const bool armed = pending_.has_value();
        pending_.reset();
        return armed;
    }
    bool expire(Clock::time_point now) {
        return pending_ && pending_->expires <= now ? retire() : false;
    }
private:
    struct Pending { std::string ssid; U32 session; U32 screen; Clock::time_point expires; };
    std::optional<Pending> pending_;
};
}
