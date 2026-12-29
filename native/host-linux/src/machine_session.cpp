#include "machine_session.hpp"
#include "reviewed_program_file.hpp"
#include "../../core/src/internal.hpp"

#include <smoothie_control/machine.hpp>
#include <algorithm>
#include <fcntl.h>
#include <sys/syscall.h>
#include <thread>

namespace smoothie_control::linux_host {

namespace {
// The Pi cross-toolchain predates the openat2 headers. These are the stable
// Linux userspace ABI values for the supported Linux host architectures.
#if defined(SYS_openat2)
constexpr long openat2_number = SYS_openat2;
#elif defined(__aarch64__) || defined(__x86_64__)
constexpr long openat2_number = 437;
#else
constexpr long openat2_number = -1;
#endif
struct OpenAt2Arguments {
    std::uint64_t flags;
    std::uint64_t mode;
    std::uint64_t resolve;
};
constexpr std::uint64_t no_mount_crossing = 0x01;
constexpr std::uint64_t no_symlinks = 0x04;
constexpr std::uint64_t stay_beneath = 0x08;

struct SelectionFile {
    int descriptor;
    ~SelectionFile() { if (descriptor >= 0) close(descriptor); }
};

int open_controller_media_file(const std::string& mount, const std::string& path) {
    if (mount.empty() || mount == "." || mount == ".." ||
        mount.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.") != std::string::npos ||
        path.empty() || path.front() == '/' || path.find('\0') != std::string::npos) return -1;
    constexpr int directory_flags = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC;
    const SelectionFile root{open("/run/smoothie-media", directory_flags)};
    if (root.descriptor < 0) return -1;
    const SelectionFile volume{openat(root.descriptor, mount.c_str(), directory_flags)};
    struct stat root_info {}, volume_info {};
    if (volume.descriptor < 0 || fstat(root.descriptor, &root_info) != 0 ||
        fstat(volume.descriptor, &volume_info) != 0 || root_info.st_dev == volume_info.st_dev) return -1;

    if (openat2_number < 0) return -1;
    const OpenAt2Arguments how{O_RDONLY | O_NONBLOCK | O_CLOEXEC, 0,
                              stay_beneath | no_symlinks | no_mount_crossing};
    return static_cast<int>(syscall(openat2_number, volume.descriptor, path.c_str(), &how, sizeof how));
}
} // namespace

MachineSession::MachineSession(U32 session_id, const TransportLimits& limits,
                               std::optional<std::string> expected_usb_serial, const std::atomic<bool>* stopping)
    : access_(session_id), limits_(limits),
      serial_([this](MachineEvent event) { return enqueue(std::move(event)); }, limits,
              std::move(expected_usb_serial)),
      network_([this](MachineEvent event) { return enqueue(std::move(event)); }, limits, [stopping] { return stopping && *stopping; }) {}

MachineSession::~MachineSession() {
    if (service_) shutdown([](MachineEffect) {});
}

Result<void> MachineSession::start(MachineConfig config) {
    if (service_) return Result<void>::failure(sc_error("busy", "Machine session already started"));
    config.authorization_port = &access_;
    config.limits = limits_;
    firmware_pinned_ = config.profile.firmware_version.has_value();
    if (firmware_pinned_) config.profile.capabilities["query.firmware_identity.require_match"] = true;
    auto created = create_machine_service(config);
    if (!created.ok) return Result<void>::failure(created.error);
    smoothieware_v2_ = config.profile.firmware_generation == MachineProfile::Generation::v2;
    service_ = std::move(created.value);
    return Result<void>::success();
}

bool MachineSession::enqueue(MachineEvent event) {
    // Reserve room for callbacks emitted by one bounded service dispatch.
    if (events_.size() >= limits_.max_queue_depth + 256) {
        overflow_ = true;
        return false;
    }
    events_.push_back(std::move(event));
    return true;
}

void MachineSession::submit(RequestKey key, MachineIntent intent, Origin origin) {
    if (intent.kind == MachineIntent::Kind::disconnect) access_.revoke_all();
    origin.session_id = access_.grant().session_id;
    enqueue({0, MachineRequestEvent{{key, std::move(intent), std::move(origin), access_.grant()}}});
}

bool MachineSession::submit_approved_pause(RequestKey key, MachineIntent intent, Origin origin,
                                           std::uint64_t lifetime_ms, std::function<bool()> current) {
    if (!service_) return false;
    origin.session_id = access_.grant().session_id;
    auto grant = access_.issue_pause(key, origin, intent, now_ms(), lifetime_ms, std::move(current));
    if (!grant) return false;
    if (enqueue({0, MachineRequestEvent{{key, std::move(intent), std::move(origin), std::move(*grant)}}}))
        return true;
    access_.revoke(key);
    return false;
}

bool MachineSession::submit_approved_cancel(RequestKey key, MachineIntent intent, Origin origin,
                                            std::uint64_t lifetime_ms, std::function<bool()> current) {
    if (!service_) return false;
    origin.session_id = access_.grant().session_id;
    auto grant = access_.issue_cancel(key, origin, intent, now_ms(), lifetime_ms, std::move(current));
    if (!grant) return false;
    if (enqueue({0, MachineRequestEvent{{key, std::move(intent), std::move(origin), std::move(*grant)}}}))
        return true;
    access_.revoke(key);
    return false;
}

bool MachineSession::submit_approved_stop(RequestKey key, MachineIntent intent, Origin origin,
                                         std::uint64_t lifetime_ms, std::function<bool()> current) {
    if (!service_) return false;
    origin.session_id = access_.grant().session_id;
    auto grant = access_.issue_stop(key, origin, intent, now_ms(), lifetime_ms, std::move(current));
    if (!grant) return false;
    if (enqueue({0, MachineRequestEvent{{key, std::move(intent), std::move(origin), std::move(*grant)}}}))
        return true;
    access_.revoke(key);
    return false;
}

std::uint64_t MachineSession::now_ms() const {
    return 1 + std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started_at_).count();
}

