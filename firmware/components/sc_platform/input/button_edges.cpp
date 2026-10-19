#include "sc_platform/button_edges.hpp"
namespace smoothie_control::platform {

void ButtonEdgeCapture::on_edge(void* context) {
    auto& pin = *static_cast<PinContext*>(context);
    auto& self = *pin.owner;
    if (pin.activity) {
        self.activity_edges_.fetch_add(1, std::memory_order_relaxed);
    } else {
        const ButtonEdge edge{now_ms(), pin.pin, bool(gpio_get_level(gpio_num_t(pin.pin)))};
        if (xQueueSendFromISR(self.edges_, &edge, nullptr) != pdTRUE) {
            const uint8_t lost = 1;
            xQueueSendFromISR(self.overflow_, &lost, nullptr);
        }
    }
    BaseType_t woken = pdFALSE;
    if (auto task = self.wake_task_.load())
        vTaskNotifyGiveFromISR(task, &woken);
    portYIELD_FROM_ISR(woken);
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
        auto status = idf_status(gpio_install_isr_service(0), "button interrupt service ownership");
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
