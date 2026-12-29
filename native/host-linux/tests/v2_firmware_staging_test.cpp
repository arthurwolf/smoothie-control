#include <array>
// Runs against a disposable Smoothie Server board using its loopback HTTP port.
#include "../transport/network_transport.hpp"
#include "../transport/smoothieware_v2_staging.hpp"
#include "../src/machine_worker.hpp"

#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <future>
#include <fstream>
#include <set>
#include <string_view>
#include <thread>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;

namespace {

bool verify_file(const std::string& origin, const std::string& path, const Bytes* expected) {
    TransportLimits limits;
    limits.connect_timeout_ms = limits.read_timeout_ms = limits.write_timeout_ms = 2000;
    limits.max_response_bytes = 4096;
    for (unsigned attempt = 0; attempt < 6; ++attempt) {
        bool answered = false;
        bool matches = false;
        NetworkTransport connection([&](MachineEvent event) {
            if (const auto* response = std::get_if<TransportResponseEvent>(&event.data)) {
                answered = true;
                matches = expected ? response->response.status == 200 && response->response.body == *expected
                                   : response->response.status == 404;
            }
            return true;
        }, limits);
        connection.open({{1, 1}, {TransportConfig::Kind::http, 115200, {}, origin, {}}});
        connection.http({{1, 2}, "GET", path.substr(7), {}, {}});
        if (answered) return matches;
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
    }
    return false;
}

// Simulator only. M24 addresses whichever file is open, so this test
// cannot establish permission to use M24 on a shared controller.
bool finish_comment_fixture(const std::string& port, const std::string& nonce) {
    const Bytes marker(nonce.begin(), nonce.end());
    if (nonce.size() != 48 || nonce.find_first_not_of("0123456789abcdef") != std::string::npos ||
        !verify_file("http://127.0.0.1:" + port, "/sd/www/playback-fixture.txt", &marker)) return false;
    std::string reply;
    bool overflow = false;
    NetworkTransport command([&](MachineEvent event) {
        if (const auto* data = std::get_if<TransportData>(&event.data)) {
            if (reply.size() + data->bytes.size() > 4096) overflow = true;
            else reply.append(data->bytes.begin(), data->bytes.end());
        }
        return true;
    }, TransportLimits{});
    command.open({{1, 1}, {TransportConfig::Kind::websocket, 115200, {}, {},
                          "ws://127.0.0.1:" + port + "/command"}});
    const auto exchange = [&](U32 id, const std::string& line, const std::string& expected) {
        if (!command.is_open()) return false;
        reply.clear();
        command.websocket_send({{1, id}, Bytes(line.begin(), line.end())});
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!overflow && command.is_open() && std::chrono::steady_clock::now() < limit) {
            command.poll();
            if (!overflow && reply == expected) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        std::fprintf(stderr, "Simulator playback step %u received %.180s\n", id, reply.c_str());
        return false;
    };
    if (!exchange(2, "M27\n", "SD printing byte 0/10\nok\n") ||
        !exchange(3, "M24\n", "ok\nDone printing file\n") ||
        !exchange(4, "M27\n", "Not currently playing\nok\n")) return false;
    std::puts(R"({"type":"result","comment_fixture_complete_then_idle":true})");
    return true;
}

enum class RenameResult { unknown, renamed, collision };

RenameResult rename_file(const std::string& port, const std::string& source, const std::string& destination) {
    std::string reply;
    NetworkTransport command([&](MachineEvent event) {
        if (const auto* data = std::get_if<TransportData>(&event.data)) {
            if (reply.size() + data->bytes.size() <= 4096) reply.append(data->bytes.begin(), data->bytes.end());
        }
        return true;
    }, TransportLimits{});
    command.open({{1, 1}, {TransportConfig::Kind::websocket, 115200, {}, {},
                          "ws://127.0.0.1:" + port + "/command"}});
    if (!command.is_open()) return RenameResult::unknown;
    const auto request = "mv " + source + " " + destination + "\n";
    command.websocket_send({{1, 2}, Bytes(request.begin(), request.end())});
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (command.is_open() && std::chrono::steady_clock::now() < deadline) {
        command.poll();
        if (reply.find("Could not rename " + source + " to " + destination + "\n") != std::string::npos) {
            return RenameResult::collision;
        }
        if (reply == "ok\n") return RenameResult::renamed;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return RenameResult::unknown;
}

std::optional<CoreMachineCompleted> discovery_query(MachineWorker& worker, U32 id, const char* kind) {
    using Clock = std::chrono::steady_clock;
    MachineIntent query;
    query.kind = MachineIntent::Kind::query;
    query.query_kind = kind;
    Origin origin;
    origin.service = Origin::Service::core;
    origin.session_id = 1;
    origin.screen_instance_id = 42;
    origin.node_id = "n7";
    const RequestKey key{1, id};
    std::optional<Clock::time_point> activation;
    if (query.query_kind == "machine_config") activation = Clock::now();
    if (!worker.submit({key, query, origin, true}, 7, activation)) return {};
    const auto expires = Clock::now() + std::chrono::seconds(18);
    while (Clock::now() < expires) {
        for (const auto& completion : worker.take_updates().completions)
            if (completion.screen_runtime == 7 && completion.event.key == key) return completion.event;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return {};
}

bool verify_network_discovery(MachineWorker& worker) {
    using Clock = std::chrono::steady_clock;
    const auto premature = discovery_query(worker, 138, "machine_config");
    if (!premature || premature->result.ok || premature->result.error.code != "busy" ||
        premature->delivery_state != DeliveryState::not_sent) return false;
    const auto status = discovery_query(worker, 139, "status");
    const auto playback = discovery_query(worker, 140, "job_progress");
    if (!status || !status->result.ok || status->delivery_state != DeliveryState::acknowledged ||
        !playback || !playback->result.ok || playback->delivery_state != DeliveryState::acknowledged) return false;
    const auto* player = std::get_if<JsonValue::Object>(&playback->result.value.data);
    if (!player || !player->count("state") || !player->count("path") || !player->count("idle_observed_at"))
        return false;
    const auto* state = std::get_if<std::string>(&player->at("state").data);
    const auto* idle = std::get_if<double>(&player->at("idle_observed_at").data);
    if (!state || *state != "unknown" || !std::holds_alternative<std::nullptr_t>(player->at("path").data) ||
        !idle || !std::isfinite(*idle) || *idle <= 0 || std::trunc(*idle) != *idle) {
        std::fputs("Expected acknowledged empty player with explicit idle evidence\n", stderr);
        return false;
    }
    std::puts(R"({"type":"result","empty_player_idle":true,"path":null})");
    const auto start = Clock::now();
    const auto profile = discovery_query(worker, 141, "machine_config");
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
    if (!profile || !profile->result.ok || profile->delivery_state != DeliveryState::acknowledged) {
        std::fprintf(stderr, "Network discovery failed: %s\n", profile ? profile->result.error.code.c_str() : "no response");
        return false;
    }
    const auto* fields = std::get_if<JsonValue::Object>(&profile->result.value.data);
    if (!fields || fields->count("config_text") || !fields->count("status") || !fields->count("source") ||
        std::get<std::string>(fields->at("status").data) != "ready" ||
        std::get<std::string>(fields->at("source").data) != "/sd/config.ini") return false;
    const auto resumed = discovery_query(worker, 142, "status");
    if (!resumed || !resumed->result.ok) return false;
    std::printf(R"({"type":"result","network_discovery_ms":%lld,"status_after_read":true})" "\n",
                static_cast<long long>(elapsed));
    return true;
}

bool transfer_through_machine_worker(const std::string& origin, const std::filesystem::path& fixture_card) {
    MachineConfig config;
    config.profile.id = "firmware-transfer-fixture";
    config.profile.firmware_generation = MachineProfile::Generation::v2;
    config.profile.transport.kind = TransportConfig::Kind::http;
    config.profile.transport.base_url = origin;
    config.profile.capabilities = {{"query.status", true}, {"query.job_progress", true},
                                   {"query.firmware_identity", true}, {"query.installation_identity", true}};
    config.telemetry_policy.poll_interval_ms = 0;
    using Clock = std::chrono::steady_clock;
    if (!fixture_card.empty()) {
        {
            MachineWorker different_installation(config, {}, "726f1b82d25d354c2080f7ca681e0855");
            const auto expires = Clock::now() + std::chrono::seconds(5);
            bool rejected = false;
            while (!rejected && Clock::now() < expires) {
                const auto updates = different_installation.take_updates();
                if (updates.controller_identity) {
                    const auto& fields = std::get<JsonValue::Object>(updates.controller_identity->data);
                    const auto state = fields.find("status");
                    if (state == fields.end()) return false;
                    const auto& status = std::get<std::string>(state->second.data);
                    if (status == "verified") return false;
                    if (status == "rejected") {
                        const auto failure = fields.find("error");
                        rejected = failure != fields.end() &&
                            std::get<std::string>(failure->second.data) == "installation_identity_mismatch";
                        if (!rejected) return false;
                    }
                }
                if (!rejected) std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            if (!rejected || different_installation.submit_transfer(
                {Bytes{'X'}, std::string(64, '0'), 7, Clock::now(), [] { return true; }})) return false;
        }
        std::puts(R"({"type":"result","same_firmware_different_installation_rejected":true})");
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
    }
    const Bytes program{';', ' ', 'f', 'i', 'x', 't', 'u', 'r', 'e', '\n'};
    const std::string digest = "47f95be048a9014c0067c9edd90db992a551ae7b734c40db4ef1e2ca3f655ebd";
    const auto verified_after = [](MachineWorker& worker, std::uint64_t previous, std::string* observed = nullptr) {
        const auto expires = Clock::now() + std::chrono::seconds(12);
        while (Clock::now() < expires) {
            const auto updates = worker.take_updates();
            if (updates.reviewed_selection_path || updates.selection_result || updates.transfer_result ||
                !updates.completions.empty()) return false;
            if (updates.controller_identity) {
                const auto& fields = std::get<JsonValue::Object>(updates.controller_identity->data);
                const auto state = fields.find("status");
                if (state != fields.end() && std::get<std::string>(state->second.data) == "verified") {
                    if (observed) {
                        const auto version = fields.find("firmware_version");
                        if (version == fields.end()) return false;
                        const auto* reported = std::get_if<std::string>(&version->second.data);
                        if (!reported || reported->empty()) return false;
                        *observed = *reported;
                    }
                    const auto binding = fields.find("device_binding");
                    return updates.connection_generation > previous && binding != fields.end() &&
                        std::get<std::string>(binding->second.data) == "installation_marker";
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return false;
    };
    if (!fixture_card.empty()) {
        namespace fs = std::filesystem;
        const auto state = fixture_card.parent_path().parent_path() / "operator-storage";
        const auto prior = state.parent_path() / "detached-storage";
        if (!fs::create_directory(state)) return false;
        {
            MachineWorker guarded(config, {}, "626f1b82d25d354c2080f7ca681e0855", state.string());
            // Learn the disposable simulator build on an independent connection.
            // Production profiles only pin versions explicitly saved by the operator.
            std::string reported;
            if (!verified_after(guarded, 0, &reported)) {
                std::fputs("Storage replacement fixture never verified its initial controller identity\n", stderr);
                return false;
            }
            config.profile.firmware_version = reported;
            const auto replace_storage = [state, prior] {
                if (!fs::exists(prior)) {
                    fs::rename(state, prior);
                    fs::create_directory(state);
                    fs::copy_file(prior / "program-request", state / "program-request");
                }
                return true;
            };
            if (!guarded.submit_transfer({program, digest, 22, Clock::now(), replace_storage})) {
                std::fputs("Storage replacement fixture could not reserve its transfer\n", stderr);
                return false;
            }
            const auto expires = Clock::now() + std::chrono::seconds(8);
            bool refused = false;
            while (Clock::now() < expires) {
                auto updates = guarded.take_updates();
                if (updates.transfer_result) {
                    const auto& result = updates.transfer_result->result;
                    refused = !result.verified && result.remote_path.empty() &&
                        updates.program_recovery == "invalid" && fs::exists(prior / "program-request");
                    if (!refused)
                        std::fprintf(stderr, "Storage replacement: verified=%d path=%s recovery=%s prior=%d error=%s\n",
                            int(result.verified), result.remote_path.c_str(), updates.program_recovery.value_or("absent").c_str(),
                            int(fs::exists(prior / "program-request")), result.error.c_str());
                    break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            if (!refused) {
                if (Clock::now() >= expires)
                    std::fputs("Storage replacement transfer did not settle within 8 seconds\n", stderr);
                return false;
            }
        }
        std::puts(R"({"type":"result","storage_replacement_prevented_upload":true})");
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
    }
    MachineWorker worker(config, {}, "626f1b82d25d354c2080f7ca681e0855");
    if (!verified_after(worker, 0)) {
        std::fprintf(stderr, "Firmware command session failed to verify\n");
        return false;
    }
    if (!fixture_card.empty()) {
        MachineIntent query;
        query.kind = MachineIntent::Kind::query;
        query.query_kind = "installation_identity";
        Origin originator;
        originator.service = Origin::Service::core;
        originator.session_id = 1;
        const RequestKey key{1, 137};
        if (!worker.submit({key, query, originator}, 7)) return false;
        const auto expires = Clock::now() + std::chrono::seconds(5);
        bool verified = false;
        while (!verified && Clock::now() < expires) {
            for (const auto& completion : worker.take_updates().completions) {
                const auto& event = completion.event;
                if (!(event.key == key)) continue;
                if (completion.screen_runtime != 7 || !event.result.ok ||
                    event.delivery_state != DeliveryState::acknowledged) return false;
                const auto* fields = std::get_if<JsonValue::Object>(&event.result.value.data);
                if (!fields) return false;
                const auto field = fields->find("installation_id");
                if (field == fields->end()) return false;
                const auto* value = std::get_if<std::string>(&field->second.data);
                if (!value || *value != "626f1b82d25d354c2080f7ca681e0855") return false;
                verified = true;
            }
            if (!verified) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (!verified) return false;
        std::puts(R"({"type":"result","typed_installation_identity_query":true})");
        if (!verify_network_discovery(worker)) return false;
    }
    const auto await_transfer = [&](U32 runtime) -> std::optional<V2StagingResult> {
        const auto expires = Clock::now() + std::chrono::seconds(10);
        while (Clock::now() < expires) {
            auto updates = worker.take_updates();
            if (updates.transfer_result) {
                if (updates.transfer_result->screen_runtime != runtime) return {};
                return std::move(updates.transfer_result->result);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return {};
    };
    const auto transfer = [&](bool consent) -> std::optional<V2StagingResult> {
        if (!worker.submit_transfer({program, digest, 7, Clock::now(), [consent] { return consent; }})) return {};
        return await_transfer(7);
    };
    const auto invalid_activation_times = [] {
        return std::array<Clock::time_point, 3>{
            Clock::time_point::min(), Clock::time_point::max(), Clock::now() - std::chrono::seconds(2)};
    };
    for (const auto stamp : invalid_activation_times())
        if (worker.submit_transfer({program, digest, 7, stamp, [] { return true; }})) return false;
    auto changed = program;
    changed[2] = 'F';
    if (!worker.submit_transfer({std::move(changed), digest, 6, Clock::now(), [] { return true; }}))
        return false;
    const auto mismatch = await_transfer(6);
    if (!mismatch || mismatch->verified || !mismatch->remote_path.empty() ||
        mismatch->error != "Program bytes do not match the reviewed SHA-256") return false;
    const auto denied = transfer(false);
    if (!denied || denied->verified || !denied->remote_path.empty()) return false;
    std::promise<void> entered;
    std::promise<void> release;
    auto entered_future = entered.get_future();
    auto release_future = release.get_future();
    const auto binding = [&] {
        entered.set_value();
        release_future.wait();
        return true;
    };
    if (!worker.submit_transfer({program, digest, 8, Clock::now(), binding})) return false;
    const bool reserved = entered_future.wait_for(std::chrono::seconds(3)) == std::future_status::ready &&
        !worker.submit_transfer({program, digest, 9, Clock::now(), [] { return true; }});
    worker.retire_runtime(8);
    release.set_value();
    const auto retired = await_transfer(8);
    if (!reserved || !retired || retired->verified || !retired->remote_path.empty()) {
        std::fprintf(stderr, "Retired screen or concurrent transfer escaped the worker reservation\n");
        return false;
    }
    std::promise<void> loss_entered;
    std::promise<void> loss_release;
    auto loss_entered_future = loss_entered.get_future();
    auto loss_release_future = loss_release.get_future();
    const auto loss_binding = [&] {
        loss_entered.set_value();
        loss_release_future.wait();
        return true;
    };
    if (!worker.submit_transfer({program, digest, 14, Clock::now(), loss_binding})) return false;
    const bool loss_pending = loss_entered_future.wait_for(std::chrono::seconds(3)) == std::future_status::ready;
    worker.revoke_operator_requests();
    loss_release.set_value();
    const auto lost_input = await_transfer(14);
    if (!loss_pending || !lost_input || lost_input->verified || !lost_input->remote_path.empty()) {
        std::fprintf(stderr, "Input loss failed to revoke a pending program transfer\n");
        return false;
    }
    std::puts(R"({"type":"result","input_loss_revoked_pending_transfer":true})");
    if (!fixture_card.empty()) {
        namespace fs = std::filesystem;
        const auto marker = fixture_card / "sc-installation-id.txt";
        const auto hidden_marker = fixture_card / "sc-installation-id.saved";
        // A missing installation marker can retire the connection. Require a
        // new handshake before each independent fixture, even on a fast host.
        const auto reconnect_restored_card = [&] {
            if (!worker.set_connection_enabled(false)) return false;
            const auto closed = worker.take_updates();
            if (closed.transfer_result || closed.selection_result || !closed.completions.empty() ||
                !worker.set_connection_enabled(true) || !verified_after(worker, closed.connection_generation)) {
                std::fputs("Restored simulator card failed fresh installation verification\n", stderr);
                return false;
            }
            return true;
        };
        fs::rename(marker, hidden_marker);
        const auto missing_identity = transfer(true);
        fs::rename(hidden_marker, marker);
        if (!missing_identity || missing_identity->verified || !missing_identity->remote_path.empty() ||
            missing_identity->error != "Controller command installation identity could not be verified for staging") {
            std::fprintf(stderr, "Transfer accepted a missing marker after the connection was verified\n");
            return false;
        }
        std::puts(R"({"type":"result","missing_live_marker_prevented_staging":true})");
        if (!reconnect_restored_card()) return false;
        const auto library = fixture_card.parent_path().parent_path().parent_path() / "program-library";
        if (!worker.submit_transfer({MachineWorker::LibraryProgram{library.string(), "linked.nc", program.size()},
                                     digest, 11, Clock::now(), [] { return true; }}))
            return false;
        const auto linked = await_transfer(11);
        if (!linked || linked->verified || !linked->remote_path.empty()) return false;
        if (!worker.submit_transfer({MachineWorker::LibraryProgram{library.string(), "fixture.nc", program.size()},
                                     digest, 12, Clock::now(), [] { return true; }}))
            return false;
        const auto from_library = await_transfer(12);
        if (!from_library || !from_library->verified || !verify_file(origin, from_library->remote_path, &program))
            return false;
        std::set<fs::path> existing;
        for (const auto& entry : fs::directory_iterator(fixture_card)) existing.insert(entry.path());
        const auto hide_marker_after_upload = [&] {
            if (fs::exists(hidden_marker)) return true;
            for (const auto& entry : fs::directory_iterator(fixture_card)) {
                if (!existing.count(entry.path()) && entry.path().extension() == ".part" &&
                    entry.file_size() == program.size()) {
                    fs::rename(marker, hidden_marker);
                    break;
                }
            }
            return true;
        };
        if (!worker.submit_transfer({program, digest, 13, Clock::now(), hide_marker_after_upload}))
            return false;
        const auto changed_identity = await_transfer(13);
        if (!changed_identity) return false;
        if (fs::exists(hidden_marker)) fs::rename(hidden_marker, marker);
        if (changed_identity->verified ||
            changed_identity->remote_path.rfind("/sd/www/", 0) != 0 ||
            changed_identity->error != "Controller command installation identity could not be verified for publication")
            return false;
        const auto staged_path = fixture_card / changed_identity->remote_path.substr(8);
        auto runnable_path = staged_path;
        runnable_path.replace_extension(".gcode");
        if (existing.count(staged_path) || staged_path.extension() != ".part" ||
            fs::exists(runnable_path) || !verify_file(origin, changed_identity->remote_path, &program))
            return false;
        existing.insert(staged_path);
        std::puts(R"({"type":"result","missing_live_marker_prevented_publication":true})");
        if (!reconnect_restored_card()) return false;
        constexpr std::size_t large_size = 2 * 1024 * 1024;
        const auto current_until_bytes_written = [fixture_card, existing] {
            for (const auto& entry : fs::directory_iterator(fixture_card)) {
                if (!existing.count(entry.path()) && entry.path().extension() == ".part" && entry.file_size() > 0)
                    return false;
            }
            return true;
        };
        if (!worker.submit_transfer({Bytes(large_size, ';'),
                                     "9de9e3649dea3af379bd23fb674bed2df111a4ec7cf1f0c10b30d0da80f28252", 10, Clock::now(), current_until_bytes_written}))
            return false;
        const auto interrupted = await_transfer(10);
        if (!interrupted || interrupted->verified || interrupted->remote_path.rfind("/sd/www/", 0) != 0) {
            std::fprintf(stderr, "Expected an unverified partial transfer after revocation\n");
            return false;
        }
        auto partial = fixture_card / interrupted->remote_path.substr(8);
        auto published = partial;
        published.replace_extension(".gcode");
        if (existing.count(partial) || partial.extension() != ".part" || !fs::is_regular_file(partial) ||
            fs::file_size(partial) == 0 || fs::file_size(partial) >= large_size || fs::exists(published)) {
            std::fprintf(stderr, "Interrupted transfer did not leave only a partial staging file\n");
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
    }
    Origin operator_origin;
    operator_origin.service = Origin::Service::core;
    operator_origin.session_id = 1;
    operator_origin.screen_instance_id = 1;
    operator_origin.node_id = "local_programs_select";
    const auto select = [&](U32 runtime) {
        return worker.submit_selection({digest, program.size(), runtime, operator_origin,
                                        Clock::now(), [] { return true; }});
    };
    const auto await_selection = [&](std::optional<std::string> expected_path)
        -> std::optional<MachineRequestCompleted> {
        std::optional<MachineSnapshot> latest;
        const auto expires = Clock::now() + std::chrono::seconds(12);
        while (Clock::now() < expires) {
            auto updates = worker.take_updates();
            if (updates.snapshot) latest = std::move(updates.snapshot);
            if (updates.selection_result) {
                if (expected_path && (!latest || latest->connection_state != MachineSnapshot::ConnectionState::connected ||
                                      latest->job.state != "selected" || latest->job.path != expected_path)) {
                    std::fprintf(stderr, "Selection receipt lacks a matching live controller snapshot\n");
                    return {};
                }
                if (updates.reviewed_selection_path != expected_path) {
                    std::fprintf(stderr, "Job Review path did not match the verified selection\n");
                    return {};
                }
                return std::move(updates.selection_result);
            }
            if (updates.reviewed_selection_path) return {};
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return {};
    };
    if (!fixture_card.empty()) {
        const auto replaced = transfer(true);
        if (!replaced || !replaced->verified || replaced->remote_path.rfind("/sd/www/", 0) != 0)
            return false;
        const auto target = fixture_card / replaced->remote_path.substr(8);
        auto substitute = target;
        substitute.replace_extension(".replacement");
        {
            std::ofstream output(substitute, std::ios::binary);
            output.write(reinterpret_cast<const char*>(program.data()), program.size());
            output.seekp(2);
            output.put('F');
            output.close();
            if (!output) return false;
        }
        std::filesystem::rename(substitute, target);
        if (!select(7)) return false;
        const auto rejected = await_selection(std::nullopt);
        if (!rejected || rejected->result.ok || rejected->result.error.code != "program_unverified" ||
            rejected->delivery_state != DeliveryState::not_sent || select(7)) {
            std::fprintf(stderr, "Selection did not reject a same-size replacement before sending the open request\n");
            return false;
        }
        std::puts(R"({"type":"result","same_size_replacement_blocked_before_open":true})");
    }
    const auto before_loss = transfer(true);
    if (!before_loss || !before_loss->verified) return false;
    worker.revoke_operator_requests();
    if (select(7)) {
        std::fprintf(stderr, "Input loss did not retire the verified publication\n");
        return false;
    }
    if (!fixture_card.empty()) {
        // Leave a verified, unconsumed selection grant live across the identity change.
        const auto unselected = transfer(true);
        if (!unselected || !unselected->verified) return false;
        const auto marker = fixture_card / "sc-installation-id.txt";
        const auto saved = fixture_card / "sc-installation-id.before-discovery";
        std::filesystem::rename(marker, saved);
        {
            std::ofstream replacement(marker);
            replacement << "sc-installation-v1:726f1b82d25d354c2080f7ca681e0855\n";
            if (!replacement) return false;
        }
        const auto generation = worker.take_updates().connection_generation;
        const auto refused = discovery_query(worker, 143, "machine_config");
        std::filesystem::rename(saved, marker);
        if (!refused || refused->result.ok || refused->result.error.code != "installation_identity_unverified" ||
            refused->delivery_state != DeliveryState::not_sent) return false;
        std::puts(R"({"type":"result","changed_marker_blocked_discovery":true})");
        if (!verified_after(worker, generation) || select(7)) return false;
        const auto fresh = discovery_query(worker, 144, "status");
        if (!fresh || !fresh->result.ok || fresh->delivery_state != DeliveryState::acknowledged) return false;
        std::puts(R"({"type":"result","installation_reverified":true,"unconsumed_publication_retired":true})");
    }
    const auto result = transfer(true); // Disposable simulator only.
    if (!result || !result->verified) {
        std::fprintf(stderr, "Machine worker transfer failed: %s\n", result ? result->error.c_str() : "no result");
        return false;
    }
    if (!verify_file(origin, result->remote_path, &program)) return false;
    const auto binding_current = [] { return true; };
    for (const auto stamp : invalid_activation_times())
        if (worker.submit_selection({digest, program.size(), 7, operator_origin, stamp, binding_current}))
            return false;
    for (int conflict = 0; conflict < 4; ++conflict) {
        auto invalid = operator_origin;
        if (conflict == 0) invalid.plugin_id = "plugin";
        if (conflict == 1) invalid.screen_instance_id = 0;
        if (conflict == 2) invalid.session_id = 0;
        if (conflict == 3) invalid.node_id = "local_programs_transfer";
        if (worker.submit_selection({digest, program.size(), 7, invalid, Clock::now(), binding_current}))
            return false;
    }
    if (worker.submit_selection({std::string(64, '0'), program.size(), 7, operator_origin,
                                 Clock::now(), binding_current}) ||
        worker.submit_selection({digest, program.size() + 1, 7, operator_origin,
                                 Clock::now(), binding_current})) {
        std::fprintf(stderr, "Selection accepted a review that did not match the verified publication\n");
        return false;
    }
    if (select(0) || select(6) || !select(7) || select(7)) return false;
    const auto selected = await_selection(result->remote_path);
    if (!selected || !selected->result.ok || selected->delivery_state != DeliveryState::acknowledged) {
        std::fprintf(stderr, "Verified selection failed: %s\n",
                     selected ? selected->result.error.message.c_str() : "no result");
        return false;
    }
    if (select(7)) return false;
    const auto report = discovery_query(worker, 149, "job_progress");
    if (!report || !report->result.ok || report->delivery_state != DeliveryState::acknowledged) {
        std::fputs("No acknowledged playback report after selection\n", stderr);
        return false;
    }
    const auto* player = std::get_if<JsonValue::Object>(&report->result.value.data);
    if (!player || !player->count("state") || !player->count("path") || !player->count("idle_observed_at"))
        return false;
    const auto* state = std::get_if<std::string>(&player->at("state").data);
    const auto* path = std::get_if<std::string>(&player->at("path").data);
    if (!state || *state != "selected" || !path || *path != result->remote_path ||
        !std::holds_alternative<std::nullptr_t>(player->at("idle_observed_at").data)) {
        std::fputs("Open file lost its selection or incorrectly reported idle\n", stderr);
        return false;
    }
    std::puts(R"({"type":"result","selected_player_not_idle":true})");
    if (config.profile.firmware_version) {
        const auto& build = *config.profile.firmware_version;
        // Only a simple simulator build label can enter the disposable YAML fixture.
        if (build.empty() || build.size() > 128 ||
            build.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._+-") != std::string::npos)
            return false;
        std::printf(R"({"type":"result","pinned_build_transfer_and_selection":true,"firmware_version":"%s"})" "\n", build.c_str());
    }
    std::puts(R"({"type":"result","reviewed_program_selected_once":true})");
    return true;
}

}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 4) {
        std::fprintf(stderr, "Usage: %s LOOPBACK_HTTP_PORT [DISPOSABLE_FIRMWARE_WWW_DIRECTORY [SIMULATOR_NONCE]]\n", argv[0]);
        return 2;
    }
    const std::string_view port(argv[1]);
    unsigned number = 0;
    const auto parsed = std::from_chars(port.data(), port.data() + port.size(), number);
    if (parsed.ec != std::errc{} || parsed.ptr != port.data() + port.size() || number < 1024 || number > 65535) {
        std::fprintf(stderr, "Invalid loopback fixture port\n");
        return 2;
    }
    const std::string port_text = std::to_string(number);
    const std::string origin = "http://127.0.0.1:" + port_text;
    const Bytes source_bytes(1027, 'A');
    const Bytes destination_bytes(1027, 'B');
    const auto authorized = [] { return true; };
    const V2WriteChecks checks{authorized, authorized};
    const auto source = stage_v2_program(origin, source_bytes, checks);
    if (!source.verified) {
        std::fprintf(stderr, "Source staging failed: %s\n", source.error.c_str());
        return 1;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    const auto destination = stage_v2_program(origin, destination_bytes, checks);
    if (!destination.verified) {
        std::fprintf(stderr, "Destination staging failed: %s\n", destination.error.c_str());
        return 1;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    if (source.remote_path == destination.remote_path ||
        rename_file(port_text, source.remote_path, destination.remote_path) != RenameResult::collision ||
        !verify_file(origin, source.remote_path, &source_bytes) ||
        !verify_file(origin, destination.remote_path, &destination_bytes)) {
        std::fprintf(stderr, "Rename collision did not preserve both staged files\n");
        return 1;
    }
    const auto published = source.remote_path.substr(0, source.remote_path.size() - 5) + ".gcode";
    const auto expired = publish_v2_program(origin, source, source_bytes, {authorized, [] { return false; }});
    if (expired.verified || expired.remote_path != source.remote_path ||
        expired.error != "Idle confirmation expired before publication") return 1;
    const auto revoked = publish_v2_program(origin, source, source_bytes, {[] { return false; }, authorized});
    const auto changed = publish_v2_program(origin, source, destination_bytes, checks);
    if (publish_v2_program(origin + "/", source, source_bytes, checks).verified ||
        revoked.verified || revoked.remote_path != source.remote_path ||
        changed.verified || changed.remote_path != source.remote_path ||
        !verify_file(origin, published, nullptr) ||
        !verify_file(origin, source.remote_path, &source_bytes)) {
        std::fprintf(stderr, "Rejected publication changed the staged or destination file\n");
        return 1;
    }
    const auto result = publish_v2_program(origin, source, source_bytes, checks);
    if (!result.verified || result.remote_path != published ||
        !verify_file(origin, published, &source_bytes) || !verify_file(origin, source.remote_path, nullptr)) {
        std::fprintf(stderr, "Publication did not move the exact bytes to the new filename: %s\n", result.error.c_str());
        return 1;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    constexpr std::string_view source_sha256 = "78dd2c7b85d5697fb61bfe517618b368923fa35325f4a8c8f6b242ba54c45e2c";
    constexpr std::string_view other_sha256 = "79672627b6501755c8f03badc3207899585e858586d1ddb124df23dfc2afa0c2";
    const auto size = source_bytes.size();
    if (!verify_v2_published_program_digest(origin, published, size, source_sha256, authorized) ||
        verify_v2_published_program_digest(origin, published, size, other_sha256, authorized) ||
        verify_v2_published_program_digest(origin, published, size + 1, source_sha256, authorized) ||
        verify_v2_published_program_digest(origin, source.remote_path, size, source_sha256, authorized) ||
        verify_v2_published_program_digest(origin, published, size, source_sha256, [] { return false; })) {
        std::fprintf(stderr, "Published file reverification failed\n");
        return 1;
    }
    std::puts(R"({"type":"result","published_program_reverification":true})");
    const std::filesystem::path fixture_card = argc >= 3 ? argv[2] : "";
    if (!transfer_through_machine_worker(origin, fixture_card)) return 1;
    if (argc == 4 && !finish_comment_fixture(port_text, argv[3])) return 1;
    std::puts(R"({"type":"result","firmware_staging_readback":true,"rename_collision_preserved_both_files":true,"publication_verified":true,"machine_worker_transfer":true})");
    if (!fixture_card.empty()) std::puts(R"({"type":"result","revoked_partial_transfer_left_no_runnable_program":true})");
}
