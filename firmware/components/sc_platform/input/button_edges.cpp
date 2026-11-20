#include "sc_platform/button_edges.hpp"
#include <esp_attr.h>
namespace smoothie_control::platform {

// The edge handler and everything it calls must live in internal RAM and the service must be installed with the IRAM
// flag: otherwise the CPU defers the interrupt for the whole time the flash cache is disabled (settings, OTA and
// storage writes), and a press that starts and ends in that window reaches the handler only as a lone "released" edge.
void IRAM_ATTR ButtonEdgeCapture::on_edge(void* context) {
    auto& pin = *static_cast<PinContext*>(context);
    auto& self = *pin.owner;
    if (pin.activity) {
        self.activity_edges_.fetch_add(1, std::memory_order_relaxed);
    } else {
        const int64_t micros = esp_timer_get_time();
        const ButtonEdge edge{micros <= 0 ? 0 : uint64_t(micros / 1000), pin.pin, bool(gpio_get_level(gpio_num_t(pin.pin)))};
        pin.statistics.record(uint32_t(micros), edge.level);
        pin.queued_level.store(edge.level ? 1 : 0, std::memory_order_relaxed);
        pin.queued_at_ms.store(uint32_t(edge.at), std::memory_order_relaxed);
        self.log_.record('i', pin.pin, edge.level, uint32_t(edge.at));
        if (xQueueSendFromISR(self.edges_, &edge, nullptr) != pdTRUE) {
            self.dropped_edges_.fetch_add(1, std::memory_order_relaxed);
            const uint8_t lost = 1;
            xQueueSendFromISR(self.overflow_, &lost, nullptr);
        }
    }
    BaseType_t woken = pdFALSE;
    if (auto task = self.wake_task_.load())
        vTaskNotifyGiveFromISR(task, &woken);
    portYIELD_FROM_ISR(woken);
}

// Poll period and debounce of the redundant level path. 5 ms is below any human press; 15 ms rides out contact bounce
// (the measured GPIO0 glitches are sub-millisecond) while adding well under the 25 ms the gesture layer already uses.
static constexpr unsigned poller_period_ms = 5;
static constexpr uint32_t poller_debounce_ms = 15;
static constexpr unsigned poller_priority = 20;  // above the scheduler, below the interrupt and Wi-Fi/USB system tasks

void ButtonEdgeCapture::poller_task(void* context) {
    auto& self = *static_cast<ButtonEdgeCapture*>(context);
    self.poller_loop();
    self.poller_running_.store(false);
    vTaskDelete(nullptr);
}

void ButtonEdgeCapture::poller_loop() {
    std::array<ButtonLevelDebouncer, highest_pin + 1> debouncers{};
    for (auto& d : debouncers) d = ButtonLevelDebouncer(poller_debounce_ms);
    while (!poller_stop_.load()) {
        vTaskDelay(pdMS_TO_TICKS(poller_period_ms));
        const int64_t micros = esp_timer_get_time();
        const uint64_t now_ms = micros <= 0 ? 0 : uint64_t(micros / 1000);
        bool queued_any = false;
        for (auto& context : contexts_) {
            if (!context.attached || context.activity) continue;
            const bool level = gpio_get_level(gpio_num_t(context.pin)) != 0;
            const bool seeded_before = debouncers[context.pin].seeded();
            const auto change = debouncers[context.pin].observe(level, now_ms);
            if (!seeded_before) {
                // Start from the level the interrupt path would report so a button held at boot is not a "disagreement".
                int32_t unknown = -1;
                context.queued_level.compare_exchange_strong(unknown, level ? 1 : 0);
                continue;
            }
            if (!change || context.queued_level.load(std::memory_order_relaxed) == (change->level ? 1 : 0)) continue;
            // Never earlier than the last edge already queued for this pin, so consumers see time move forward.
            const uint64_t last = context.queued_at_ms.load(std::memory_order_relaxed);
            const ButtonEdge edge{change->since_ms < last ? last : change->since_ms, context.pin, change->level, 'p'};
            context.queued_level.store(change->level ? 1 : 0);
            context.queued_at_ms.store(uint32_t(edge.at));
            poller_corrections_.fetch_add(1, std::memory_order_relaxed);
            log_.record('p', context.pin, edge.level, uint32_t(edge.at));
            if (xQueueSend(edges_, &edge, 0) != pdTRUE) {
                dropped_edges_.fetch_add(1, std::memory_order_relaxed);
                const uint8_t lost = 1;
                xQueueSend(overflow_, &lost, 0);
            }
            queued_any = true;
        }
        if (queued_any)
            if (auto task = wake_task_.load()) xTaskNotifyGive(task);
    }
}

Status ButtonEdgeCapture::start_level_poller() {
    if (poller_running_.load()) return {};
    if (!edges_ || !overflow_) return {"input_unavailable", "Attach a button pin before starting the level poller"};
    poller_stop_.store(false);
    poller_running_.store(true);
    if (xTaskCreate(&ButtonEdgeCapture::poller_task, "btn_poll", 3072, this, poller_priority, nullptr) != pdPASS) {
        poller_running_.store(false);
        return {"resource_limit", "Button level poller task"};
    }
    return {};
}

Status ButtonEdgeCapture::attach(int pin) {
    return attach_pin(pin, false);
}

Status ButtonEdgeCapture::attach_activity(int pin) {
    return attach_pin(pin, true);
}

Status ButtonEdgeCapture::attach_pin(int pin, bool activity) {
    if (pin < 0 || pin > highest_pin)
        return Status::failure("input_pin_invalid", "Button edge pin out of range");
    if (!edges_)
        edges_ = xQueueCreate(capacity, sizeof(ButtonEdge));
    if (!overflow_)
        overflow_ = xQueueCreate(1, sizeof(uint8_t));
    if (!edges_ || !overflow_)
        return {"resource_limit", "Button edge queues"};
    if (!service_owned_) {
        // Own the service so uninstall synchronizes all callbacks before the
        // stable per-pin contexts or queue storage can be destroyed.
        auto status = idf_status(gpio_install_isr_service(ESP_INTR_FLAG_IRAM), "button interrupt service ownership");
        if (!status.ok())
            return status;
        service_owned_ = true;
    }
    auto status = idf_status(gpio_set_intr_type(gpio_num_t(pin), activity ? GPIO_INTR_NEGEDGE : GPIO_INTR_ANYEDGE),
                             "button edge interrupt");
    if (!status.ok())
        return status;
    auto& context = contexts_[pin];
    context.owner = this;
    context.pin = pin;
    context.activity = activity;
    status = idf_status(gpio_isr_handler_add(gpio_num_t(pin), &ButtonEdgeCapture::on_edge, &context),
                        "button edge handler");
    context.attached = status.ok();
    return status;
}

unsigned ButtonEdgeCapture::pending() const {
    return edges_ ? uxQueueMessagesWaiting(edges_) : 0;
}

bool ButtonEdgeCapture::pop(ButtonEdge& edge) {
    return edges_ && xQueueReceive(edges_, &edge, 0) == pdTRUE;
}

bool ButtonEdgeCapture::take_overflow() {
    uint8_t lost = 0;
    if (!overflow_ || xQueueReceive(overflow_, &lost, 0) != pdTRUE)
        return false;
    discard();
    return true;
}

void ButtonEdgeCapture::discard() {
    if (edges_)
        xQueueReset(edges_);
}

Status ButtonEdgeCapture::detach() {
    // The poller reads the contexts and the queues, so it must be gone before either is released.
    poller_stop_.store(true);
    for (unsigned waited = 0; poller_running_.load() && waited < 200; ++waited) vTaskDelay(pdMS_TO_TICKS(5));
    if (poller_running_.load()) return {"resource_busy", "Button level poller did not stop"};
    for (auto& context : contexts_) {
        if (!context.attached)
            continue;
        auto status = idf_status(gpio_isr_handler_remove(gpio_num_t(context.pin)), "button edge handler release");
        if (!status.ok())
            return status;
        context.attached = false;
    }
    if (service_owned_) {
        gpio_uninstall_isr_service();
        service_owned_ = false;
    }
    if (edges_) {
        vQueueDelete(edges_);
        edges_ = nullptr;
    }
    if (overflow_) {
        vQueueDelete(overflow_);
        overflow_ = nullptr;
    }
    return {};
}

}  // namespace smoothie_control::platform
