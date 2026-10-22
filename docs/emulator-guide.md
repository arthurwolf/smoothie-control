# Emulator guide (test firmware without the hardware)

Status: work in progress, updated as the emulation grows. Last updated 2026-10-22.

**Everything here is emulation only. It is not hardware qualification, and the emulated image must never be flashed to a board.**
Do not touch USB or serial ports of the real S3, C6 or Smoothieboard for emulator work; other agents hold custody of them.

## What it is

The full `smoothie_control_panel` app (ESP-IDF 5.5.2, LVGL 9.2.2, ESP32-S3 target) runs inside Espressif's QEMU fork
(`qemu-system-xtensa -machine esp32s3`, build `esp_develop_9.2.2_20250817`) on **ni-vm**. All compilation and QEMU runs happen on
ni-vm through `ni-build`; never compile or run QEMU locally.

QEMU has no ST77916 display, touch, ADC or SD-over-SPI model, so the firmware has an emulated board profile
(`CONFIG_SC_BOARD_EMULATED`, board name `qemu-virtual-360`) that replaces those pieces:

| Piece | Emulation | State |
|---|---|---|
| Display (360x360) | Framebuffer backend; `Renderer::flush` feeds the debug protocol, screenshots via `snapshot`/`bmp` | works |
| Debug console | Debug protocol over QEMU UART1 (GPIO17/18), host side is a TCP socket | works |
| SD card | VFS-level card served by the host (`emulated_sd.cpp` <-> `firmware/tools/emulated_sd_host.py`) over the same UART1 link, framed `0x03 + u32 length + payload` | mounts; demo content served from a flash overlay (see below) |
| Touch | No controller model; pointer events via debug `input down/move/up-pointer X Y` go through the same event path | injection only |
| Joystick | No ADC model; `input joystick X Y` (-1..1) injects the calibrated stick position; run 114 got no error reply (the response body was empty), so acceptance is shown but no effect on the UI was observed | injection only |
| Backlight | Virtual (no LEDC); brightness calls succeed | virtual |
| Settings | In-RAM NVS shim (real NVS partition lookup fails in QEMU); settings do not survive a reboot; is meant to remove the `platform_io_error` boot warning (absent in run 114; no before/after comparison run) | virtual, volatile |
| Wi-Fi | Virtual station coded to report connected 10.0.2.15 when an SSID is configured and to return `QEMU-Virtual-AP`/`QEMU-Open` from scans; no packets | virtual; not observed in any run (the `network`/`settings` console commands exist only in the USB-composite build, so they answer `unsupported`) |
| Audio | Virtual PCM sink: applies gain, honours cancel, logs `sc_audio virtual sink: ...`; no I2S | virtual; no sound was triggered in run 114, so the log line is unverified |
| USB composite, OTA slots | QEMU has no USB-OTG device model / the otadata partition crashed QEMU | not emulated |

Why UART1 for SD: the QEMU esp32s3 machine wires only UART0 (logs) and UART1. UART2 has no chardev, so anything on it is lost.
QEMU's UART has a small RX FIFO and no flow control, so the host paces replies (64-byte pieces, 1 ms apart) and the guest lowers
its RX full threshold.

## How to run it

From the repo root (use a fresh `N`; scratch folders live under `/media/arthur/build/`):

```
T=/media/arthur/build/smoothie-control-emulate-N; mkdir -p $T; touch $T/.scratch-reaper
setsid -f background-run python3 firmware/tools/remote_validate.py emulate --task-dir $T >$T/runner.out 2>&1
ilium progress set --command "python3 $PWD/firmware/tools/remote_validate.py emulate --task-dir $T --probe" --interval-seconds 60 --wait
```

Before registering, perform independent work until the runner has written its initial progress record; validate the probe once with `ilium progress check`. Register once and wait through Ilium; do not poll. Build and emulated content-loading duration varies.
`remote_validate.py emulate` ships the working tree (including uncommitted edits) to ni-vm and runs
`firmware/tools/target_job.py --emulate-display`, which builds, boots QEMU, stages the SD card, captures a screenshot and tears down.

Outputs, in `$T/outputs/target-output/`:
- `emulated-screenshot.png` / `.bmp`: the captured screen
- `qemu-emulation.log`: guest serial log (grep `sc_emu_sd`, `sc_content`, `sc_platform`)
- `qemu-debug.log`: debug-protocol traffic
- `sd-card/`, `sd-fonts/`: the staged SD content the guest saw
- app, bootloader and partition binaries

Receipt logs: `/media/arthur/build/ni-build-receipts/<job_id>/stdout.log` (use `grep -a`); find the id with
`grep -a -o '"job_id": "[0-9a-f]*"' $T/dispatcher.jsonl | head -1`. Dispatcher exit 75 with empty logs means the job failed before
executing (transient); retry.

## Driving a running instance

