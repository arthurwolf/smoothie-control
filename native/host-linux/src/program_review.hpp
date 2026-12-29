#pragma once

#include <smoothie_control/core.hpp>
#include <future>

namespace smoothie_control::linux_host {
class PanelCommand {
public:
    bool review(const std::string& library, const std::string& filename);
    bool scan_media();
    bool import_media(const std::string& selection);
    bool startup(std::string_view action);
    bool diagnostics();
    bool pending() const { return request_.valid(); }
    std::optional<JsonValue::Object> take_result();

private:
    bool start(std::vector<std::string> command, JsonValue::Object failure, std::string duration);
    std::future<JsonValue::Object> request_;
};
}
