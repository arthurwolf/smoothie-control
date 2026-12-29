#pragma once

#include "read_only_machine_access.hpp"
#include <chrono>
#include <optional>
#include <utility>

namespace smoothie_control::linux_host {

// The host owns the confirmation. It is not a request from the screen pack.
// Capture the exact loaded screen, not just its recyclable instance number.
class PiProbePrompt {
public:
    using Clock = std::chrono::steady_clock;
    using Stamp = Clock::time_point;
    PiProbePrompt(U32 runtime, const RuntimeSnapshot& screen, std::uint64_t generation, Stamp opened)
        : runtime_(runtime), session_(screen.session_id), screen_(screen.screen_instance_id.value_or(0)),
          interface_(screen.interface_id.value_or("")), path_(screen.screen_path.value_or("")),
          source_(screen.screen_source_sha256.value_or("")), generation_(generation), opened_(opened) {}

    bool current(U32 runtime, const RuntimeSnapshot& screen, std::uint64_t generation, Stamp now) const {
        return runtime_ && runtime == runtime_ && session_ && session_ == screen.session_id &&
            screen_ && screen_ == screen.screen_instance_id && !screen.shutdown &&
            !interface_.empty() && screen.interface_id == interface_ && !path_.empty() &&
            screen.screen_path == path_ && !source_.empty() && screen.screen_source_sha256 == source_ &&
            generation_ && generation == generation_ && now >= opened_ && now - opened_ < std::chrono::seconds(60);
    }

    void presented(Stamp now) {
        if (!presented_ && now >= opened_) presented_ = now;
    }

    // Reject buffered input from before the dialog's first paint. The renderer
    // also checks that the touch starts and ends on the same visible choice.
    bool activation(const InputEvent& input, std::optional<Stamp> observed, Stamp now) {
        using Kind = InputEvent::Kind;
        const bool fresh = observed && presented_ && *observed > *presented_ && !input.repeat &&
            remaining_operator_time(*observed, now).count() > 0;
        if (input.kind == Kind::pointer_down) {
            contact_.reset();
            if (fresh && input.source == InputEvent::Source::touch)
                contact_ = std::make_pair(input.id, *observed);
            return false;
        }
        if (input.kind == Kind::pointer_cancel) contact_.reset();
        if (input.kind == Kind::pointer_up) {
            const auto contact = std::exchange(contact_, std::nullopt);
            return fresh && contact && input.source == InputEvent::Source::touch &&
                   contact->first == input.id && *observed >= contact->second;
        }
        return fresh && input.kind == Kind::activate && input.source == InputEvent::Source::keyboard;
    }

private:
    U32 runtime_, session_, screen_;
    std::string interface_, path_, source_;
    std::uint64_t generation_;
    Stamp opened_;
    std::optional<Stamp> presented_;
    std::optional<std::pair<I32, Stamp>> contact_;
};

} // namespace smoothie_control::linux_host
