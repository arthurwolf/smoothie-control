# Screen latency work: final report (2026-10-22)

Companion to `latency-current-state.md` (how the display path works and the advisor's 31 ideas).

## Status in one line
Coded and correctness-tested together. **Not yet measured on the real panel.** Download mode was reached (2026-10-22), the last-commit trace build was flashed and its console answers, but the panel has no SD card, so it shows only the "copy the data folders to the SD card" message, never repaints on navigation, and has nothing to time.

## What was done
- Current-state report written: `latency-current-state.md`.
- Advisor returned 31 ideas. Outcome: 20 implemented, 9 variants of implemented ones, 2 rejected (dropping the RGB565 byte swap, and TE-pin sync).
- Main edits: `Renderer::present()` split into `stage_frame()` and `refresh_now()`; DMA strip fallback shrinks by a quarter instead of halving; separate `lvgl` and `lvgl_timers` trace spans; bounded LRU text-run cache (`sc_platform/text_run_cache.hpp`); wider `-O2` hot-path set; host-mode includes and an `interfaces` suite in `firmware/tools/remote_validate.py`.
- Parity fixtures regenerated (657 cases).

## Verified (correctness only)
- Full host suite `all`: exit 0.
- Host latency suite: exit 0 (functional unit tests; it prints no timings).
- ESP32-S3 target build: exit 0.
- QEMU: 16 tests, 0 failures.

## Not verified
- **Speed.** No baseline-versus-current `frame_submit` / `frame_complete` timing exists. The installed S3 app console never answers `hello`, so software cannot enter download mode. Needed: hold BOOT while powering up or replugging USB.
- **Size, controlled.** Non-debug image: baseline (HEAD) 4,453,888 bytes, current 4,556,032 bytes, difference +102,144. This includes about 107 files of other agents' uncommitted work, so it is not attributable to these changes. `.flash.text` +98,792, `.flash.rodata` +3,236, `.dram0.bss` -13,944, `.ext_ram.bss` +13,976.
- **Unoptimized build.** The tooling has no debug (unoptimized) option.
- **Mainstream Smoothie comparison.** Mainstream Smoothie has no ESP32-S3 build, so no same-board comparison exists.

## Ready for the measurement
Both trace-enabled images are built and flash-ready (scratch, not durable): last commit `/media/arthur/build/smoothie-control-final-verify/t-dbghead/outputs/target-output/` (4,447,792 bytes) and current tree `.../t-dbgcur/outputs/target-output/` (4,549,344 bytes). `esptool` 5.6.0 is in `/media/arthur/build/smoothie-s3-measure/v/bin/esptool`.

Procedure once the S3 shows up as "Espressif USB JTAG/serial debug unit": flash baseline, `debug_client.py command enable 1` and `trace 1`, run one fixed navigation sequence, `log --out`; repeat with the current image; compare `frame_submit` and `frame_complete`.

## Hardware attempt, 2026-10-22
- User held BOOT while plugging in USB; the S3 appeared as the ROM Serial/JTAG device. Flashed the last-commit trace build (`t-dbghead`) with esptool 5.6.0 (all regions hash-verified). `--after hard-reset` re-entered ROM because BOOT was still held; `--after watchdog-reset` returned to the application. `hello` and `info` now answer.
- The panel reports `/sd=absent /flash=absent`. UI content (interfaces, shared screens and every font except one compiled-in Montserrat 14) is read only from the SD card (`sd_fonts.cpp` reads `<root>/data/fonts/`); the internal `interface` flash partition is host-filled, currently not a valid FAT volume (`storage flash host` returns `usb_storage_unavailable`), and cannot supply the fonts.
- Result: 10 injected navigation inputs produced one `frame` record in total (342 us, an unrelated repaint); input admission to dispatch was about 1.6 ms. Screenshot returns `not_ready` (no completed raster). Those numbers are not screen timings.
- Staged SD content tree is ready (72 MB; demo package 2 MB, fonts 9 files): `build_sd_content.py` output in the scratch folder `/media/arthur/build/smoothie-control-final-verify/content/sd`.
- Panel state left as found: maintenance mode 0, last-commit trace build installed (not the user's original image).

## Needed to finish the measurement
Insert a FAT-formatted SD card into the S3 panel's slot before it boots (storage initialises at boot). Then: `maintenance 1`, `storage sd host`, copy the staged tree plus a selection record, `storage sd app`, `maintenance 0`; run the fixed navigation sequence on the last-commit build and on the current-tree build (flash through `reboot download`, which works from maintenance mode) and compare `frame_submit` / `frame_complete`.

## Update 2026-10-23
- The SD card was present and does mount: a diagnostic trace build (extra `diag=` fields in the `settings` console reply, `main/composition.cpp`) reported `/sd=application`. The earlier `/sd=absent` came from the previous image/run, not a missing card.
- Demo content (`data`, `shared`, `interfaces/demo`) was merged into the card; it already held the other interfaces and `selection.1`.
- After `maintenance 0` the S3 enumerated for 3 s and then left USB (later a reboot/USB-remount loop, now handled by the controls lane). Cause not yet isolated: boot crash with the card content, or the diagnostic build.
- Speed measurement still pending; S3 custody released to the controls lane.

## Update 2026-10-24: emulator comparison (emulation only, not hardware)

Full-app QEMU runs with the same navigation (two taps on the Home title button), last commit f4d602fc versus the current working tree (includes other agents' uncommitted work). Receipts de29127fd36c415dbd8774ab804ecee3 (last commit) and c0d8077c4b3146c083860b778aa3a2ea (current). Trace times are microseconds of emulated time; one sample per build, QEMU is not deterministic.

| Tap | input_admitted to frame_complete, last commit | current tree |
|---|---|---|
| 1 | 118.2 ms | 147.2 ms |
| 2 | 124.0 ms | 140.9 ms |

Result: the current tree is not faster in the emulator; it is about 15 to 25 percent slower. The emulator has no QSPI panel, DMA or real flash cache, so it cannot show the hardware gains; it does show the software path did not get cheaper. Cause not isolated (the current tree also carries other agents' changes). Real-panel timing remains unmeasured.
