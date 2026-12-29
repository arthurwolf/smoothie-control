#pragma once

#include <smoothie_control/core.hpp>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace smoothie_control::linux_host {
struct PiSystemObservation {
    bool available = false;
    std::string active;
    std::optional<std::string> saved;
    std::string error;
    std::optional<bool> synchronized = std::nullopt;
};

class PiSystemSettingWorker {
public:
    using Request = std::function<JsonValue::Object(const std::string&, const JsonValue::Object&)>;
    enum class Field { hostname, zone };
    explicit PiSystemSettingWorker(Request request = {}, Field field = Field::hostname);
    PiSystemSettingWorker(const PiSystemSettingWorker&) = delete;
    PiSystemSettingWorker& operator=(const PiSystemSettingWorker&) = delete;
    bool check();
    bool pending() const;
    bool apply(std::string value);
    std::optional<PiSystemObservation> take();

private:
    struct Shared;
    bool start(std::string operation, JsonValue::Object parameters);
    std::shared_ptr<Shared> shared_;
    Request request_;
    Field field_;
};
}
