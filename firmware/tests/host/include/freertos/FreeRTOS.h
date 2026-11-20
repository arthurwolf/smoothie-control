#pragma once
#include <cstdint>
#define pdMS_TO_TICKS(value) (value)
using BaseType_t=int;
using TickType_t=unsigned;
inline constexpr BaseType_t pdPASS=1,pdTRUE=1,pdFALSE=0;
inline constexpr TickType_t portMAX_DELAY=~TickType_t{0};
inline thread_local bool host_isr_context=false;
inline BaseType_t xPortInIsrContext(){return host_isr_context?pdTRUE:pdFALSE;}
#define portYIELD_FROM_ISR(woken) ((void)(woken))
