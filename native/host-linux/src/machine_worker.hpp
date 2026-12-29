#pragma once

#include "machine_session.hpp"
#include "pi_probe_owner.hpp"

#include <atomic>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

namespace smoothie_control::linux_host {

class MachineWorker final {
public:
    explicit MachineWorker(MachineConfig config, std::optional<std::string> expected_usb_serial = {},
                           std::optional<std::string> expected_installation_id = {},
                           std::optional<std::string> program_state_directory = {});
    ~MachineWorker();

    bool submit(MachineRequestEffect request, U32 screen_runtime,
                std::optional<std::chrono::steady_clock::time_point> activation = {});
    struct LibraryProgram {
        std::string directory;
        std::string filename;
        std::size_t reviewed_size;
    };
    struct TransferRequest {
        std::variant<Bytes, LibraryProgram> program;
        std::string expected_program_sha256;
        U32 screen_runtime;
        std::chrono::steady_clock::time_point activation;
        // Host-owned binding check, invoked on the I/O thread. Must be thread-safe.
        std::function<bool()> controller_binding_current;
    };
    bool submit_transfer(TransferRequest request);
    struct SelectionRequest {
        std::string reviewed_sha256;
        std::size_t reviewed_bytes;
        U32 screen_runtime;
        Origin origin;
        std::chrono::steady_clock::time_point activation;
        std::function<bool()> controller_binding_current;
        struct ControllerMedia {
            std::string mount;
            std::string path;
        };
        std::optional<ControllerMedia> controller_media = {};
    };
    bool submit_selection(SelectionRequest request);
    void revoke_operator_requests();
    bool set_connection_enabled(bool enabled);
    bool apply_connection_review(const ConnectionReview& review, const std::optional<MachineSnapshot>& displayed);
    bool retry_connection(std::uint64_t expected_generation);
    void request_stop();
    void cancel(RequestKey key, U32 screen_runtime);
    void retire_runtime(U32 screen_runtime);
    struct Completion {
        U32 screen_runtime;
        CoreMachineCompleted event;
        std::optional<std::uint64_t> observation_generation{};
    };
    struct TransferCompletion {
        U32 screen_runtime;
        std::uint64_t connection_generation;
        V2StagingResult result;
        std::string reviewed_sha256;
        std::size_t reviewed_bytes;
    };
    struct Updates {
        std::optional<MachineSnapshot> snapshot;
        std::optional<JsonValue> controller_identity;
        std::deque<Completion> completions;
        std::optional<std::pair<std::size_t, std::size_t>> upload_bytes;
        std::optional<TransferCompletion> transfer_result;
        std::optional<MachineRequestCompleted> selection_result;
        std::optional<std::string> reviewed_selection_path;
        std::optional<std::string> program_recovery;
        std::uint64_t connection_generation = 0;
        bool stopped = false;
        std::optional<std::chrono::steady_clock::time_point> status_time;
        void retire_program_results();
        void retire_stale_observations();
    };
    Updates take_updates();
    std::optional<ProbeControllerBinding> probe_binding(std::uint64_t generation, const MachineSnapshot& displayed);

private:
    bool set_connection_enabled_locked(bool enabled);
    struct Pending {
        U32 screen_runtime;
        RequestKey key;
        bool canceled = false;
        std::optional<std::chrono::steady_clock::time_point> activation;
        std::uint64_t connection_generation = 0;
        bool observation = false;
    };
    void run(MachineConfig config, std::optional<std::string> expected_usb_serial,
             std::optional<std::string> expected_installation_id);
    void consume(MachineEffect effect, std::optional<JsonValue> identity = std::nullopt);

    static constexpr std::size_t capacity = 32;
    std::mutex mutex_;
    std::condition_variable ready_;
    std::atomic<bool> stopping_{false};
    bool stopped_ = false;
    bool available_ = true;
    bool connection_enabled_ = true;
    bool connection_changed_ = false;
    bool disconnect_requested_ = false;
    bool pinned_usb_connection_verified_ = false;
    std::uint64_t connection_generation_ = 0;
    // Both sides use the evdev monotonic clock. A queued press must not
    // acquire authority from a connection the panel had not yet received.
    std::uint64_t delivered_generation_ = 0;
    std::chrono::steady_clock::time_point delivered_at_{};
    bool current_activation(std::chrono::steady_clock::time_point activation) const {
        return connection_generation_ == delivered_generation_ && activation > delivered_at_;
    }
    // Portable service wire request numbers start at the high bit.
    static constexpr U32 first_wire_request = 0x80000000;
    U32 next_request_ = 1;
    std::map<RequestKey, Pending> pending_;
    std::deque<MachineRequest> requests_;
    std::deque<RequestKey> cancellations_;
    std::optional<TransferRequest> queued_transfer_;
    std::optional<SelectionRequest> queued_selection_;
    std::optional<TransferCompletion> verified_publication_;
    std::optional<U32> transfer_runtime_;
    bool transfer_revoked_ = false;
    bool transfer_connection_verified_ = false;
    Updates updates_;
    std::optional<std::chrono::steady_clock::time_point> session_origin_;
    ProbeControllerBinding probe_binding_;
    std::uint64_t probe_verified_at_ = 0, probe_freshness_ms_ = 0;
    const std::optional<std::string> program_state_directory_;
    std::thread thread_;
};

} // namespace smoothie_control::linux_host
