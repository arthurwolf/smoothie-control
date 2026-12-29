// Exercise the real child process boundary without a display or machine.
#include "../plugins/guest_process.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>

namespace {
using namespace smoothie_control;
namespace guest = linux_host::guest;
using Clock = std::chrono::steady_clock;
constexpr U32 session = 17;

// Match the call space used by native/plugins/src/service.cpp. The protocol
// peer must still see calls starting at one on each fresh socket.
RequestKey service_key(U32 sequence) {
    return {session, 0x80000000u + sequence - 1};
}

void require(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

void no_children() {
    siginfo_t status{};
    require(::waitid(P_ALL, 0, &status, WEXITED | WNOHANG | WNOWAIT) == -1 && errno == ECHILD,
            "child left behind");
}

PluginCapabilitySnapshot scene_grants() {
    PluginCapabilitySnapshot grants;
    grants.declared = grants.host = grants.user = grants.machine = {"scene"};
    grants.revision = 1;
    return grants;
}

plugins::EngineLoad load_request(const Bytes& module) {
    return {session, service_key(1), module, plugins::Budgets{}, scene_grants(), false, true};
}

plugins::EngineCall initialize() {
    JsonValue::Object envelope{
        {"abi_version", 1}, {"entry", "main"}, {"payload", JsonValue::Object{}},
        {"delivery_mode", "push"}, {"capabilities", JsonValue::Array{"scene"}},
        {"session_id", double(session)}, {"instance_id", double(session)}};
    return {session, service_key(2), "sc_init", JsonValue(std::move(envelope))};
}

plugins::EngineCall input(const char* kind) {
    JsonValue::Object envelope{
        {"abi_version", 1}, {"request_id", 0}, {"event", "input"}, {"sequence", 1},
        {"payload", JsonValue::Object{{"kind", kind}}}};
    return {session, service_key(3), "sc_on_event", JsonValue(std::move(envelope))};
}

Result<JsonValue> drain(guest::Process& process, U32 call, U32 scene_id = 0) {
    const auto cutoff = Clock::now() + std::chrono::seconds(4);
    bool scene_seen = false;
    while (Clock::now() < cutoff) {
        if (auto event = process.take()) {
            if (auto request = std::get_if<PluginGuestRequest>(&event->data)) {
                require(!scene_seen && scene_id && request->session_id == session &&
                        request->request.request_id == scene_id &&
                        request->request.operation == "scene.present", "unexpected guest request");
                const auto* screen = plugins::field(request->request.payload, "screen");
                require(screen && plugins::text(plugins::field(*screen, "id")) == "hello",
                        "wrong scene");
                scene_seen = true;
                continue;
            }
            auto done = std::get_if<PluginExecutionFinished>(&event->data);
            require(done && done->key == service_key(call), "unexpected call completion");
            require(scene_seen == bool(scene_id) && !process.busy() && !process.take(),
                    "missing scene or duplicate completion");
            return std::move(done->result);
        }
        require(process.busy(), "no completion");
        process.pump();
    }
    throw std::runtime_error("outer deadline");
}

void start(guest::Process& process, const Bytes& module) {
    require(process.load(load_request(module)).ok, "spawn");
    require(!process.call(initialize()).ok, "concurrent call accepted");
    require(drain(process, 1).ok && process.alive(), "load");
    require(!process.call(initialize()).ok, "missing grant accepted");
    process.grants(session, scene_grants());
    require(process.call(initialize()).ok && drain(process, 2, 1).ok, "initialize");
    require(process.alive(), "child lost after initialization");
}

void timeout(const std::string& helper, const Bytes& module) {
    guest::Process process(helper);
    start(process, module);
    const auto begin = Clock::now();
    require(process.call(input("focus_previous")).ok, "hang input");
    const auto result = drain(process, 3);
    const auto elapsed = Clock::now() - begin;
    require(!result.ok && result.error.code == "plugin_timeout", "hang did not time out");
    require(elapsed >= std::chrono::milliseconds(plugins::Budgets{}.deadline_ms) &&
            elapsed < std::chrono::seconds(4), "timeout outside expected bounds");
    require(!process.alive() && !process.call(input("activate")).ok &&
            !process.load(load_request(module)).ok, "retired child reused");
    no_children();
    std::cout << R"({"type":"result","case":"guest-loop","child_reaped":true,"deadline_ms":)"
              << plugins::Budgets{}.deadline_ms << R"(,"elapsed_ms":)"
              << std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count() << "}\n";
}

void recover(const std::string& helper, const Bytes& module) {
    guest::Process process(helper);
    start(process, module);
    require(process.terminate(session + 1) && process.alive(), "foreign termination");
    require(process.call(input("activate")).ok && drain(process, 3, 2).ok, "redraw");
    require(!process.call(input("activate")).ok, "duplicate service call replayed");
    auto revoked = scene_grants();
    revoked.active = false;
    ++revoked.revision;
    process.grants(session, revoked);
    auto next = input("activate");
    next.key = service_key(4);
    require(!process.call(next).ok, "revoked grant accepted");
    process.grants(session, scene_grants());
    require(!process.call(next).ok, "stale grant restored permission");
    revoked.active = true;
    process.grants(session, revoked);
    require(!process.call(next).ok, "grant replay restored permission");
    require(process.call({session, service_key(4), "sc_shutdown", {}}).ok &&
            drain(process, 4).ok, "shutdown");
    require(process.dispose() && process.dispose() && !process.alive(), "dispose");
    no_children();
}

void cancel(const std::string& helper, const Bytes& module) {
    guest::Process process(helper);
    start(process, module);
    require(process.call(input("focus_previous")).ok, "cancel input");
    require(process.terminate(session) && !process.busy() && !process.alive() &&
            !process.take(), "cancel left a pending event");
    no_children();
}

void reject(const std::string& helper, const Bytes& module) {
    guest::Process relative("smoothie-plugin-guest");
    require(!relative.load(load_request(module)).ok, "relative helper path accepted");
    guest::Process embedded(helper + std::string(1, '\0') + "other");
    require(!embedded.load(load_request(module)).ok, "ambiguous helper path accepted");
    guest::Process process(helper);
    auto request = load_request(module);
    request.limits.deadline_ms = 0;
    require(!process.load(request).ok, "unbounded deadline accepted");
    request = load_request(module);
    request.pull = true;
    require(!process.load(request).ok, "pull transport admitted");
    request.pull = false;
    request.bytes.resize(guest::limit + 1);
    require(!process.load(request).ok, "oversized module admitted");
    request = load_request(module);
    request.trusted = false;
    require(!process.load(request).ok, "untrusted module admitted");
    request.trusted = true;
    request.grants.declared.push_back("sound");
    require(!process.load(request).ok, "extra permission admitted");
    no_children();
    request.grants = scene_grants();
    request.bytes.back() ^= 1;
    require(process.load(std::move(request)).ok, "cannot submit tampered module");
    const auto result = drain(process, 1);
    require(!result.ok && result.error.code == "plugin_untrusted", "tamper not rejected");
    no_children();
}

// The standalone test also acts as a disposable protocol peer. The real
// interpreter has no command for an idle exit or a malformed reply.
enum class Scenario : std::uint8_t { idle, wrong_session, wrong_call, unauthorized, skipped_operation };

int short_lived_peer() {
    auto packet = guest::read_message(STDIN_FILENO);
    if (!packet || packet->kind != guest::Kind::load) return 65;
    const auto scenario = Scenario(packet->payload.front());
    if (scenario == Scenario::wrong_session) ++packet->call.session_id;
    if (scenario == Scenario::wrong_call) ++packet->call.request_id;
    if (!guest::write_message(STDIN_FILENO, {guest::Kind::completed, packet->call, 0, {}})) return 65;
    if (scenario != Scenario::unauthorized && scenario != Scenario::skipped_operation) return 0;
    auto init = guest::read_message(STDIN_FILENO);
    if (!init || init->kind != guest::Kind::initialize) return 65;
    const bool skipped = scenario == Scenario::skipped_operation;
    auto encoded = plugins::request_bytes(
        GuestRequest{skipped ? "scene.present" : "sound.play", 0, JsonValue::Object{}}, {});
    if (!encoded.ok) return 65;
    return guest::write_message(STDIN_FILENO, {guest::Kind::request, init->call, skipped ? 2u : 1u,
                                                std::move(encoded.value)}) ? 0 : 65;
}

void peer_case(Scenario scenario, const char* expected_error = nullptr) {
    guest::Process process("/proc/self/exe");
    Bytes marker(8);
    marker.front() = std::uint8_t(scenario);
    require(process.load(load_request(marker)).ok, "short-lived peer");
    auto result = drain(process, 1);
    if (scenario == Scenario::unauthorized || scenario == Scenario::skipped_operation) {
        require(result.ok, "peer load");
        process.grants(session, scene_grants());
        require(process.call(initialize()).ok, "peer init");
        result = drain(process, 2);
    }
    if (expected_error) {
        require(!result.ok && result.error.code == expected_error && !process.alive(), "bad reply admitted");
        no_children();
        return;
    }
    require(result.ok, "short-lived peer completion");
    siginfo_t status{};
    require(::waitid(P_ALL, 0, &status, WEXITED | WNOWAIT) == 0 &&
            status.si_code == CLD_EXITED && status.si_status == 0, "peer exit status");
    require(!process.alive() && process.dispose(), "idle child exit missed");
    no_children();
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1 && ::geteuid() != 0) return short_lived_peer();
    if (argc != 3 || ::geteuid() == 0) return 64;
    try {
        std::ifstream file(argv[2], std::ios::binary);
        const Bytes module{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        require(!file.bad() && module.size() >= 8 && module.size() <= guest::limit, "module size");
        reject(argv[1], module);
        peer_case(Scenario::idle);
        peer_case(Scenario::wrong_call, "plugin_channel_failed");
        peer_case(Scenario::wrong_session, "plugin_channel_failed");
        peer_case(Scenario::skipped_operation, "plugin_unexpected_message");
        peer_case(Scenario::unauthorized, "permission_denied");
        timeout(argv[1], module);
        recover(argv[1], module);
        cancel(argv[1], module);
        recover(argv[1], module);
        std::cout << R"({"type":"summary","suite":"pi-guest-process","result":"passed"})" << '\n';
        return 0;
    } catch (const std::runtime_error& error) {
        std::cerr << R"({"type":"error","suite":"pi-guest-process","failure":")"
                  << error.what() << "\"}\n";
        return 1;
    }
}
