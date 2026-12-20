# Screen verification memory, 2026-12-19

The background checker has two reasons to read sources. A quick check may publish an updated pack and needs the bytes for an atomic comparison. A deep check finishes after comparing digests. Only the quick check needs a retained copy.

## Host experiment

I took the 1,028 regular YAML files under examples and demos, including themes and shared files. The largest was 260,044 bytes. For each file I compared the digest of all bytes with incremental SHA-256 over successive chunks. The replay allowed 50 ms per slice and included a final empty read for exact multiples. It simulated the default polling interval, without input interruptions or card latency.

| Chunk bytes | Reads | Matching files |
| ---: | ---: | ---: |
| 16,384 | 4,025 | 1,028 |
| 12,288 | 5,108 | 1,028 |

Keep the default chunk size. Smaller chunks added 1,083 reads. Remove the deep pass's accumulated copy and release pack bytes once header and dependency checks finish. Use the running offset to enforce the 262,144-byte document limit even if the file grows. Keep the quick path's conditional write intact.

The experiment measured payloads on a host. It cannot establish the biggest free block on a board. Compare free bytes and largest block for each memory capability separately, as described in the [ESP-IDF 5.5.2 heap header](https://raw.githubusercontent.com/espressif/esp-idf/v5.5.2/components/heap/include/esp_heap_caps.h). Firmware allocation diagnostics already report both in firmware/components/sc_platform/system/allocation.cpp.
