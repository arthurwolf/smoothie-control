# Smoothie Control ESP32 panel: how a button press becomes pixels today (2026-10-19)

Board: Waveshare ESP32-S3 1.85" round touch (360x360, ST77916, QSPI), 240 MHz, 16 MB flash, octal PSRAM 80 MHz,
ESP-IDF 5.5.2, LVGL 9.2.2 (software renderer, 1 draw unit), build optimized for SIZE (-Os) to fit composite USB + dual OTA.

## Measured (from docs/TODO.md; scheduler-observed, not optical)
- Button poll gap ~155 ms (earlier), now edge-time stamped GPIO events. 25 ms release debounce.
- Press -> dispatch ~3 ms; scene rebuild + layout ("placement") ~38 ms; damage diff ~7 ms; scene setup ~10 ms.
- Input-to-frame 138-393 ms, final LCD completion 172-537 ms depending on image. LCD flush alone ~35 ms median.
- Startup content validation 1.4-1.9 s per screen (now deferred to idle). Native 100 idle ticks allocated 103,900 times.
- User now reports the screen is "still very slow to react and update". Board currently unusable for measurement.

## The path
1. GPIO edge ISR (button_edges.cpp) stamps edge time; `Inputs::poll` (inputs.cpp) runs once per scheduler turn, runs gesture
   logic (tap / hold 0.6-1.5 s / hold 1.5 s, action on RELEASE), touch is polled over I2C.
2. ONE cooperative scheduler task (app_main.cpp loop, `Application::turn()` composition.cpp:2106) does EVERYTHING serially:
   storage admit, frozen event batch (4 ms budget, 64 events), lifetimes, settings, input poll, transport poll, Tick events
   every 20 ms (Core/Machine/Plugin/Package = 4 dispatches), `renderer_.tick()` (= `lv_timer_handler`), background work
   (prefetch/validation), power, host services (100 ms). Then `vTaskDelay(pdMS_TO_TICKS(2))` (tick = 1 ms).
3. Engine (native/core): dispatch -> scene cache (focus moves restamp, else rebuild: layout, 1/64 snapping, text measure via
   LVGL font calls) -> RenderFrame (vector of nodes, strings, std::optional fields, copied by value into `present`).
4. `Renderer::present` (present.cpp): validates every node's finite geometry (loops over all nodes and draw primitives),
   re-resolves assets with `assets_.find` (map lookups, refcounts), `theme_tokens`, builds dirty areas (now FULL-WIDTH bands),
   moves the frame, `lv_obj_invalidate_area`. Whole-surface invalidate on any non-continuing frame.
5. LVGL 9.2.2 refresh timer (default period LV_DEF_REFR_PERIOD = 33 ms, unverified in tree) renders on its next firing, so an
   invalidation can wait up to ~33 ms before any work starts. Render mode PARTIAL, two buffers of 360 x 12 rows x 2 B =
   8,640 B each in internal DMA RAM (reduced from 36 rows to fix DMA allocation failure). A full 360x360 frame = 30 strips.
   Every strip: LVGL draw (SW, -Os) -> `flush` cb: debug_flush hook, `lv_draw_sw_rgb565_swap` (CPU byte swap of every
   pixel), `esp_lcd_panel_draw_bitmap` (one queued SPI transaction, trans_queue_depth = 1) -> completion ISR counter;
   `flush_wait_cb` polls `complete_flush` with `vTaskDelay(1)` (>= 1 ms granularity per strip when it must wait).
   Each draw_bitmap also sends CASET/RASET/RAMWR command phases before pixel data (extra SPI transactions per strip).
6. LCD link: QSPI on SPI2_HOST, pclk 40 MHz (3 MHz only for the one-time identity read), 4 data lines => theoretical
   ~20 MB/s => 259 KB full frame ~13 ms ideal; max_transfer_sz 21,600 B. TE pin GPIO18 declared in profiles.cpp:37 but UNUSED
   (no tearing sync, no VSYNC-aligned flush). SPI bus cannot go beyond 80 MHz; ST77916 QSPI write max not yet checked.
