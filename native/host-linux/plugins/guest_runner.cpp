// One restricted interpreter per instance. The panel retains the plugin
// service, declaration checks, host capabilities and request correlations.
#include "guest_channel.hpp"
#include "../../plugins/src/internal.hpp"
#include "../../core/src/internal.hpp"
#include <chrono>
#include <csignal>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <climits>

namespace smoothie_control::linux_host::guest {
namespace {
constexpr int channel = STDIN_FILENO;

bool close_inherited_descriptors() {
#ifdef SYS_close_range
    if (!::syscall(SYS_close_range, 3u, UINT_MAX, 0u)) return true;
    if (errno != ENOSYS) return false;
#endif
    // Older Pi kernels can predate close_range even when the build headers
    // declare it. Use the hard limit to cover fds above a lower soft limit.
    rlimit inherited{};
    if (::getrlimit(RLIMIT_NOFILE, &inherited) || inherited.rlim_max > INT_MAX) return false;
    for (int fd = 3; fd < static_cast<int>(inherited.rlim_max); ++fd)
        if (::close(fd) && errno != EBADF) return false;
    return true;
}

bool restrict_guest() {
    if (getuid() == 0 || geteuid() != getuid() || getegid() != getgid() ||
        prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() == 1) return false;
    int type = 0;
    socklen_t length = sizeof(type);
    if (::getsockopt(channel, SOL_SOCKET, SO_TYPE, &type, &length) ||
        type != SOCK_SEQPACKET || !close_inherited_descriptors()) return false;
    // Leave room for interpreter and libc bookkeeping such as stack discovery.
    const rlimit none{0, 0}, memory{128u << 20, 128u << 20}, cpu{10, 10}, descriptors{16, 16};
    return !prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) && !prctl(PR_SET_DUMPABLE, 0) &&
        !setrlimit(RLIMIT_CORE, &none) && !setrlimit(RLIMIT_FSIZE, &none) &&
        !setrlimit(RLIMIT_AS, &memory) && !setrlimit(RLIMIT_CPU, &cpu) &&
        !setrlimit(RLIMIT_NOFILE, &descriptors) && !chdir("/");
}

bool valid_init(const JsonValue& envelope, U32 session) {
    using plugins::field;
    const auto* capabilities = field(envelope, "capabilities");
    const auto* payload = field(envelope, "payload");
    return plugins::number(field(envelope, "instance_id")) == session &&
        plugins::number(field(envelope, "session_id")) == session &&
        plugins::text(field(envelope, "entry")) == "main" &&
        plugins::text(field(envelope, "delivery_mode")) == "push" &&
        capabilities && *capabilities == JsonValue(JsonValue::Array{"scene"}) &&
        payload && *payload == JsonValue(JsonValue::Object{});
}

class Interpreter {
    Bytes arena_{Bytes(8u << 20)};
    std::shared_ptr<plugins::Engine> engine_;
    plugins::Budgets limits_;
    RequestKey current_{};
    bool complete_ = false, failed_ = false;

    void fail(const std::string& code) {
        failed_ = true;
        write_message(channel, {Kind::failed, current_, 0, Bytes(code.begin(), code.end())});
    }

    void reply(PluginEvent event) {
        if (failed_ || complete_) { failed_ = true; return; }
        if (auto* guest = std::get_if<PluginGuestRequest>(&event.data)) {
            if (guest->session_id != current_.session_id || guest->request.operation != "scene.present")
                return fail("permission_denied");
            auto encoded = plugins::request_bytes(guest->request, limits_);
            if (!encoded.ok || !write_message(channel, {Kind::request, current_,
                    guest->request.request_id, std::move(encoded.value)})) failed_ = true;
            return;
        }
        if (const auto* trap = std::get_if<PluginExecutionTrapped>(&event.data)) {
            if (!(trap->key == current_)) return fail("unexpected_guest_event");
            return fail(trap->error.code);
        }
        const auto* done = std::get_if<PluginExecutionFinished>(&event.data);
        if (!done || !(done->key == current_)) return fail("unexpected_guest_event");
        if (!done->result.ok) return fail(done->result.error.code);
        complete_ = write_message(channel, {Kind::completed, current_, 0, {}});
    }

    Result<void> submit(Message message) {
        if (message.kind == Kind::load) {
            if (detail::sha256(message.payload) != reference_digest)
                return Result<void>::failure(sc_error("plugin_untrusted", "Unexpected reference module"));
            PluginCapabilitySnapshot grants;
            grants.declared = grants.host = grants.user = grants.machine = {"scene"};
            grants.revision = 1;
            return engine_->load({current_.session_id, current_, std::move(message.payload), limits_, grants, false, true});
        }
        if (message.kind == Kind::shutdown)
            return engine_->call({current_.session_id, current_, "sc_shutdown", {}});
        auto envelope = plugins::decode_json(message.payload, limits_);
        if (!envelope.ok) return Result<void>::failure(envelope.error);
        if (plugins::number(plugins::field(envelope.value, "abi_version")) != 1 ||
            (message.kind == Kind::initialize && !valid_init(envelope.value, current_.session_id)))
            return Result<void>::failure(sc_error("invalid_envelope", "Unexpected plugin context"));
        return engine_->call({current_.session_id, current_,
            message.kind == Kind::initialize ? "sc_init" : "sc_on_event", std::move(envelope.value)});
    }

public:
    ~Interpreter() { if (engine_) engine_->dispose(); }
    int run() {
        WamrOptions options;
        options.runtime_arena = arena_.data();
        options.runtime_arena_bytes = U32(arena_.size());
        options.allow_cooperative_trusted = true;
        options.now_ms = [] {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        };
        options.enqueue = [this](PluginEvent event) { reply(std::move(event)); };
        auto engine = plugins::make_wamr_engine(options);
        if (!engine.ok) return 70;
        engine_ = std::move(engine.value);
        while (auto message = read_message(channel)) {
            if (!current_.session_id) current_.session_id = message->call.session_id;
            if (message->call.session_id != current_.session_id ||
                message->call.request_id != current_.request_id + 1) return 65;
            const auto kind = message->kind;
            if (current_.request_id == 0 ? kind != Kind::load :
                current_.request_id == 1 ? kind != Kind::initialize :
                kind != Kind::event && kind != Kind::shutdown) return 65;
            current_ = message->call;
            complete_ = false;
            auto queued = submit(std::move(*message));
            if (!queued.ok) { fail(queued.error.code); return 65; }
            engine_->pump();
            if (failed_ || !complete_) return 70;
            if (kind == Kind::shutdown) return 0;
        }
        return 65;
    }
};
} // namespace
} // namespace smoothie_control::linux_host::guest

int main() {
    using namespace smoothie_control::linux_host::guest;
    if (!restrict_guest()) return 77;
    return Interpreter{}.run();
}
