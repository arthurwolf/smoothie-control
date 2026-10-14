# Portable C++17 machine service

Host qualification passes in both implementation languages: 77 TypeScript tests/316 assertions, 191 sanitized C++17 assertions, fifteen matching cross-language turns, strict TypeScript and warning-enabled native checks, and the actual CMake/CTest target. Exact receipts and remaining platform/hardware limits are recorded in the handoff. Endpoint grammar currently admits ASCII DNS or canonical dotted IPv4, optional decimal port 1–65535; IPv6 is explicitly unsupported. Protocol coverage, integration dependencies and unverified behavior are listed in [the Task 05 handoff](../../docs/implementation/05-machine-services.md).

Include `<smoothie_control/machine.hpp>` and call `smoothie_control::create_machine_service(const MachineConfig&)`, returning canonical `Result<std::unique_ptr<MachineService>>`. Public events, effects, requests and snapshots are exclusively `<smoothie_control/contracts.hpp>`. The component manifest exports C++17 library `sc_machine` with dependency `sc_contracts`; firmware owns its ESP-IDF component registration/symlink names. No ESP-IDF, UART, HTTP, WebSocket, display or filesystem driver is imported here.

The configuration is retained by value; its authorization port is non-owning and must outlive the service. Host calls are serialized and non-reentrant. Supply monotonically increasing event time. Effects are owned variants in a bounded vector. Execute effects in order outside dispatch, and return stream callbacks with the open-channel key and write receipts with the individual write key. Caller requests retain their original completion keys. Preserve all delivery stages rather than interpreting a successful socket/UART write as machine execution.

Use an explicit V1/V2 profile, axis units, module-specific output bindings and capabilities. V2 HTTP-origin configuration opens the documented WebSocket `/command`, with each command as one complete text frame. V1 HTTP/WebSocket and unknown-generation wire operations are unsupported. There is no POST command implementation, upload dialect, auto-unlock, hidden retry or machine-type inference.

Provide ticks to drain bounded input, expire state and schedule coalesced read-only polls. Shutdown effects must be executed before disposal. Cancellation cannot retract submitted bytes; uncertain mutations never replay on reconnect. Software halt and successful or rejected privileged console replies terminate their channel to avoid response-tail ownership leakage. Retired callbacks emit a bounded diagnostic without advancing another owner.

Storage growth is bounded by validated ceilings, including input, lines, commands, queue depth, response size, listing entries, fields, effects and retained errors. Native allocation failure is translated where exceptions are enabled. Exception-disabled allocator failure, embedded runtime memory usage, ESP-IDF linking and actual firmware behavior remain unqualified. Portable host execution does not qualify those boundaries.


Portable native regressions live in `tests/machine_tests.cpp`; they use the real factory and private protocol helpers, in-memory callback injection and explicit assertions that remain active in release builds. The verifier uses the installed whole-job remote service’s bounded bash route; there is no Rust machine implementation.

```sh
python3 native/machine/tests/tools/run_remote.py --suite native --output /media/arthur/build/smoothie-control-machine-native-UNIQUE
python3 native/machine/tests/tools/run_remote.py --suite cmake --output /media/arthur/build/smoothie-control-machine-cmake-UNIQUE
```

Run from the repository root with a fresh output directory. `all` additionally checks and tests TypeScript from the same captured canonical source. The native verifier compiles every production translation unit as C++17 with RTTI disabled; current sanitizer runs use AddressSanitizer and UndefinedBehaviorSanitizer. The `cmake` route builds the actual component manifests with an opt-in `SC_MACHINE_BUILD_TESTS` target, extracting SHA-256-pinned CMake 4.4.4 only inside the temporary remote job. Compiler descendants and tests execute on ni-vm, never locally. Source/input hashes and dispatcher receipts identify each attempt; scratch output must be removed after evidence is recorded. No flash, firmware transport or real controller is involved.
