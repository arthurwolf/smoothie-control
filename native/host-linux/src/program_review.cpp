#include "program_review.hpp"
#include "components.hpp"

#include <cerrno>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace smoothie_control::linux_host {
namespace {
JsonValue::Object run_panel_command(std::vector<std::string> command, JsonValue::Object failure, std::string duration) {
    using Object = JsonValue::Object;
    std::vector<std::string> timeout_args{"/usr/bin/timeout", "--kill-after=1", std::move(duration)};
    std::vector<char*> arguments;
    for (auto& arg : timeout_args) arguments.push_back(arg.data());
    for (auto& arg : command) arguments.push_back(arg.data());
    arguments.push_back(nullptr);
    int output_pipe[2];
    if (pipe2(output_pipe, O_CLOEXEC) != 0) return failure;

    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions) != 0) {
        close(output_pipe[0]);
        close(output_pipe[1]);
        return failure;
    }
    pid_t child;
    const int spawn_error = posix_spawn_file_actions_adddup2(&actions, output_pipe[1], STDOUT_FILENO) ||
        posix_spawn(&child, arguments.front(), &actions, nullptr, arguments.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    close(output_pipe[1]);
    if (spawn_error) {
        close(output_pipe[0]);
        return failure;
    }

    constexpr std::size_t max_output = 65536;
    std::string output;
    char buffer[1024];
    while (output.size() <= max_output) {
        const auto count = read(output_pipe[0], buffer, sizeof(buffer));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) break;
        output.append(buffer, static_cast<std::size_t>(count));
    }
    close(output_pipe[0]);
    int status = 0;
    pid_t waited;
    do { waited = waitpid(child, &status, 0); } while (waited < 0 && errno == EINTR);
    if (waited != child || !WIFEXITED(status) || WEXITSTATUS(status) > 1 || output.size() > max_output)
        return failure;
    auto decoded = detail::parse_json_text(output);
    if (!decoded.ok) return failure;
    auto* data = std::get_if<Object>(&decoded.value.data);
    if (!data) return failure;
    if (const auto filename = failure.find("filename"); filename != failure.end())
        data->insert_or_assign("filename", filename->second);
    return std::move(*data);
}
}

bool PanelCommand::review(const std::string& library, const std::string& filename) {
    return start({"/usr/bin/smoothie-review-program", "--library", library, "--", filename},
                 {{"filename", filename}, {"type", "error"}, {"message", "Program review unavailable"}}, "30");
}

bool PanelCommand::scan_media() {
    return start({"/usr/bin/smoothie-import-program", "--list-mounted"},
                 {{"type", "error"}, {"message", "Mounted programs unavailable"}}, "30");
}

bool PanelCommand::import_media(const std::string& selection) {
    return start({"/usr/bin/smoothie-import-program", "--import-mounted-selection=" + selection},
                 {{"type", "error"}, {"message", "Import result unavailable. Check the library before retrying."}},
                 "120");
}

bool PanelCommand::diagnostics() {
    return start({"/usr/libexec/smoothie-diagnostics-page"},
                 {{"status", "Diagnostics unavailable. Try Refresh again."}}, "15");
}

bool PanelCommand::startup(std::string_view action) {
    JsonValue::Object failure{{"error", "Startup setting unconfirmed. Check again."}};
    if (action == "pi_startup.poweroff")
        return start({"/usr/bin/sudo", "-n", "/usr/libexec/smoothie-panel-poweroff"},
                     {{"error", "Shutdown unconfirmed. Keep power connected."}}, "10");
    if (action == "pi_startup.exit")
        return start({"/usr/bin/smoothie-exit-to-desktop"},
                     {{"error", "Desktop switch unconfirmed. Check the display."}}, "10");
    const char* mode = action == "pi_startup.check" ? "--status" :
                       action == "pi_startup.desktop" ? "desktop" :
                       action == "pi_startup.panel" ? "smoothie-control" : nullptr;
    return mode && start({"/usr/bin/smoothie-boot-default", mode}, std::move(failure), "10");
}

bool PanelCommand::start(std::vector<std::string> command, JsonValue::Object failure, std::string duration) {
    if (request_.valid()) return false;
    try {
        request_ = std::async(std::launch::async, run_panel_command, std::move(command),
                              std::move(failure), std::move(duration));
    } catch (const std::system_error&) {
        return false;
    }
    return true;
}

std::optional<JsonValue::Object> PanelCommand::take_result() {
    if (!request_.valid() || request_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return std::nullopt;
    return request_.get();
}
}
