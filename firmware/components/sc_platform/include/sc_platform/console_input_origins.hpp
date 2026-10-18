#pragma once
// Remembers which console request injected each queued platform input, so the
// navigation trace can name the input that caused a screen change.
//
// The debug console admits an input and queues it for the scheduler; the
// scheduler dispatches it later, in queue order. Only the console produces
// inputs from the `platform` source, so one first-in first-out list of request
// ids, with one entry per queued platform input, lines up exactly with the
// platform inputs the scheduler dispatches:
//   * `queued` is called once per platform input that entered the queue, with
//     the console request id, or 0 when the input has no console request (for
//     example the pointer cancel the console synthesizes when it is disabled);
//   * `dispatched` is called once per platform input taken from the queue and
//     returns its request id, if it has one.
//
// Invariant: entries are never skipped, so alignment cannot drift. When more
// than `capacity` inputs are outstanding the oldest entry is discarded; the
// matching input is then dispatched without an origin and later inputs would be
// misattributed, which the capacity (far above the event queue depth) makes
// practically unreachable. Scheduler task only; no locking.
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>

namespace smoothie_control::platform {

class ConsoleInputOrigins {
  public:
    static constexpr size_t capacity = 64;

    /** A platform input entered the scheduler queue; `console_request_id` is 0 when it has none. */
    void queued(uint64_t console_request_id) {
        if (ids_.size() == capacity)
            ids_.pop_front();
        ids_.push_back(console_request_id);
    }

    /** The next queued platform input is being dispatched; its console request id, if any. */
    std::optional<uint64_t> dispatched() {
        if (ids_.empty())
            return std::nullopt;
        const auto id = ids_.front();
        ids_.pop_front();
        if (!id)
            return std::nullopt;
        return id;
    }

    size_t outstanding() const { return ids_.size(); }

  private:
    std::deque<uint64_t> ids_;
};

} // namespace smoothie_control::platform
