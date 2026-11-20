#pragma once
#include "FreeRTOS.h"
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <vector>
inline void vTaskDelay(unsigned ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));}
struct host_task {std::thread thread;std::mutex mutex;std::condition_variable changed;unsigned notifications=0;~host_task(){if(thread.joinable())thread.join();}};
using TaskHandle_t=host_task*;
namespace executor_double {inline bool fail_task=false;inline std::vector<std::unique_ptr<host_task>> tasks;inline thread_local host_task* current=nullptr;inline void (*before_notify)(TaskHandle_t)=nullptr;inline void join(){for(auto& task:tasks)if(task->thread.joinable())task->thread.join();tasks.clear();}}
inline BaseType_t xTaskCreate(void(*entry)(void*),const char*,unsigned,void* context,unsigned,TaskHandle_t* out){
    if(executor_double::fail_task)return 0;
    auto task=std::make_unique<host_task>();if(out)*out=task.get();auto* handle=task.get();
    executor_double::tasks.push_back(std::move(task));handle->thread=std::thread([=]{executor_double::current=handle;entry(context);});return pdPASS;
}
inline void xTaskNotifyGive(TaskHandle_t task){if(executor_double::before_notify)executor_double::before_notify(task);std::lock_guard<std::mutex> lock(task->mutex);++task->notifications;task->changed.notify_all();}
inline void vTaskNotifyGiveFromISR(TaskHandle_t task,BaseType_t*){xTaskNotifyGive(task);}
inline unsigned ulTaskNotifyTake(BaseType_t clear,TickType_t timeout){
    auto* task=executor_double::current;std::unique_lock<std::mutex> lock(task->mutex);
    task->changed.wait_for(lock,std::chrono::milliseconds(timeout),[&]{return task->notifications>0;});
    auto count=task->notifications;if(count)task->notifications=clear?0:count-1;return count;
}
inline void vTaskDelete(TaskHandle_t){}
// Diagnostics doubles (debug `info`): no named tasks exist on the host.
inline TaskHandle_t xTaskGetCurrentTaskHandle(){return executor_double::current;}
inline TaskHandle_t xTaskGetHandle(const char*){return nullptr;}
inline unsigned uxTaskGetStackHighWaterMark(TaskHandle_t){return 0;}
