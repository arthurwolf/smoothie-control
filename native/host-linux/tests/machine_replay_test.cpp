// End-to-end: PortableMachineService -> Linux SerialTransport -> pseudo-terminal acting as a Smoothieboard header UART.
// Proves the one-line-in-flight rule: the fake board fails if it ever sees a second line before it answered the first.
#include "../src/machine_worker.hpp"
#include <algorithm>
#include <atomic>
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
            if (line == "M115") reply = "FIRMWARE_NAME:Smoothieware, FIRMWARE_VERSION:replay, PROTOCOL_VERSION:1.0\nok\n";
            if (line == "M115" && v2_greeting) reply = "FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:replay, PROTOCOL_VERSION:1.0\nok\n";
            if (line == "M105") reply = "ok T:21.5 /0 @0\n";
            if (line == "M27") reply = "SD printing byte 20/100\nok\n";
            if (line == "M27" && transfer_fixture) reply = "Not currently playing\nok\n";
            if (line == "get status" && transfer_fixture) reply = idle ? "Idle|MPos:0,0,0\nok\n" : "Run|MPos:0,0,0\nok\n";
            if (line == "$G") reply = "[GC:G0 G54 G17 G21 G90 G94 M5 M9 T0 F0 S0]\nok\n";
            if (::write(master, reply.data(), reply.size()) < 0) break; } }); }
    void finish() { stop = true; if (th.joinable()) th.join(); }
    ~FakeBoard() { finish(); } };
int main() {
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
    MachineSession greeting_session(1, greeting_config.limits);
    CHECK(greeting_session.start(greeting_config).ok);
    FakeBoard greeting_board(greeting_master, false, true);
    done.clear();
    Origin greeting_origin; greeting_origin.service = Origin::Service::platform;
    greeting_session.submit({1, 1}, connect, greeting_origin);
    for (int i = 0; i < 60; ++i) { greeting_session.poll(sink); usleep(5000); }
    MachineIntent identify; identify.kind = MachineIntent::Kind::query; identify.query_kind = "firmware_identity";
    greeting_session.submit({1, 2}, identify, greeting_origin);
    for (int i = 0; i < 100; ++i) { greeting_session.poll(sink); usleep(5000); }
    CHECK(done.size() == 2 && done[1].key.request_id == 2 && done[1].result.ok);
    CHECK(greeting_board.received == 1);
    greeting_session.shutdown(sink); greeting_board.finish(); close(greeting_master);

    const int pause_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(pause_master >= 0 && !grantpt(pause_master) && !unlockpt(pause_master));
    auto pause_config = cfg;
    pause_config.profile.transport.port_id = ptsname(pause_master);
    pause_config.profile.capabilities["query.job_progress"] = true;
    pause_config.profile.capabilities["job.pause"] = true;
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
    pause_session.shutdown(sink);
    pause_board.finish();
    CHECK(std::count(pause_board.lines.begin(), pause_board.lines.end(), "M25") == 1);
    close(pause_master);

    const int transfer_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(transfer_master >= 0 && !grantpt(transfer_master) && !unlockpt(transfer_master));
    auto transfer_config = pause_config;
    transfer_config.profile.firmware_generation = MachineProfile::Generation::v2;
    transfer_config.profile.transport.port_id = ptsname(transfer_master);
    MachineSession transfer_session(1, transfer_config.limits);
    CHECK(transfer_session.start(transfer_config).ok);
    FakeBoard transfer_board(transfer_master, true);
    transfer_session.submit({1, 1}, connect, platform);
    transfer_session.poll(sink);
    CHECK(transfer_session.probe_transfer_idle({1, 2}, {1, 3}, 500, [] { return true; }, sink));
    transfer_board.idle = false;
    CHECK(!transfer_session.probe_transfer_idle({1, 4}, {1, 5}, 500, [] { return true; }, sink));
    CHECK(!transfer_session.probe_transfer_idle({1, 6}, {1, 7}, 500, [] { return false; }, sink));
    transfer_session.shutdown(sink);
    transfer_board.finish();
    CHECK((transfer_board.lines == std::vector<std::string>{"$G", "get status", "M27", "$G", "get status", "M27"}));
    close(transfer_master);

    const int worker_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(worker_master >= 0 && !grantpt(worker_master) && !unlockpt(worker_master));
    const int replacement_master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    CHECK(replacement_master >= 0 && !grantpt(replacement_master) && !unlockpt(replacement_master));
    char replay_directory[] = "host-output/serial-replay-XXXXXX";
    CHECK(mkdtemp(replay_directory) != nullptr);
    const std::string port_link = std::string(replay_directory) + "/controller";
    cfg.profile.transport.port_id = port_link;
    cfg.profile.capabilities["query.firmware_identity"] = true;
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

        CHECK(worker.set_connection_enabled(false));
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        bool manually_disconnected = false;
        while (!manually_disconnected && std::chrono::steady_clock::now() < timeout) {
            const auto updates = worker.take_updates();
            manually_disconnected = updates.snapshot &&
                updates.snapshot->connection_state == MachineSnapshot::ConnectionState::disconnected;
            if (!manually_disconnected) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(manually_disconnected);
        std::this_thread::sleep_for(std::chrono::milliseconds(1200));
        CHECK(replacement_board.received == 1);

        CHECK(worker.set_connection_enabled(true));
        timeout = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        bool manually_reconnected = false;
        while (!manually_reconnected && std::chrono::steady_clock::now() < timeout) {
            const auto updates = worker.take_updates();
            manually_reconnected = updates.snapshot &&
                updates.snapshot->connection_state == MachineSnapshot::ConnectionState::connected;
            if (!manually_reconnected) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        CHECK(manually_reconnected);
        worker.request_stop();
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
    CHECK((replacement_board.lines == std::vector<std::string>{"M115", "M115"})); // Both reconnects reverify without replay.
    close(replacement_master);
    CHECK(unlink(port_link.c_str()) == 0 && rmdir(replay_directory) == 0);
    std::printf("Linux machine replay over pty: %d checks passed\n", checks);
}
