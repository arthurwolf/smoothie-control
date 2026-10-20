# ESP32-S3 performance plan: code placement, display link, two-core split

Status: plan only. Nothing here is implemented. Written 2026-10-20 from the discussion about memory use, code placement, display communication and cores.

## 1. Purpose

Make the ESP32-S3 panel firmware (Waveshare ESP32-S3 1.85" round touch, 360x360 ST77916 over QSPI, 240 MHz, 16 MiB flash, 8 MiB octal PSRAM at 80 MHz) respond faster to touch and navigation, without losing stability. Three families of change are covered, each as an experiment that is measured before it is kept:

- A. Code placement: hot display/render code into internal RAM (IRAM); an all-or-nothing test of running the rest of the code from PSRAM.
- B. Display link: six ideas to speed up the path from rendered pixels to the panel.
- C. Cores: a deliberate two-core split instead of floating tasks.

## 2. Baseline (last installed build)

Source: target receipt `df6a88b5e5414813922a7e1c576b0ff8`, app SHA256 `d60dfac11917e907bae209368df16abf88834ae2e4b974bebe7faea19ab30078`, built 2026-10-19 22:09. Figures from the linker map and partition table, not from the running device.

| Resource | Baseline |
|---|---|
| App image | 3,533,216 B of a 6 MiB OTA slot (56%) |
| Flash code (`.flash.text`) | 0x28f530 = 2,684,208 B |
| Flash read-only data (`.flash.rodata`) | 0xb3228 = 733,736 B |
| IRAM code (`.iram0.vectors` + `.iram0.text`) | 96,035 B |
| Internal static data (`.dram0.data` + `.dram0.bss`) | 66,496 B |
| Instruction / data cache | 32 KiB / 32 KiB (`latency` profile) |
| Main task stack | 98,304 B |
| Internal heap floor kept free for LVGL | 65,536 B (`SC_LVGL_INTERNAL_FLOOR_BYTES`) |
| Display link | QSPI, 40 MHz, 360x360 RGB565 (about 259 KB per frame) |
| Runtime free heap, largest block, stack high-water | not measured; Phase 0 measures them |

Facts about the current code (verify before relying on them):

- Display driver: `firmware/components/sc_platform/display/panel.cpp`. Two internal DMA strip buffers, LVGL partial render mode, clock `SC_DISPLAY_PCLK_HZ` (default 40,000,000, range 10-80 MHz, panel limit unverified), flush completion by interrupt plus semaphore, CPU byte swap with `lv_draw_sw_rgb565_swap` before each strip, TE pin GPIO18 declared in `board/profiles.cpp` but unused.
- Tasks: UI on the main task (pinned to core 0 by ESP-IDF). Workers created by `Executor::start` with plain `xTaskCreate` (no core pinning): `sc_storage` (32768 B, prio 3), `sc_transport` (8192, prio 5), `sc_audio` (6144, prio 3), `sc_guest` (12288, prio 2), `sc_update` (8192, prio 2), `sc_net` (8192, prio 2); `sc_usb` (6144, prio 5) in `usb_device.cpp`. See `firmware/main/composition.cpp:336-351`.
- Code runs from flash through the instruction cache. PSRAM holds data only. `SPIRAM_USE_MALLOC` is on.
- Internal RAM is the scarce resource: DMA buffers have failed to allocate, and two recent crashes were heap exhaustion.

## 3. Rules that apply to all phases

- Compilation only on ni-vm via ni-build (`cargo`-style local entry points are not used here; the ESP32 build uses the project's existing target job). No local compilation.
- No flash, serial or reset without the USB custody release from the navigation/timing owner. Read `docs/esp32-debug-interface.md` first. Write only after a fresh custody check; return custody with an explicit release record.
- No Git command without exact per-command authorization.
- Machine actuation stays disabled.
- Layout and geometry parity (TypeScript core vs C++ core) must not change. This plan touches placement, transport and scheduling only. If any item changes visible pixels, stop and add parity coverage.
- Every experiment is a build option or Kconfig switch, off by default until measured to help, so that it can be reverted without code removal.
- Add an `[Unreleased]` CHANGELOG entry for every user-visible or build-visible change, in the same change.
- Report memory with the Phase 0 method before and after every phase.

## 4. Phase 0: measurement harness (prerequisite for everything)

Goal: be able to say "this changed latency by N ms" and "this cost N bytes of internal RAM".

0.1 Latency marks: use the existing `nav_storage_read`, `nav_activate`, `nav_present`, `nav_lcd` debug marks; add `flush_start`, `flush_done`, `render_strip` per strip and a per-frame total. Record cold and warm screen changes for a fixed set of screens (Printer status Home, Settings, return to Home) plus one scroll or animation case.
0.2 Runtime memory report over the debug interface: internal free, minimum free ever, largest free block, PSRAM free, largest PSRAM block, DMA-capable largest block, stack high-water for every task (main stack included, per the note in `sdkconfig.defaults` to read `scheduler_stack_free_bytes` before shrinking it).
0.3 CPU profile: per-core idle percentage over a navigation run; ESP32-S3 instruction-cache miss counters during a screen change, to learn whether instruction misses matter at all.
0.4 Baseline run on the installed image: record all of the above as the reference. Keep the raw files in the task scratch folder; put summary numbers in this plan's results section (section 11).
0.5 Static size report script: parse the linker map for the baseline table in section 2 so every later build prints the same rows and signed byte deltas.

Done when: one command prints static sizes with deltas, one hardware run prints latency and runtime memory for the fixed screen set, and baseline numbers are recorded.

## 5. Phase A: code placement

### A1. Hot display code into IRAM (target experiment)

- Candidates: LVGL software draw files used by the panel (fill, blend, rectangle, label/glyph drawing, image blit), the RGB565 swap, the flush callback and the strip dispatch, the renderer's inner loops.
- Method: a linker fragment file (`linker.lf`) in the component, naming whole object files, not per-function `IRAM_ATTR` scattered through third-party code. Add a Kconfig `SC_IRAM_HOT_RENDER` (default off until measured).
- Constraint: code in IRAM must not call flash-resident code while the flash cache is disabled; keep it to code that runs with the cache enabled, and check with the IDF linker report that no flash-only callee sits on the path in interrupt context.
- Budget: IRAM cost comes straight out of the internal heap. Set an explicit budget (start at 100 KB added, hard stop when internal free after boot falls below the 64 KiB floor plus a margin that Phase 0 shows to be safe). Rank candidates by measured time share (Phase 0.3) and move the heaviest first, stopping when the gain per KB flattens.
- Measure: screen-change latency and frame time before/after; internal free and largest DMA block after boot and after the heaviest screen.
- Keep if: median screen-change latency improves by a meaningful, repeatable margin (define the threshold from the Phase 0 noise: at least twice the run-to-run spread) and memory margins hold. Otherwise revert to default off.

### A2. Rest of the code from PSRAM (all-or-nothing test)

- ESP-IDF can copy the entire flash code section into PSRAM at boot (`SPIRAM_FETCH_INSTRUCTIONS`, and `SPIRAM_RODATA` for read-only data). It cannot place individual modules there without a hand-written custom linker script, which this plan does not do.
- Cost: about 2.6 MiB of the 8 MiB PSRAM for code, about 0.7 MiB more for rodata. Instructions then compete with the heap, fonts, frames and display DMA for the PSRAM bus. It shares the same instruction cache, so a cache hit is no faster.
- Possible gain: octal PSRAM at 80 MHz moves data faster than quad flash at 80 MHz, so instruction-cache misses should be cheaper, and execution no longer stalls while flash is being written.
- Run it as a single on/off experiment after A1 (so the hottest code is already in IRAM), with the prefetch and cache sizes unchanged. Measure latency, frame time and PSRAM headroom (including the 512 KiB prefetch cache and the four stored scenes).
- Keep only if it helps and PSRAM headroom still covers the worst-case content (the full demo admission peak of 2,384,864 bytes plus the screenshot copy). Otherwise leave off and record the result.
- Also record the interaction with the 32 KiB instruction cache and with quad-I/O 80 MHz flash reads (the latter takes effect only when the bootloader is reflashed; note whether that was done for each run).

## 6. Phase B: display link (six ideas)

Run after A1 so render time is not hiding transfer time. Each has its own switch and its own measurement.

B1. 80 MHz QSPI clock. Set `SC_DISPLAY_PCLK_HZ` to 80,000,000 as a test. Find the ST77916 write-clock limit in the vendor datasheet first (primary source, cite it in the results). Look for corrupted pixels, blank panel, or intermittent errors across a long run and across temperature if possible. Expected: full frame about 13 ms to about 6.5 ms. Keep only if stable; otherwise try the next divider the SPI driver allows.
B2. Tearing-effect (TE) synchronisation. Wire GPIO18 as an input interrupt, start the flush only in the safe window of the panel's refresh, or at least pace frames to it. Primary benefit is no tearing and consistent frame timing, not raw speed. Verify the TE pin is actually connected on this board revision before relying on it.
B3. Larger strips. Raise the preferred strip height as far as internal DMA RAM allows (currently 12 rows in the notes; the driver halves the strip when the DMA block cannot hold two buffers). Trade-off: strip RAM versus fewer command phases (CASET/RASET/RAMWR) and DMA setups per frame. Consider one large buffer plus a small second one if the allocator allows it. Re-measure internal free and DMA largest block.
B4. Overlap render and transfer. Establish from the LVGL version in the tree what its flush wait does with two buffers; the current comment in `panel.cpp` says LVGL serialises strips. If rendering strip N+1 can run while strip N is on the wire, enable it; otherwise implement the handoff (render task fills buffer A while the transfer completes B) while keeping LVGL state touched from one task only. Verify with the per-strip marks that render and transfer actually overlap.
B5. Remove the CPU byte swap. Either render directly in wire order (LVGL colour format or a swapped-RGB565 build option) or use a panel register for byte order if the ST77916 supports it. Pixel output must be identical; compare captured screenshots byte for byte against baseline for the fixed screen set.
B6. Send only what changed. Confirm that each flush sends only the invalidated narrow band (dirty region padded by 2 px plus text reach) and not whole strips; trim the window sent per strip to the dirty rectangle with the correct address commands. Check `SC_DISPLAY_FULL_WIDTH_BANDS` stays off.

Done for Phase B when each of B1-B6 has a recorded result (kept with numbers, or rejected with the reason), screenshots match baseline pixels except where a deliberate change is documented, and no new display corruption appears over a long soak (at least one hour of automated navigation).

## 7. Phase C: two-core split

Today only the UI task is deliberately placed (core 0). Everything else floats. Target layout:

- Core 0 (everything the user feels): main UI task, input polling, layout, LVGL drawing, display flush and the TE/DMA completion handling. Display interrupts should be installed from a task on this core.
- Core 1 (background): storage (`sc_storage`), content decode and prefetch, audio, plugin host (`sc_guest`), updates, network, transport if not time critical, and USB (`sc_usb`) with its interrupts, so priority-5 work no longer preempts the frame path.
- Wi-Fi/lwIP: set the Wi-Fi task core (`CONFIG_ESP_WIFI_TASK_CORE_ID`) to core 1 if the SDK allows it; check where the lwIP tasks run.

Method: add a core-affinity argument to `Executor::start` (default pinned per role from one table in `composition.cpp`) using `xTaskCreatePinnedToCore`; Kconfig `SC_CORE_SPLIT` (default off until measured). Do not split LVGL across cores. Verify thread-safety of every cross-core handoff (existing fixed queues and the executor admission lock cover most of it; list any shared state touched from both cores and review it).

Optional heavier step (only after the above is measured): split the render pipeline so core 1 does swap and DMA submit while core 0 draws the next strip. This overlaps B4; do it once, not twice.

Watch: both cores share the PSRAM bus and caches, so background decode on core 1 can still slow core 0's PSRAM reads. Measure with and without prefetch running. Also re-check stack sizes (Phase 0.2) and task priorities after the move, and the watchdog (idle task on each core).

Done for Phase C when per-core idle percentage and latency are recorded with the split on and off, the split is on by default only if it measurably helps, and a one-hour soak shows no watchdog resets, deadlocks or queue overruns.

## 8. Order and gating

1. Phase 0 (measure). Nothing else starts before the baseline exists.
2. A1 (IRAM hot render), then B1, B5, B3 (cheap link wins), then C (core split), then B4/B6/B2, then A2 (PSRAM code test last, because it changes how every other result is read).
3. After each step: rebuild on ni-vm, pass the 15 SDK tests and the host tests, run the fixed screen set on hardware, record results, keep or revert the switch.
4. If a step regresses stability (heap exhaustion, display corruption, watchdog), stop, revert that switch, and record why before continuing.

## 9. Risks

- Internal RAM exhaustion: IRAM code, bigger strips and extra stacks all draw on it. Keep the 64 KiB internal floor plus the margin from Phase 0 as a hard gate.
- 80 MHz display clock may be out of spec: unverified against the panel.
- PSRAM code may slow things through bus contention rather than speed them up.
- Two-core races: LVGL is single-threaded; any new cross-core path needs review and a stress test.
- Hardware access is shared: USB custody must be released by its owner before any device step.
- Measurement noise: use repeated runs and a median, define the keep threshold before looking at results.

## 10. Definition of done

All of the following, with evidence:

1. Phase 0 harness exists and the baseline is recorded (static sizes, runtime memory, latency, per-core idle).
2. A1 and A2 each have a recorded keep-or-reject decision with before/after numbers. Kept options are built into the default configuration; rejected ones are documented and left off.
3. B1-B6 each have a recorded keep-or-reject decision with numbers and, for B1, a cited primary source for the clock limit.
4. The core split (Phase C) is implemented behind `SC_CORE_SPLIT`, measured, and left on by default only if it helps.
5. The final image improves the median screen-change latency over the Phase 0 baseline by a stated, measured amount (target: a clear, repeatable reduction; report the actual percentage whatever it is), and no cold or warm navigation case regresses.
6. Pixel output is unchanged from baseline for the fixed screen set (byte-for-byte screenshot comparison) except for documented deliberate differences.
7. Memory margins hold: internal free after boot and after the heaviest screen stay above the Phase 0 safe margin, largest DMA block still allows the strip buffers, PSRAM headroom covers the worst-case content.
8. Stability: a soak of at least one hour of automated navigation with no reset, watchdog, heap failure or display corruption, on the final image.
9. All SDK tests (currently 15) and the host tests pass; the TypeScript/native parity tests are unaffected.
10. Final report: signed byte deltas for flash, IRAM, internal data, PSRAM, and the before/after latency table. Docs updated (`docs/TODO.md`, `CHANGELOG.md` `[Unreleased]`, `firmware/docs/latency-current-state.md`, `docs/esp32-debug-interface.md` if the harness changes). Installed receipt id and app SHA256 recorded, and USB custody released with an explicit release record.

## 11. Results (fill in during the work)

Record each experiment as: switch name, build receipt id, app SHA256, static size delta, runtime memory, latency table (cold/warm medians and spread), pixel comparison result, decision.
