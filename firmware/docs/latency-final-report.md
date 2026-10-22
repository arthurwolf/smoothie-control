# Screen latency work: final report (2026-10-22)

Companion to `latency-current-state.md` (how the display path works and the advisor's 31 ideas).

## Status in one line
Coded and correctness-tested together. **Not yet measured on the real panel**: the ESP32-S3 needs to be put in download mode by hand before the timing comparison can run.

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
