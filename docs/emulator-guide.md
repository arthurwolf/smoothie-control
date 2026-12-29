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
| Wi-Fi / networking | Historical virtual-station builds skipped lwIP initialization and never reported an IP; forcing connected state aborted `getaddrinfo`. The new OpenETH backend initializes the real stack; runtime qualification passes below. Scans and credentials remain simulated. | real IP/DNS/HTTP/HTTPS verified; radio simulated |
| Audio | Virtual PCM sink: applies gain, honours cancel, logs `sc_audio virtual sink: ...`; no I2S. Emulated builds default sound on at volume 0.5 | virtual; run 119 logged one 440 Hz tone from a boot self-test (`composition.cpp`, emulation only) |
| USB composite, OTA slots | QEMU has no USB-OTG device model / the otadata partition crashed QEMU | not emulated |

Why UART1 for SD: the QEMU esp32s3 machine wires only UART0 (logs) and UART1. UART2 has no chardev, so anything on it is lost.
QEMU's UART has a small RX FIFO and no hardware flow control. SD replies use 96-byte pages: the guest requests each subsequent
page after consuming the previous one, and the guest lowers its RX full threshold. Debug traffic shares the link; large debug
commands still use timed pacing. Full-app reliability of this revised transport remains under test.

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

- Other agents edit the same tree concurrently (`target_job.py`, `composition.cpp`, `volume.cpp`, `debug.cpp`, CMake, sdkconfig). Edit around their hunks; never revert them.
- The emulated build uses its own partition table (`partitions/qemu-16mb.csv`, factory app, no otadata) because the otadata partition crashed QEMU; `boot_state()` returns empty when emulated.
- Boot order is the stored interface (NVS `v2:<id>`) when valid, then the other valid SD folders by name, then flash folders, then the embedded demo (`builtin:demo`); each attempt succeeds when its home screen is displayed. A card with no valid interface folders therefore ends at the embedded demo, and when every attempt fails the recovery screen appears. (The old rule that only an empty card with no preference could fall back to the demo no longer applies.)
- Trace-enabled emulated builds start navigation tracing before application startup, so a late QEMU host can still observe the first completed package frame. The no-SD runner waits for `frame_scene`, `frame_assets 0`, and a matching completed `frame_submit`/`frame_complete` before its first screenshot; it then requires zero Home asset failures. This avoids capturing the initial placeholder repaint as the icon-complete Home screen. Each simulated navigation action uses the completed-frame boundary instead of fixed multi-second sleeps when tracing is available. The trace ring holds 256 records. Before input the runner briefly freezes recording and asks for the next sequence number. During the frame wait it reads up to 16 consecutive records at a time with the emulator-only `log-batch CURSOR` command. Recording continues while the host checks dispatch and the matching presentation. A reported gap discards incomplete frame evidence. The header and title diagnostic dumps still freeze the ring. SD-backed qualification retains its conservative 330-second/SD-idle gate; no-SD firmware without trace support also retains the 330-second fallback. These are runner gates, not measured physical startup latency.
- Emulated results say nothing about timing, touch controller, panel, audio, radio or flash wear. Label them as emulation.

## Content overlay and emulation quirks (why things are built this way)

