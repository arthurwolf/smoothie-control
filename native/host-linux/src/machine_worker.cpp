#include "machine_worker.hpp"
#include "reviewed_program_file.hpp"
#include "../../core/src/internal.hpp"

#include <algorithm>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

namespace smoothie_control::linux_host {
namespace {

std::optional<Bytes> read_library_program(const MachineWorker::LibraryProgram& source) {
    constexpr int flags = O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC;
    const int directory = open(source.directory.c_str(), flags | O_DIRECTORY);
    if (directory < 0) return std::nullopt;
    const int file = openat(directory, source.filename.c_str(), flags);
    close(directory);
    if (file < 0) return std::nullopt;

    auto bytes = read_reviewed_program_file(file, source.reviewed_size);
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
                             std::optional<std::string> expected_installation_id)
    : thread_([this, config = std::move(config), usb_serial = std::move(expected_usb_serial),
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
    std::lock_guard<std::mutex> lock(mutex_);
    if (!available_ || stopping_ || transfer_runtime_ || next_request_ >= first_wire_request ||
        pending_.size() + updates_.completions.size() >= capacity)
        return false;

    RequestKey key{1, next_request_++};
    pending_.emplace(key, Pending{screen_runtime, request.key, false, activation, connection_generation_});
    // Only the worker can create platform lifecycle requests.
    if (request.origin.service == Origin::Service::platform)
        request.origin.service = Origin::Service::core;
    requests_.push_back({key, std::move(request.intent), std::move(request.origin), {}});
    ready_.notify_one();
    return true;
}

bool MachineWorker::submit_transfer(TransferRequest request) {
    using namespace std::chrono;
    const auto age = steady_clock::now() - request.activation;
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
        age < steady_clock::duration::zero() || age >= seconds(2)) return false;
    transfer_runtime_ = request.screen_runtime;
    transfer_revoked_ = false;
    verified_publication_.reset();
    queued_transfer_ = std::move(request);
    ready_.notify_one();
    return true;
}

bool MachineWorker::submit_selection(SelectionRequest request) {
    const auto age = std::chrono::steady_clock::now() - request.activation;
    std::lock_guard<std::mutex> lock(mutex_);
    const bool source_verified = request.controller_media ?
        pinned_usb_connection_verified_ :
        transfer_connection_verified_ && verified_publication_ &&
        verified_publication_->screen_runtime == request.screen_runtime &&
        verified_publication_->connection_generation == connection_generation_ &&
        verified_publication_->reviewed_sha256 == request.reviewed_sha256 &&
        verified_publication_->reviewed_bytes == request.reviewed_bytes;
    if (!available_ || stopping_ || !connection_enabled_ || !source_verified ||
        transfer_runtime_ || updates_.selection_result || !pending_.empty() ||
        request.reviewed_bytes == 0 || request.reviewed_bytes > max_program_bytes ||
        request.reviewed_sha256.size() != 64 ||
        !request.controller_binding_current || age < decltype(age)::zero() || age >= std::chrono::seconds(2))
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

bool MachineWorker::set_connection_enabled(bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!available_ || stopping_) return false;
    if (connection_enabled_ != enabled) {
        pinned_usb_connection_verified_ = false;
        transfer_connection_verified_ = false;
        transfer_revoked_ = true;
        ++connection_generation_;
        connection_enabled_ = enabled;
        connection_changed_ = true;
        ready_.notify_one();
    }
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

MachineWorker::Updates MachineWorker::take_updates() {
    std::lock_guard<std::mutex> lock(mutex_);
    Updates result;
    std::swap(result, updates_);
    result.connection_generation = connection_generation_;
    result.stopped = stopped_;
    return result;
}

void MachineWorker::consume(MachineEffect effect, std::optional<JsonValue> identity) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (identity) updates_.controller_identity = std::move(identity);
    if (auto* snapshot = std::get_if<SnapshotChanged>(&effect)) {
        // Authored screens often bind directly to value. Preserve the validity
        // flag but withhold an expired number from the presentation snapshot.
        hide_expired_values(snapshot->snapshot);
        updates_.snapshot = std::move(snapshot->snapshot);
    } else if (auto* completed = std::get_if<MachineRequestCompleted>(&effect)) {
        auto pending = pending_.find(completed->key);
        if (pending != pending_.end()) {
            updates_.completions.push_back({pending->second.screen_runtime,
                {pending->second.key, std::move(completed->result), completed->delivery_state}});
            pending_.erase(pending);
        }
    } else if (auto* diagnostic = std::get_if<Diagnostic>(&effect)) {
        std::fprintf(stderr, "machine session: %s\n", diagnostic->error.code.c_str());
    }
}

void MachineWorker::run(MachineConfig config, std::optional<std::string> expected_usb_serial,
                        std::optional<std::string> expected_installation_id) {
    const auto identity_capability = config.profile.capabilities.find("query.firmware_identity");
    const bool verify_firmware = identity_capability != config.profile.capabilities.end() && identity_capability->second;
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
        config.profile.capabilities["job.select"] = true;
    }
    MachineSession session(1, config.limits, std::move(expected_usb_serial));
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
    bool usb_serial_mismatch = false;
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
            diagnostic && opening && diagnostic->error.code == "controller_identity_mismatch") {
            usb_serial_mismatch = true;
        } else if (auto* snapshot = std::get_if<SnapshotChanged>(&effect)) {
            const auto next = snapshot->snapshot.connection_state;
            if (connection == Connection::connected && next != connection) {
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    pinned_usb_connection_verified_ = false;
                    transfer_connection_verified_ = false;
                    transfer_revoked_ = true;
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
                        {"status", usb_serial_mismatch ? "rejected" : "unavailable"},
                        {"error", usb_serial_mismatch ? "controller_identity_mismatch" : result->result.error.code}};
                }
                schedule_retry();
                std::fprintf(stderr, "machine connection: %s\n", result->result.error.code.c_str());
            }
        } else if (const auto* result = std::get_if<MachineRequestCompleted>(&effect);
                   result && identity_check && result->key == *identity_check) {
            const bool checking_installation = firmware_report.has_value();
            identity_check.reset();
            if (result->result.ok && verify_installation && !checking_installation) {
                firmware_report = std::get<JsonValue::Object>(result->result.value.data);
                identity_check = installation_check;
                MachineIntent query;
                query.kind = MachineIntent::Kind::query;
                query.query_kind = "installation_identity";
                session.submit(*identity_check, std::move(query), platform);
                return;
            }
            auto checked = result->result;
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
                identity_verified = true;
                retry_delay = std::chrono::seconds(1);
                auto identity = std::get<JsonValue::Object>(std::move(checked.value.data));
                identity["status"] = "verified";
                identity["device_binding"] = verify_usb_serial ? "usb_serial" :
                    checking_installation ? "installation_marker" : "endpoint_only";
                std::lock_guard<std::mutex> lock(mutex_);
                pinned_usb_connection_verified_ = verify_usb_serial && connection_enabled_ &&
                    connection == Connection::connected;
                transfer_connection_verified_ = checking_installation && connection_enabled_ &&
                    connection == Connection::connected;
                ++connection_generation_;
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

    while (true) {
        std::deque<MachineRequest> requests;
        std::deque<RequestKey> cancellations;
        std::optional<TransferRequest> transfer;
        std::optional<SelectionRequest> selection;
        std::optional<TransferCompletion> publication;
        std::array<RequestKey, 4> selection_keys{};
        std::uint64_t selection_generation = 0;
        std::uint64_t transfer_generation = 0;
        std::array<RequestKey, 6> transfer_keys{};
        {
            std::unique_lock<std::mutex> lock(mutex_);
            ready_.wait_for(lock, std::chrono::milliseconds(10), [this] {
                return stopping_ || connection_changed_ || !requests_.empty() || !cancellations_.empty() ||
                       queued_transfer_.has_value() || queued_selection_.has_value();
            });
            if (stopping_) break;
            if (connection_changed_) {
                connection_changed_ = false;
                connection_enabled = connection_enabled_;
                if (connection_enabled) {
                    retry_at = Clock::now();
                    retry_delay = std::chrono::seconds(1);
                } else if (next_request_ < first_wire_request) {
                    opening.reset();
                    identity_check.reset();
                    firmware_report.reset();
                    MachineIntent disconnect;
                    disconnect.kind = MachineIntent::Kind::disconnect;
                    session.submit({1, next_request_++}, std::move(disconnect), platform);
                }
            }
            if (connection_enabled && !opening && !identity_check &&
                next_request_ < first_wire_request - 3 && Clock::now() >= retry_at &&
                (connection == Connection::disconnected || connection == Connection::error)) {
                opening = RequestKey{1, next_request_++};
                usb_serial_mismatch = false;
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
            bool operator_request = false;
            bool approved = false;
            std::chrono::milliseconds remaining{0};
            {
                std::lock_guard<std::mutex> lock(mutex_);
                const auto pending = pending_.find(request.key);
                if (pending != pending_.end() && pending->second.activation) {
                    operator_request = true;
                    const auto age = std::chrono::duration_cast<std::chrono::milliseconds>(
                        Clock::now() - *pending->second.activation);
                    remaining = std::chrono::milliseconds(operator_pause_lifetime_ms) - age;
                    approved = !stopping_ && !pending->second.canceled &&
                        connection_enabled_ && pinned_usb_connection_verified_ &&
                        connection_generation_ == pending->second.connection_generation &&
                        age.count() >= 0 && remaining.count() > 0;
                }
            }
            if (operator_request) {
                const auto still_current = [this, key = request.key] {
                    std::lock_guard<std::mutex> lock(mutex_);
                    const auto pending = pending_.find(key);
                    return pending != pending_.end() && pending->second.activation &&
                        !pending->second.canceled && !stopping_ && connection_enabled_ &&
                        pinned_usb_connection_verified_ &&
                        pending->second.connection_generation == connection_generation_;
                };
                if (!approved || !session.submit_approved_pause(request.key, std::move(request.intent),
                                                               std::move(request.origin), remaining.count(), still_current))
                    consume(MachineRequestCompleted{request.key,
                        Result<JsonValue>::failure(sc_error("permission_denied", "Pause approval is unavailable or expired")),
                        DeliveryState::not_sent, {}});
            } else if (connection_enabled && identity_verified) {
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
                return reserved() && selection->controller_binding_current() && reserved();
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
                result = session.select_verified_program({
                    path, selection->reviewed_bytes, selection->reviewed_sha256,
                    expected_installation_id ? *expected_installation_id : empty_installation_id,
                    {selection_keys[0], selection_keys[1], selection_keys[2]}, 5000, authorized, mount},
                    selection_keys[3], std::move(selection->origin), sink);
            }
            std::lock_guard<std::mutex> lock(mutex_);
            transfer_runtime_.reset();
            if (result.result.ok && (stopping_ || transfer_revoked_ ||
                connection_generation_ != selection_generation)) {
                result.result = Result<JsonValue>::failure(sc_error("selection_unconfirmed", "Selection approval retired"));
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
            const auto authorized = [&] {
                return reservation_current() && transfer->controller_binding_current() && reservation_current();
            };
            V2StagingResult result;
            std::optional<Bytes> bytes;
            if (reservation_current()) {
                if (const auto* source = std::get_if<LibraryProgram>(&transfer->program))
                    bytes = read_library_program(*source);
                else
                    bytes = std::move(std::get<Bytes>(transfer->program));
            }
            if (!bytes)
                result.error = "Reviewed program is unavailable or transfer authorization expired";
            else if (detail::sha256(*bytes) != transfer->expected_program_sha256)
                result.error = "Program bytes do not match the reviewed SHA-256";
            else
                result = session.transfer_program({*bytes, *expected_installation_id, transfer_keys, 2000, authorized}, sink);
            std::lock_guard<std::mutex> lock(mutex_);
            transfer_runtime_.reset();
            if (result.verified && (stopping_ || transfer_revoked_ || connection_generation_ != transfer_generation)) {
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