void MachineSession::cancel(RequestKey key) {
    access_.revoke(key);
    enqueue({0, CancelRequest{key}});
}

void MachineSession::poll(const EffectSink& sink) {
    if (!service_) return;
    drain(sink);
    serial_.poll();
    network_.poll();
    enqueue({0, Tick{}});
    drain(sink);
}

bool MachineSession::probe_transfer_idle(RequestKey firmware_key, RequestKey motion_key, RequestKey playback_key,
                                         std::uint64_t freshness_ms, const std::function<bool()>& still_current,
                                         const EffectSink& sink) {
    const auto session_id = access_.grant().session_id;
    if (!service_ || !still_current || !still_current() || freshness_ms == 0 ||
        session_id == 0 || motion_key.session_id != session_id || playback_key.session_id != session_id ||
        motion_key.request_id == 0 || playback_key.request_id == 0 || motion_key == playback_key)
        return false;

    const auto connected = [&] {
        return active_transport_ == TransportConfig::Kind::serial ? serial_.is_open() : network_.is_open();
    };
    if (!connected()) return false;
    const auto start = now_ms();
    const auto current = [&] { return still_current() && connected() && now_ms() - start < freshness_ms; };
    // A controller can restart between staging and publication. The service
    // verifies the exact version and faults the link on a mismatched reply.
    if (firmware_pinned_) {
        if (firmware_key.session_id != session_id || !firmware_key.request_id ||
            firmware_key == motion_key || firmware_key == playback_key) return false;
        const auto firmware = probe_query(firmware_key, "firmware_identity", current, sink);
        if (!firmware || !firmware->result.ok || firmware->delivery_state != DeliveryState::acknowledged)
            return false;
    }
    // The firmware check consumes the shared budget but cannot establish
    // motion freshness. Only a status observed after submission qualifies.
    const auto motion_started = now_ms();
    const auto motion = probe_query(motion_key, "status", current, sink);
    if (!motion || !motion->result.ok) return false;
    const auto playback_started = now_ms();
    const auto playback = probe_query(playback_key, "job_progress", current, sink);
    return playback && current() &&
        fresh_transfer_idle({motion_key, motion_started, *motion}, {playback_key, playback_started, *playback},
                            now_ms(), freshness_ms);
}

std::optional<MachineRequestCompleted> MachineSession::probe_query(
    RequestKey key, const char* kind, const std::function<bool()>& current, const EffectSink& sink) {
    if (!current()) return {};
    Origin origin;
    origin.service = Origin::Service::platform;
    MachineIntent intent;
    intent.kind = MachineIntent::Kind::query;
    intent.query_kind = kind;
    submit(key, std::move(intent), origin);
    std::optional<MachineRequestCompleted> completed;
    do {
        poll([&](MachineEffect effect) {
            auto* result = std::get_if<MachineRequestCompleted>(&effect);
            if (result && result->key == key) completed = std::move(*result);
            else sink(std::move(effect));
        });
        if (completed) return current() ? std::move(completed) : std::nullopt;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    } while (current());
    cancel(key);
    return {};
}