`firmware/tools/debug_client.py --port tcp:HOST:PORT <command>` speaks the debug protocol (`command`, `sequence`, `button`,
`screenshot --out FILE`, `log --out FILE`). Within `target_job.py` it connects to the SD multiplexer's client port, not to QEMU
directly (the host mux owns the UART1 socket and relays non-SD bytes). See `docs/esp32-debug-interface.md` for the protocol and
its opt-ins (input injection and tracing need runtime opt-in).

## Pitfalls

- Other agents edit the same tree concurrently (`target_job.py`, `composition.cpp`, `revisions.cpp`, `debug.cpp`, CMake, sdkconfig). Edit around their hunks; never revert them.
- The emulated build uses its own partition table (`partitions/qemu-16mb.csv`, factory app, no otadata) because the otadata partition crashed QEMU; `boot_state()` returns empty when emulated.
- A card without a valid selection record shows "No valid selection record; explicit recovery required". That is the firmware's real recovery screen, not an emulator fault; the card needs a selection record or the Choose-interface flow.
- Capture admission currently waits at least 330 seconds for software-SHA/content loading, then uses the public debug protocol. This delay is emulator tooling behavior, not measured physical startup latency.
- Emulated results say nothing about timing, touch controller, panel, audio, radio or flash wear. Label them as emulation.

## Content overlay and emulation quirks (why things are built this way)

- **Serial SD is slow (~5 KB/s)**, so the 68 MB staged SD tree cannot be loaded over UART1. `tools/pack_emulated_content.py` packs `data`, `shared`, `interfaces/demo` and `interfaces/universal-small` (~8.4 MB) into a read-only flash partition `content` (offset 0x520000, `partitions/qemu-16mb.csv`). `emulated_sd.cpp` serves read-only opens, stats and directory listings of those paths locally (ROM fds 128..255); writes, config, selection records and every other interface still go to the host over serial. A host-side write to a file that also exists in the overlay is not seen by ROM reads. Other interfaces are not available in the emulator.
- **QEMU flash read bug:** `esp_flash_read` returns data shifted by 2 bytes with the first two bytes of every 64-byte stretch zeroed; the reader reads 64-byte blocks and keeps 62 bytes. The `esp_partition` API also fails in QEMU (`load_partitions returned 0x105` is expected); flash is read at the fixed offset.
- **ESP-IDF VFS keeps driver fds in 8 bits**, so ROM fds must stay below 256 (`rom_fd_base = 0x80`, at most 127 open).
- **QEMU does not emulate the ESP32-S3 SHA accelerator**; emulated builds set `CONFIG_MBEDTLS_HARDWARE_SHA=n` (otherwise manifest digests come out as garbage and recovery reports `manifest_digest_mismatch`). Software SHA plus loading make boot-to-Home take about 5 emulated minutes, hence the 330 s capture delay and 600 s limit.
- **Stacks/heap:** the content validator recurses about 5 KiB per nesting level and needs more than 64 KiB on the demo (a firmware property that hardware with the same content will also hit; not fixed here). Emulated builds give the main task 96 KiB and run `sc_storage` with a 128 KiB stack allocated from PSRAM (`Executor::start`); `esp_flash_read` asserts on a PSRAM stack, so ROM reads run in an internal-stack helper task. `CONFIG_FREERTOS_WATCHPOINT_END_OF_STACK=y` names an overflowing task.
- Log level is warn: use `ESP_LOGW` for diagnostics. On a failed run the outputs are not fetched; read the receipt `stdout.log` (it carries the transcript tail, `OVERFLOW_LINES` and `PANIC_LINES`) and resolve backtraces with `xtensa-esp32s3-elf-addr2line` on ni-vm.

## Not emulated / open work

Real touch controller (CST816/CST9217) and ADC models, real I2S, real radio, OTA slots, USB composite (and its `network`/`settings` console commands), IO expander/battery/RTC (the PMIC is absent in the emulated profile). Run 114 (2026-10-22) booted with no `power_configuration_invalid` or `platform_io_error` warnings.
This file is updated as each is added.

## Qualified demo boundary

Receipt `2ad4f9c342f04cd686f5d1422c03bd4f` completed with remote cleanup verified. Home and Print from media screenshots were visually inspected: real demo icons and readable captions render. This is not physical-switch, radio, optical or latency acceptance. Earlier screen-decoding crashes remain an intermittent-stability concern; one successful run does not establish their root cause.

The runner retains exact UART bytes in `qemu-emulation.raw` and replacement-decoded text in `qemu-emulation.log`; malformed UTF-8 cannot terminate transcript collection. Run 114 executed the Settings/asset-status/return sequence, but four of its five captures are byte-identical "Print from media" frames, so it did not demonstrably reach Settings or return Home; treat navigation coverage as unproven. Its gestures are never replayed after an uncertain outcome, and a partial navigation capture fails the job.
