#include "pi_network.hpp"
#include "components.hpp"
#include <cerrno>
#include <csignal>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace smoothie_control::linux_host {
namespace {
std::string quote(const std::string& value) {
    constexpr char hex[] = "0123456789abcdef";
    std::string json = "\"";
    for (const unsigned char ch : value) {
        if (ch < 32) {
            json += "\\u00";
            json += hex[ch >> 4];
            json += hex[ch & 15];
        } else {
            if (ch == '"' || ch == '\\') json += '\\';
            json += static_cast<char>(ch);
        }
    }
    return json + "\"";
}
}

JsonValue::Object network_helper_request(const std::string& operation, const JsonValue::Object& parameters) {
    const JsonValue::Object failure{{"error", "Network helper unavailable"}};
    std::string input = "{\"operation\":" + quote(operation);
    for (const auto& [key, value] : parameters) {
        const auto* string = std::get_if<std::string>(&value.data);
        if (!string) return failure;
        input += "," + quote(key) + ":" + quote(*string);
    }
    input += "}";
    int pair[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, pair) != 0) return failure;
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions) != 0) {
        close(pair[0]); close(pair[1]);
        return failure;
    }
    char timeout[] = "/usr/bin/timeout";
    char duration[] = "75";
    char sudo[] = "/usr/bin/sudo";
    char noninteractive[] = "-n";
    char helper[] = "/usr/libexec/smoothie-pi-network";
    char* arguments[]{timeout, duration, sudo, noninteractive, helper, nullptr};
    pid_t child;
    const int error = posix_spawn_file_actions_adddup2(&actions, pair[1], STDIN_FILENO) ||
        posix_spawn_file_actions_adddup2(&actions, pair[1], STDOUT_FILENO) ||
        posix_spawn(&child, timeout, &actions, nullptr, arguments, environ);
    posix_spawn_file_actions_destroy(&actions);
    close(pair[1]);
    if (error) {
        close(pair[0]);
        return failure;
    }
    std::size_t written = 0;
    while (written < input.size()) {
        const auto count = send(pair[0], input.data() + written, input.size() - written, MSG_NOSIGNAL);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) break;
        written += static_cast<std::size_t>(count);
    }
    shutdown(pair[0], SHUT_WR);
    std::string output;
    char buffer[2048];
    while (output.size() <= 16384) {
        const auto count = read(pair[0], buffer, sizeof(buffer));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) break;
        output.append(buffer, static_cast<std::size_t>(count));
    }
    close(pair[0]);
    int status = 0;
    pid_t result;
    do { result = waitpid(child, &status, 0); } while (result < 0 && errno == EINTR);
    if (result != child || !WIFEXITED(status) || WEXITSTATUS(status) != 0 || output.size() > 16384) return failure;
    auto decoded = detail::parse_json_text(output);
    if (decoded.ok) {
        if (auto* object = std::get_if<JsonValue::Object>(&decoded.value.data)) return std::move(*object);
    }
    return failure;
}

PiNetwork::PiNetwork(Request request) : request_handler_(request ? std::move(request) : Request{network_helper_request}) {}

bool PiNetwork::start(std::string operation, JsonValue::Object parameters) {
    const bool login_change = operation == "login-enable" || operation == "login-disable";
    if (request_.valid()) {
        if (operation_ != "status" || operation == "status" || queued_) return false;
        queued_ = Command{std::move(operation), std::move(parameters)};
        if (queued_->operation == "forget") forget_status_.clear();
        if (login_change) { login_freshness_.clear(); login_refresh_due_ = true; }
        return true;
    }
    try {
        request_ = std::async(std::launch::async, request_handler_, operation, std::move(parameters));
    } catch (const std::system_error&) {
        return false;
    }
    operation_ = std::move(operation);
    if (operation_ == "forget") forget_status_.clear();
    if (login_change) { login_freshness_.clear(); login_refresh_due_ = true; }
    return true;
}