- **Card reads over the shared serial port are slow.** The default emulator stages `demo`, `universal-small`, the shared screen library and nine font sizes. The packer indexes the staged `data` tree in the read-only `content` partition at `0x620000` (capacity `0x9e0000` bytes in `firmware/partitions/qemu-16mb.csv`). If the payload is too large, it leaves the largest eligible files under `data/screens/src/shared/machine-v1` and `data/screens/src/universal-small` on the host. Package, interface and Home definitions stay in flash. If the remaining data still exceeds capacity, packing fails.
- **Reading after a write.** The guest reads deferred files and files marked with `--writable-file` from the host. Other packed files stay immutable in flash. A host edit to one of those files only appears after repacking. The host serves 96-byte pages and releases its reply buffer after the last page or when another operation replaces the read.
- **QEMU flash read bug:** `esp_flash_read` returns data shifted by 2 bytes with the first two bytes of every 64-byte stretch zeroed; the reader reads 64-byte blocks and keeps 62 bytes. The `esp_partition` API also fails in QEMU (`load_partitions returned 0x105` is expected); flash is read at the fixed offset.
- **ESP-IDF VFS keeps driver fds in 8 bits**, so ROM fds must stay below 256 (`rom_fd_base = 0x80`, at most 127 open).
- **QEMU does not emulate the ESP32-S3 SHA accelerator**; emulated builds set `CONFIG_MBEDTLS_HARDWARE_SHA=n` (otherwise SHA-256 digests come out as garbage; this was seen as `manifest_digest_mismatch` with the old manifest-based firmware, and the embedded demo's own SHA-256 check still needs it). Software SHA and content validation can take several emulated minutes. The no-SD runner uses the debug frame trace instead of treating 330 seconds as proof of readiness; initial frame readiness is bounded by the remaining part of 600 seconds, each screenshot transfer by 180 seconds, and all post-Home navigation/capture work by 1,800 seconds. BMP screenshot responses use 1,152 decoded bytes per request so captures require about one-third as many UART exchanges as the previous 384-byte limit.
- **Stacks/heap:** the content validator recurses about 5 KiB per nesting level and needs more than 64 KiB on the demo (a firmware property that hardware with the same content will also hit; not fixed here). Emulated builds give the main task 96 KiB and run `sc_storage` with a 128 KiB stack allocated from PSRAM (`Executor::start`); `esp_flash_read` asserts on a PSRAM stack, so ROM reads run in an internal-stack helper task. `CONFIG_FREERTOS_WATCHPOINT_END_OF_STACK=y` names an overflowing task.
- Log level is warn: use `ESP_LOGW` for diagnostics. On a failed run the outputs are not fetched; read the receipt `stdout.log` (it carries the transcript tail, `OVERFLOW_LINES` and `PANIC_LINES`) and resolve backtraces with `xtensa-esp32s3-elf-addr2line` on ni-vm.

## Not emulated / open work

Real touch controller (CST816/CST9217) and ADC models, real I2S, real radio, OTA slots, USB composite (and its `network`/`settings` console commands), IO expander/battery/RTC (the PMIC is absent in the emulated profile). Run 114 (2026-10-22) booted with no `power_configuration_invalid` or `platform_io_error` warnings.
This file is updated as each is added.

## Qualified demo boundary

Receipt `2ad4f9c342f04cd686f5d1422c03bd4f` completed with remote cleanup verified. Home and Print from media screenshots were visually inspected: real demo icons and readable captions render. This is not physical-switch, radio, optical or latency acceptance. Earlier screen-decoding crashes remain an intermittent-stability concern; one successful run does not establish their root cause.

The runner retains exact UART bytes in `qemu-emulation.raw` and replacement-decoded text in `qemu-emulation.log`; malformed UTF-8 cannot terminate transcript collection. Run 119 (2026-10-22) reached Home, Print from media, back to Home, then Printer settings (tap at 250,270), then Back to Home; the final Home capture is byte-identical to the first. Replies from `enable`/`input` carry an empty OK body. The navigation phase needs a 120 s debug-client reply timeout because the guest answers slowly while reloading content (run 115 timed out at 20 s). Touch is still pointer injection only.

### Asset admission and title qualification (2026-10-22)

Real Home, Print and Settings navigation now runs in the full-app emulator. Repeated frame requests previously queued duplicate reads of the same pinned asset until the storage backlog rejected icons; composition now shares one outstanding read per package revision/path (old revision-based firmware) and routes its completion to the newest requesting frame. Receipt `60249b818e5643f89207cb0435e30e34` restored the Settings row icons without enlarging the queue. Receipt `20faeb8e0ad24087ae71740b6a3378b9` retains intact title pixels: Home and Settings share identical Printer-prefix pixels. Visual-reading claims of missing letters in these captures were withdrawn. This is emulated content/render evidence, not physical startup or panel acceptance.

The full-app runner now continues into all 17 SDK cases after capture; a full-app success therefore requires their terminal result too. The eight navigation captures must show each focus/action transition and restore Home to its original pixels; asset-status must report zero failed image loads on Settings and Wi-Fi. Wi-Fi focus and destination captures are named candidates until actual pixels establish the reached screen. Unsupported radio/network console operations remain explicitly unverified.

### Deliberate no-SD qualification

`firmware/tools/remote_validate.py emulate --internal-demo --task-dir <marked scratch directory>` builds the real S3 application with `SC_EMULATED_NO_SD`. The virtual SD mount returns storage_unavailable after the debug link initializes, so the normal recovery path must select the firmware-embedded authored package. It does not substitute screens or populate guest SD files. Embedded members are independently compressed, bounded by their original lengths and verified against their embedded SHA256 after decompression (interface id `builtin:demo`, read by `storage/builtin_content.cpp`).

The title-fit no-SD full-app run (receipt `aedb66975df541e8bbb53f509a2b9c2f`) passed eight navigation captures and the then-current 16 SDK cases. Captures show Home, Print, Settings and Wi-Fi navigation, zero reported image failures, and Home restored pixel-identically. The compiled-font source added afterward passes all 17 SDK cases (receipt `9e1d51c06d694000a7101698811c97c0`); its full-app no-SD run is still pending, so the earlier screenshots do not qualify that newer source. Physical SD detection, actual startup timing, optical appearance and electrical touch remain separate.

## Real network access qualification (2026-10-24, in progress)

Host regressions (measured with the old revision-based firmware, so the `revision storage` suite no longer exists) pass: settings 107, network 173, settings storage 173, online client 200 and revision storage 205 reported checks (remote receipt `e53aefec6a6c48b489477b12d3e45540`, exit 0). The online suite checks HTTPS certificate-bundle attachment against SDK doubles. Actual QEMU networking now passes all32 cases (receipt `270fce03ba2544358ddb199d69244b54`, exit0, remote cleanup verified); full-app navigation is also verified in the requalification below.

The emulator networking upgrade uses OpenCores virtual Ethernet and QEMU user-mode networking beneath ESP-IDF's real lwIP stack. Wi-Fi scanning and credentials remain simulated. No host bridge, root access or physical board is required. The adapter must report an address received from the actual network interface, never a fabricated connected flag.

The standalone acceptance command is `python3 firmware/tools/remote_validate.py network --task-dir /absolute/marked/scratch/directory`. Use the scratch lifecycle and progress-monitor procedure above. This command builds and runs real ESP32-S3 firmware on ni-vm through ni-build; it never flashes a board. The actual guest received10.0.2.15, resolved example.com, returned local HTTP200/404 and authenticated HTTPS200, and fetched public https://example.com/ (HTTP200,577 bytes, expected body). Untrusted-root and wrong-identity certificates, oversize/truncated bodies, DNS failure, refused connections and stopped-interface requests were rejected. Reconfiguration/restart restored web requests; shared/owned event-loop lifecycle checks passed. Retained transcript: `docs/emulator-status/network-2026-10-24.log`.

The runner starts isolated loopback HTTP and HTTPS fixtures. A generated CA is added only to the standalone test application's certificate bundle; the production bundle is unchanged. The firmware uses host UTC supplied to that test build so certificate validity dates are checked. The acceptance transcript requires HTTP body/status checks, authenticated HTTPS, rejection of an untrusted certificate, hostname failure, refused connections, public HTTPS and shutdown/reconfiguration/restart recovery. `firmware/tests/network-transcript.test.py` checks that incomplete, duplicated, failed or panicking transcripts cannot be accepted.

Virtual Ethernet can test firmware web behavior but cannot qualify physical Wi-Fi association, authentication, signal strength, interference or radio timing. Existing screenshots are historical until a current full-app run is verified.

The full emulator application seeds an unset clock from its remote build UTC, without rewinding a newer clock. Certificate verification remains enabled. This is not time synchronization: rebuild an old emulator image before testing certificate validity against today's services. Hardware clock policy is unchanged. Network-only and full-display QEMU jobs use a separate dated dependency cache so a physical-board validation job cannot hold their preparation lock.

Full-app requalification: receipt `4adac106f8774ad1b6ab370a0108d2c7`, exit0, remote cleanup verified. Screenshots confirm Home → Print → Home → Settings → Wi-Fi → Home; Wi-Fi shows actual `10.0.2.15`, and the log confirms build-UTC initialization. SDK16 pass. Existing `shared/gestures-v1` content admission was repaired with traversal/case/version isolation retained (old revision-based firmware; revision-store suite since deleted); settings/network/settings-store/online/revision-store host regressions pass107/173/173/200/211 checks (receipt `e76a43ded408494bac0595d5e2e96600`). No existing inbound firmware HTTP server was found; forwarding is not applicable.
