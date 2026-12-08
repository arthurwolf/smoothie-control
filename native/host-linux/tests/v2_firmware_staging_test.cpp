// Runs against a disposable Smoothie Server board using its loopback HTTP port.
#include "../transport/network_transport.hpp"
#include "../transport/smoothieware_v2_staging.hpp"
#include "../src/machine_worker.hpp"

#include <charconv>
#include <chrono>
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
    MachineWorker worker(config, {}, "626f1b82d25d354c2080f7ca681e0855");
    const auto deadline = Clock::now() + std::chrono::seconds(10);
    bool connected = false;
    while (!connected && Clock::now() < deadline) {
        const auto updates = worker.take_updates();
        if (updates.controller_identity) {
            const auto& fields = std::get<JsonValue::Object>(updates.controller_identity->data);
            const auto state = fields.find("status");
            connected = state != fields.end() && std::get<std::string>(state->second.data) == "verified";
        }
        if (!connected) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if (!connected) {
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
    }
    const Bytes program{';', ' ', 'f', 'i', 'x', 't', 'u', 'r', 'e', '\n'};
    const std::string digest = "47f95be048a9014c0067c9edd90db992a551ae7b734c40db4ef1e2ca3f655ebd";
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
    if (!fixture_card.empty()) {
        namespace fs = std::filesystem;
        const auto marker = fixture_card / "sc-installation-id.txt";
        const auto hidden_marker = fixture_card / "sc-installation-id.saved";
        fs::rename(marker, hidden_marker);
        const auto missing_identity = transfer(true);
        fs::rename(hidden_marker, marker);
        if (!missing_identity || missing_identity->verified || !missing_identity->remote_path.empty() ||
            missing_identity->error != "Controller command installation identity could not be verified for staging") {
            std::fprintf(stderr, "Transfer accepted a missing marker after the connection was verified\n");
            return false;
        }
        std::puts(R"({"type":"result","missing_live_marker_prevented_staging":true})");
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
    operator_origin.screen_instance_id = 1;
    operator_origin.node_id = "local_programs_select";
    const auto select = [&](U32 runtime) {
        return worker.submit_selection({digest, program.size(), runtime, operator_origin,
                                        Clock::now(), [] { return true; }});
    };
    const auto await_selection = [&]() -> std::optional<MachineRequestCompleted> {
        const auto expires = Clock::now() + std::chrono::seconds(12);
        while (Clock::now() < expires) {
            auto updates = worker.take_updates();
            if (updates.selection_result) return std::move(updates.selection_result);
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
        const auto rejected = await_selection();
        if (!rejected || rejected->result.ok || rejected->result.error.code != "program_unverified" ||
            rejected->delivery_state != DeliveryState::not_sent || select(7)) {
            std::fprintf(stderr, "Selection did not reject a same-size replacement before sending the open request\n");
            return false;
        }
        std::puts(R"({"type":"result","same_size_replacement_blocked_before_open":true})");
    }
    const auto result = transfer(true); // Disposable simulator only.
    if (!result || !result->verified) {
        std::fprintf(stderr, "Machine worker transfer failed: %s\n", result ? result->error.c_str() : "no result");
        return false;
    }
    if (!verify_file(origin, result->remote_path, &program)) return false;
    const auto binding_current = [] { return true; };
    if (worker.submit_selection({std::string(64, '0'), program.size(), 7, operator_origin,
                                 Clock::now(), binding_current}) ||
        worker.submit_selection({digest, program.size() + 1, 7, operator_origin,
                                 Clock::now(), binding_current})) {
        std::fprintf(stderr, "Selection accepted a review that did not match the verified publication\n");
        return false;
    }
    if (select(6) || !select(7) || select(7)) return false;
    const auto selected = await_selection();
    if (!selected || !selected->result.ok || selected->delivery_state != DeliveryState::acknowledged) {
        std::fprintf(stderr, "Verified selection failed: %s\n",
                     selected ? selected->result.error.message.c_str() : "no result");
        return false;
    }
    if (select(7)) return false;
    std::puts(R"({"type":"result","reviewed_program_selected_once":true})");
    return true;
}

}

int main(int argc, char** argv) {
    if (argc != 2 && argc != 3) {
        std::fprintf(stderr, "Usage: %s LOOPBACK_HTTP_PORT [DISPOSABLE_FIRMWARE_WWW_DIRECTORY]\n", argv[0]);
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
    const auto source = stage_v2_program(origin, source_bytes, [] { return true; });
    if (!source.verified) {
        std::fprintf(stderr, "Source staging failed: %s\n", source.error.c_str());
        return 1;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    const auto destination = stage_v2_program(origin, destination_bytes, [] { return true; });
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
    const auto authorized = [] { return true; };
    const auto revoked = publish_v2_program(origin, source, source_bytes, [] { return false; });
    const auto changed = publish_v2_program(origin, source, destination_bytes, authorized);
    if (publish_v2_program(origin + "/", source, source_bytes, authorized).verified ||
        revoked.verified || revoked.remote_path != source.remote_path ||
        changed.verified || changed.remote_path != source.remote_path ||
        !verify_file(origin, published, nullptr) ||
        !verify_file(origin, source.remote_path, &source_bytes)) {
        std::fprintf(stderr, "Rejected publication changed the staged or destination file\n");
        return 1;
    }
    const auto result = publish_v2_program(origin, source, source_bytes, [] { return true; });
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
    const std::filesystem::path fixture_card = argc == 3 ? argv[2] : "";
    if (!transfer_through_machine_worker(origin, fixture_card)) return 1;
    std::puts(R"({"type":"result","firmware_staging_readback":true,"rename_collision_preserved_both_files":true,"publication_verified":true,"machine_worker_transfer":true})");
    if (!fixture_card.empty()) std::puts(R"({"type":"result","revoked_partial_transfer_left_no_runnable_program":true})");
}
