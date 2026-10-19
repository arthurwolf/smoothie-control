#pragma once
#include "base.hpp"
#include <array>
#include <atomic>
#include <driver/gpio.h>
#include <freertos/queue.h>
#include <freertos/task.h>
namespace smoothie_control::platform {

/** One level change of a button pin, stamped by the GPIO interrupt when it happened. */
struct ButtonEdge {
    uint64_t at = 0;
    int pin = -1;
    bool level = false;
};

/**
 * Interrupt-driven capture of button pin edges.
 *
 * Ownership and threading:
 *  - The GPIO interrupt service is the only producer. Its handler does no
 *    allocation, logging or core calls; it timestamps the edge and queues it.
 *  - One consumer (the UI scheduler task) drains with pop().
 *  - Every edge also notifies the task given to wake_on(), so a scheduler that
 *    sleeps in ulTaskNotifyTake handles it at once instead of at its next turn.
 *  - The queue is bounded. When it is full the newest edge is dropped and a
 *    one-slot overflow flag is raised instead; the consumer learns of the loss
 *    through take_overflow() and must treat every button as unobserved.
 *
 * Teardown: detach() removes the handlers and uninstalls the interrupt
 * service, which waits for any running handler, before the queues are freed.
 * A capture that is still attached must not be destroyed.
 */
class ButtonEdgeCapture {
public:
    static constexpr unsigned capacity = 63;
    static constexpr int highest_pin = 48;

    ButtonEdgeCapture() = default;
    ButtonEdgeCapture(const ButtonEdgeCapture&) = delete;
    ButtonEdgeCapture& operator=(const ButtonEdgeCapture&) = delete;

    /** Starts capturing both edges of a pin, creating the queues and interrupt service on first use. */
    Status attach(int pin);
    /**
     * Counts falling edges of a pin (an active-low interrupt line) instead of queueing them. Shares the interrupt
     * service with attach(), which a second owner could not install.
     */
    Status attach_activity(int pin);
    /** Falling edges counted by attach_activity() pins; wraps, so compare for inequality only. */
    uint32_t activity_edges() const { return activity_edges_.load(std::memory_order_relaxed); }
    /** Task notified from every captured edge; set it before attaching, null stops notifying. */
    void wake_on(TaskHandle_t task) { wake_task_.store(task); }
    /** Edges waiting to be consumed. */
    unsigned pending() const;
    /** Removes the oldest edge; false when none is waiting. */
    bool pop(ButtonEdge& edge);
    /**
     * Consumes the overflow flag. On overflow every queued edge is discarded
     * as well, because the missing edge makes the remaining order unusable.
     */
    bool take_overflow();
    /** Discards queued edges without touching the overflow flag. */
    void discard();
    /** Releases handlers, interrupt service and queues. Safe to call again after a failure. */
    Status detach();

private:
    struct PinContext {
        ButtonEdgeCapture* owner = nullptr;
        int pin = -1;
        bool attached = false;
        bool activity = false;
    };
    static void on_edge(void* context);
    Status attach_pin(int pin, bool activity);

    QueueHandle_t edges_ = nullptr;
    QueueHandle_t overflow_ = nullptr;
    std::array<PinContext, highest_pin + 1> contexts_{};
    std::atomic<uint32_t> activity_edges_{0};
    std::atomic<TaskHandle_t> wake_task_{nullptr};
    bool service_owned_ = false;
};

}  // namespace smoothie_control::platform
