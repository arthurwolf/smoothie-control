#include "machine_worker.hpp"
#include "pi_program_record.hpp"
#include "reviewed_program_file.hpp"
#include "../../core/src/internal.hpp"

#include <algorithm>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

namespace smoothie_control::linux_host {
namespace {

bool fresh_program_approval(std::chrono::steady_clock::time_point activation) {
    using namespace std::chrono;
    const auto now = steady_clock::now();
    return activation > steady_clock::time_point{} && activation <= now && now - activation < seconds(2);
}

std::optional<Bytes> read_library_program(const MachineWorker::LibraryProgram& source,
                                          const std::function<bool()>& still_current) {
    constexpr int flags = O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC;
    const int directory = open(source.directory.c_str(), flags | O_DIRECTORY);
    if (directory < 0) return std::nullopt;
    const int file = openat(directory, source.filename.c_str(), flags);
    close(directory);
    if (file < 0) return std::nullopt;

    auto bytes = read_reviewed_program_file(file, source.reviewed_size, still_current);
    close(file);
    return bytes;
}

void hide_expired_values(MachineSnapshot& snapshot) {
    const auto hide = [](Measurement& point) {
        if (point.validity != Measurement::Validity::known) point.value.reset();
    };
    for (auto* fields : {&snapshot.axes, &snapshot.machine_axes, &snapshot.work_axes,
                         &snapshot.outputs, &snapshot.temperatures, &snapshot.targets})
        for (auto& field : *fields) hide(field.second);
    for (auto* point : {&snapshot.job.progress, &snapshot.job.total, &snapshot.job.percent,
                        &snapshot.job.elapsed_s, &snapshot.job.remaining_s, &snapshot.job.layer,
                        &snapshot.job.layer_count, &snapshot.tool, &snapshot.work_offset})
        if (*point) hide(**point);
    if (snapshot.overrides)
        for (auto* point : {&snapshot.overrides->feed, &snapshot.overrides->speed, &snapshot.overrides->flow})
            if (*point) hide(**point);
    if (snapshot.spindle && snapshot.spindle->speed) hide(*snapshot.spindle->speed);
    if (snapshot.laser && snapshot.laser->power) hide(*snapshot.laser->power);
    if (snapshot.power)
        for (auto* point : {&snapshot.power->voltage, &snapshot.power->current})
            if (*point) hide(**point);
    if (snapshot.network && snapshot.network->rssi) hide(*snapshot.network->rssi);
    if (snapshot.fans)
        for (auto& fan : *snapshot.fans) {
            hide(fan.percent);
            if (fan.rpm) hide(*fan.rpm);
        }
}

} // namespace

MachineWorker::MachineWorker(MachineConfig config, std::optional<std::string> expected_usb_serial,
                             std::optional<std::string> expected_installation_id,
                             std::optional<std::string> program_state_directory)
    : program_state_directory_(std::move(program_state_directory)), thread_([this, config = std::move(config), usb_serial = std::move(expected_usb_serial),
               installation_id = std::move(expected_installation_id)]() mutable {
          run(std::move(config), std::move(usb_serial), std::move(installation_id));
      }) {}

MachineWorker::~MachineWorker() {
    request_stop();
    thread_.join();
}

void MachineWorker::request_stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
    }
    ready_.notify_one();
}

bool MachineWorker::submit(MachineRequestEffect request, U32 screen_runtime,
                           std::optional<std::chrono::steady_clock::time_point> activation) {
    // Validate the original request before translating its session and reserving the Stop slot.
    if (!activation && (!core_observation(request.intent.kind) || configuration_read(request.intent))) return false;
    if (activation && (!screen_runtime || !request.direct_activation ||
        !core_control_origin(request.origin) || request.origin.session_id != request.key.session_id ||
        (!approved_pause_intent(request.intent) && !approved_stop_intent(request.intent) &&
         !approved_cancel_intent(request.intent) && !approved_configuration_read(request.intent)))) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    if (activation && (!current_activation(*activation) ||
        remaining_operator_time(*activation, std::chrono::steady_clock::now()).count() == 0))
        return false;
    const bool stop = request.intent.kind == MachineIntent::Kind::stop && activation.has_value();
    const auto limit = stop ? capacity : capacity - 1;
    if (!available_ || stopping_ || (transfer_runtime_ && !stop) || next_request_ >= first_wire_request ||
        pending_.size() + updates_.completions.size() >= limit)
        return false;

    if (stop && transfer_runtime_) {
        transfer_revoked_ = true;
        verified_publication_.reset();
    }

    RequestKey key{1, next_request_++};
    pending_.emplace(key, Pending{screen_runtime, request.key, false, activation,
                                  connection_generation_, core_observation(request.intent.kind)});
    // Only the worker can create platform lifecycle requests.
    if (request.origin.service == Origin::Service::platform)
        request.origin.service = Origin::Service::core;
    MachineRequest queued{key, std::move(request.intent), std::move(request.origin), {}};
    if (stop) requests_.push_front(std::move(queued));
    else requests_.push_back(std::move(queued));
    ready_.notify_one();
    return true;
}

