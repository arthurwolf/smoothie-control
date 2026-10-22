# Port to Waveshare ESP32-C6-Touch-AMOLED-2.16 (multi-target firmware)

Status: build-system split written; S3 regression build running on ni-vm; C6 board code in progress (2026-10-20).
Goal: one firmware tree builds both the round ESP32-S3 board (unchanged) and the square C6 board.

## Evidence (vendor demo repo, read-only, not built or run)
Source: github.com/waveshareteam/ESP32-C6-Touch-AMOLED-2.16 (no LICENSE file at repo root; check before copying code, otherwise rewrite from the register values).
- I2C0 SCL=7 SDA=8: AXP2101 PMIC, touch, QMI8658, PCF85063, ES8311/ES7210.
- LCD QSPI: PCLK=0, D0..D3=1..4. 480x480, SH8601-compatible init (CO5300 per wiki).
- LCD CS = 15 and touch INT = 5 (vendor display_bsp default and XiaoZhi board config), but vendor user_config.h says CS=5, INT=15. CONFLICT: verify on hardware (probe INT activity / panel response).
- Touch reset 11. No LCD reset GPIO and no backlight GPIO: display power/reset = AXP2101 ALDO3 off/on; brightness = DCS 0x51.
- SD card is SPI on GPIO0 (CLK), 1 (MOSI), 2 (MISO), CS 6: the SAME pins as the LCD QSPI. SD and display cannot be used at the same time without bus arbitration.
- BOOT button = GPIO9. KEY button GPIO not found in any vendor source; PWR key is on the AXP2101.
- Audio I2S: MCLK19 SCLK20 DIN21 LCLK22 DOUT23.

## Decisions (assumptions, recorded per the autonomous workflow)
1. Memory (C6: about 328 KiB free heap at factory boot, no PSRAM possible). On C6 these are off or shrunk through Kconfig defaults:
   - WAMR plugin engine and its 512 KiB arena: off.
   - Prefetch cache (524288 default): 0 or about 32 KiB. Asset cache (1 MiB default): about 96 KiB.
   - Debug screenshot shadow (5 bytes/pixel = 1.15 MB at 480x480): unavailable; the debug `hello` already reports pixel availability.
   - Main task stack 96 KiB: must be measured on C6, not copied.
   - LVGL partial strips: 2 buffers of 480 x N x 2 bytes, N chosen at runtime (existing shrink logic).
2. Content on C6 comes from the flash `interface` FAT partition; SD is `absent` in the C6 profile at first (shared bus). Prerequisite check: the S3 firmware must already boot and render with SD absent.
3. Console: phase 1 = USB-Serial/JTAG console, no SC_DEBUG_*; composite USB, mass-storage handoff and maintenance mode are native-USB features and are reported unsupported on C6.
4. Build: `IDF_TARGET` becomes a cache variable; S3-only keys move from `sdkconfig.defaults` into a per-board overlay; C6 overlay sets `CONFIG_IDF_TARGET="esp32c6"`. `target_job.py` gains a target option (riscv32-esp-elf toolchain, `--targets=esp32c6`), built on ni-vm only.
5. Board layer: optional expander, AXP2101 init before the display (DC1 + ALDO1-4 at 3300 mV, about 8 register writes, no XPowersLib), profile fields instead of `id` string checks, panel driver chosen by profile (st77916 / sh8601), SPI max transfer derived from width, even-aligned flush windows for the AMOLED.
6. Shape: profile geometry must reach the core viewport as a non-round 480x480; add a 480 square parity fixture (TS vs native).

## AXP2101 facts (from vendor pmicpower library, rewritten not copied)
I2C 0x34. DC1: reg 0x82 = (mV-1500)/100, enable reg 0x80 bit0. ALDO1..4: reg 0x92..0x95 low 5 bits = (mV-500)/100, enable reg 0x90 bits 0..3. 3300 mV: DC1 = 0x12, ALDO = 0x1C.

## Steps (earliest unchecked first)
- [x] Chatroom claim naming `/dev/ttyACM1` and the owned files.
- [x] Gate build files by target (CMake SC_TARGET, sdkconfig.<target>.defaults overlays, sc_platform/wamr REQUIRES, manifest rules); latency-profile test passes. S3 build still to be re-verified (step below).
- [x] Touch CST9217 path, sdkconfig.esp32c6.defaults, PSRAM sites guarded via bulk_memory.hpp (written, not compiled).
- [ ] `target_job.py` esp32c6 support; S3 build re-verified with size delta.
- [ ] C6 board profile + AXP2101 + SH8601 display + CST9217 touch + buttons.
- [ ] Memory trims behind Kconfig; measure free heap on device.
- [ ] Square viewport + parity fixture.
- [ ] Host tests, S3 and C6 builds via ni-build, flash `/dev/ttyACM1` only, hardware check.
- [ ] CHANGELOG `[Unreleased]`, `firmware/docs/hardware.md` C6 section, README.

## Status 2026-10-21 (measured on the board)
- Boots and runs stably from the flash-embedded built-in package `demos/c6-compact` (4 small screens) with a compact theme (no per-component overrides). The 3D-printer demo cannot be decoded in about 350 KiB: its screens are 45-120 KB of YAML and the manifest alone peaks at 210 KB.
- Main task stack 49152 B (peak use about 10 KB after boot, 38,032 B free minimum). A 24 KB and a 40 KB stack both faulted; the render path needs about 41 KB at its peak. Asset cache 48 KiB, prefetch 32 KiB.
- Free internal heap 99,172 B (largest block 62,464 B) at adoption_ready.
- New downsides: compact theme; tiny built-in content instead of the 3D-printer demo.
- Open: Home render and touch not visually verified (no screenshots on C6); CS/INT vendor conflict; CST9217 report ack byte; AXP2101 power configuration warning; 658 stale parity fixtures from other agents' contract edits.
