// End-to-end: PortableMachineService -> Linux SerialTransport -> pseudo-terminal acting as a Smoothieboard header UART.
// Proves the one-line-in-flight rule: the fake board fails if it ever sees a second line before it answered the first.
#include "../src/machine_worker.hpp"
#include <algorithm>
#include <atomic>
#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#include <cstdio>
#include <fcntl.h>
#include <set>
#include <thread>
#include <unistd.h>
using namespace smoothie_control; using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "FAIL %s:%d %s\n", __func__, __LINE__, #c); std::_Exit(1); } } while (0)
struct FakeBoard { // the "Smoothieboard": answers each line, records what it saw
    int master; std::atomic<bool> stop{false}; std::vector<std::string> lines; std::atomic<int> pipelined{0}; std::thread th;
    std::atomic<bool> hold_reply{false};
    std::atomic<bool> changed_build{false};
    std::atomic<bool> idle{true};
    std::atomic<unsigned> received{0};
    explicit FakeBoard(int m, bool transfer_fixture = false, bool v2_greeting = false) : master(m) { th = std::thread([this, transfer_fixture, v2_greeting] { std::string buf; char b[256]; bool greeted = false;
        while (!stop) { ssize_t n = ::read(master, b, sizeof b); if (n <= 0) { usleep(2000); continue; } buf.append(b, size_t(n));
            auto nl = buf.find('\n'); if (nl == std::string::npos) continue;
            if (buf.find('\n', nl + 1) != std::string::npos) ++pipelined; // second line arrived before our ok
            std::string line = buf.substr(0, nl); buf.erase(0, nl + 1); lines.push_back(line);
            ++received;
            while (hold_reply && !stop) usleep(2000);
            if (stop) break;
            if (v2_greeting && !greeted) { const std::string welcome = "Welcome to Smoothie\nok\n"; if (::write(master, welcome.data(), welcome.size()) < 0) break; greeted = true; }
            std::string reply = "ok\n";
            if (line == "M115") {
                const auto name = transfer_fixture || v2_greeting ? "Smoothieware2" : "Smoothieware";
                reply = std::string("FIRMWARE_NAME:") + name + ", FIRMWARE_VERSION:" +
                        (changed_build ? "replaced" : "replay") + ", PROTOCOL_VERSION:1.0\nok\n";
            }
            if (line == "M112") reply = "ok Emergency Stop Requested - reset or M999 required to exit HALT state\n";
            if (line == "M105") reply = "ok T:21.5 /0 @0\n";
            if (line == "M27") reply = "SD printing byte 20/100\nok\n";
            if (line == "M27" && transfer_fixture) reply = "Not currently playing\nok\n";
            if (line == "cat /sd/config.ini -d" && transfer_fixture)
                reply = "you have 5 seconds to initiate the upload command on the host...\n[laser]\nenable = true\n\x1a";
            if (line == "get status" && transfer_fixture) reply = idle ? "Idle|MPos:0,0,0\nok\n" : "Run|MPos:0,0,0\nok\n";
            if (line == "$G") reply = "[GC:G0 G54 G17 G21 G90 G94 M5 M9 T0 F0 S0]\nok\n";
            if (::write(master, reply.data(), reply.size()) < 0) break; } }); }
    void finish() { stop = true; if (th.joinable()) th.join(); }
    ~FakeBoard() { finish(); } };
// Hold the V2 handshake open. Retiring the worker must not wait for the
// controller's response timeout or dispatch identity commands on a new socket.
static void retire_during_handshake() {
    const int listener = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    CHECK(listener >= 0);
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    CHECK(bind(listener, reinterpret_cast<sockaddr*>(&local), sizeof local) == 0);
    CHECK(listen(listener, 2) == 0);
    socklen_t size = sizeof local;
    CHECK(getsockname(listener, reinterpret_cast<sockaddr*>(&local), &size) == 0);
    MachineConfig config;
    config.profile.id = "handshake-retirement";
    config.profile.firmware_generation = MachineProfile::Generation::v2;
    config.profile.transport.kind = TransportConfig::Kind::http;
    config.profile.transport.base_url = "http://127.0.0.1:" + std::to_string(ntohs(local.sin_port));
    config.profile.capabilities["query.firmware_identity"] = true;
    config.limits.read_timeout_ms = 10000;
    auto worker = std::make_unique<MachineWorker>(config);
    pollfd ready{listener, POLLIN, 0};
    CHECK(poll(&ready, 1, 3000) == 1);
    const int peer = accept(listener, nullptr, nullptr);
    CHECK(peer >= 0);
    pollfd incoming{peer, POLLIN, 0};
    std::string handshake;
    char data[1024];
    while (handshake.find("\r\n\r\n") == std::string::npos) {
        CHECK(handshake.size() < 4096 && poll(&incoming, 1, 2000) == 1);
        const auto count = recv(peer, data, sizeof data, 0);
        CHECK(count > 0);
        handshake.append(data, std::size_t(count));
    }
    CHECK(handshake.find("GET /command HTTP/1.1") == 0);
    const auto started = std::chrono::steady_clock::now();
    worker.reset();
    CHECK(std::chrono::steady_clock::now() - started < std::chrono::seconds(2));
    CHECK(poll(&incoming, 1, 500) == 1 && recv(peer, data, sizeof data, 0) == 0);
    CHECK(poll(&ready, 1, 0) == 0);
    close(peer);
    close(listener);
}

