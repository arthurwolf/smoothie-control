#pragma once
#include "FreeRTOS.h"
#include <chrono>
#include <condition_variable>
#include <mutex>
struct host_semaphore {std::mutex mutex;std::condition_variable changed;bool given=false;unsigned waits=0;};
using SemaphoreHandle_t=host_semaphore*;
namespace executor_double {inline bool fail_semaphore=false;}
inline SemaphoreHandle_t xSemaphoreCreateBinary(){return executor_double::fail_semaphore?nullptr:new host_semaphore;}
inline void vSemaphoreDelete(SemaphoreHandle_t semaphore){delete semaphore;}
inline BaseType_t xSemaphoreGive(SemaphoreHandle_t semaphore){std::lock_guard<std::mutex> lock(semaphore->mutex);semaphore->given=true;semaphore->changed.notify_all();return pdTRUE;}
inline BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t semaphore,BaseType_t*){return xSemaphoreGive(semaphore);}
inline BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore,TickType_t timeout){
    std::unique_lock<std::mutex> lock(semaphore->mutex);const auto given=[&]{return semaphore->given;};
    if(timeout){++semaphore->waits;semaphore->changed.notify_all();}
    if(timeout==portMAX_DELAY)semaphore->changed.wait(lock,given);
    else if(!semaphore->changed.wait_for(lock,std::chrono::milliseconds(timeout),given))return pdFALSE;
    semaphore->given=false;return pdTRUE;
}
