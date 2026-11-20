#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>

namespace smoothie_control::platform {
// Scheduler-owned startup retry state. Worker completions are delivered by the scheduler.
class WifiStartupRetry {
public:
    enum class Result { success, transient_failure, invalid_configuration };
    static Result classify(bool ok, std::string_view code, bool enabled, bool paused) {
        if (ok || (code == "network_connect_retrying" && enabled && !paused)) return Result::success;
        if (code == "network_config_invalid") return Result::invalid_configuration;
        return Result::transient_failure;
    }
    struct Attempt { uint64_t revision; uint64_t token; };
    void changed(uint64_t due, bool scan) {
        ++revision_;
        deadline_ = due;
        attempts_ = 0;
        pending_scan_ = scan;
        scan_ready_ = false;
    }
    uint64_t revision() const { return revision_; }
    bool pending_scan() const { return pending_scan_; }
    bool scheduled() const { return deadline_ != 0; }
    bool due(uint64_t now) const { return !in_flight_ && deadline_ && now >= deadline_; }
    Attempt submitted() { in_flight_ = true; deadline_ = 0; active_token_ = ++next_token_; return {revision_, active_token_}; }
    bool current(Attempt attempt) const { return in_flight_ && attempt.token == active_token_ && attempt.revision == revision_; }
    void completed(Attempt attempt, Result result, uint64_t now) {
        if (!in_flight_ || attempt.token != active_token_) return;
        in_flight_ = false;
        if (attempt.revision != revision_) return;
        if (result == Result::success) {
            attempts_ = 0;
            scan_ready_ = pending_scan_;
            pending_scan_ = false;
        } else if (result == Result::transient_failure) {
            deadline_ = now + std::min<uint64_t>(1000ULL << std::min(attempts_, 5U), 30000);
            ++attempts_;
        } else {
            pending_scan_ = false;
        }
    }
    bool take_scan() { const bool ready = scan_ready_; scan_ready_ = false; return ready; }
private:
    uint64_t revision_ = 0, deadline_ = 0, next_token_ = 0, active_token_ = 0;
    unsigned attempts_ = 0;
    bool in_flight_ = false, pending_scan_ = false, scan_ready_ = false;
};
}
