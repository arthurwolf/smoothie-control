# Three-screen bring-up plan (round 1.85", long-bar 3.49", five-inch)

Created 2026-11-05 from Codex session 01a19f2a (2026-11-03..04) and chatroom history. Square screen is out of scope (user removed it 2026-11-03).

## Loop contract
Work every task that needs no user. When only physical checks remain (touch, buttons, what the display shows, replug), ask once in a single batched message with selectable options, pause the goal, and resume from this file when the user reports. Never ask for what logs, serial, screenshots or tests can show.

## Rules
- Reserve each board with `ilium resource reserve <agent> <slug> <duration>` (slugs: round-screen-usb, long-bar-esp32-s3, esp32-s3-5inch); wait once; release after use. Post claim/release in the chatroom.
- Builds only through ni-build; flash only with hash readback; keep the last user-tested firmware restorable.
- Shared layout/geometry stays identical in `packages/core` and `native/core`; board trade-offs live in board profiles.
- Add `[Unreleased]` CHANGELOG entries; keep this file's checkpoint section current.

## Dynamic workflow
Use a Workflow with parallel lanes, one per screen (disjoint file ownership), each sized with canon-lookup, then one integration and independent-verification stage:
1. Lane A long-bar input, Lane B five-inch glitch, Lane C regression/round-screen guard.
2. Integrator merges, runs host tests and full ni-build, flashes sequentially (one board reserved at a time).
3. Tester agent verifies the integrated result independently.

## Tasks
1. Long-bar: validation worker stack is only about 3.3 KiB free at 60 KiB. Measure headroom, make the margin safe (bound or shrink validation work, or raise stack within heap budget); add a host regression.
2. Long-bar: touch. Verify against manufacturer touch transaction; get serial/trace evidence of touch events (input injection plus trace) and prove touch press/release reaches the UI.
3. Long-bar: buttons. Prove prompt button navigation (latency under 100 ms measured), no reboot over a scripted 50-event run; capture and fix any panic/reset cause (enable usable logging or coredump).
4. Five-inch: identify scanout glitch on screen switch (bounce buffers, cache, PSRAM bandwidth, framebuffer count, tearing). Capture evidence by screenshot/camera or frame readback where possible; try fixes one variable at a time; flash best candidate.
5. Round: confirm no regression after shared changes (boot, touch, buttons).
6. Flash final builds on all three, hash-verified; update docs/TODO.md checkpoint and CHANGELOG.
7. Measure firmware flash/RAM size per project rule only if preparing a PR (not now).

## Definition of done
All three screens run our firmware from the final flashed hash-verified images and: (a) long-bar touch and both navigation buttons act within 100 ms and survive a 50-event scripted run with no reboot, confirmed by the user; (b) five-inch shows no glitches on repeated screen switching, confirmed by the user; (c) round screen unchanged and working; (d) host tests, ni-build target builds and independent Tester verification pass; (e) boards released, CHANGELOG and checkpoint updated.

## Checkpoint 2026-11-05 (integrator)
- Done in tree: long-bar stack raised to 69632 bytes with runtime headroom guard and host regression; long-bar debug-USB target build option; touch_stats trace; tools/bar_input_stress.py (compiles, not run on hardware).
- Five-inch: no change; the 64-byte cache-line single-framebuffer image stays as flashed. The board has only a CH340 UART, so no screenshot or injection route; the glitch needs a camera on the panel or the user's eye. Candidate single-variable order: bounce rows, pixel clock, PSRAM speed, double buffer with vsync swap.
- Round: baseline replay at /media/arthur/tmp/screens-round/replay.sh works. Open: a fresh-boot `trace 1` plus input burst dropped the device off USB twice (unexplained, possibly existing trace-build bug).
- Open: host background suite result, integrated target builds, flashing with hash readback, 50-event run, reboot cause, utility YAML inventory test (198-gesture-screens-unit.test.ts:22) failing from other agents' YAML edits.

