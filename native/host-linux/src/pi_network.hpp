#pragma once

#include <smoothie_control/core.hpp>
#include <future>

namespace smoothie_control::linux_host {
class PiNetwork {
public:
    bool start(std::string operation, JsonValue::Object parameters = {});
    bool poll();
    JsonValue snapshot() const;

private:
    struct Command { std::string operation; JsonValue::Object parameters; };
    std::string operation_;
    std::future<JsonValue::Object> request_;
    std::optional<Command> queued_;
    JsonValue::Object status_, networks_;
    std::string error_, status_error_, scan_error_, ethernet_error_, login_error_;
};
}
