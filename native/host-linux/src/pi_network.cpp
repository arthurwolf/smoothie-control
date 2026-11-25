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

JsonValue::Object network_request(const std::string& operation, const JsonValue::Object& parameters) {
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
}

bool PiNetwork::start(std::string operation, JsonValue::Object parameters) {
    if (request_.valid()) {
        if (operation_ != "status" || operation == "status" || queued_) return false;
        queued_ = Command{std::move(operation), std::move(parameters)};
        return true;
    }
    try {
        request_ = std::async(std::launch::async, network_request, operation, std::move(parameters));
    } catch (const std::system_error&) {
        return false;
    }
    operation_ = std::move(operation);
    return true;
}

bool PiNetwork::poll() {
    if (!request_.valid() || request_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    auto response = request_.get();
    const auto* error = std::get_if<std::string>(&response["error"].data);
    if (operation_ == "scan") {
        scan_error_ = error ? *error : "";
        if (auto* networks = std::get_if<JsonValue::Object>(&response["networks"].data)) networks_ = std::move(*networks);
        else networks_.clear();
    } else if (operation_ == "login-enable" || operation_ == "login-disable") {
        login_error_ = error ? *error : "";
        if (std::holds_alternative<JsonValue::Object>(response["login"].data))
            status_["login"] = std::move(response["login"]);
    } else {
        if (operation_ == "ethernet") ethernet_error_ = error ? *error : "";
        else if (operation_ == "status") status_error_ = error ? *error : "";
        else error_ = error ? *error : "";
        if (auto* status = std::get_if<JsonValue::Object>(&response["status"].data)) status_ = std::move(*status);
    }
    operation_.clear();
    if (queued_) {
        auto next = std::move(*queued_);
        queued_.reset();
        if (!start(std::move(next.operation), std::move(next.parameters))) error_ = "Could not start network operation";
    }
    return true;
}

JsonValue PiNetwork::snapshot() const {
    auto snapshot = status_;
    const auto& active = queued_ ? queued_->operation : operation_;
    snapshot["scanning"] = active == "scan";
    snapshot["networks"] = networks_;
    snapshot["scan_error"] = scan_error_;
    snapshot["error"] = error_.empty() ? status_error_ : error_;
    auto& ethernet = snapshot["ethernet"];
    if (!std::holds_alternative<JsonValue::Object>(ethernet.data)) ethernet = JsonValue::Object{};
    auto& link = std::get<JsonValue::Object>(ethernet.data);
    link["error"] = ethernet_error_;
    link["applying"] = active == "ethernet";
    auto& login = snapshot["login"];
    if (!std::holds_alternative<JsonValue::Object>(login.data)) login = JsonValue::Object{};
    auto& account = std::get<JsonValue::Object>(login.data);
    if (!login_error_.empty()) account["error"] = login_error_;
    account["applying"] = active == "login-enable" || active == "login-disable";
    if (active == "connect") snapshot["state"] = "connecting";
    else if (!error_.empty() || !status_error_.empty()) snapshot["state"] = "failed";
    return snapshot;
}
}