bool MachineWorker::submit_transfer(TransferRequest request) {
    const auto* local = std::get_if<LibraryProgram>(&request.program);
    if (local && (local->directory.empty() || local->directory.find('\0') != std::string::npos ||
                  local->filename.empty() || local->filename.front() == '.' ||
                  local->filename.find('/') != std::string::npos ||
                  local->filename.find('\0') != std::string::npos)) return false;
    const auto size = local ? local->reviewed_size : std::get<Bytes>(request.program).size();
    if (!size || size > max_program_bytes || request.expected_program_sha256.size() != 64) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!available_ || stopping_ || !connection_enabled_ || !transfer_connection_verified_ ||
        transfer_runtime_ || updates_.transfer_result || updates_.selection_result || !pending_.empty() ||
        request.screen_runtime == 0 || !request.controller_binding_current ||
        !current_activation(request.activation) || !fresh_program_approval(request.activation)) return false;
    transfer_runtime_ = request.screen_runtime;
    transfer_revoked_ = false;
    verified_publication_.reset();
    queued_transfer_ = std::move(request);
    ready_.notify_one();
    return true;
}

bool MachineWorker::submit_selection(SelectionRequest request) {
    if (!core_control_origin(request.origin) ||
        request.origin.node_id != "local_programs_select") return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const bool source_verified = request.controller_media ?
        pinned_usb_connection_verified_ :
        transfer_connection_verified_ && verified_publication_ &&
        verified_publication_->screen_runtime == request.screen_runtime &&
        verified_publication_->connection_generation == connection_generation_ &&
        verified_publication_->reviewed_sha256 == request.reviewed_sha256 &&
        verified_publication_->reviewed_bytes == request.reviewed_bytes;
    if (!available_ || stopping_ || !connection_enabled_ || !source_verified ||
        transfer_runtime_ || updates_.transfer_result || updates_.selection_result || !pending_.empty() ||
        request.screen_runtime == 0 ||
        request.reviewed_bytes == 0 || request.reviewed_bytes > max_program_bytes ||
        request.reviewed_sha256.size() != 64 ||
        !request.controller_binding_current || !current_activation(request.activation) ||
        !fresh_program_approval(request.activation))
        return false;
    transfer_runtime_ = request.screen_runtime;
    transfer_revoked_ = false;
    queued_selection_ = std::move(request);
    ready_.notify_one();
    return true;
}

void MachineWorker::revoke_operator_requests() {
    std::lock_guard<std::mutex> lock(mutex_);
    transfer_revoked_ = true;
    verified_publication_.reset();
    for (auto& [key, pending] : pending_) {
        if (!pending.activation || pending.canceled) continue;
        pending.canceled = true;
        cancellations_.push_back(key);
    }
    ready_.notify_one();
}

bool MachineWorker::apply_connection_review(const ConnectionReview& review,
                                            const std::optional<MachineSnapshot>& displayed) {
    std::lock_guard<std::mutex> lock(mutex_);
    // The operator may have been reading the warning while a new identity
    // or a new job arrived. Include observations queued for the next frame.
    if (!review.current(ConnectionReview::Clock::now(), connection_generation_,
                        updates_.snapshot ? updates_.snapshot : displayed)) return false;
    if (!review.connect) return set_connection_enabled_locked(false);
    stopping_ = true;
    ready_.notify_one();
    return true;
}

bool MachineWorker::set_connection_enabled(bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);
    return set_connection_enabled_locked(enabled);
}

bool MachineWorker::set_connection_enabled_locked(bool enabled) {
    if (!available_ || stopping_) return false;
    if (connection_enabled_ != enabled) {
        pinned_usb_connection_verified_ = false;
        transfer_connection_verified_ = false;
        transfer_revoked_ = true;
        ++connection_generation_;
        verified_publication_.reset();
        if (!enabled) {
            disconnect_requested_ = true;
            // Withdraw the badge before the worker pumps the close. A
            // connected update may still be queued for the next frame.
            updates_.controller_identity = JsonValue::Object{{"status", "disconnected"}};
            if (updates_.snapshot &&
                updates_.snapshot->connection_state == MachineSnapshot::ConnectionState::connected)
                updates_.snapshot.reset();
        }
        connection_enabled_ = enabled;
        connection_changed_ = true;
        ready_.notify_one();
    }
    return true;
}

bool MachineWorker::retry_connection(std::uint64_t expected_generation) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (expected_generation != connection_generation_ || !set_connection_enabled_locked(true)) return false;
    connection_changed_ = true;
    ready_.notify_one();
    return true;
}