int main() {
    retire_during_handshake();
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK); CHECK(master >= 0 && !grantpt(master) && !unlockpt(master)); const std::string slave = ptsname(master);
    MachineConfig cfg; cfg.profile.id = "pty-v1"; cfg.profile.firmware_generation = MachineProfile::Generation::v1;
    cfg.profile.transport.kind = TransportConfig::Kind::serial; cfg.profile.transport.port_id = slave; cfg.profile.transport.baud_rate = 115200;
    for (const char* k : {"query.status", "query.temperature", "console", "stop"}) cfg.profile.capabilities[k] = true;
    cfg.profile.capabilities["protocol.grbl_mode"] = false; cfg.limits.read_timeout_ms = 2000; cfg.limits.write_timeout_ms = 1000; cfg.limits.connect_timeout_ms = 2000;
    cfg.telemetry_policy.stale_after_ms = 100000; cfg.telemetry_policy.poll_interval_ms = 0;
    MachineSession session(1, cfg.limits);
    CHECK(session.start(cfg).ok);
    std::vector<MachineRequestCompleted> done;
    auto sink = [&](MachineEffect effect) {
        if (auto* result = std::get_if<MachineRequestCompleted>(&effect))
            done.push_back(std::move(*result));
    };
    auto pump = [&](int ms) {
        for (int spent = 0; spent < ms; spent += 5) {
            session.poll(sink);
            usleep(5000);
        }
    };
    auto submit = [&](U32 id, MachineIntent intent) {
        Origin origin;
        origin.service = Origin::Service::platform;
        session.submit({1, id}, std::move(intent), origin);
    };
    FakeBoard board(master);
    MachineIntent connect; connect.kind = MachineIntent::Kind::connect; submit(1, connect); pump(300);
    for (U32 id = 2; id < 5; ++id) { MachineIntent c; c.kind = MachineIntent::Kind::query; c.query_kind = id == 4 ? "status" : "temperature"; submit(id, c); }
    MachineIntent jog;
    jog.kind = MachineIntent::Kind::jog;
    jog.axis = "x";
    submit(5, jog);
    pump(1500);
    board.finish();
    CHECK(board.pipelined == 0);                           // never two lines in flight on a UART without flow control
    int completed_ok = 0; for (auto& d : done) if (d.key.request_id >= 2 && d.result.ok) ++completed_ok;
    for (auto& d : done) std::fprintf(stderr, "completion %u ok=%d code=%s msg=%s\n", d.key.request_id, int(d.result.ok), d.result.ok ? "" : d.result.error.code.c_str(), d.result.ok ? "" : d.result.error.message.c_str());
    std::fprintf(stderr, "board saw %zu lines, %zu completions, %d ok\n", board.lines.size(), done.size(), completed_ok);
    for (auto& l : board.lines) std::fprintf(stderr, "line: %s\n", l.c_str());
    CHECK(done.size() == 5 && board.lines.size() == 4 && completed_ok == 2 && board.lines[2] == "$G");
    bool denied_jog = false;
    for (const auto& completion : done) {
        if (completion.key.request_id == 5)
            denied_jog = !completion.result.ok && completion.result.error.code == "permission_denied" &&
                         completion.delivery_state == DeliveryState::not_sent;
    }
    CHECK(denied_jog);
    session.shutdown(sink);
    close(master);

    // A V2 USB welcome precedes the first command response on the same byte stream.
    const int greeting_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(greeting_master >= 0 && !grantpt(greeting_master) && !unlockpt(greeting_master));
    auto greeting_config = cfg;
    greeting_config.profile.firmware_generation = MachineProfile::Generation::v2;
    greeting_config.profile.transport.port_id = ptsname(greeting_master);
    greeting_config.profile.capabilities["query.firmware_identity"] = true;
    greeting_config.profile.capabilities["query.machine_config"] = true;
    greeting_config.profile.capabilities["query.machine_config.manual_idle"] = true;
    greeting_config.profile.capabilities["query.job_progress"] = true;
    MachineSession greeting_session(1, greeting_config.limits);
    CHECK(greeting_session.start(greeting_config).ok);
    FakeBoard greeting_board(greeting_master, true, true);
    done.clear();
    Origin greeting_origin; greeting_origin.service = Origin::Service::platform;
    greeting_session.submit({1, 1}, connect, greeting_origin);
    for (int i = 0; i < 60; ++i) { greeting_session.poll(sink); usleep(5000); }
    MachineIntent identify; identify.kind = MachineIntent::Kind::query; identify.query_kind = "firmware_identity";
    greeting_session.submit({1, 2}, identify, greeting_origin);
    for (int i = 0; i < 100; ++i) { greeting_session.poll(sink); usleep(5000); }
    CHECK(done.size() == 2 && done[1].key.request_id == 2 && done[1].result.ok);
    CHECK(greeting_board.received == 1);
    const auto query = [&](U32 id, const char* kind) {
        MachineIntent intent;
        intent.kind = MachineIntent::Kind::query;
        intent.query_kind = kind;
        const auto previous = done.size();
        greeting_session.submit({1, id}, intent, greeting_origin);
        for (int i = 0; i < 300 && done.size() == previous; ++i) {
            greeting_session.poll(sink);
            usleep(5000);
        }
        CHECK(done.size() == previous + 1 && done.back().key.request_id == id);
        return done.back().result.ok;
    };
    CHECK(!query(3, "machine_config") && done.back().delivery_state == DeliveryState::not_sent);
    CHECK(query(4, "status"));
    CHECK(!query(5, "machine_config") && done.back().delivery_state == DeliveryState::not_sent);
    CHECK(query(6, "job_progress"));
    CHECK(query(7, "machine_config"));
    const auto& discovered = std::get<JsonValue::Object>(done.back().result.value.data);
    CHECK(std::get<bool>(discovered.at("laser").data) && !discovered.count("config_text"));
    greeting_board.idle = false;
    CHECK(query(8, "status"));
    CHECK(!query(9, "machine_config") && done.back().delivery_state == DeliveryState::not_sent);
    greeting_session.shutdown(sink); greeting_board.finish(); close(greeting_master);
    CHECK((greeting_board.lines == std::vector<std::string>{"M115", "$G", "get status", "M27",
        "cat /sd/config.ini -d", "$G", "get status"}));

    const int pause_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(pause_master >= 0 && !grantpt(pause_master) && !unlockpt(pause_master));
    auto pause_config = cfg;
    pause_config.profile.transport.port_id = ptsname(pause_master);
    pause_config.profile.capabilities["query.job_progress"] = true;
    pause_config.profile.capabilities["job.pause"] = true;
    pause_config.profile.capabilities["job.cancel"] = true;
    MachineSession pause_session(1, pause_config.limits);
    CHECK(pause_session.start(pause_config).ok);
    FakeBoard pause_board(pause_master);
    done.clear();
    auto pump_pause = [&](int rounds) {
        for (int i = 0; i < rounds; ++i) {
            pause_session.poll(sink);
            usleep(5000);
        }
    };
    Origin platform;
    platform.service = Origin::Service::platform;
    pause_session.submit({1, 1}, connect, platform);
    pump_pause(40);
    MachineIntent progress;
    progress.kind = MachineIntent::Kind::query;
    progress.query_kind = "job_progress";
    pause_session.submit({1, 2}, progress, platform);
    pump_pause(40);
    Origin control;
    control.screen_instance_id = 42;
    control.node_id = "n29";
    MachineIntent pause;
    pause.kind = MachineIntent::Kind::job_pause;
    pause_session.submit({1, 3}, pause, control);
    CHECK(pause_session.submit_approved_pause({1, 4}, pause, control));
    pump_pause(40);
    CHECK(!pause_session.submit_approved_pause({1, 4}, pause, control));
    CHECK(pause_session.submit_approved_pause({1, 5}, pause, control));
    pause_session.cancel({1, 5});
    pump_pause(40);
    CHECK(done.size() >= 4 && !done[2].result.ok && done[2].result.error.code == "permission_denied");
    CHECK(done[3].key.request_id == 4 && done[3].result.ok);
    // M27 byte progress does not identify a selected controller file.
    MachineIntent cancel_job;
    cancel_job.kind = MachineIntent::Kind::job_cancel;
    cancel_job.path = "/sd/part.nc";
    auto confirmation = control;
    confirmation.node_id = "n10";
    CHECK(!pause_session.submit_approved_cancel({1, 6}, cancel_job, confirmation, 500, [] { return false; }));
    CHECK(pause_session.submit_approved_cancel({1, 6}, cancel_job, confirmation, 500, [] { return true; }));
    pump_pause(40);
    CHECK(done.back().key.request_id == 6 && !done.back().result.ok &&
          done.back().delivery_state == DeliveryState::not_sent);
    pause_session.shutdown(sink);
    pause_board.finish();
    CHECK(std::count(pause_board.lines.begin(), pause_board.lines.end(), "M25") == 1);
    CHECK(std::count(pause_board.lines.begin(), pause_board.lines.end(), "abort") == 0);
    close(pause_master);

    const int stop_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(stop_master >= 0 && !grantpt(stop_master) && !unlockpt(stop_master));
    auto stop_config = cfg;
    stop_config.profile.transport.port_id = ptsname(stop_master);
    stop_config.profile.capabilities["stop"] = true;
    MachineSession stop_session(1, stop_config.limits);
    CHECK(stop_session.start(stop_config).ok);
    FakeBoard stop_board(stop_master);
    done.clear();
    stop_session.submit({1, 1}, connect, platform);
    auto pump_stop = [&](int rounds) {
        for (int i = 0; i < rounds; ++i) { stop_session.poll(sink); usleep(5000); }
    };
    pump_stop(40);
    MachineIntent stop_intent;
    stop_intent.kind = MachineIntent::Kind::stop;
    Origin stop_control;
    stop_control.screen_instance_id = 42;
    stop_control.node_id = "operator_stop";
    stop_session.submit({1, 2}, stop_intent, stop_control);
    CHECK(stop_session.submit_approved_stop({1, 3}, stop_intent, stop_control));
    pump_stop(80);
    CHECK(done.size() >= 3 && !done[1].result.ok && done[1].result.error.code == "permission_denied");
    CHECK(done[2].key.request_id == 3 && done[2].result.ok);
    stop_session.shutdown(sink);
    stop_board.finish();
    CHECK(std::count(stop_board.lines.begin(), stop_board.lines.end(), "M112") == 1);
    close(stop_master);

    const int transfer_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(transfer_master >= 0 && !grantpt(transfer_master) && !unlockpt(transfer_master));
    auto transfer_config = pause_config;
    transfer_config.profile.firmware_generation = MachineProfile::Generation::v2;
    transfer_config.profile.firmware_version = "replay";
    transfer_config.profile.capabilities["query.firmware_identity"] = true;
    transfer_config.profile.transport.port_id = ptsname(transfer_master);
    MachineSession transfer_session(1, transfer_config.limits);
    CHECK(transfer_session.start(transfer_config).ok);
    FakeBoard transfer_board(transfer_master, true);
    transfer_session.submit({1, 1}, connect, platform);
    transfer_session.poll(sink);
    CHECK(transfer_session.probe_transfer_idle({1, 12}, {1, 2}, {1, 3}, 500, [] { return true; }, sink));
    transfer_board.idle = false;
    CHECK(!transfer_session.probe_transfer_idle({1, 14}, {1, 4}, {1, 5}, 500, [] { return true; }, sink));
    CHECK(!transfer_session.probe_transfer_idle({1, 16}, {1, 6}, {1, 7}, 500, [] { return false; }, sink));
    transfer_board.idle = true;
    transfer_board.changed_build = true;
    CHECK(!transfer_session.probe_transfer_idle({1, 18}, {1, 19}, {1, 20}, 500, [] { return true; }, sink));
    transfer_session.shutdown(sink);
    transfer_board.finish();
    CHECK((transfer_board.lines == std::vector<std::string>{"M115", "$G", "get status", "M27", "M115", "$G", "get status", "M27", "M115"}));
    close(transfer_master);

    {
        MachineWorker::Updates queued;
        queued.connection_generation = 2;
        const auto read = Result<JsonValue>::success(JsonValue{"old controller"});
        queued.completions.push_back({7, {{1, 38}, read, DeliveryState::acknowledged}, 1});
        queued.completions.push_back({7, {{1, 39}, read, DeliveryState::acknowledged}, 2});
        queued.completions.push_back({7, {{1, 40}, Result<JsonValue>::success(JsonValue{}),
                                           DeliveryState::acknowledged}});
        queued.completions.push_back({7, {{1, 41}, Result<JsonValue>::failure(sc_error("busy", "Busy")),
                                           DeliveryState::not_sent}, 1});
        queued.retire_stale_observations();
        CHECK(!queued.completions[0].event.result.ok);
        CHECK(queued.completions[0].event.result.error.code == "stale_observation");
        CHECK(queued.completions[0].event.delivery_state == DeliveryState::acknowledged);
        CHECK(queued.completions[1].event.result.ok && queued.completions[2].event.result.ok);
        CHECK(queued.completions[3].event.result.error.code == "busy");
        queued.stopped = true;
        queued.retire_stale_observations();
        CHECK(!queued.completions[1].event.result.ok && queued.completions[2].event.result.ok);
        queued.stopped = false;
        queued.reviewed_selection_path = "/sd/www/demo.gcode";
        queued.selection_result = MachineRequestCompleted{
            {1, 42}, Result<JsonValue>::success(JsonValue{}), DeliveryState::acknowledged, {}};
        queued.retire_program_results();
        CHECK(!queued.reviewed_selection_path);
        CHECK(queued.selection_result && !queued.selection_result->result.ok);
        CHECK(queued.selection_result->result.error.code == "selection_unconfirmed");
        CHECK(queued.selection_result->delivery_state == DeliveryState::acknowledged);

        queued.transfer_result = MachineWorker::TransferCompletion{
            7, 1, {"/sd/www/demo.gcode", {}, true, {}}, std::string(64, 'a'), 32};
        queued.retire_program_results();
        CHECK(!queued.transfer_result->result.verified);
        CHECK(!queued.transfer_result->result.error.empty());
        CHECK(queued.transfer_result->result.remote_path == "/sd/www/demo.gcode");
        queued.transfer_result->result.error = "Readback failed";
        queued.retire_program_results();
        CHECK(queued.transfer_result->result.error == "Readback failed");
    }

    const int worker_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(worker_master >= 0 && !grantpt(worker_master) && !unlockpt(worker_master));
    const int replacement_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(replacement_master >= 0 && !grantpt(replacement_master) && !unlockpt(replacement_master));
    char replay_directory[] = "host-output/serial-replay-XXXXXX";
    CHECK(mkdtemp(replay_directory) != nullptr);
    const std::string port_link = std::string(replay_directory) + "/controller";
    cfg.profile.transport.port_id = port_link;
    cfg.profile.capabilities["query.firmware_identity"] = true;
    for (const auto& endpoint : {std::string("/dev/ptmx"), port_link}) {
        auto refused = cfg;
        refused.profile.transport.port_id = endpoint;
        MachineWorker worker(refused);
        std::string cause;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        while (cause.empty() && std::chrono::steady_clock::now() < deadline) {
            const auto update = worker.take_updates();
            if (update.controller_identity) {
                const auto& identity = std::get<JsonValue::Object>(update.controller_identity->data);
                if (identity.count("error")) {
                    CHECK(std::get<std::string>(identity.at("status").data) == "unavailable");
                    cause = std::get<std::string>(identity.at("error").data);
                }
            }
            if (cause.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(cause == (endpoint == port_link ? "transport_unavailable" : "invalid_transport"));
    }
    for (bool matching : {false, true}) {
        const int pinned_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
        CHECK(pinned_master >= 0 && !grantpt(pinned_master) && !unlockpt(pinned_master));
        FakeBoard peer(pinned_master);
        auto pinned = cfg;
        pinned.profile.transport.port_id = ptsname(pinned_master);
        pinned.profile.firmware_version = matching ? "replay" : "replay-other";
        {
            MachineWorker worker(pinned);
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
            bool reported = false;
            while (!reported && std::chrono::steady_clock::now() < deadline) {
                const auto update = worker.take_updates();
                if (!matching && update.snapshot)
                    CHECK(update.snapshot->connection_state != MachineSnapshot::ConnectionState::connected);
                if (update.controller_identity) {
                    const auto& identity = std::get<JsonValue::Object>(update.controller_identity->data);
                    const auto& status = std::get<std::string>(identity.at("status").data);
                    if (status == "verified" || status == "rejected") {
                        CHECK(status == (matching ? "verified" : "rejected"));
                        if (!matching) CHECK(std::get<std::string>(identity.at("error").data) == "firmware_version_mismatch");
                        reported = true;
                    }
                }
                if (!reported) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            CHECK(reported);
            if (matching) {
                peer.changed_build = true;
                MachineRequestEffect identify_again;
                identify_again.key = {1, 44};
                identify_again.intent.kind = MachineIntent::Kind::query;
                identify_again.intent.query_kind = "firmware_identity";
                CHECK(worker.submit(identify_again, 1));
                bool rejected = false, withdrawn = false, completed = false;
                const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(3);
                while ((!rejected || !withdrawn || !completed) && std::chrono::steady_clock::now() < until) {
                    const auto update = worker.take_updates();
                    if (update.snapshot && update.snapshot->connection_state != MachineSnapshot::ConnectionState::connected)
                        withdrawn = true;
                    if (update.controller_identity) {
                        const auto& identity = std::get<JsonValue::Object>(update.controller_identity->data);
                        if (std::get<std::string>(identity.at("status").data) == "rejected")
                            rejected = std::get<std::string>(identity.at("error").data) == "firmware_version_mismatch";
                    }
                    for (const auto& reply : update.completions) {
                        CHECK(reply.event.key == identify_again.key && !reply.event.result.ok);
                        completed = reply.event.result.error.code == "firmware_version_mismatch";
                    }
                    if (!rejected || !withdrawn || !completed) std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
                CHECK(rejected && withdrawn && completed);
            }
        }
        peer.finish();
        CHECK((peer.lines == std::vector<std::string>(matching ? 2 : 1, "M115")));
        close(pinned_master);
    }
    FakeBoard worker_board(worker_master);
    FakeBoard replacement_board(replacement_master);
    {
        MachineWorker worker(cfg);
        auto timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        bool initially_missing = false;
        while (!initially_missing && std::chrono::steady_clock::now() < timeout) {
            auto updates = worker.take_updates();
            initially_missing = updates.snapshot && updates.snapshot->session_id != 0 &&
                updates.snapshot->connection_state == MachineSnapshot::ConnectionState::disconnected;
            if (!initially_missing) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(initially_missing);
        CHECK(symlink(ptsname(worker_master), port_link.c_str()) == 0);
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(4);
        U32 connected_session = 0;
        while (!connected_session && std::chrono::steady_clock::now() < timeout) {
            auto updates = worker.take_updates();
            if (updates.snapshot &&
                updates.snapshot->connection_state == MachineSnapshot::ConnectionState::connected)
                connected_session = updates.snapshot->session_id;
            if (!connected_session) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(connected_session != 0);

        MachineRequestEffect endpoint_pause{{1, 6}, pause, control, true};
        endpoint_pause.origin.session_id = 1;
        auto discovery = endpoint_pause;
        discovery.intent = {};
        discovery.intent.kind = MachineIntent::Kind::query;
        discovery.intent.query_kind = "machine_config";
        discovery.origin.node_id = "n7";
        CHECK(!worker.submit(discovery, 1));
        discovery.intent.path = "/sd/other";
        CHECK(!worker.submit(discovery, 1, std::chrono::steady_clock::now()));
        discovery.intent.path.clear();
        CHECK(!worker.submit(endpoint_pause, 1));
        CHECK(!worker.submit(endpoint_pause, 1, std::chrono::steady_clock::time_point::min()));
        CHECK(!worker.submit(endpoint_pause, 1, std::chrono::steady_clock::time_point::max()));
        CHECK(worker.submit(endpoint_pause, 1, std::chrono::steady_clock::now()));
        bool endpoint_denied = false;
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(1);
        while (!endpoint_denied && std::chrono::steady_clock::now() < timeout) {
            for (const auto& completion : worker.take_updates().completions) {
                CHECK(completion.event.key == endpoint_pause.key);
                endpoint_denied = !completion.event.result.ok &&
                    completion.event.result.error.code == "permission_denied" &&
                    completion.event.delivery_state == DeliveryState::not_sent;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(endpoint_denied);
        CHECK(worker_board.received == 1);  // firmware identification only

        MachineRequestEffect query;
        query.key = {1, 7};
        query.intent.kind = MachineIntent::Kind::query;
        query.intent.query_kind = "temperature";
        // A recreated screen runtime can reuse the original request key.
        CHECK(worker.submit(query, 1));
        CHECK(worker.submit(query, 2));

        std::set<U32> completed_runtimes;
        bool observed_temperature = false;
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        while ((completed_runtimes.size() != 2 || !observed_temperature) &&
               std::chrono::steady_clock::now() < timeout) {
            auto updates = worker.take_updates();
            if (updates.snapshot && !updates.snapshot->temperatures.empty())
                observed_temperature = true;
            for (const auto& completion : updates.completions) {
                CHECK(completion.event.result.ok && completion.event.key == query.key);
                CHECK(completed_runtimes.insert(completion.screen_runtime).second);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK((completed_runtimes == std::set<U32>{1, 2}));
        CHECK(observed_temperature);

        worker_board.hold_reply = true;
        CHECK(worker.submit(query, 2));
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(1);
        while (worker_board.received < 4 && std::chrono::steady_clock::now() < timeout)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        CHECK(worker_board.received == 4);
        auto queued = query;
        queued.key = {1, 8};
        CHECK(worker.submit(queued, 2));
        worker.retire_runtime(2);
        CHECK(worker.submit(query, 3));

        bool retired_active = false;
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(1);
        while (!retired_active && std::chrono::steady_clock::now() < timeout) {
            for (const auto& completion : worker.take_updates().completions) {
                CHECK(completion.screen_runtime == 2 && !completion.event.result.ok);
                if (completion.event.key == query.key) {
                    CHECK(completion.event.result.error.code == "outcome_unknown");
                    retired_active = true;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(retired_active && worker_board.received == 4);
        worker_board.hold_reply = false;
        bool new_runtime_completed = false;
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (!new_runtime_completed && std::chrono::steady_clock::now() < timeout) {
            for (const auto& completion : worker.take_updates().completions) {
                if (completion.screen_runtime == 3) {
                    CHECK(completion.event.result.ok && completion.event.key == query.key);
                    new_runtime_completed = true;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(new_runtime_completed);

        worker_board.finish();
        CHECK((worker_board.lines == std::vector<std::string>{"M115", "M105", "M105", "M105", "M105"}));
        CHECK(unlink(port_link.c_str()) == 0);
        CHECK(close(worker_master) == 0);
        auto has_display_temperature = [](const MachineSnapshot& snapshot) {
            const auto point = snapshot.temperatures.find("T");
            return point != snapshot.temperatures.end() &&
                   point->second.value.has_value();
        };
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        bool link_lost = false;
        while (!link_lost && std::chrono::steady_clock::now() < timeout) {
            auto updates = worker.take_updates();
            if (updates.snapshot && updates.snapshot->connection_state != MachineSnapshot::ConnectionState::connected) {
                CHECK(!has_display_temperature(*updates.snapshot));
                CHECK(updates.controller_identity);
                const auto& identity = std::get<JsonValue::Object>(updates.controller_identity->data);
                CHECK(std::get<std::string>(identity.at("status").data) == "disconnected");
                link_lost = true;
            }
            if (!link_lost) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(link_lost);
        CHECK(symlink(ptsname(replacement_master), port_link.c_str()) == 0);
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(4);
        bool reconnected = false;
        while (!reconnected && std::chrono::steady_clock::now() < timeout) {
            auto updates = worker.take_updates();
            if (updates.snapshot && updates.snapshot->connection_state == MachineSnapshot::ConnectionState::connected) {
                CHECK(updates.snapshot->session_id != connected_session);
                CHECK(!has_display_temperature(*updates.snapshot));
                reconnected = true;
            }
            if (!reconnected) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(reconnected);

        const auto pre_disconnect = std::chrono::steady_clock::now();
        CHECK(worker.set_connection_enabled(false));
        CHECK(!worker.submit(endpoint_pause, 1, std::chrono::steady_clock::now()));
        const auto retired = worker.take_updates();
        CHECK(!worker.submit(endpoint_pause, 1, pre_disconnect));
        CHECK(!worker.submit(discovery, 1, pre_disconnect));
        CHECK(retired.controller_identity && !retired.status_time);
        const auto& retired_identity = std::get<JsonValue::Object>(retired.controller_identity->data);
        CHECK(std::get<std::string>(retired_identity.at("status").data) == "disconnected");
        CHECK(!retired.snapshot ||
              retired.snapshot->connection_state != MachineSnapshot::ConnectionState::connected);
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        bool manually_disconnected = retired.snapshot &&
            retired.snapshot->connection_state == MachineSnapshot::ConnectionState::disconnected;
        while (!manually_disconnected && std::chrono::steady_clock::now() < timeout) {
            const auto updates = worker.take_updates();
            manually_disconnected = updates.snapshot &&
                updates.snapshot->connection_state == MachineSnapshot::ConnectionState::disconnected;
            if (!manually_disconnected) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(manually_disconnected);
        std::this_thread::sleep_for(std::chrono::milliseconds(1200));
        CHECK(replacement_board.received == 1);

        const auto retry_generation = worker.take_updates().connection_generation;
        CHECK(!worker.retry_connection(retry_generation + 1));
        CHECK(worker.retry_connection(retry_generation));
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        U32 manual_session = 0;
        std::optional<MachineSnapshot> displayed;
        bool manually_reconnected = false;
        while (!manually_reconnected && std::chrono::steady_clock::now() < timeout) {
            const auto updates = worker.take_updates();
            manually_reconnected = updates.snapshot &&
                updates.snapshot->connection_state == MachineSnapshot::ConnectionState::connected;
            if (manually_reconnected) {
                displayed = updates.snapshot;
                manual_session = displayed->session_id;
            }
            if (!manually_reconnected) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(manually_reconnected && manual_session);
        const auto before_switch = worker.take_updates();
        if (before_switch.snapshot) displayed = before_switch.snapshot;
        const auto disconnect = ConnectionReview::capture(false, std::chrono::steady_clock::now(),
                                                          before_switch.connection_generation, displayed);
        CHECK(worker.apply_connection_review(disconnect, displayed));
        CHECK(worker.set_connection_enabled(true));
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(4);
        bool new_session = false;
        while (!new_session && std::chrono::steady_clock::now() < timeout) {
            const auto update = worker.take_updates();
            if (update.snapshot && update.snapshot->connection_state == MachineSnapshot::ConnectionState::connected &&
                update.snapshot->session_id && update.snapshot->session_id != manual_session) {
                CHECK(update.controller_identity);
                const auto& identity = std::get<JsonValue::Object>(update.controller_identity->data);
                CHECK(std::get<std::string>(identity.at("status").data) == "verified");
                new_session = true;
            }
            if (!new_session) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(new_session);
        CHECK(!worker.apply_connection_review(disconnect, {}));
        auto replacement = disconnect;
        replacement.connect = true;
        CHECK(!worker.apply_connection_review(replacement, {}));
        replacement.generation = worker.take_updates().connection_generation;
        CHECK(worker.apply_connection_review(replacement, {}));
        CHECK(!worker.submit(query, 3));
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        bool stopped = false;
        while (!stopped && std::chrono::steady_clock::now() < timeout) {
            stopped = worker.take_updates().stopped;
            if (!stopped) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(stopped && worker.take_updates().stopped);
    }
    replacement_board.finish();
    CHECK((replacement_board.lines == std::vector<std::string>{"M115", "M115", "M115"})); // All reconnects reverify without replay.
    close(replacement_master);
    CHECK(unlink(port_link.c_str()) == 0 && rmdir(replay_directory) == 0);

    // Reserve one bounded queue slot for an operator stop, even when observations are backlogged.
    auto offline_config = cfg;
    offline_config.profile.transport.port_id = "/dev/smoothie-test-not-a-device";
    {
        MachineWorker worker(offline_config);
        MachineRequestEffect observation;
        observation.intent.kind = MachineIntent::Kind::query;
        observation.intent.query_kind = "temperature";
        for (U32 id = 1; id <= 31; ++id) {
            observation.key = {1, id};
            CHECK(worker.submit(observation, 1));
        }
        observation.key = {1, 32};
        CHECK(!worker.submit(observation, 1));
        MachineRequestEffect urgent;
        urgent.key = {1, 33};
        urgent.intent.kind = MachineIntent::Kind::stop;
        urgent.origin.session_id = 1;
        urgent.origin.screen_instance_id = 42;
        urgent.origin.node_id = "operator_stop";
        CHECK(!worker.submit(urgent, 1, std::chrono::steady_clock::now()));
        urgent.direct_activation = true;
        urgent.origin.service = Origin::Service::platform;
        CHECK(!worker.submit(urgent, 1, std::chrono::steady_clock::now()));
        urgent.origin.service = Origin::Service::core;
        urgent.origin.session_id = 2;
        CHECK(!worker.submit(urgent, 1, std::chrono::steady_clock::now()));
        urgent.origin.session_id = 1;
        urgent.intent.path = "unexpected.nc";
        CHECK(!worker.submit(urgent, 1, std::chrono::steady_clock::now()));
        urgent.intent.path.clear();
        CHECK(!worker.submit(urgent, 1, std::chrono::steady_clock::now() - std::chrono::milliseconds(500)));
        CHECK(!worker.submit(urgent, 1, std::chrono::steady_clock::now() + std::chrono::seconds(10)));
        CHECK(worker.submit(urgent, 1, std::chrono::steady_clock::now()));
        urgent.key = {1, 34};
        CHECK(!worker.submit(urgent, 1, std::chrono::steady_clock::now()));
    }
    std::printf("Linux machine replay over pty: %d checks passed\n", checks);
}
