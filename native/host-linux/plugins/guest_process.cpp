#include "guest_process.hpp"
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

namespace smoothie_control::linux_host::guest {
namespace {
Result<void> denied(const char* code) {
    return Result<void>::failure(sc_error(code, "Plugin process unavailable"));
}
}

bool Process::spawn() {
    if (executable_.empty() || executable_.front() != '/' || executable_.find('\0') != std::string::npos)
        return false;
    int ends[2];
    if (::socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, ends)) return false;
    posix_spawn_file_actions_t actions;
    bool started = false;
    if (ends[0] > STDERR_FILENO && !posix_spawn_file_actions_init(&actions)) {
        char* args[] = {const_cast<char*>(executable_.c_str()), nullptr};
        char* environment[] = {nullptr};
        pid_t child = -1;
        started = !posix_spawn_file_actions_adddup2(&actions, ends[1], STDIN_FILENO) &&
            !posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0) &&
            !posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO) &&
            !posix_spawn(&child, args[0], &actions, nullptr, args, environment);
        posix_spawn_file_actions_destroy(&actions);
        if (started) pid_ = child;
    }
    ::close(ends[1]);
    if (started) socket_ = ends[0];
    else ::close(ends[0]);
    return started;
}

void Process::close_child() noexcept {
    if (socket_ >= 0) ::close(socket_);
    socket_ = -1;
    if (pid_ > 0) {
        int status = 0;
        pid_t result;
        do { result = ::waitpid(pid_, &status, WNOHANG); } while (result < 0 && errno == EINTR);
        if (result == 0) {
            ::kill(pid_, SIGKILL);
            while (::waitpid(pid_, &status, 0) < 0 && errno == EINTR) {}
        }
        pid_ = -1;
    }
    call_.reset();
    allowed_ = false;
}

Result<void> Process::send(Message message) {
    if (call_ || message.call.request_id <= last_service_call_ || wire_sequence_ == 0xffffffffu ||
        message.call.session_id != session_) return denied("invalid_identity");
    // The portable service reserves the upper half of the ID space for
    // engine calls. The interpreter has its own one-based sequence.
    const auto service_key = message.call;
    message.call.request_id = wire_sequence_ + 1;
    if (!alive() || !write_message(socket_, message, MSG_DONTWAIT)) {
        close_child();
        return denied("plugin_channel_failed");
    }
    ++wire_sequence_;
    last_service_call_ = service_key.request_id;
    call_ = service_key;
    method_ = message.kind;
    deadline_ = Clock::now() + std::chrono::milliseconds(limits_.deadline_ms);
    return Result<void>::success();
}

Result<void> Process::load(plugins::EngineLoad load) {
    if (disposed_ || session_ || !load.session_id || load.session_id != load.key.session_id ||
        !load.trusted || load.pull || load.grants.declared != std::vector<std::string>{"scene"} ||
        !load.key.request_id || load.bytes.size() < 8 || load.bytes.size() > limit ||
        load.bytes.size() > load.limits.module_bytes || !load.limits.deadline_ms ||
        load.limits.deadline_ms > 30000)
        return denied("plugin_not_admitted");
    if (!spawn()) return denied("plugin_launch_failed");
    session_ = load.session_id;
    limits_ = load.limits;
    return send({Kind::load, load.key, 0, std::move(load.bytes)});
}

void Process::grants(U32 session, const PluginCapabilitySnapshot& value) {
    if (!session || session != session_ || value.revision < grants_revision_ ||
        (value.revision == grants_revision_ && value.active)) return;
    grants_revision_ = value.revision;
    GuestRequest scene{"scene.present", 1, nullptr};
    allowed_ = value.active && plugins::authorize(scene, value).ok;
}

Result<void> Process::call(plugins::EngineCall call) {
    if (disposed_ || socket_ < 0 || call.session_id != session_ || call.key.session_id != session_ || call_)
        return denied("retired_session");
    if (call.method == "sc_shutdown") return send({Kind::shutdown, call.key, 0, {}});
    if (!allowed_ || !call.envelope || (call.method != "sc_init" && call.method != "sc_on_event"))
        return denied("permission_denied");
    auto data = plugins::encode_json(*call.envelope, limits_);
    if (!data.ok) return Result<void>::failure(data.error);
    return send({call.method == "sc_init" ? Kind::initialize : Kind::event, call.key, 0, std::move(data.value)});
}

void Process::fail(std::string code) {
    const auto key = *call_;
    close_child();
    events_.clear();
    events_.push_back({0, PluginExecutionFinished{key, Result<JsonValue>::failure(
        sc_error(std::move(code), "Plugin stopped before completion"))}});
}

bool Process::alive() const noexcept {
    if (disposed_ || socket_ < 0 || pid_ <= 0) return false;
    pollfd input{socket_, POLLIN, 0};
    const int ready = ::poll(&input, 1, 0);
    if (ready < 0) return errno == EINTR;
    // An unsolicited datagram while idle cannot belong to a future call.
    return !ready || (call_ && input.revents == POLLIN);
}

void Process::pump() {
    if (!call_) return;
    const auto remaining = std::chrono::ceil<std::chrono::milliseconds>(deadline_ - Clock::now());
    if (remaining.count() <= 0) return fail("plugin_timeout");
    pollfd input{socket_, POLLIN, 0};
    const int ready = ::poll(&input, 1, int(std::min<std::int64_t>(remaining.count(), 20)));
    if (ready == 0 || (ready < 0 && errno == EINTR)) return;
    if (ready < 0 || !(input.revents & POLLIN)) return fail("plugin_process_lost");
    auto reply = read_message(socket_, MSG_DONTWAIT);
    if (Clock::now() >= deadline_) return fail("plugin_timeout");
    if (!reply || reply->call.session_id != call_->session_id || reply->call.request_id != wire_sequence_)
        return fail("plugin_channel_failed");
    if (reply->kind == Kind::completed) {
        events_.push_back({0, PluginExecutionFinished{*call_, Result<JsonValue>::success(nullptr)}});
        call_.reset();
        return;
    }
    if (reply->kind == Kind::failed) return fail(std::string(reply->payload.begin(), reply->payload.end()));
    if (reply->kind != Kind::request || !allowed_ || events_.size() >= limits_.queue_depth ||
        (method_ != Kind::initialize && method_ != Kind::event) || reply->operation != next_operation_)
        return fail("plugin_unexpected_message");
    auto request = plugins::decode_request(reply->payload, limits_);
    if (!request.ok || request.value.operation != "scene.present") return fail("permission_denied");
    request.value.request_id = next_operation_++;
    events_.push_back({0, PluginGuestRequest{session_, std::move(request.value)}});
}

std::optional<PluginEvent> Process::take() {
    if (events_.empty()) return {};
    auto event = std::move(events_.front());
    events_.pop_front();
    return event;
}

bool Process::terminate(U32 session) {
    if (session == session_) { close_child(); events_.clear(); }
    return true;
}

bool Process::dispose() noexcept {
    disposed_ = true;
    close_child();
    events_.clear();
    return true;
}
} // namespace smoothie_control::linux_host::guest