void MachineWorker::cancel(RequestKey key, U32 screen_runtime) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [child, pending] : pending_) {
        if (!pending.canceled && pending.screen_runtime == screen_runtime && pending.key == key) {
            pending.canceled = true;
            cancellations_.push_back(child);
            ready_.notify_one();
            return;
        }
    }
}

void MachineWorker::retire_runtime(U32 screen_runtime) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (transfer_runtime_ == screen_runtime) transfer_revoked_ = true;
    if (verified_publication_ && verified_publication_->screen_runtime == screen_runtime)
        verified_publication_.reset();
    for (auto request = requests_.begin(); request != requests_.end();) {
        auto pending = pending_.find(request->key);
        if (pending != pending_.end() && pending->second.screen_runtime == screen_runtime) {
            pending_.erase(pending);
            request = requests_.erase(request);
        } else {
            ++request;
        }
    }
    for (auto& [child, pending] : pending_) {
        if (pending.screen_runtime == screen_runtime && !pending.canceled) {
            pending.canceled = true;
            cancellations_.push_back(child);
        }
    }
    ready_.notify_one();
}

void MachineWorker::Updates::retire_program_results() {
    reviewed_selection_path.reset();
    if (selection_result && selection_result->result.ok)
        selection_result->result = Result<JsonValue>::failure(
            sc_error("selection_unconfirmed", "Selection approval retired"));
    if (transfer_result && transfer_result->result.verified) {
        transfer_result->result.verified = false;
        transfer_result->result.error = "Transfer authorization retired before display";
    }
}

void MachineWorker::Updates::retire_stale_observations() {
    // A reply can arrive just before a disconnect and still be waiting
    // for the display when a replacement controller is identified.
    for (auto& reply : completions) {
        if (!reply.observation_generation || !reply.event.result.ok ||
            (!stopped && *reply.observation_generation == connection_generation)) continue;
        reply.event.result = Result<JsonValue>::failure(
            sc_error("stale_observation", "Controller changed. Read the value again."));
    }
}

MachineWorker::Updates MachineWorker::take_updates() {
    std::lock_guard<std::mutex> lock(mutex_);
    Updates result;
    std::swap(result, updates_);
    result.connection_generation = connection_generation_;
    if (delivered_generation_ != connection_generation_) {
        delivered_generation_ = connection_generation_;
        delivered_at_ = std::chrono::steady_clock::now();
    }
    result.stopped = stopped_;
    result.retire_stale_observations();
    // Input loss can occur after completion but before the panel consumes it.
    if (transfer_revoked_ || stopping_) result.retire_program_results();
    if (connection_enabled_ && !disconnect_requested_ && !stopping_ &&
        (pinned_usb_connection_verified_ || transfer_connection_verified_) &&
        session_origin_ && result.snapshot && result.snapshot->status_observed_at) {
        // Session time starts at 1 ms. Retain the report's original age
        // across identity checks and time spent in the display queue.
        const auto stamp = *result.snapshot->status_observed_at;
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - *session_origin_);
        if (stamp && stamp - 1 <= static_cast<std::uint64_t>(elapsed.count()))
            result.status_time = *session_origin_ + std::chrono::milliseconds(stamp - 1);
    }
    return result;
}

std::optional<ProbeControllerBinding> MachineWorker::probe_binding(std::uint64_t generation,
                                                                 const MachineSnapshot& displayed) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!session_origin_ || !generation || generation != connection_generation_ ||
        !available_ || stopping_ || stopped_ || !connection_enabled_ || disconnect_requested_ ||
        !(pinned_usb_connection_verified_ || transfer_connection_verified_) ||
        !probe_binding_.verified || probe_binding_.verified_generation != generation)
        return {};
    const auto tool = probe_tool_index(displayed);
    if (!tool) return {};
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - *session_origin_).count();
    if (now < 0) return {};
    const auto stamp = static_cast<std::uint64_t>(now) + 1;
    // Neither retained values from before identity verification nor newer
    // observations still waiting for the display can authorize this edit.
    const auto current = [&](const MachineSnapshot& state) {
        return current_probe_tool(state, *tool, probe_verified_at_, stamp, probe_freshness_ms_);
    };
    if (!current(displayed) || (updates_.snapshot && !current(*updates_.snapshot))) return {};
    auto binding = probe_binding_;
    binding.tool_observed_generation = generation;
    return binding;
}

