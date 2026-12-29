#pragma once

#include <smoothie_control/contracts.hpp>
#include <chrono>
#include <optional>
#include <utility>

namespace smoothie_control::linux_host {

// A controller, screen or review can change between press and release.
// Only grant one activation for a contact begun after its first paint.
class PiControlActivation {
    using Stamp = std::chrono::steady_clock::time_point;
    std::optional<Stamp> painted_, approved_, consumed_;
    std::optional<std::pair<I32, Stamp>> contact_;
public:
    void presented(Stamp now) {
        if (!painted_) painted_ = now;
    }
    void observe(const InputEvent& input, std::optional<Stamp> stamp) {
        using Kind = InputEvent::Kind;
        approved_.reset();
        const bool fresh = stamp && painted_ && *stamp > *painted_ &&
                           (!consumed_ || *stamp > *consumed_) && !input.repeat;
        if (input.kind == Kind::pointer_down || input.kind == Kind::pointer_cancel)
            contact_.reset();
        if (input.kind == Kind::pointer_down && fresh && input.source == InputEvent::Source::touch)
            contact_ = std::make_pair(input.id, *stamp);
        if (input.kind == Kind::pointer_up) {
            const auto prior = std::exchange(contact_, std::nullopt);
            if (fresh && input.source == InputEvent::Source::touch && prior &&
                prior->first == input.id && prior->second <= *stamp) approved_ = stamp;
        }
        if (fresh && input.kind == Kind::activate && input.source == InputEvent::Source::keyboard)
            approved_ = stamp;
    }
    bool consume(Stamp stamp) {
        if (std::exchange(approved_, std::nullopt) != stamp) return false;
        consumed_ = stamp;
        return true;
    }
};

class PiScreenActivation {
    using Stamp = std::chrono::steady_clock::time_point;
    PiControlActivation press_;
    U32 runtime_ = 0, screen_ = 0;
    std::uint64_t generation_ = 0;
    bool alarm_ = false;

    bool owns(U32 runtime, std::optional<U32> screen, std::uint64_t generation, bool alarm) const {
        return runtime && runtime == runtime_ && screen_ && screen == screen_ && generation == generation_ && alarm == alarm_;
    }
public:
    void presented(U32 runtime, std::optional<U32> screen, std::uint64_t generation, Stamp now, bool alarm = false) {
        if (owns(runtime, screen, generation, alarm)) return;
        runtime_ = runtime;
        screen_ = screen.value_or(0);
        generation_ = generation;
        alarm_ = alarm;
        press_ = {};
        press_.presented(now);
    }
    bool activate(const InputEvent& input, std::optional<Stamp> stamp, U32 runtime,
                  std::optional<U32> screen, std::uint64_t generation, bool alarm = false) {
        if (!owns(runtime, screen, generation, alarm)) {
            *this = {};
            return false;
        }
        press_.observe(input, stamp);
        return stamp && press_.consume(*stamp);
    }
};
} // namespace smoothie_control::linux_host
