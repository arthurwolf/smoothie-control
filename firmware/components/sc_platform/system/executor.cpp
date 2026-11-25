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
#ifdef ESP_PLATFORM
    pthread_mode_ = as_pthread;
    if (as_pthread) {
        // WAMR's ESP-IDF platform layer calls pthread_self(), which asserts on a plain FreeRTOS task.
        esp_pthread_cfg_t cfg = esp_pthread_get_default_config();
        cfg.stack_size = stack;
        cfg.prio = priority;
        cfg.thread_name = name;
        cfg.inherit_cfg = false;
#if CONFIG_SC_BOARD_EMULATED
        if (stack > 32768)
            cfg.stack_alloc_caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
#else
        if (CONFIG_SC_EXTERNAL_WORKER_STACKS && external_stack)
            cfg.stack_alloc_caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
#endif
        esp_pthread_set_cfg(&cfg);
        pthread_t thread;
        if (pthread_create(&thread, nullptr, pthread_entry, this) != 0) {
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
#if CONFIG_SC_BOARD_EMULATED
    // QEMU emulation only: stacks over 32 KiB come from PSRAM (internal RAM is exhausted by the main task); the
    // emulated flash cache never stalls, which is why this is unsafe on hardware.
    const BaseType_t created = stack > 32768 ? xTaskCreateWithCaps(entry, name, stack, this, priority, &task_, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
                                              : xTaskCreate(entry, name, stack, this, priority, &task_);
#else
    const BaseType_t created = (CONFIG_SC_EXTERNAL_WORKER_STACKS && external_stack)
        ? xTaskCreateWithCaps(entry, name, stack, this, priority, &task_, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
        : xTaskCreate(entry, name, stack, this, priority, &task_);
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
    return submit_impl(std::move(operation),std::move(work),std::move(allocation_failure),false);
}
bool Executor::submit_optional(std::shared_ptr<Operation> operation,std::function<void()> work,
                               std::function<void()> allocation_failure) {
    return submit_impl(std::move(operation),std::move(work),std::move(allocation_failure),true);
}
bool Executor::submit_impl(std::shared_ptr<Operation> operation,std::function<void()> work,
                           std::function<void()> allocation_failure,bool optional) {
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
    if(optional) {
        OptionalAllocationScope scope;
        if(!scope)return false;
        try {operations_.push_back(operation);}
        catch(const std::bad_alloc&){return false;}
        catch(const std::length_error&){return false;}
        if(scope.failed()){operations_.pop_back();return false;}
    } else operations_.push_back(operation);
    // A worker may already be awake: ownership must end before queue push,
    // not only before notify. Fixed slots and noexcept Work moves allocate nothing.
    static_assert(std::is_nothrow_move_constructible<Work>::value,"Executor work publication must not allocate");
    pending_.fetch_add(1);
    if (!queue_.push({std::move(operation), std::move(work), std::move(allocation_failure)})) {
        pending_.fetch_sub(1);
        operations_.pop_back();
        return false;
    }
    xTaskNotifyGive(task_);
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
    if (self->pthread_mode_)
        return;
    vTaskDelete(nullptr);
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
    {
        std::lock_guard<std::mutex> lock(operations_mutex_);
        task_ = nullptr;
    }
    vSemaphoreDelete(stopped_);
    stopped_ = nullptr;
    queue_.close();
}
} // namespace smoothie_control::platform