V2StagingResult MachineSession::transfer_program(const ProgramTransfer& request, const EffectSink& sink) {
    if (!service_ || transfer_origin_.empty() || !network_.is_open() ||
        !request.still_authorized || !request.still_authorized()) {
        return {{}, "Verified network controller authorization unavailable"};
    }
    const auto session_id = access_.grant().session_id;
    const auto& keys = request.query_keys;
    for (auto key = keys.begin(); key != keys.end(); ++key) {
        if (key->session_id != session_id || key->request_id == 0 ||
            std::find(keys.begin(), key, *key) != key) {
            return {{}, "Transfer query keys must be distinct within the active session"};
        }
    }
    const auto origin = transfer_origin_;
    const auto generation = channel_generation_;
    const auto current = [&] {
        return service_ && network_.is_open() && channel_generation_ == generation && request.still_authorized();
    };
    const auto current_after_poll = [&] {
        if (!current()) return false;
        poll(sink);
        return current();
    };
    auto check_started = now_ms();
    const V2WriteChecks checks{current_after_poll, [&] {
        return current() && now_ms() - check_started < request.freshness_ms;
    }, request.sent_bytes};
    if (!verify_command_installation(keys[0], request.installation_id, request.freshness_ms, current, sink))
        return {{}, "Controller command installation identity could not be verified for staging"};
    if (!probe_transfer_idle(keys[6], keys[1], keys[2], request.freshness_ms, current, sink)) {
        return {{}, "Controller is not confirmed idle for staging"};
    }
    if (!verify_v2_installation_file(origin, request.installation_id, current_after_poll))
        return {{}, "Controller HTTP installation identity could not be verified for staging"};
    const auto staged = stage_v2_program(origin, request.reviewed_bytes, checks);
    if (!staged.verified) return staged;
    check_started = now_ms();
    if (!verify_command_installation(keys[3], request.installation_id, request.freshness_ms, current, sink))
        return {staged.remote_path, "Controller command installation identity could not be verified for publication"};
    if (!probe_transfer_idle(keys[7], keys[4], keys[5], request.freshness_ms, current, sink)) {
        return {staged.remote_path, "Controller is not confirmed idle for publication"};
    }
    if (!verify_v2_installation_file(origin, request.installation_id, current_after_poll))
        return {staged.remote_path, "Controller HTTP installation identity could not be verified for publication"};
    return publish_v2_program(origin, staged, request.reviewed_bytes, checks);
}

bool MachineSession::verify_command_installation(
    RequestKey key, const std::string& installation_id, std::uint64_t freshness_ms,
    const std::function<bool()>& current, const EffectSink& sink) {
    if (!service_ || !current || !network_.is_open() || !freshness_ms || !key.request_id ||
        key.session_id != access_.grant().session_id || installation_id.empty()) return false;
    const auto started = now_ms();
    const auto within_deadline = [&] { return current() && now_ms() - started < freshness_ms; };
    const auto report = probe_query(key, "installation_identity", within_deadline, sink);
    if (!report || !report->result.ok || report->delivery_state != DeliveryState::acknowledged) return false;
    const auto* fields = std::get_if<JsonValue::Object>(&report->result.value.data);
    if (!fields) return false;
    const auto field = fields->find("installation_id");
    if (field == fields->end()) return false;
    const auto* observed = std::get_if<std::string>(&field->second.data);
    return observed && *observed == installation_id;
}

