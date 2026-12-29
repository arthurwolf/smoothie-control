#pragma once

#include "read_only_machine_access.hpp"
#include "../transport/network_transport.hpp"
#include "../transport/serial_transport.hpp"
#include "../transport/smoothieware_v2_staging.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <deque>
#include <memory>

namespace smoothie_control::linux_host {

// Preserve actionable setup errors before the portable service generalizes
// transport failures. Never forward arbitrary diagnostics to profile content.
inline bool profile_open_error(const std::string& code) {
    return code == "controller_identity_mismatch" || code == "console_unknown" ||
           code == "invalid_transport" || code == "transport_busy" || code == "transport_unavailable";
}

// Single-owner machine session. Run it on the controller I/O thread because
// opening a network channel and writing to a transport can block.
class MachineSession final {
public:
    using EffectSink = std::function<void(MachineEffect)>;
    explicit MachineSession(U32 session_id, const TransportLimits& limits,
                            std::optional<std::string> expected_usb_serial = {},
                            const std::atomic<bool>* stopping = nullptr);
    ~MachineSession();

    Result<void> start(MachineConfig config);
    void submit(RequestKey key, MachineIntent intent, Origin origin);
    bool submit_approved_pause(RequestKey key, MachineIntent intent, Origin origin,
                               std::uint64_t lifetime_ms = operator_pause_lifetime_ms,
                               std::function<bool()> current = {});
    bool submit_approved_cancel(RequestKey key, MachineIntent intent, Origin origin,
                                std::uint64_t lifetime_ms, std::function<bool()> current);
    bool submit_approved_stop(RequestKey key, MachineIntent intent, Origin origin,
                              std::uint64_t lifetime_ms = operator_pause_lifetime_ms,
                              std::function<bool()> current = {});
    void cancel(RequestKey key);
    void poll(const EffectSink& sink);
    // Recheck the installation on the current command channel before a file operation.
    bool verify_command_installation(RequestKey key, const std::string& installation_id,
                                     std::uint64_t freshness_ms, const std::function<bool()>& current,
                                     const EffectSink& sink);
    // Called by the I/O owner with three newly allocated request keys.
    bool probe_transfer_idle(RequestKey firmware_key, RequestKey motion_key, RequestKey playback_key,
                             std::uint64_t freshness_ms, const std::function<bool()>& still_current,
                             const EffectSink& sink);
    struct ProgramTransfer {
        const Bytes& reviewed_bytes;
        const std::string& installation_id;
        std::array<RequestKey, 8> query_keys;
        std::uint64_t freshness_ms;
        const std::function<bool()>& still_authorized;
        std::function<void(std::size_t)> sent_bytes{};
    };
    // The I/O owner reserves exclusive access before calling this method.
    // Authorization must bind the actual controller and revoke on operator or profile changes.
    V2StagingResult transfer_program(const ProgramTransfer& request, const EffectSink& sink);
    struct ProgramSelectionPreflight {
        const std::string& published_path;
        std::size_t reviewed_size;
        std::string_view reviewed_sha256;
        const std::string& installation_id;
        std::array<RequestKey, 4> query_keys;
        std::uint64_t freshness_ms;
        const std::function<bool()>& still_authorized;
        // The mount name is relative to /run/smoothie-media.
        std::optional<std::string> controller_media_mount = {};
    };
    // The caller must hold the worker reservation through the subsequent selection.
    MachineRequestCompleted select_verified_program(const ProgramSelectionPreflight& request, RequestKey open_key,
                                                    Origin origin, const EffectSink& sink);
    void shutdown(const EffectSink& sink);

    std::chrono::steady_clock::time_point clock_origin() const { return started_at_; }
private:
    Result<void> verify_program_for_selection(const ProgramSelectionPreflight& request,
                                              std::optional<int> media_file, const EffectSink& sink);
    bool selection_connection_current(std::optional<int> media_file) const;
    bool matches_reviewed_controller_media(int file, std::size_t size, std::string_view sha256,
                                           const std::function<bool()>& still_current) const;
    std::optional<MachineRequestCompleted> probe_query(
        RequestKey key, const char* kind, const std::function<bool()>& current, const EffectSink& sink);
    bool enqueue(MachineEvent event);
    std::uint64_t now_ms() const;
    void drain(const EffectSink& sink);
    std::deque<MachineEvent> events_;
    MachineSessionAccess access_;
    TransportLimits limits_;
    SerialTransport serial_;
    NetworkTransport network_;
    std::unique_ptr<MachineService> service_;
    std::chrono::steady_clock::time_point started_at_ = std::chrono::steady_clock::now();
    TransportConfig::Kind active_transport_ = TransportConfig::Kind::serial;
    std::string transfer_origin_;
    bool firmware_pinned_ = false;
    bool smoothieware_v2_ = false;
    std::uint64_t channel_generation_ = 0;
    bool overflow_ = false;
};

} // namespace smoothie_control::linux_host
