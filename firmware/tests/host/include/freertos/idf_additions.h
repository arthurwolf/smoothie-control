#pragma once
#include "task.h"
// Host tasks use std::thread; capability flags have no equivalent allocator here.
inline BaseType_t xTaskCreateWithCaps(void (*entry)(void *), const char *name, unsigned stack,
                                     void *context, unsigned priority, TaskHandle_t *out, unsigned) {
    return xTaskCreate(entry, name, stack, context, priority, out);
}