Result<void> MachineSession::verify_program_for_selection(
    const ProgramSelectionPreflight& request, std::optional<int> media_file, const EffectSink& sink) {
    if (!selection_connection_current(media_file) ||
        !request.still_authorized || !request.still_authorized())
        return Result<void>::failure(sc_error("permission_denied", "Verified controller authorization unavailable"));

    const auto session_id = access_.grant().session_id;
    const auto& keys = request.query_keys;
    for (auto key = keys.begin(); key != keys.end(); ++key) {
        if (key->session_id != session_id || key->request_id == 0 ||
            std::find(keys.begin(), key, *key) != key)
            return Result<void>::failure(sc_error("invalid_request", "Selection query keys must be distinct within the active session"));
    }

    const auto origin = transfer_origin_;
    const auto generation = channel_generation_;
    const auto started = now_ms();
    const auto current = [&] {
        return channel_generation_ == generation && selection_connection_current(media_file) &&
               now_ms() - started < request.freshness_ms && request.still_authorized();
    };
    const auto current_after_poll = [&] {
        if (!current()) return false;
        poll(sink);
        return current();
    };
    if (media_file) {
        if (!matches_reviewed_controller_media(*media_file, request.reviewed_size, request.reviewed_sha256, current))
            return Result<void>::failure(sc_error("program_unverified", "Controller media does not match the active review"));
    } else {
        if (!verify_command_installation(keys[0], request.installation_id, request.freshness_ms, current, sink) ||
            !verify_v2_installation_file(origin, request.installation_id, current_after_poll))
            return Result<void>::failure(sc_error("controller_unverified", "Controller installation identity changed before selection"));
        if (!verify_v2_published_program_digest(origin, request.published_path, request.reviewed_size,
                                               request.reviewed_sha256, current_after_poll))
            return Result<void>::failure(sc_error("program_unverified", "Published file does not match the active review"));
    }
    if (!probe_transfer_idle(keys[3], keys[1], keys[2], request.freshness_ms, current, sink))
        return Result<void>::failure(sc_error("busy", "Controller is not confirmed idle for selection"));
    return Result<void>::success();
}

bool MachineSession::selection_connection_current(std::optional<int> media_file) const {
    if (!service_) return false;
    if (media_file)
        return active_transport_ == TransportConfig::Kind::serial &&
               serial_.matches_read_only_usb_file(*media_file);
    return !transfer_origin_.empty() && network_.is_open();
}

bool MachineSession::matches_reviewed_controller_media(int file, std::size_t size,
                                                       std::string_view sha256,
                                                       const std::function<bool()>& still_current) const {
    if (sha256.size() != 64 || !serial_.matches_read_only_usb_file(file)) return false;
    const auto bytes = read_reviewed_program_file(file, size, still_current);
    return bytes && still_current() && detail::sha256(*bytes) == sha256 && still_current() &&
           serial_.matches_read_only_usb_file(file);
}