### Integrator results 2026-11-05
- Host background suite (ni-build) exit 0. ni-build target builds exit 0 for waveshare-349-bar (--debug-usb), elecrow-crowpanel-advance-50 and waveshare-original-touch-185 (--debug-usb --s3-usb-local-only).
- Long-bar flashed at 0x20000 with the integrated image (SHA256 ff814e93...81a0, 5,160,672 bytes), readback hash identical. Previous app region (6 MiB at 0x20000) backed up with SHA256 1fee7616...3b8c in the scratch folder smoothie-control-bar349/integ (restorable by write-flash 0x20000). After flash the framed debug channel on the long-bar JTAG port gives no reply (hello/info time out, device stays enumerated, no reboot loop): the new long-bar debug-USB image is not yet proven to start debug_start; cause unknown. Touch/button latency and 50-event run NOT measured.
- Round: not reflashed (still the older image). Baseline replay: hello/info/inputs fine; `trace 1` plus input burst makes the device reboot (reproduced at 5.5 days uptime, back after ~100 s), so it is not fresh-boot-only; the trigger is trace + input burst in the debug build.
- Five-inch not touched (no debug channel).

## Checkpoint 2026-11-05 (second round)
- Long-bar booted again: worker stack back to 61440 (a 69632 stack failed allocation, largest internal block 63488); guard minimum headroom 2048. Flashed sha256 53514bb8854b080c7345fab63cf767aed3fce7afa68f2d6dd150a9b3e0ca8afc, readback verified; 50 injected button events, no reboot; touch_stats 15029 ok / 0 failed.
- Button latency median 380 ms. Cause (from code, not yet changed): `PressTiming.gap_ms=300` in contracts/native/include/smoothie_control/gestures.hpp; a single press is held back for the double-click window. Reaching <100 ms needs immediate singles for buttons without double/triple bindings (TS and C++ parity) or a shorter gap. Decision pending user's product call; recommended: immediate single on buttons with no multi-click binding, keep gap for bound buttons.
- Unmeasured: validation_stack_free (demo cached as validated), physical touch, five-inch glitch.

## Checkpoint 2026-11-06 (fourth board: Waveshare ESP32-S3-Touch-AMOLED-2.41, slug 2-41-inch)
- Board: ESP32-S3 QFN56 rev v0.2, 16 MB flash, 8 MB PSRAM, USB serial 28:84:85:B1:5A:44. RM690B0 600x450 AMOLED over QSPI (SH8601 framing, even-boundary updates, 16-row window offset, MADCTL 0x36=0x30), FT6336 touch at I2C 0x38 (polled, INT is on the TCA9554 expander), SD over SPI, BOOT on GPIO0 only. Pin map, init sequence and touch transform come from the vendor demo and schematic; see firmware/docs/hardware.md.
- Code: profile `waveshare-241-amoled`, rm690b0 branch in display/sh8601.cpp and panel.cpp, ft6336 touch in input/inputs.cpp, sdkconfig.waveshare-241-amoled.defaults, wiring in tools/target_job.py and remote_validate.py, host profile test (28 checks). Host job (ni-build receipt 55c1c5ef95f34142a4297040fd9804bb) passed for all five profiles; target build `--debug-usb --confirmed-board-profile waveshare-241-amoled` passed.
- Backup of the vendor 16 MB flash: scratch folder smoothie-control-s241/backup/full16m.bin, SHA256 6ce18bd6c63599cd8584e5334282afbfa44b23dd689de65bf49d871ee6e9474d (restore with write-flash 0).
- Flashed with esptool, per-segment hash verified: bootloader 0x0 (2854c34c...6271), partition table 0x8000 (5da8d808...557c), otadata 0xf000 (7d2c7ac4...c62c), app 0x20000 SHA256 9c906f978db0d4c5ee2765a22f2ac5367ed27ebbc7200614bfe2939c5da5ca49 (5,175,952 bytes).
- Observed: debug channel answers `hello`; `screenshot` returns the demo "Printer status" screen at 600x450 (framebuffer content, not the physical glass). Trace and input injection were off (opt-in), so no touch or panel log was captured; the ESP console is disabled in the debug-USB image.
- Unverified: physical display output and orientation, touch position and direction, BOOT key, SD behaviour without a card, FT6336 chip id read.
