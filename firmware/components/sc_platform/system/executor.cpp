#include "sc_platform/executor.hpp"
namespace smoothie_control::platform {
Status Executor::start(const char *name, unsigned stack, unsigned priority) {
    if (stopping_.load())
        return {"executor_stopped", "Stopped executors cannot reopen their closed queue"};
    if (!queue_.ready())
        return {"resource_limit", "Executor fixed queue allocation"};
    if (task_)
        return Status::failure("executor_started", "Executor already owns a task");
    finished_.store(false);
    stopped_ = xSemaphoreCreateBinary();
    if (!stopped_) {
        finished_.store(true);
        return Status::failure("resource_limit", "Executor stop semaphore");
    }
#if CONFIG_SC_BOARD_EMULATED
    // QEMU emulation only: stacks over 32 KiB come from PSRAM (internal RAM is exhausted by the main task); the
    // emulated flash cache never stalls, which is why this is unsafe on hardware.
    const BaseType_t created = stack > 32768 ? xTaskCreateWithCaps(entry, name, stack, this, priority, &task_, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
                                              : xTaskCreate(entry, name, stack, this, priority, &task_);
#else
    const BaseType_t created = xTaskCreate(entry, name, stack, this, priority, &task_);
#endif
    if (created != pdPASS) {
        vSemaphoreDelete(stopped_);
        stopped_ = nullptr;
        finished_.store(true);
        return Status::failure("resource_limit", "Executor task");
    }
    return {};
}
bool Executor::submit(std::shared_ptr<Operation> operation, std::function<void()> work,
                      std::function<void()> allocation_failure) {
    if (!operation || !work)
        return false;
    // Serialize admission through queue publication with stop. Registering an
    // operation before shutdown but enqueueing it afterwards can strand its
    // completion when the worker observes an empty queue and retires.
    std::lock_guard<std::mutex> lock(operations_mutex_);
    if (stopping_.load() || AllocationBoundary::is_failed() || !task_)
        return false;
    operations_.erase(std::remove_if(operations_.begin(), operations_.end(), [](auto &w) { return w.expired(); }),
                      operations_.end());
    if (operations_.size() >= 32)
        return false;
    operations_.push_back(operation);
    pending_.fetch_add(1);
    if (!queue_.push({std::move(operation), std::move(work), std::move(allocation_failure)})) {
        pending_.fetch_sub(1);
        operations_.pop_back();
        return false;
    }
    xTaskNotifyGive(task_);
    return true;
}
void Executor::cancel(OperationId id) {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    for (auto &weak : operations_)
        if (auto operation = weak.lock())
            if (operation->id == id)
                operation->cancel();
}
void Executor::cancel_all() {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    for (auto &weak : operations_)
        if (auto operation = weak.lock())
            operation->cancel();
}
void Executor::entry(void *p) {
    auto *self = static_cast<Executor *>(p);
    for (;;) {
        while (auto work = self->queue_.pop()) {
            try {
                if (AllocationBoundary::is_failed())
                    work->operation->cancel();
                work->call();
            } catch (const std::bad_alloc &) {
                AllocationBoundary::failed();
                work->operation->cancel();
                try {
                    if (work->allocation_failure)
                        work->allocation_failure();
                } catch (...) {
                    for (;;)
                        vTaskDelay(pdMS_TO_TICKS(1000));
                }
            } catch (const std::length_error &) {
                AllocationBoundary::failed();
                work->operation->cancel();
                try {
                    if (work->allocation_failure)
                        work->allocation_failure();
                } catch (...) {
                    for (;;)
                        vTaskDelay(pdMS_TO_TICKS(1000));
                }
            }
            self->pending_.fetch_sub(1);
        }
        // A producer can publish immediately after the last empty pop. Once stop
        // is visible, admission is closed and pending counts all accepted work.
        if (self->stopping_.load()) {
            if (self->pending_.load() == 0)
                break;
            continue;
        }
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
    }
    self->finished_.store(true);
    xSemaphoreGive(self->stopped_);
    vTaskDelete(nullptr);
}
void Executor::request_stop() {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    if (!task_) {
        finished_.store(true);
        return;
    }
    stopping_.store(true);
    for (auto &weak : operations_)
        if (auto op = weak.lock())
            op->cancel();
    xTaskNotifyGive(task_);
}
void Executor::shutdown() {
    if (!task_)
        return;
    request_stop();
    xSemaphoreTake(stopped_, portMAX_DELAY);
    task_ = nullptr;
    vSemaphoreDelete(stopped_);
    stopped_ = nullptr;
    queue_.close();
}
} // namespace smoothie_control::platform