MachineRequestCompleted MachineSession::select_verified_program(
    const ProgramSelectionPreflight& request, RequestKey open_key, Origin origin, const EffectSink& sink) {
    if (open_key.session_id != access_.grant().session_id || open_key.request_id == 0 ||
        std::find(request.query_keys.begin(), request.query_keys.end(), open_key) != request.query_keys.end())
        return {open_key, Result<JsonValue>::failure(sc_error("invalid_request", "Invalid selection request key")),
                DeliveryState::not_sent, {}};
    const auto generation = channel_generation_;
    const SelectionFile file{request.controller_media_mount ?
        open_controller_media_file(*request.controller_media_mount, request.published_path) : -1};
    struct stat reviewed {};
    if (request.controller_media_mount &&
        (file.descriptor < 0 || fstat(file.descriptor, &reviewed) != 0 || !S_ISREG(reviewed.st_mode)))
        return {open_key, Result<JsonValue>::failure(sc_error("program_unverified", "Controller media file could not be opened")),
                DeliveryState::not_sent, {}};
    const auto media_file = request.controller_media_mount ? std::optional<int>(file.descriptor) : std::nullopt;
    const auto preflight_at = now_ms();
    const auto preflight = verify_program_for_selection(request, media_file, sink);
    if (!preflight.ok)
        return {open_key, Result<JsonValue>::failure(preflight.error), DeliveryState::not_sent, {}};

    const auto current = [&] {
        if (channel_generation_ != generation || !selection_connection_current(media_file) ||
            !request.still_authorized()) return false;
        if (!request.controller_media_mount) return true;
        // An open descriptor can survive removal or replacement of its path.
        const SelectionFile named{open_controller_media_file(*request.controller_media_mount,
                                                             request.published_path)};
        return named.descriptor >= 0 && matches_program_revision(named.descriptor, reviewed) &&
               serial_.matches_read_only_usb_file(named.descriptor) && request.still_authorized();
    };
    origin.session_id = open_key.session_id;
    const auto before_selection = [&] {
        return current() && now_ms() - preflight_at < request.freshness_ms;
    };
    auto grant = access_.issue_selection(open_key, origin, request.published_path, now_ms(), before_selection);
    if (!grant)
        return {open_key, Result<JsonValue>::failure(sc_error("permission_denied", "Selection approval expired")),
                DeliveryState::not_sent, {}};
    MachineIntent intent;
    intent.kind = MachineIntent::Kind::job_select;
    intent.path = request.published_path;
    if (!enqueue({0, MachineRequestEvent{{open_key, std::move(intent), std::move(origin),
                                          std::move(*grant), request.reviewed_size}}})) {
        access_.revoke(open_key);
        return {open_key, Result<JsonValue>::failure(sc_error("queue_full", "Selection was not queued")),
                DeliveryState::not_sent, {}};
    }

    const auto started = now_ms();
    while (current() && now_ms() - started < request.freshness_ms) {
        std::optional<MachineRequestCompleted> completed;
        poll([&](MachineEffect effect) {
            auto* result = std::get_if<MachineRequestCompleted>(&effect);
            if (result && result->key == open_key) completed = std::move(*result);
            else sink(std::move(effect));
        });
        if (completed && current()) return std::move(*completed);
        if (completed) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    cancel(open_key);
    return {open_key, Result<JsonValue>::failure(sc_error("selection_unconfirmed", "Controller file selection is unconfirmed")),
            DeliveryState::outcome_unknown, {}};
}

void MachineSession::shutdown(const EffectSink& sink) {
    if (!service_) return;
    access_.revoke_all();
    enqueue({0, Shutdown{}});
    drain(sink);
    if (service_) service_->dispose();
    service_.reset();
}

void MachineSession::drain(const EffectSink& sink) {
    while (service_ && (!events_.empty() || overflow_)) {
        MachineEvent event;
        if (overflow_) {
            access_.revoke_all();
            events_.clear();
            overflow_ = false;
            event.data = Shutdown{};
            sink(Diagnostic{sc_error("queue_full", "Machine session event queue overflowed")});
        } else {
            event = std::move(events_.front());
            events_.pop_front();
        }
        event.now_ms = now_ms();
        if (std::holds_alternative<TransportClosed>(event.data)) access_.revoke_all();
        if (const auto* transport_error = std::get_if<TransportError>(&event.data);
            transport_error && transport_error->delivery_state == DeliveryState::not_sent &&
            profile_open_error(transport_error->error.code))
            sink(Diagnostic{transport_error->error});
        auto result = service_->dispatch(event);
        if (!result.ok) {
            sink(Diagnostic{result.error});
            continue;
        }
        for (auto& effect : result.value) {
            if (auto* open = std::get_if<OpenTransport>(&effect)) {
                ++channel_generation_;
                active_transport_ = open->config.kind;
                transfer_origin_.clear();
                ParsedUrl endpoint;
                std::string error;
                if (smoothieware_v2_ && active_transport_ == TransportConfig::Kind::websocket &&
                    parse_url(open->config.url, "ws", endpoint, error) && endpoint.path == "/command") {
                    transfer_origin_ = "http://" + endpoint.host + ":" + std::to_string(endpoint.port);
                }
                if (active_transport_ == TransportConfig::Kind::serial) serial_.open(*open);
                else network_.open(*open);
            } else if (auto* write = std::get_if<WriteBytes>(&effect)) {
                serial_.write(*write);
            } else if (auto* http = std::get_if<HttpRequest>(&effect)) {
                network_.http(*http);
            } else if (auto* ws = std::get_if<WebsocketSend>(&effect)) {
                network_.websocket_send(*ws);
            } else if (auto* close = std::get_if<CloseTransport>(&effect)) {
                ++channel_generation_;
                transfer_origin_.clear();
                access_.revoke_all();
                const bool serial = active_transport_ == TransportConfig::Kind::serial;
                const bool open = serial ? serial_.is_open() : network_.is_open();
                if (open && serial) {
                    serial_.close(*close);
                } else if (open) {
                    network_.close(*close);
                } else {
                    // Failed opens can leave no descriptor to close. The service
                    // still needs confirmation before it can retire the channel.
                    const auto already_closed = std::any_of(events_.begin(), events_.end(), [&](const MachineEvent& pending) {
                        const auto* closed = std::get_if<TransportClosed>(&pending.data);
                        return closed && closed->key == close->key;
                    });
                    if (!already_closed) enqueue({0, TransportClosed{close->key}});
                }
            } else {
                if (const auto* completed = std::get_if<MachineRequestCompleted>(&effect))
                    access_.revoke(completed->key);
                sink(std::move(effect));
            }
        }
    }
}

} // namespace smoothie_control::linux_host
