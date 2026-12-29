#pragma once
#include "guest_channel.hpp"
#include "../../plugins/src/internal.hpp"
#include <chrono>
#include <sys/types.h>

namespace smoothie_control::linux_host::guest {

// Owned by a single plugin dispatch worker. No spawn, I/O or waitpid on the
// renderer thread. One session and one outstanding export per child.
class Process final : public plugins::Engine {
    using Clock = std::chrono::steady_clock;
    const std::string executable_;
    int socket_ = -1;
    pid_t pid_ = -1;
    U32 session_ = 0;
    U32 last_service_call_ = 0;
    U32 wire_sequence_ = 0;
    U32 grants_revision_ = 0;
    U32 next_operation_ = 1;
    Kind method_{};
    bool disposed_ = false, allowed_ = false;
    plugins::Budgets limits_;
    std::optional<RequestKey> call_;
    Clock::time_point deadline_;
    std::deque<PluginEvent> events_;

    bool spawn();
    void close_child() noexcept;
    Result<void> send(Message message);
    void fail(std::string code);
public:
    explicit Process(std::string executable) : executable_(std::move(executable)) {}
    ~Process() override { close_child(); }
    Process(const Process&) = delete;
    Process& operator=(const Process&) = delete;
    bool hard_interruption_supported() const noexcept override { return true; }
    Result<void> load(plugins::EngineLoad load) override;
    Result<void> call(plugins::EngineCall call) override;
    void grants(U32 session, const PluginCapabilitySnapshot& value) override;
    bool terminate(U32 session) override;
    bool dispose() noexcept override;
    void pump() override;
    bool busy() const { return call_.has_value(); }
    // Called on the dispatch worker after draining completed calls.
    bool alive() const noexcept;
    std::optional<PluginEvent> take();
};
} // namespace smoothie_control::linux_host::guest