7. Frame body draws: text via LVGL `lv_draw_label` with glyphs from SD-loaded font files (memfs) -> glyph bitmap lookups
   in PSRAM-backed font data per draw; images decoded PNG/JPG (lodepng, tjpgd) into an asset cache (LV image cache resized to 0:
   `lv_image_cache_resize(0)`), so every repaint re-reads cached decoded assets via the app cache; shapes drawn by LVGL SW.
8. Memory: PSRAM is the default malloc target (SPIRAM_USE_MALLOC, ALWAYSINTERNAL=0, reserve internal 64 KiB), so ordinary
   heap objects (frames, strings, vectors, LVGL data) live in slow 80 MHz octal PSRAM through the cache; DMA buffers are
   internal. Flash cache config and I/D cache size/line size unmeasured. Core 1 appears unused: the whole UI runs on one
   task (main task, 98 KiB stack); USB task at priority 5; Wi-Fi/lwIP on their own tasks.

## Known latency contributors (ranked by plausibility)
A. Single-threaded serial pipeline: render (tens of ms) blocks input poll and the engine; LCD flush waits are polled.
B. Full engine rebuild + std::vector/std::string/optional churn on every screen change; present() re-validates and re-resolves.
C. Software rasterizer compiled -Os with a single draw unit, text from PSRAM fonts, per-strip pixel swap on the CPU.
D. Tiny 12-row strips: 30 flushes and 30 command phases per full frame; strip granularity increases flush overhead.
E. 33 ms LVGL timer + 20 ms tick cadence + 2 ms scheduler sleep + 25 ms debounce quantize responsiveness.
F. No tearing/TE sync, no frame pacing, no fast-path for animations; PSRAM contention with SPI DMA and Wi-Fi.
G. Content: screens decode synchronously (80-100 KB YAML), asset decode, SD reads inside the scheduler (partly prefetched now).
H. Diagnostics (DebugSpan, debug_record, ESP_LOGI during present) are compiled in the hot path.

## Constraints
- Both cores must keep identical layout semantics (TS and C++); engine-visible changes need parity coverage.
- DMA-capable internal RAM is scarce (previous 36-row buffers failed allocation); USB composite and Wi-Fi share it.
- No flashing/serial without the USB custody holder; all verification now goes through host + ESP32 target (QEMU) jobs.
- ni-build remote compilation only; no local compile.

# Speed-up ideas from the advisor review (31, grouped by file-ownership lane)

Items marked [check] need the API or config name verified against LVGL 9.2.2, esp_lcd_st77916 2.0.2 and ESP-IDF 5.5.2.
Open questions the lanes must answer first: does the DRAW_MAIN callback (render.cpp) cull nodes against the layer clip area
(it fires about 30 times per full frame with 12-row strips), and is LV_DEF_REFR_PERIOD really 33 ms in LVGL 9.2.2.

## Lane 1: display driver and flush (panel.cpp, renderer.hpp, board.cpp, profiles.cpp)
1. Replace the `vTaskDelay(1)` poll in `flush_wait_cb` with a task notification from the transfer-done ISR.
2. Call `lv_refr_now` right after `present()` queues invalidations; lower the default refresh period as a fallback.
3. Drop the per-strip CPU byte swap ([check] `LV_COLOR_FORMAT_RGB565_SWAPPED`, panel data_endian, ST77916 vendor option).
4. Larger strips (12 to 36-60 rows) once internal RAM is freed; [check] PSRAM-backed DMA draw buffers.
5. `trans_queue_depth` 1 to 2 so the next strip queues during the previous transfer.
6. QSPI pclk 40 to 80 MHz behind a Kconfig knob [check the ST77916 maximum write clock].
7. Use the TE pin (GPIO18) for tearing sync (optional, low latency value).
8. Remove hot-path `ESP_LOGI` from `present()`; faster UART baud / lower log level for a latency profile; confirm `DebugSpan` and `debug_record` compile out without `SC_DEBUG_TRACE`.