void MachineWorker::consume(MachineEffect effect, std::optional<JsonValue> identity) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (identity) {
        probe_binding_ = {};
        updates_.controller_identity = std::move(identity);
    }
    if (auto* snapshot = std::get_if<SnapshotChanged>(&effect)) {
        if ((!connection_enabled_ || disconnect_requested_) &&
            snapshot->snapshot.connection_state == MachineSnapshot::ConnectionState::connected)
            return;
        // Authored screens often bind directly to value. Preserve the validity
        // flag but withhold an expired number from the presentation snapshot.
        hide_expired_values(snapshot->snapshot);
        updates_.snapshot = std::move(snapshot->snapshot);
    } else if (auto* completed = std::get_if<MachineRequestCompleted>(&effect)) {
        auto pending = pending_.find(completed->key);
        if (pending != pending_.end()) {
            updates_.completions.push_back({pending->second.screen_runtime,
                {pending->second.key, std::move(completed->result), completed->delivery_state},
                pending->second.observation ? std::optional{pending->second.connection_generation} : std::nullopt});
            pending_.erase(pending);
        }
    } else if (auto* diagnostic = std::get_if<Diagnostic>(&effect)) {
        std::fprintf(stderr, "machine session: %s\n", diagnostic->error.code.c_str());
    }
}

