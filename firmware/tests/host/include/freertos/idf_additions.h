#pragma once
#include "task.h"
// Host tasks use std::thread; capability flags have no equivalent allocator here.
inline BaseType_t xTaskCreateWithCaps(void (*entry)(void *), const char *name, unsigned stack,
                                     void *context, unsigned priority, TaskHandle_t *out, unsigned) {
    return xTaskCreate(entry, name, stack, context, priority, out);
}

namespace executor_double {
inline unsigned capability_deletions = 0;
inline TaskHandle_t last_deleted = nullptr;
}
inline void vTaskSuspend(TaskHandle_t) {}  // the test worker returns and can be joined
inline void vTaskDeleteWithCaps(TaskHandle_t task) {
    if (task && task->thread.joinable()) task->thread.join();
    executor_double::last_deleted = task;
    ++executor_double::capability_deletions;
}
