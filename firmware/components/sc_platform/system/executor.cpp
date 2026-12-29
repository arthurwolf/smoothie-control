#include "sc_platform/executor.hpp"
#include <freertos/idf_additions.h>
#include <esp_heap_caps.h>
#include <type_traits>
#ifdef ESP_PLATFORM
#include <pthread.h>
#include <esp_pthread.h>
#endif
namespace smoothie_control::platform {
#ifndef CONFIG_SC_EXTERNAL_WORKER_STACKS
#define CONFIG_SC_EXTERNAL_WORKER_STACKS 0
#endif
Status Executor::start(const char *name, unsigned stack, unsigned priority, bool external_stack, bool as_pthread) {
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
    // The emulated flash cache never stalls. On hardware only explicitly
    // eligible workers can safely run with an external stack.
    (void)external_stack;
    const bool use_external = stack > 32768;
#else
    const bool use_external = CONFIG_SC_EXTERNAL_WORKER_STACKS && external_stack;
#endif
#ifdef ESP_PLATFORM
    if (as_pthread) {
        // WAMR's ESP-IDF platform layer calls pthread_self(), which asserts on a plain FreeRTOS task.
        esp_pthread_cfg_t cfg = esp_pthread_get_default_config();
        cfg.stack_size = stack;
        cfg.prio = priority;
        cfg.thread_name = name;
        cfg.inherit_cfg = false;
        if (use_external)
            cfg.stack_alloc_caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
        kind_ = WorkerKind::pthread;
        pthread_t thread;
        if (esp_pthread_set_cfg(&cfg) != ESP_OK || pthread_create(&thread, nullptr, pthread_entry, this) != 0) {
            vSemaphoreDelete(stopped_);
            stopped_ = nullptr;
            finished_.store(true);
            return Status::failure("resource_limit", "Executor pthread");
        }
        pthread_detach(thread);
        while (!task_)
            vTaskDelay(1);
        return {};
    }
#else
    (void)as_pthread;
#endif
    TaskHandle_t task = nullptr;
    kind_ = use_external ? WorkerKind::capability_task : WorkerKind::task;
    const BaseType_t created = use_external
        ? xTaskCreateWithCaps(entry, name, stack, this, priority, &task, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
        : xTaskCreate(entry, name, stack, this, priority, &task);
    if (created != pdPASS) {
        vSemaphoreDelete(stopped_);
        stopped_ = nullptr;
        finished_.store(true);
        return Status::failure("resource_limit", "Executor task");
    }
    task_.store(task);
    return {};
}
bool Executor::submit(std::shared_ptr<Operation> operation, std::function<void()> work,
                      std::function<void()> allocation_failure) {
    Work item{std::move(operation), std::move(work), std::move(allocation_failure)};
    return submit_impl(item, false);
}
bool Executor::submit_optional(std::shared_ptr<Operation> operation,std::function<void()> work,
                               std::function<void()> allocation_failure) {
    Work item{std::move(operation), std::move(work), std::move(allocation_failure)};
    return submit_impl(item, true);
}
bool Executor::submit_impl(Work& item, bool optional) {
    if (!item.operation || !item.call)
        return false;
    // Serialize admission through queue publication with stop. Registering an
    // operation before shutdown but enqueueing it afterwards can strand its
    // completion when the worker observes an empty queue and retires.
    std::lock_guard<std::mutex> lock(operations_mutex_);
    if (stopping_.load() || AllocationBoundary::is_failed() || !task_)
        return false;
    if (operations_.size() >= kCapacity)
        return false;
    if(optional) {
        OptionalAllocationScope scope;
        if(!scope)return false;
        try {operations_.push_back(item.operation.get());}
        catch(const std::bad_alloc&){return false;}
        catch(const std::length_error&){return false;}
        if(scope.failed()){operations_.pop_back();return false;}
    } else operations_.push_back(item.operation.get());
    // A worker may already be awake: ownership must end before queue push,
    // not only before notify. Fixed slots and noexcept Work moves allocate nothing.
    static_assert(std::is_nothrow_move_constructible<Work>::value,"Executor work publication must not allocate");
    pending_.fetch_add(1);
    if (!queue_.push(std::move(item))) {
        pending_.fetch_sub(1);
        operations_.pop_back();
        return false;
    }
    xTaskNotifyGive(task_.load());
    return true;
}
bool Executor::run_sync(std::shared_ptr<Operation> operation, std::function<void()> work) {
    if (!operation || !work)
        return false;
    {
        std::lock_guard<std::mutex> lock(operations_mutex_);
        if (!task_ || task_ == xTaskGetCurrentTaskHandle())
            return false;
    }
    std::mutex mutex;
    std::condition_variable changed;
    bool done = false, succeeded = false;
    auto complete = [&](bool success) {
        std::lock_guard<std::mutex> lock(mutex);
        succeeded = success;
        done = true;
        changed.notify_one();
    };
    const auto retained = operation;
    if (!submit(std::move(operation), [&, retained] {
            try {
                if (retained->cancelled() || retained->expired()) {
                    complete(false);
                    return;
                }
                work();
                complete(!retained->cancelled() && !retained->expired());
            } catch (const std::bad_alloc&) {
                throw;
            } catch (const std::length_error&) {
                throw;
            } catch (...) {
                AllocationBoundary::failed();
                complete(false);
            }
        }, [&] { complete(false); }))
        return false;
    std::unique_lock<std::mutex> lock(mutex);
    changed.wait(lock, [&] { return done; });
    return succeeded;
}
void Executor::cancel(OperationId id) {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    for (auto* operation : operations_)
        if (operation->id == id) operation->cancel();
}
void Executor::cancel_all() {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    for (auto* operation : operations_) operation->cancel();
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
            // Remove exactly one admission, even if several jobs use the
            // same operation. The local Work still owns it through unlock.
            {
                std::lock_guard<std::mutex> lock(self->operations_mutex_);
                auto& active = self->operations_;
                auto retired = std::find(active.begin(), active.end(), work->operation.get());
                *retired = active.back();
                active.pop_back();
                self->pending_.fetch_sub(1);
            }
        }
        // A producer can publish immediately after the last empty pop. Once stop
        // is visible, admission is closed and pending counts all accepted work.
        if (self->stopping_.load()) {
            if (self->pending_.load() == 0)
                break;
            continue;
        }
        // Admission and stop both notify. Notifications arriving between
        // the checks above and this call remain pending on the task.
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
    // A worker can observe stopping_ before request_stop has notified it.
    // Finish that notification before retiring the task handle.
    {
        std::lock_guard<std::mutex> lock(self->operations_mutex_);
        self->finished_.store(true);
    }
    const auto kind = self->kind_;
    xSemaphoreGive(self->stopped_);
    // The owner can destroy the executor as soon as the semaphore is given.
    if (kind == WorkerKind::task)
        vTaskDelete(nullptr);
    else if (kind == WorkerKind::capability_task)
        vTaskSuspend(nullptr);  // owner frees the stack without creating a cleanup task
    // A pthread returns to the SDK's thread trampoline.
}
#ifdef ESP_PLATFORM
void *Executor::pthread_entry(void *p) {
    auto *self = static_cast<Executor *>(p);
    self->task_ = xTaskGetCurrentTaskHandle();
    entry(p);
    return nullptr;
}
#endif
void Executor::request_stop() {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    if (!task_) {
        finished_.store(true);
        return;
    }
    if (stopping_.exchange(true)) return;  // the first stop owns the last notification
    for (auto* operation : operations_) operation->cancel();
    xTaskNotifyGive(task_.load());
}
void Executor::shutdown() {
    if (!task_)
        return;
    request_stop();
    xSemaphoreTake(stopped_, portMAX_DELAY);
    if (kind_ == WorkerKind::capability_task)
        vTaskDeleteWithCaps(task_.load());
    {
        std::lock_guard<std::mutex> lock(operations_mutex_);
        task_ = nullptr;
    }
    vSemaphoreDelete(stopped_);
    stopped_ = nullptr;
    queue_.close();
}
} // namespace smoothie_control::platform
