# Worker retirement, 2026-12-19

The host stress test passed 18,000 iterations around the worker's 100 ms timeout. It checks that accepted callbacks run and the executor finishes. The host implementation of task deletion does nothing, so the result says nothing about freeing ESP32 task stacks.

The project pins ESP-IDF 5.5.2 in firmware/tools/target_job.py. Its [task API](https://github.com/espressif/esp-idf/blob/v5.5.2/components/freertos/esp_additions/include/freertos/idf_additions.h#L275-L318) requires tasks created with xTaskCreateWithCaps to use vTaskDeleteWithCaps. The [implementation](https://github.com/espressif/esp-idf/blob/v5.5.2/components/freertos/esp_additions/idf_additions.c#L74-L169) suspends an externally retired task, deletes it, then frees the allocated stack and control block. Self-deletion needs another task and may abort under memory pressure.

| Creation path | Examples from the current sources | Retirement |
|---|---|---|
| Ordinary task | Audio and network | Worker deletes itself |
| Explicit stack capabilities | Long-bar transport, native compiler when external stacks are enabled, emulated stacks above 32 KiB | Worker signals and suspends, owner deletes with matching API |
| POSIX thread | Guest interpreter and optional WebAssembly compiler | Return from the thread function |

The long-bar defaults enable external stacks. The native compiler requests 98,304 bytes and transport requests 8,192 bytes. These are configured sizes, not measured leaks. The caller waits for all workers to finish before invoking shutdown. No owner may release a worker that is still executing a callback.

The [thread implementation](https://github.com/espressif/esp-idf/blob/v5.5.2/components/pthread/pthread.c#L277-L355) reads configuration from the creating thread. Check configuration failure before creating the thread. Keep that path separate from task deletion even when its stack is external.

Test each creation mode with a host double that records the cleanup API used, including repeated shutdown and failed startup. Confirm the target links the real API. Physical reclamation would require comparing heap and stack counters across repeated starts and shutdowns on the same board.
