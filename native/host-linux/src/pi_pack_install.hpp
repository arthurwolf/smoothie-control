#pragma once

#include "pi_record_write.hpp"
#include "pi_control_activation.hpp"
#include <atomic>
#include <chrono>
#include <future>
#include <memory>

namespace smoothie_control::linux_host {

// The pack is staged in data/screens/incoming/<id> on the same volume as
// data/screens/src. Neither review nor publication changes the boot choice.
struct PiPackOffer {
    std::string folder, version, digest;
    PiRecordDirectory::Identity volume{}, data{}, screens{}, incoming{}, source{}, pack{};
    std::size_t files = 0, bytes = 0;
    bool same(const PiPackOffer& other) const;
};

struct PiPackResult {
    std::string message;
    std::optional<PiPackOffer> offer;
    bool published = false;
};

PiPackResult inspect_pi_pack(const std::string& root, const std::optional<PiPackOffer>& confirmed,
                             const std::atomic_bool& canceled);

class PiPackInstall {
public:
    using Clock = std::chrono::steady_clock;
    ~PiPackInstall() { retire(); }
    bool pending() const { return task_.valid(); }
    bool reviewing() const { return offer_.has_value(); }
    bool owns(U32 runtime, U32 screen) const { return owner_ == runtime && screen_ == screen; }
    void presented(U32 runtime, const RenderFrame& frame, Clock::time_point now);
    void observe(const InputEvent& input, std::optional<Clock::time_point> stamp) {
        if (reviewing()) activation_.observe(input, stamp);
    }
    void retire();
    bool begin(const std::string& root, U32 runtime, U32 screen, bool install,
               Clock::time_point activated);
    static bool fresh(Clock::time_point reviewed, Clock::time_point activated, Clock::time_point now) {
        return reviewed < activated && activated <= now && now - reviewed < std::chrono::seconds(60);
    }
    bool poll();
    JsonValue state() const;
private:
    std::future<PiPackResult> task_;
    std::shared_ptr<std::atomic_bool> canceled_;
    std::optional<PiPackOffer> offer_;
    std::string message_;
    U32 owner_ = 0, screen_ = 0;
    bool installing_ = false;
    Clock::time_point reviewed_{};
    PiControlActivation activation_;
};
} // namespace smoothie_control::linux_host