bool PiNetwork::poll() {
    const auto now = NetworkObservationFreshness::Clock::now();
    const bool stale = freshness_.stale(now);
    const bool freshness_changed = stale != observation_stale_;
    observation_stale_ = stale;
    const bool login_stale = login_freshness_.stale(now);
    const bool login_freshness_changed = login_stale != login_observation_stale_;
    login_observation_stale_ = login_stale;
    if (!request_.valid() || request_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return freshness_changed || login_freshness_changed;
    auto response = request_.get();
    auto* error = std::get_if<std::string>(&response["error"].data);
    const auto* ok = std::get_if<bool>(&response["ok"].data);
    if ((error && error->empty()) || (!error && (!ok || !*ok))) {
        response["error"] = "Network helper response was invalid";
        error = std::get_if<std::string>(&response["error"].data);
    }
    if (operation_ == "scan") {
        scan_error_ = error ? *error : "";
        if (auto* networks = std::get_if<JsonValue::Object>(&response["networks"].data)) networks_ = std::move(*networks);
        else networks_.clear();
    } else if (operation_ == "login-enable" || operation_ == "login-disable") {
        login_error_ = error ? *error : "";
        if (auto* login = std::get_if<JsonValue::Object>(&response["login"].data);
            login && std::holds_alternative<bool>((*login)["enabled"].data)) {
            if (const auto* service_error = std::get_if<std::string>(&(*login)["error"].data);
                service_error && !service_error->empty()) login_error_ = *service_error;
        }
        else if (!error) login_error_ = "Login response was incomplete";
    } else if (operation_ == "login-status") {
        login_refresh_due_ = false;
        auto* login = std::get_if<JsonValue::Object>(&response["login"].data);
        if (!error && login && (std::holds_alternative<bool>((*login)["enabled"].data) ||
            std::holds_alternative<std::string>((*login)["account_error"].data)) &&
            !std::holds_alternative<std::string>((*login)["error"].data)) {
            status_["login"] = std::move(response["login"]);
            login_freshness_.observed(now);
            login_status_error_.clear();
        } else {
            login_freshness_.clear();
            login_status_error_ = error ? *error : "Login status response was incomplete";
        }
    } else {
        auto& operation_error = operation_ == "ethernet" ? ethernet_error_ :
            operation_ == "status" ? status_error_ : error_;
        operation_error = error ? *error : "";
        if (auto* status = std::get_if<JsonValue::Object>(&response["status"].data); status && !error) {
            const auto state = status->find("state");
            const auto* name = state == status->end() ? nullptr : std::get_if<std::string>(&state->second.data);
            if (name && (*name == "connected" || *name == "disconnected" ||
                         *name == "unavailable" || *name == "off")) {
                status_ = std::move(*status);
                freshness_.observed(now);
                observation_stale_ = false;
                auto* login = std::get_if<JsonValue::Object>(&status_["login"].data);
                if (!login_refresh_due_ && login && (std::holds_alternative<bool>((*login)["enabled"].data) ||
                    std::holds_alternative<std::string>((*login)["account_error"].data)) &&
                    !std::holds_alternative<std::string>((*login)["error"].data)) {
                    login_freshness_.observed(now);
                    login_status_error_.clear();
                } else if (!login_refresh_due_) {
                    login_freshness_.clear();
                    login_refresh_due_ = true;
                }
            } else operation_error = "Network status response was incomplete";
        } else if (!error) {
            operation_error = "Network status response was incomplete";
        }
    }
    if (operation_ == "forget") forget_result_ = error_.empty();
    if (operation_ == "status" && !status_error_.empty()) login_refresh_due_ = true;
    operation_.clear();
    if (queued_) {
        auto next = std::move(*queued_);
        queued_.reset();
        const bool forget = next.operation == "forget";
        if (!start(std::move(next.operation), std::move(next.parameters))) {
            error_ = "Could not start network operation";
            if (forget) forget_result_ = false;
        }
    } else if (login_refresh_due_ && !start("login-status")) {
        login_status_error_ = "Could not start login status check";
    }
    return true;
}

std::optional<bool> PiNetwork::take_forget_result() {
    auto result = forget_result_;
    forget_result_.reset();
    return result;
}

void PiNetwork::set_forget_status(std::string status) {
    forget_status_ = std::move(status);
}

JsonValue PiNetwork::snapshot() const {
    auto snapshot = status_;
    snapshot["observation_stale"] = observation_stale_;
    const auto& active = queued_ ? queued_->operation : operation_;
    snapshot["scanning"] = active == "scan";
    snapshot["radio_applying"] = active == "radio-on" || active == "radio-off";
    snapshot["forget_applying"] = active == "forget";
    snapshot["forget_status"] = forget_status_;
    snapshot["networks"] = networks_;
    snapshot["scan_error"] = scan_error_;
    snapshot["error"] = !error_.empty() ? error_ : !status_error_.empty() ? status_error_ :
        observation_stale_ ? "Network status has not been verified recently" : "";
    auto& ethernet = snapshot["ethernet"];
    if (!std::holds_alternative<JsonValue::Object>(ethernet.data)) ethernet = JsonValue::Object{};
    auto& link = std::get<JsonValue::Object>(ethernet.data);
    const auto* link_state = std::get_if<std::string>(&link["state"].data);
    const bool link_stale = observation_stale_ || !link_state ||
        (*link_state != "connected" && *link_state != "disconnected" && *link_state != "unavailable");
    link["observation_stale"] = link_stale;
    if (link_stale) {
        link["state"] = "unknown";
        link["ip"] = "";
    }
    if (observation_stale_) {
        snapshot["internet"] = "unknown";
    }
    link["error"] = !ethernet_error_.empty() ? ethernet_error_ :
        link_stale ? "Ethernet status has not been verified recently" : "";
    link["applying"] = active == "ethernet";
    auto& login = snapshot["login"];
    if (!std::holds_alternative<JsonValue::Object>(login.data)) login = JsonValue::Object{};
    auto& account = std::get<JsonValue::Object>(login.data);
    account["observation_stale"] = login_freshness_.stale(NetworkObservationFreshness::Clock::now()) ||
        !std::holds_alternative<bool>(account["enabled"].data);
    account["ssh_observation_stale"] = login_freshness_.stale(NetworkObservationFreshness::Clock::now()) ||
        !std::holds_alternative<std::string>(account["ssh_state"].data);
    if (!login_error_.empty()) account["error"] = login_error_;
    else if (!login_status_error_.empty()) account["error"] = login_status_error_;
    else if (const auto* account_error = std::get_if<std::string>(&account["account_error"].data)) account["error"] = *account_error;
    account["applying"] = active == "login-enable" || active == "login-disable";
    if (active == "connect") snapshot["state"] = "connecting";
    else if (!error_.empty() || !status_error_.empty()) snapshot["state"] = "failed";
    else if (observation_stale_) snapshot["state"] = "unknown";
    return snapshot;
}
}