## Lane 2: renderer draw path (render.cpp, present.cpp, display/*)
9. Cull nodes against the layer clip area before any draw-descriptor setup.
10. Compute text metrics once per frame revision in `present()`, not per strip.
11. Cache rasterized text runs (bounded LRU) and blit them as images.
12. Dirty bands expanded by glyph bleed instead of full width.
13. Move the finite-geometry validation out of `present()` to frame production.
14. [check] Pre-decode assets to RGB565 / RGB565A8 at cache time.

## Lane 3: scheduler and input (composition.cpp `turn()`, app_main.cpp, inputs.cpp, button_edges.cpp)
15. Replace `vTaskDelay(2)` with a notification wait woken by GPIO ISR, touch interrupt, flush completion and a tick timer.
16. Dispatch the release edge immediately with its timestamp and suppress bounce afterwards (removes the 25 ms debounce wait).
17. [check] Touch INT pin to skip the per-turn I2C read when idle.
18. Idle tick diet: Core tick only when a deadline or animation needs it; other ticks at 100 ms; no idle allocations.
19. Pin the main task to core 1 and Wi-Fi/lwIP/USB to core 0.
20. Dual-core split: a renderer task owning LVGL and flush waits fed by a frame queue; alternative [check] `LV_OS_FREERTOS` with 2 draw units.

## Lane 4: memory, build and config (sdkconfig.defaults, Kconfig.projbuild, CMakeLists)
21. Size the 98 KiB main stack from its measured high-water mark; move non-UI stacks/BSS to PSRAM where allowed.
22. Per-file `-O2` for LVGL draw_sw, display/* and hot core files while the image stays `-Os`.
23. Disable unused LVGL formats/widgets/decoders to pay for 22.
24. Larger instruction/data caches and 64 B lines (RAM trade-off); [check] flash speed/mode.
25. LVGL allocator in internal RAM so draw layers leave PSRAM.
26. SD SPI frequency (default 20 MHz to 40 MHz) and a larger `max_transfer_sz`.
27. A latency build profile: assertions, stack checks and heap poisoning reduced; debug profile intact.

## Lane 5: engine and content (native/core, content_background.cpp)
28. Wire `on_screen_prepared` to `produce_scene` / `commit_scene` so prefetched neighbours are laid out in the background.
29. Bounded text-measurement memo with the exact key from docs/TODO.md, invalidated on `MeasurementsChanged`.
30. Reuse frame node storage across frames (arena, fewer `optional<string>` copies).
31. Pre-compiled binary screen cache so repeat decodes are a read, not a YAML parse.

## Status update 2026-11-07 (display easy-wins audit)
Most ideas in this snapshot are already implemented: notification-based flush wait, queue depth 2, culling, text cache, RGB565 asset pre-conversion, deadline scheduler, core pinning, latency profile, compiled screen cache, touch-interrupt wakeup (`inputs.cpp:307-325`, idle read gated at `:493`).
Measured on the round S3 (seed-7, 100-step navigation walk): strips of 24 lines instead of 12 cut median step latency 38.6 -> 24.8 ms and max 87.1 -> 41.7 ms for 17.5 KB less free internal RAM (Kconfig default for the round board is already 24). Main-task stack peak is ~74.6 KB of 88 KiB, so it cannot be shrunk. A 60 or 80 MHz pixel clock was slower (median 51 ms, stalls up to ~1 s), so 40 MHz stays. The CPU byte swap stays (LVGL 9.2.2 has no swapped format). Details: `docs/plan/2026-11-07-display-easy-wins.md`.

Update 2026-11-13: strip height measured on the 2.41-inch (16 lines) and long bar (24 lines); taller strips gave at most 8% on the median and left under 30 KB of internal RAM, so both stay as they are. The five-inch RGB panel renders into full framebuffers and does not use the strip height. Neither small board wires a touch interrupt GPIO; both poll.