void MachineWorker::run(MachineConfig config, std::optional<std::string> expected_usb_serial,
                        std::optional<std::string> expected_installation_id) {
    const auto identity_capability = config.profile.capabilities.find("query.firmware_identity");
    const auto expected_version = config.profile.firmware_version;
    const bool verify_firmware = expected_version.has_value() ||
        (identity_capability != config.profile.capabilities.end() && identity_capability->second);
    const bool verify_usb_serial = expected_usb_serial.has_value() &&
        config.profile.transport.kind == TransportConfig::Kind::serial;
    const bool network_v2 = config.profile.firmware_generation == MachineProfile::Generation::v2 &&
        config.profile.transport.kind != TransportConfig::Kind::serial;
    const bool verify_installation = network_v2 && verify_firmware && expected_installation_id.has_value();
    const bool verify_controller_media = verify_usb_serial && verify_firmware &&
        config.profile.firmware_generation == MachineProfile::Generation::v1;
    if (verify_controller_media) config.profile.capabilities["job.select"] = true;
    if (verify_installation) {
        config.profile.capabilities["query.installation_identity"] = true;
        // The V2 HTTP profile carries commands on its verified WebSocket.
        // Leave unpinned network endpoints without file discovery.
        if (config.profile.transport.kind == TransportConfig::Kind::http) {
            config.profile.capabilities["query.machine_config"] = true;
            config.profile.capabilities["query.machine_config.manual_idle"] = true;
        }
        config.profile.capabilities["job.select"] = true;
    }
    const auto probe_usb_serial = expected_usb_serial;
    MachineSession session(1, config.limits, std::move(expected_usb_serial), &stopping_);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        session_origin_ = session.clock_origin();
    }
    const auto discovery_freshness = config.telemetry_policy.stale_after_ms;
    auto started = session.start(std::move(config));
    if (!started.ok) {
        std::lock_guard<std::mutex> lock(mutex_);
        available_ = false;
        for (const auto& [child, pending] : pending_) {
            updates_.completions.push_back({pending.screen_runtime,
                {pending.key, Result<JsonValue>::failure(started.error), DeliveryState::not_sent}});
        }
        pending_.clear();
        requests_.clear();
        cancellations_.clear();
        MachineSnapshot snapshot;
        snapshot.connection_state = MachineSnapshot::ConnectionState::error;
        updates_.snapshot = std::move(snapshot);
        stopped_ = true;
        std::fprintf(stderr, "machine configuration: %s\n", started.error.code.c_str());
        return;
    }

    Origin platform;
    platform.service = Origin::Service::platform;
    using Connection = MachineSnapshot::ConnectionState;
    using Clock = std::chrono::steady_clock;
    auto connection = Connection::disconnected;
    auto retry_at = Clock::now();
    auto retry_delay = std::chrono::seconds(1);
    const auto schedule_retry = [&] {
        retry_at = Clock::now() + retry_delay;
        retry_delay = std::min(retry_delay * 2, std::chrono::seconds(15));
    };
    std::optional<RequestKey> opening;
    std::string opening_error;
    std::optional<RequestKey> identity_check;
    RequestKey installation_check{};
    std::optional<JsonValue::Object> firmware_report;
    std::optional<MachineSnapshot> verifying_snapshot;
    RequestKey reject_connection{};
    bool identity_verified = !verify_firmware;
    bool connection_enabled = true;
    const auto sink = [&](MachineEffect effect) {
        std::optional<JsonValue> identity_update;
        if (const auto* diagnostic = std::get_if<Diagnostic>(&effect);
            diagnostic && opening && profile_open_error(diagnostic->error.code)) {
            opening_error = diagnostic->error.code;
        } else if (diagnostic && expected_version &&
                   (diagnostic->error.code == "firmware_version_mismatch" ||
                    diagnostic->error.code == "firmware_identity_mismatch")) {
            identity_verified = false;
            identity_update = JsonValue::Object{{"status", "rejected"}, {"error", diagnostic->error.code}};
        } else if (auto* snapshot = std::get_if<SnapshotChanged>(&effect)) {
            const auto next = snapshot->snapshot.connection_state;
            if (connection == Connection::connected && next != connection) {
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    pinned_usb_connection_verified_ = false;
                    transfer_connection_verified_ = false;
                    transfer_revoked_ = true;
                    verified_publication_.reset();
                    ++connection_generation_;
                }
                schedule_retry();
                verifying_snapshot.reset();
                if (verify_firmware && identity_verified)
                    identity_update = JsonValue::Object{{"status", "disconnected"}};
                identity_verified = !verify_firmware;
            }
            connection = next;
            if (next == Connection::connected && !identity_verified) {
                verifying_snapshot = snapshot->snapshot;
                snapshot->snapshot.connection_state = Connection::connecting;
            }
            if (!connection_enabled && next != Connection::connected)
                identity_update = JsonValue::Object{{"status", "disconnected"}};
        } else if (const auto* result = std::get_if<MachineRequestCompleted>(&effect);
                   result && opening && result->key == *opening) {
            opening.reset();
            if (result->result.ok && identity_check) {
                MachineIntent verify;
                verify.kind = MachineIntent::Kind::query;
                verify.query_kind = "firmware_identity";
                session.submit(*identity_check, std::move(verify), platform);
            } else if (result->result.ok) {
                retry_delay = std::chrono::seconds(1);
            } else {
                identity_check.reset();
                if (verify_firmware) {
                    std::lock_guard<std::mutex> lock(mutex_);
                    updates_.controller_identity = JsonValue::Object{
                        {"status", opening_error == "controller_identity_mismatch" ? "rejected" : "unavailable"},
                        {"error", opening_error.empty() ? result->result.error.code : opening_error}};
                }
                schedule_retry();
                std::fprintf(stderr, "machine connection: %s\n", result->result.error.code.c_str());
            }
        } else if (const auto* result = std::get_if<MachineRequestCompleted>(&effect);
                   result && identity_check && result->key == *identity_check) {
            const bool checking_installation = firmware_report.has_value();
            identity_check.reset();
            auto checked = result->result;
            if (checked.ok && verify_installation && !checking_installation) {
                firmware_report = std::get<JsonValue::Object>(result->result.value.data);
                identity_check = installation_check;
                MachineIntent query;
                query.kind = MachineIntent::Kind::query;
                query.query_kind = "installation_identity";
                session.submit(*identity_check, std::move(query), platform);
                return;
            }
            if (checked.ok && checking_installation) {
                const auto* fields = std::get_if<JsonValue::Object>(&checked.value.data);
                const std::string* observed = nullptr;
                if (fields) {
                    const auto id = fields->find("installation_id");
                    if (id != fields->end()) observed = std::get_if<std::string>(&id->second.data);
                }
                if (!observed || *observed != *expected_installation_id)
                    checked = Result<JsonValue>::failure(sc_error("installation_identity_mismatch",
                                                                   "Controller installation does not match the saved profile"));
                else
                    checked = Result<JsonValue>::success(std::move(*firmware_report));
            }
            firmware_report.reset();
            if (checked.ok) {
                retry_delay = std::chrono::seconds(1);
                auto identity = std::get<JsonValue::Object>(std::move(checked.value.data));
                identity["status"] = "verified";
                identity["device_binding"] = verify_usb_serial ? "usb_serial" :
                    checking_installation ? "installation_marker" : "endpoint_only";
                std::lock_guard<std::mutex> lock(mutex_);
                if (!connection_enabled_ || disconnect_requested_ || stopping_ || connection != Connection::connected) {
                    verifying_snapshot.reset();
                    return;
                }
                identity_verified = true;
                pinned_usb_connection_verified_ = verify_usb_serial;
                transfer_connection_verified_ = checking_installation;
                ++connection_generation_;
                probe_binding_ = {};
                const auto version = identity.find("firmware_version");
                const auto* reported = version == identity.end() ? nullptr : std::get_if<std::string>(&version->second.data);
                if (reported && (verify_usb_serial || checking_installation)) {
                    probe_binding_ = {verify_usb_serial ? ProbeControllerBinding::Kind::usb_serial :
                        ProbeControllerBinding::Kind::installation_marker,
                        verify_usb_serial ? *probe_usb_serial : *expected_installation_id,
                        *reported, connection_generation_, 0, true};
                    probe_verified_at_ = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                        Clock::now() - session.clock_origin()).count()) + 1;
                    probe_freshness_ms_ = discovery_freshness;
                }
                updates_.controller_identity = std::move(identity);
                if (verifying_snapshot) {
                    hide_expired_values(*verifying_snapshot);
                    updates_.snapshot = std::move(verifying_snapshot);
                    verifying_snapshot.reset();
                }
            } else {
                std::fprintf(stderr, "machine controller identity: %s\n", checked.error.code.c_str());
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    updates_.controller_identity = JsonValue::Object{
                        {"status", "rejected"}, {"error", checked.error.code}};
                }
                MachineIntent disconnect;
                disconnect.kind = MachineIntent::Kind::disconnect;
                session.submit(reject_connection, std::move(disconnect), platform);
            }
        }
        consume(std::move(effect), std::move(identity_update));
    };

    const auto verify_discovery = [&](RequestKey request_key) {
        RequestKey check{};
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (next_request_ >= first_wire_request) return false;
            check = {1, next_request_++};
        }
        const auto current = [&] {
            std::lock_guard<std::mutex> lock(mutex_);
            const auto request = pending_.find(request_key);
            return request != pending_.end() && !request->second.canceled &&
                request->second.connection_generation == connection_generation_ &&
                transfer_connection_verified_ && connection_enabled_ && !disconnect_requested_ && !stopping_;
        };
        if (session.verify_command_installation(check, *expected_installation_id, discovery_freshness, current, sink))
            return current();
        if (current()) {
            // Withdraw the badge before another queued request can see this session.
            identity_verified = false;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                transfer_connection_verified_ = false;
                transfer_revoked_ = true;
                verified_publication_.reset();
                updates_.controller_identity = JsonValue::Object{
                    {"status", "rejected"}, {"error", "installation_identity_unverified"}};
            }
            MachineIntent disconnect;
            disconnect.kind = MachineIntent::Kind::disconnect;
            session.submit(reject_connection, std::move(disconnect), platform);
        }
        return false;
    };

    while (true) {
        std::deque<MachineRequest> requests;
        std::deque<RequestKey> cancellations;
        std::optional<TransferRequest> transfer;
        std::optional<SelectionRequest> selection;
        std::optional<TransferCompletion> publication;
        std::array<RequestKey, 5> selection_keys{};
        std::uint64_t selection_generation = 0;
        std::uint64_t transfer_generation = 0;
        std::array<RequestKey, 8> transfer_keys{};
        {
            std::unique_lock<std::mutex> lock(mutex_);
            ready_.wait_for(lock, std::chrono::milliseconds(10), [this] {
                return stopping_ || connection_changed_ || !requests_.empty() || !cancellations_.empty() ||
                       queued_transfer_.has_value() || queued_selection_.has_value();
            });
            if (stopping_) break;
            if (connection_changed_) {
                // Disconnect is an event, even when Connect arrived in the
                // same input batch. Pump the close before admitting a retry.
                connection_enabled = connection_enabled_ && !disconnect_requested_;
                connection_changed_ = connection_enabled_ && disconnect_requested_;
                disconnect_requested_ = false;
                if (connection_enabled) {
                    retry_at = Clock::now();
                    retry_delay = std::chrono::seconds(1);
                } else if (next_request_ < first_wire_request) {
                    opening.reset();
                    identity_check.reset();
                    firmware_report.reset();
                    verifying_snapshot.reset();
                    MachineIntent disconnect;
                    disconnect.kind = MachineIntent::Kind::disconnect;
                    session.submit({1, next_request_++}, std::move(disconnect), platform);
                }
            }
            if (connection_enabled && !opening && !identity_check &&
                next_request_ < first_wire_request - 3 && Clock::now() >= retry_at &&
                (connection == Connection::disconnected || connection == Connection::error)) {
                opening = RequestKey{1, next_request_++};
                opening_error.clear();
                if (verify_firmware) {
                    identity_check = RequestKey{1, next_request_++};
                    reject_connection = RequestKey{1, next_request_++};
                    if (verify_installation) installation_check = RequestKey{1, next_request_++};
                    updates_.controller_identity = JsonValue::Object{{"status", "verifying"}};
                }
                MachineIntent connect;
                connect.kind = MachineIntent::Kind::connect;
                session.submit(*opening, std::move(connect), platform);
            }
            requests.swap(requests_);
            cancellations.swap(cancellations_);
            if (queued_transfer_) {
                transfer = std::move(queued_transfer_);
                queued_transfer_.reset();
                transfer_generation = connection_generation_;
                if (next_request_ <= first_wire_request - transfer_keys.size()) {
                    for (auto& key : transfer_keys) key = {1, next_request_++};
                }
            }
            if (queued_selection_) {
                selection = std::move(queued_selection_);
                queued_selection_.reset();
                selection_generation = connection_generation_;
                if (!selection->controller_media) {
                    publication = std::move(verified_publication_);
                    verified_publication_.reset();
                }
                if (next_request_ <= first_wire_request - selection_keys.size()) {
                    for (auto& key : selection_keys) key = {1, next_request_++};
                }
            }
        }
        for (auto& request : requests) {
            const bool discovery = configuration_read(request.intent);
            const bool operator_request = !core_observation(request.intent.kind);
            bool approved = false;
            std::chrono::milliseconds remaining{0};
            {
                std::lock_guard<std::mutex> lock(mutex_);
                const auto pending = pending_.find(request.key);
                if (pending != pending_.end() && pending->second.activation) {
                    remaining = remaining_operator_time(*pending->second.activation, Clock::now());
                    approved = !stopping_ && !pending->second.canceled &&
                        connection_enabled_ && (discovery || pinned_usb_connection_verified_) &&
                        connection_generation_ == pending->second.connection_generation &&
                        remaining.count() > 0;
                }
            }
            if (operator_request) {
                const auto still_current = [this, key = request.key] {
                    std::lock_guard<std::mutex> lock(mutex_);
                    const auto pending = pending_.find(key);
                    return pending != pending_.end() && pending->second.activation &&
                        remaining_operator_time(*pending->second.activation, Clock::now()).count() > 0 &&
                        !pending->second.canceled && !stopping_ && connection_enabled_ &&
                        pinned_usb_connection_verified_ &&
                        pending->second.connection_generation == connection_generation_;
                };
                const auto submit = request.intent.kind == MachineIntent::Kind::stop ? &MachineSession::submit_approved_stop :
                    request.intent.kind == MachineIntent::Kind::job_cancel ? &MachineSession::submit_approved_cancel :
                    &MachineSession::submit_approved_pause;
                const bool submitted = approved && (session.*submit)(request.key, std::move(request.intent),
                    std::move(request.origin), remaining.count(), still_current);
                if (!submitted)
                    consume(MachineRequestCompleted{request.key,
                        Result<JsonValue>::failure(sc_error("permission_denied", "Operator approval is unavailable or expired")),
                        DeliveryState::not_sent, {}});
            } else if (connection_enabled && identity_verified) {
                // Discovery is a manual read. Keep it on the observation path,
                // but discard a press queued against a retired connection.
                if (discovery && !approved) {
                    consume(MachineRequestCompleted{request.key, Result<JsonValue>::failure(
                        sc_error("permission_denied", "Operator approval is unavailable or expired")),
                        DeliveryState::not_sent, {}});
                    continue;
                }
                if (verify_installation && discovery && !verify_discovery(request.key)) {
                    consume(MachineRequestCompleted{request.key, Result<JsonValue>::failure(
                        sc_error("installation_identity_unverified", "Check the saved controller installation")),
                        DeliveryState::not_sent, {}});
                    continue;
                }
                session.submit(request.key, std::move(request.intent), std::move(request.origin));
            } else {
                consume(MachineRequestCompleted{request.key,
                    Result<JsonValue>::failure(connection_enabled
                        ? sc_error("controller_unverified", "Verify controller firmware before issuing requests")
                        : sc_error("not_connected", "Controller connection disabled by the operator")),
                    DeliveryState::not_sent, {}});
            }
        }
        for (auto key : cancellations) session.cancel(key);
        session.poll(sink);
        if (selection) {
            std::optional<PiProgramRecord> record;
            const auto reserved = [&] {
                std::lock_guard<std::mutex> lock(mutex_);
                const bool source_verified = selection->controller_media ?
                    verify_controller_media && pinned_usb_connection_verified_ :
                    transfer_connection_verified_ && publication &&
                    publication->connection_generation == selection_generation;
                return source_verified && !stopping_ && !transfer_revoked_ && connection_enabled_ &&
                       connection_generation_ == selection_generation &&
                       Clock::now() - selection->activation < std::chrono::seconds(10);
            };
            const auto authorized = [&] {
                return reserved() && selection->controller_binding_current() &&
                       (!record || record->pending_current()) && reserved();
            };
            MachineRequestCompleted result{selection_keys[3],
                Result<JsonValue>::failure(sc_error("permission_denied", "Selection approval is unavailable")),
                DeliveryState::not_sent, {}};
            if (selection_keys[3].request_id != 0 && reserved() &&
                (selection->controller_media || expected_installation_id)) {
                const std::string empty_installation_id;
                const auto& path = selection->controller_media ?
                    selection->controller_media->path : publication->result.remote_path;
                const auto mount = selection->controller_media ?
                    std::optional<std::string>(selection->controller_media->mount) : std::nullopt;
                if (program_state_directory_) record.emplace(*program_state_directory_);
                if (record && !record->begin(true, selection->reviewed_sha256)) {
                    result.result = Result<JsonValue>::failure(sc_error("selection_not_recorded",
                        "Selection not sent. Check Pi storage and prior requests."));
                } else {
                    result = session.select_verified_program({
                        path, selection->reviewed_bytes, selection->reviewed_sha256,
                        expected_installation_id ? *expected_installation_id : empty_installation_id,
                        {selection_keys[0], selection_keys[1], selection_keys[2], selection_keys[4]}, 5000, authorized, mount},
                        selection_keys[3], std::move(selection->origin), sink);
                    const bool confirmed = result.result.ok && result.delivery_state == DeliveryState::acknowledged;
                    if (confirmed && !authorized())
                        result.result = Result<JsonValue>::failure(sc_error("selection_unconfirmed", "Selection approval retired"));
                    else if (record && (result.delivery_state == DeliveryState::not_sent || confirmed) &&
                             !record->finish())
                        result.result = Result<JsonValue>::failure(sc_error("selection_record_uncertain",
                            "Check controller selection. Pi storage could not confirm the record."));
                }
            }
            const auto recovery = record ? std::optional<std::string>(record->read()) : std::nullopt;
            record.reset();
            std::lock_guard<std::mutex> lock(mutex_);
            if (recovery) updates_.program_recovery = recovery;
            transfer_runtime_.reset();
            if (result.result.ok && (stopping_ || transfer_revoked_ || (recovery && !recovery->empty()) ||
                connection_generation_ != selection_generation)) {
                result.result = Result<JsonValue>::failure(sc_error("selection_unconfirmed", "Selection approval retired"));
            }
            if (result.result.ok && result.delivery_state == DeliveryState::acknowledged) {
                const auto& path = selection->controller_media ?
                    selection->controller_media->path : publication->result.remote_path;
                updates_.reviewed_selection_path = path.rfind("/sd/", 0) == 0 ? path : "/sd/" + path;
            }
            updates_.selection_result = std::move(result);
        }
        if (transfer) {
            const auto reservation_current = [&] {
                std::lock_guard<std::mutex> lock(mutex_);
                return !stopping_ && !transfer_revoked_ && connection_enabled_ && transfer_connection_verified_ &&
                       connection_generation_ == transfer_generation &&
                       Clock::now() - transfer->activation < std::chrono::seconds(90);
            };
            std::optional<PiProgramRecord> record;
            const auto authorized = [&] {
                return reservation_current() && transfer->controller_binding_current() &&
                       (!record || record->pending_current()) && reservation_current();
            };
            V2StagingResult result;
            std::optional<Bytes> bytes;
            if (reservation_current()) {
                if (const auto* source = std::get_if<LibraryProgram>(&transfer->program))
                    bytes = read_library_program(*source, reservation_current);
                else
                    bytes = std::move(std::get<Bytes>(transfer->program));
            }
            if (!bytes)
                result.error = "Reviewed program is unavailable or transfer authorization expired";
            else if (detail::sha256(*bytes) != transfer->expected_program_sha256)
                result.error = "Program bytes do not match the reviewed SHA-256";
            else {
                if (program_state_directory_) record.emplace(*program_state_directory_);
                if (record && !record->begin(false, transfer->expected_program_sha256)) {
                    result.error = "Upload not sent. Check Pi storage and prior requests.";
                } else {
                    const auto progress = [&](std::size_t sent) {
                        std::lock_guard<std::mutex> lock(mutex_);
                        if (!transfer_revoked_ && connection_generation_ == transfer_generation)
                            updates_.upload_bytes = std::make_pair(sent, bytes->size());
                    };
                    result = session.transfer_program({*bytes, *expected_installation_id, transfer_keys, 2000,
                                                       authorized, progress}, sink);
                    if (result.verified && !authorized()) {
                        result.verified = false;
                        result.error = "Transfer authorization retired before display";
                    } else if (record && result.verified && !record->finish()) {
                        result.verified = false;
                        result.error = "Check controller storage. Pi storage could not confirm the record";
                    }
                }
            }
            const auto recovery = record ? std::optional<std::string>(record->read()) : std::nullopt;
            record.reset();
            std::lock_guard<std::mutex> lock(mutex_);
            if (recovery) updates_.program_recovery = recovery;
            transfer_runtime_.reset();
            if (result.verified && (stopping_ || transfer_revoked_ || (recovery && !recovery->empty()) ||
                connection_generation_ != transfer_generation)) {
                result.verified = false;
                result.error = "Transfer authorization retired before completion";
            }
            updates_.transfer_result = TransferCompletion{transfer->screen_runtime, transfer_generation,
                                                          std::move(result), transfer->expected_program_sha256,
                                                          bytes ? bytes->size() : 0};
            if (updates_.transfer_result->result.verified)
                verified_publication_ = *updates_.transfer_result;
        }
    }
    session.shutdown(sink);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& [key, pending] : pending_)
            updates_.completions.push_back({pending.screen_runtime,
                {pending.key, Result<JsonValue>::failure(sc_error("canceled", "Controller session retired")),
                 DeliveryState::not_sent}});
        pending_.clear();
        stopped_ = true;
    }
}

} // namespace smoothie_control::linux_host
