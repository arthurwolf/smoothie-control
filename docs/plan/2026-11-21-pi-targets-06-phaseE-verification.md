# Pi targets, phase E: contract tests, end-to-end tests, gates

Part of `docs/plan/2026-11-21-pi-targets-00-index.md`. Depends on: C and D tasks as noted. Ownership: `native/linux/tests/**`, `firmware/tests/host/contracts/**`
(new). Purpose: the same behavioural contract runs against every implementation of a port, so a new platform is accepted by passing the contract, not by
inspection. Every test is run through `ni-build` (R1) under ASan+UBSan; thread tests also once under TSan.

## E1: Shared port contract tests

Create `firmware/tests/host/contracts/<port>_contract.hpp` (templated test bodies taking a factory) and instantiate each in two places: the ESP-free
double/fake used by the host suites and the Linux implementation under `native/linux/tests/`. Ports and the assertions (each assertion is a named case):

| Port | Cases (minimum) |
|---|---|
| Settings | read missing -> not-found; write/read roundtrip; secret namespace isolated; erase_if_equal true/false; replace_if_equal true/false; 1 MiB value; interrupted write leaves old value (Linux: fault injection hook before rename; ESP double: skipped with reason) |
| Volume/ContentFiles | with_root while mounted; busy_probe blocks unmount (`storage_busy`); mount generation increments on change; read_root_file limit; write only when ready |
| Executor | 32-slot bound; run_sync; cancel queued; cancel_all; shutdown joins; submit after stop false; no reentry of run_sync from own thread is rejected or documented |
| TransportPort | V7 table, one case per row |
| InputSource | normalized coordinates per rotation; ordering of DOWN/MOVE/UP; encoder detent; hotplug re-scan (Linux only) |
| PaintTarget | begin/end frame; dirty rect list bounds; format enum matches buffer stride; capture returns identical bytes twice |

Verify: both instantiations pass; deliberately break one Linux behaviour (comment out the bound check) and see the matching case fail (record, restore).

## E2: Parity between engine hosts

Native engine output is already compared with Wasm by `native/core/qualification`. Add one case: the headless Linux host's `RenderFrame` for each fixture
equals (field-by-field JSON) the fixture's frame produced by the Wasm build (`packages/core`). Use the frame dump in the debug protocol if one exists; otherwise add a
`--dump-frame FILE` flag to the host that serializes the last `RenderFrame` with the contract JSON encoder. Compare under bun: `bun test` a new file
`packages/core/src/test/linux_host_parity.test.ts` that reads dump files from an env path (skips with a visible message when absent).

## E3: Headless end-to-end suite (L2)

One script `native/linux/tests/e2e.sh` (JSONL output). Cases: (1) boot at `rect-800x480`, `rect-720x1280`, `round-360`; home screen non-blank; (2) touch navigation through FIFO to a second screen and back (screenshot hash differs, then returns to the first hash); (3) serial machine action via D7; (4) WebSocket machine action; (5) SIGTERM clean exit; (6) crash-restart simulation: kill -9, restart, settings intact; (7) missing display/bad config exit codes (C9); (8) memory growth: run 2 minutes with 10 inputs per second, assert RSS growth under 5 MB after warm-up.
Verify: all cases pass in one `ni-build` job. Long run (case 8 and ASan) uses an `ilium progress` monitor (R13).

## E4: Regression gate for the ESP32 firmware

Re-run phase B's GATE on all four boards and QEMU after phases C-D (they should not touch ESP code, but shared sources changed in D5). Record sizes in the status log.

## E5: Boundary and manifest checks as CI-style gates

`bun run targets:check` (A8) must pass; extend `boundaries.yaml` `portable_scopes` with `firmware/components/sc_platform/include` after B11 (the ESP-free header
claim) and with the shared `.cpp` files listed by V1; add them with an empty baseline. Add `native/linux/**` to a new scope `adapters_native` that forbids `esp_`, `freertos`, `lvgl` outside `native/linux/display` and `third_party`.

## E6: Hardware-free coverage report

Write `docs/pi-targets-coverage.md` (internal, under docs/) from the status log: per feature, the highest level reached (L0-L5) and what remains. Cite it in the final report. It must list every item that stays `unverified` (DRM output, touch, UART electrical, boot time, image boot).

## Addendum
- E2 Verify: `bun test packages/core/src/test/linux_host_parity.test.ts` with `SC_LINUX_FRAME_DUMPS=<dir>` passes for all fixtures. Done when it passes and the skip message is absent.
- E4 Done when: the table of sizes before/after is in the status log and every board still passes (never lower a gate).
- E5 Verify: `bun run targets:check` exits 0 with the new scopes. E6 Done when `docs/pi-targets-coverage.md` lists every unverified item.
- If an E task fails: fix the implementation, not the test (R12); if the contract test itself is wrong, fix it in both instantiations and say why in the log.
