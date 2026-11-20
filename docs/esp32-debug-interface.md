# ESP32 USB console, screenshots and storage

The ESP32-S3 application exposes a composite native USB device: a CDC ACM serial console and one mass-storage function with two logical volumes. The volumes correspond to device filesystem paths `/sd` and `/flash`; the computer chooses its own mount paths. The console supports normal panel input injection, rendered screenshots, bounded RAM timing records, storage ownership and recovery commands. It is a local developer interface, not authentication or a machine-authorization bypass.

Input injection is off after boot and requires `enable 1`. Tracing requires compiled support and then `trace 1`. Injected events use the normal scheduler, dialogs, editors, wake handling and machine authorization. Use an isolated machine setup when exercising actionable screens. An `OK` input reply means admitted, not completed; never automatically retry an input after an ambiguous timeout.

## Configuration and connection

`CONFIG_SC_USB_COMPOSITE` defaults on for the supported ESP32-S3 configuration, subject to console conflicts. Composite mode includes the debug service regardless of the legacy `CONFIG_SC_DEBUG_USB` switch. `CONFIG_SC_DEBUG_TRACE` independently controls timing-record support and defaults off. The remote `target --debug-usb` build enables debug and trace in private defaults.

Select UART or no ESP-IDF console. Neither the primary nor secondary console may claim USB Serial/JTAG, and the USB CDC console must be disabled. Composite USB owns the shared native USB PHY; it cannot coexist with another application owner of that PHY. Application USB identity differs from the ESP32 ROM downloader, so the serial path can change across reboot or recovery. `/dev/ttyACM0` below is an example: identify the actual device explicitly. The host baud setting is nominal for native USB.

With composite mode disabled, the legacy optional `CONFIG_SC_DEBUG_USB` transport uses USB Serial/JTAG and does not expose mass storage or the composite console's maintenance commands. It refuses to replace an installed Serial/JTAG driver. Do not run a terminal monitor and the client on the same port.

Legacy USB and UART debug transports also provide read-only `network`, `health` and `settings` commands when their application status providers are available. The newly exposed `settings` response includes masked settings and recent diagnostic summaries; host debug receipt `472711e9351c4e3db1f1e74e0dd2cace` passes, while target and physical checks remain pending. These report Wi-Fi scan/connection state and boot-health flags without exposing a password or modifying settings. The host debug regression passed, including missing providers, extra arguments, input opt-in and legacy maintenance rejection (receipt `d77c408fdd2b41399bbc9ea4c48b02a6`). The network and health commands were physically verified over legacy USB on the 3.49-inch long-bar display, including a confirmed reboot and saved Wi-Fi reconnection; other boards and the UART transport remain to be verified.

## Framing and commands

Use `firmware/tools/debug_client.py`. It opens the explicitly named POSIX serial port exclusively, does not reset the device merely by opening it, and never automatically retries input. Each request starts with the start-of-text byte `0x02`, then `<positive-id> <command>\n`. Replies are `SCDBG1 <id> OK [payload]\n` or `SCDBG1 <id> ERR <reason>\n`. There is one outstanding request per client; identifiers correlate replies and do not deduplicate actions.

The start-of-text byte resets an interrupted request without executing its prefix. Do not try to recover an interrupted command by sending an empty newline: that can terminate a previously buffered actionable command. Use the client, which supplies the framing byte for every request. Malformed and oversized lines are rejected; partial commands time out and are discarded. Query `hello` before acting.

| Command | Purpose |
| --- | --- |
| `hello` | Protocol version, input/trace state, trace availability and pixel availability |
| `help` | Composite console command names |
| `info` | Firmware version, uptime, maintenance state and volume ownership |
| `enable 0` / `enable 1` | Disable/enable injected input |
| `input activate`, `input back`, `input next`, `input previous` | Button and encoder navigation |
| `input up`, `input down-direction`, `input left`, `input right` | Spatial focus navigation |
| `input down X Y`, `input move X Y`, `input up-pointer X Y`, `input cancel` | Pointer gesture in display pixels |
| `input adjust DELTA`, `input scroll DX DY` | Encoder adjustment and scrolling |
| `input joystick X Y` | Normalized stick position, each axis -1..1 (used by the emulated board, which has no ADC) |
| `input key NAME`, `input text TEXT` | Keyboard/editor input |
| `snapshot` | Freeze a completed raster; returns generation, width and height |
| `bmp GENERATION OFFSET COUNT` | Independently decodable base64 chunk of a top-down 24-bit BMP; maximum 1,152 decoded bytes |
| `pixels GENERATION OFFSET COUNT` | Read-only RGB565 compatibility retrieval; maximum 128 pixels, four hexadecimal digits each |
| `trace 0` / `trace 1` | Freeze/resume timing recording without clearing it |
| `trace navigation` | Record navigation/frame stages while omitting scheduler and general drawing noise; preserves explicit cursor/loss semantics |
| `log CURSOR` | One timing record, oldest retained cursor/loss indication, or end cursor |
| `network` | Read-only Wi-Fi status JSON: `state`, `ssid`, `ip`, `rssi`, `internet`, `error`, `scanning` and the strongest scan results; never contains the password |
| `settings` | Read-only `config.yaml` settings dump, one `key=value` per registry entry with ` (default)` on values that are not stored explicitly; `wifi.password` is shown only as `<N chars>` |
| `storage` | Report ownership/availability of both volumes |
| `sd-import begin TRANSFER SEQ FOLDER TOTAL` | Start uploading one interface folder (`[a-z][a-z0-9_-]{0,47}`, or `shared` for the shared library) of `TOTAL` bytes into `data/screens/src/.incoming-FOLDER/`; the existing folder is untouched until `publish` |
| `sd-import path-begin` / `path-fragment` / `chunk` | Declare the next file's relative path in hex fragments, then send its bytes in contiguous hex chunks (`chunk TRANSFER SEQ OFFSET LAST HEX`, `-` for an empty file) |
| `sd-import publish TRANSFER SEQ` / `sd-import abort TRANSFER SEQ` | Publish: check `package.yaml` and `interface.yaml` (id = folder; not for `shared`), move any existing `data/screens/src/FOLDER` to `.trash-FOLDER-N`, rename the upload into place, then delete the old copy and refresh the interface list. Abort: delete the incoming folder |
| `sd-import state` | After `sd-import enable`, report the last completed and active transfer IDs for this firmware session; the values reset on reboot and do not establish a restart-safe identity |
| `storage sd host` / `storage sd app` | Hand SD to the host / return SD to the application; maintenance required |
| `storage flash host` / `storage flash app` | Hand flash to the host / return flash to the application; maintenance required |
| `maintenance 1` / `maintenance 0` | Persist maintenance/normal mode and reboot; host-owned volumes must be returned first |
| `reboot download` | Enter ROM download mode from maintenance; host-owned volumes must be returned first |

The screenshot client uses `snapshot` followed by `bmp` chunks, with a 900-second total transfer deadline for slower serial links and a separate per-request timeout. BMP offsets/counts are bytes; `pixels` offsets/counts are pixel indices. A new snapshot invalidates the previous generation. `not_ready` means no complete successful raster has been captured, not a black image. `pixels` remains available to compatible readers; the current screenshot client does not automatically fall back to it.

## Web console, human output, `man` and boot timeline (CrowPanel 5-inch)

- Every console command prints for a person by default (ls/df/cat/stat style, real `ls` flags `-1alhSrtdFR`); add `--machine` for the compact `OK key=value` / `ERR code` form that programs parse. `help NAME` and `man NAME` describe one command; pages are plain text in `/data/man/NAME.txt` on the card (source in `data/man/` in the repository; copy the folder to the card). `man -l` lists, `man -k WORD` searches (10 pages per call, `--from=N` continues).
- `scan` reports RGB scan-out health (vsyncs, frames, long frames). `stages` lists the boot stages with milliseconds since reset.
- `GET /f?p=/PATH` streams a raw card file with Content-Type, Content-Length and one `Range` (add `&dl=1` to download). `POST /api/cmd` runs one command; the server drops a request whose client has already closed the connection, because the single server task used to run abandoned requests one after another.
- Known open issue: after a reset the first web request can wait 40-95 s (data segment unacknowledged, retransmitted with doubling intervals) in about half of the boots. The firmware is fully started after about 1 s (`stages`); the cause is not identified. Clients should wait, not retry.

## Screenshots and timing


The display's partial RGB565 transfers also update a PSRAM shadow before wire byte swapping. Capture becomes ready after full pixel coverage and completion of the final transfer. A separate immutable snapshot lets rendering continue during download. Transfer failure invalidates readiness until coverage is rebuilt. The rectangular raster includes pixels outside circular glass.

A capture represents pixels submitted to the LCD, not proof of optical output, orientation, brightness or undamaged glass. Full shadow, snapshot and coverage use five bytes per pixel: a 360 × 360 raster needs 648,000 bytes. Allocation failure advertises `pixels=0` while leaving console/input/trace available. The maximum raster is 1024 × 1024. BMP bytes are generated on demand without a third full framebuffer.

The timing ring holds up to 256 records when compiled. Record layout is compiler-dependent; trace-disabled target builds reserve one unused record. Records carry monotonic microsecond timestamps, stage names and numeric metadata, not user text, credentials or machine payloads. Old records are overwritten with explicit sequence/loss reporting. Reset or power loss destroys the log.

`input_read` records physical sampling; `input_admitted` records accepted debug input; `input_dispatch` records queue age with millisecond timestamp granularity. `frame`, `paint`, `lvgl` and `scheduler` describe application stages. `lcd_complete` includes the delay until the scheduler observes completion. These form a timeline, not a proven causal link from an individual input to an optical change. Other input and timers can interleave.

Navigation diagnostics use `frame_scene` (duration = screen instance, value = revision), `frame_assets` (duration = unresolved asset count, value = revision), and `frame_submit` (duration = presentation identity, value = revision). `frame_complete` carries the presentation identity captured at the first submitted chunk; its duration is the final chunk's scheduler-observed transfer time. An asset-ready repaint can reuse a revision, so revision alone cannot establish completion. Mixed-presentation refreshes emit `frame_failed`; asset read/decode failures emit `asset_failed`. Filtered trace protocol and USB host regressions pass remote receipt `82cc5fcc20dc41cc9da346b1a812405c`; firmware target diagnostics remain under qualification, and installed-image timing is not yet established. The analyzer requires one `nav_origin` (duration = navigation request id, value = console input request id) after the exact admission and before the first target frame; it rejects missing, unrelated or ambiguous origins. Matching `nav_activate`/`nav_present` request IDs and the target `frame_scene` immediately preceding `nav_present` bind the request to its target. Fourteen synthetic analyzer tests pass. Collector-proven target identity and settling are still required; an origin alone does not establish which pixels completed.

Debug copies, USB servicing and trace recording add overhead. Compare tracing enabled/disabled and avoid screenshot downloads during baseline latency measurements. The client `log` operation freezes recording before downloading at most 256 records; recording stays frozen until `trace 1`.

```sh
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command hello
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command info
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command trace 1
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 sequence 'enable 1' 'input next' 'input activate' 'enable 0'
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 screenshot --out panel.bmp
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 log --out timings.jsonl
```

Choose unused capture filenames: the client refuses overwrites. Temporary captures belong in a marked task scratch directory. Closing the CDC connection or dropping its terminal-ready signal disables injected input and cancels an active gesture. Separate client processes cannot carry an `enable 1` session into a later input command. Use `sequence` to send ordered commands on one connection; it stops on the first error and never retries. A persistent terminal connection can retain its opt-in state.

For the original S3 in held rescue, `rescue_client.py supervise --serial 80B54ED7B8E8 --seconds 0 --stdio` owns the application serial link and renews the recovery lease while accepting newline-delimited debug commands on standard input. It emits one JSON reply per command; input replies deliberately omit entered text. `snapshot`, `bmp` and `log` replies carry the same data as the regular client. Closing standard input requests a return to held rescue; a lost or stalled host instead relies on the watchdog. Supervised storage, maintenance, recovery, timing retrieval, injected recovery-menu selection and a rendered screenshot have been exercised on the round panel. They do not establish physical touch or full navigation. Never run a separate debug client on the same serial link during supervision.

The client retries the specific Linux serial-enumeration failure observed when a USB device disappears during sysfs inspection, within the existing connection deadline. Host tests cover the retry and propagation of unrelated errors; physical recovery with this change remains unverified.

A touch click therefore uses:

```sh
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 sequence 'enable 1' 'input down 120 180' 'input up-pointer 120 180' 'enable 0'
```

`input cancel` cancels a gesture. A `busy` reply means admission failed. After an ambiguous timeout, inspect state before considering another action.

## Exclusive storage ownership

Composite S3 builds process at most one TinyUSB event before servicing the application CDC receive/transmit queues. The packaged TinyUSB default is sixteen events. This limits queued event work between console pumps, not elapsed time: an individual synchronous SD operation or a descheduled host can still interrupt supervision. The focused source-bound busy/idle host regression and original-S3 target compilation with 25 SDK checks pass; physical qualification of this limit is pending. Do not treat it as proof that mass-storage handoff or sustained writable publication is reliable.

Maintenance mode intentionally runs only the console: the panel UI does not run and the display can remain black while USB works. A black panel in this mode is not by itself a crash. To resume the panel, safely unmount both host filesystems, return any host-owned volumes with `storage sd app` and `storage flash app`, then send `maintenance 0`. Confirm `info` reports `maintenance=0` after reboot. Normal panel operation requires application ownership; do not leave maintenance enabled after storage work unless the user wants continued host editing.

Both volumes start application-owned. They appear as unavailable media to the host until explicitly handed over. Firmware-mounted FAT filesystems are never simultaneously exposed for host writes. Handoff refuses with `storage_busy` while a content write session is open, and detaches FAT before raw host access; `ContentFiles` is notified of the ownership change. Reclaim remounts FAT; a failure retains handles and is reported rather than allowing teardown underneath USB callbacks. An absent SD card does not make boot depend on SD availability.

`storage` and composite-console `info` include `sd_reason`: `ready`, `not_initialized`, `no_mounted_card`, `unsupported_geometry`, `drive_unregistered`, or `fat_lookup_failed`. This identifies the USB storage initialization stage; `no_mounted_card` means no mounted card handle was supplied and does not prove physical absence. The existing `/sd` field reports ownership or unavailability. One round-display trial reported the missing handle in normal and maintenance modes; other values and displays remain physically unverified. The reason does not diagnose the underlying mount error or later I/O failures.

An experimental `storage sd host-readonly` command requests a read-only handoff and reports `/sd=host-readonly`; host reload retains the selected mode, and changing mode while the host owns the volume is rejected in host tests. The supervisor accepts this command, `storage sd app`, `storage`, and `maintenance 0`/`maintenance 1`, returning to held rescue after an acknowledged maintenance reboot. On the original round panel, the card enumerated read-only in Linux, mounted read-only, and was unmounted and reclaimed before maintenance was cleared. This did not test actual rejected USB writes or compare the entire card before and after; physical card protection remains unqualified. Do not rely on this mode to protect a card until those checks pass.

The supervisor also accepts `storage flash host-readonly` and `storage flash app` for inspecting the flash volume and returning it to the application. It continues to reject writable flash handoff. On the round panel an initial flash read timed out and USB reset; its cause remains unknown. A later supervised read-only handoff successfully read and hash-verified all 85 manifest members (2,731,012 bytes), then unmounted and reclaimed the volume and cleared maintenance. One successful inspection does not establish reliable handoff. Unmount the host filesystem before returning ownership.

For supervised, explicitly authorized SD edits, `rescue_client.py supervise --serial 80B54ED7B8E8 --seconds 0 --stdio --allow-sd-write` additionally permits `storage sd host`. The option is restricted to supervised stdio and does not hand off the card by itself. On the original round panel (with the old revision-based firmware), a writable handoff, a verified host copy of a package, host unmount and application reclaim succeeded. Safely unmount and return ownership before exiting maintenance; other boards and power-loss behavior remain unverified.

Enter maintenance to release application content safely. `maintenance 1` persists the mode and reboots into the console-only path. Reidentify the serial device after reboot, then hand over only the volumes needed:

```sh
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command maintenance 1
# After the device re-enumerates, confirm its actual serial path.
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command info
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command storage flash host
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command storage sd host
```

### Nautilus and GNOME Disks: disks present but no mount button

The qualified board's on-media FAT labels are `SC-SDCARD` for the SD filesystem and `SC-FLASH` for internal flash. These labels travel with the media to other computers; no host-specific naming configuration is used. Linux mounts them under `/run/media/<user>/SC-SDCARD` and `/run/media/<user>/SC-FLASH` when those paths are available. Labels persist in the filesystems, rather than being rewritten by firmware; replacing or formatting media can remove them.

In normal panel mode, the two USB disks can enumerate with a size of 0 bytes and Linux can report `Media removed, stopped polling`. This means the application owns the filesystems. Nautilus cannot mount them until the maintenance/host handoff above succeeds. Installing another USB driver or formatting the disks does not perform that handoff.

Insert the SD card **before** the maintenance reboot: storage is initialized at boot, and inserting a card into an already running application does not initialize that card for USB export. Run `info` and `storage` after reboot; both volumes must report `host` before mounting them on the computer. If SD still reports `absent` or `usb_storage_unavailable`, inspect card initialization and filesystem compatibility without formatting existing data.

Linux processes the media insertion asynchronously after each `storage ... host` command. Wait for the filesystem to appear in Disks/Nautilus. Identify the exact board and each logical volume using its stable `/dev/disk/by-id/` links, rather than assuming `/dev/sdl` or `/dev/sdm` always refers to this board. On the currently qualified board the serial number is `80B54ED7B8E8`:

```sh
udisksctl info -b /dev/disk/by-id/usb-SMOOTHIE_SD_content_80B54ED7B8E8-0:0
udisksctl info -b /dev/disk/by-id/usb-SMOOTHIE_Default_content_80B54ED7B8E8-0:1
# Mount the filesystem device identified above; an SD partition may have a -part1 suffix.
udisksctl mount -b /dev/disk/by-id/usb-SMOOTHIE_SD_content_80B54ED7B8E8-0:0-part1
udisksctl mount -b /dev/disk/by-id/usb-SMOOTHIE_Default_content_80B54ED7B8E8-0:1
```

An unpartitioned FAT SD card uses the disk link without `-part1`; a partitioned card uses the filesystem partition reported by Disks or `lsblk -f`. `udisksctl mount` prints the actual host directory; open that directory in Nautilus. Device `/sd` and `/flash` are firmware paths, not Linux mount directories. If desktop automount has already mounted a volume, use its existing mount directory.

Unmount each actual filesystem device with `udisksctl unmount -b <filesystem-device>` before running `storage sd app` or `storage flash app`. Leave the board in maintenance with both volumes host-owned while editing them. Rebooting resets ownership to the application, so repeat the explicit host claims after a reboot. Returning to `maintenance 0` restores the panel interface after both volumes are safely returned.

Flush and unmount/eject the host filesystems before returning ownership. A successful host eject can return a volume automatically; the explicit `app` commands are idempotent. Do not send them while the computer still has pending writes. Both volume claims are independent; a missing SD can fail without preventing flash access.

```sh
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command storage sd app
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command storage flash app
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command storage
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 command maintenance 0
```

Normal mode scans the interface folders under `data/screens/src/` after reboot and decodes each screen when it opens. There is no file inventory, so extra files an operating system creates on removable media do not cause admission failure; they are simply not referenced by any screen.

### Verified Linux mount result (2026-10-15)

With a card inserted, both filesystems were verified simultaneously host-owned and mounted through UDisks. The SD disk contained a FAT partition: 15,927,345,152 bytes, filesystem UUID `3130-3138`, mounted from its `-part1` device. Default flash was an unpartitioned FAT filesystem: 4,022,272 bytes, UUID `0021-03D6`. Directory enumeration and file reads passed on both; both mounts were registered by the GIO UDisks volume monitor used by Nautilus. Existing contents were not formatted or edited.

The missing mount controls were resolved by `maintenance 1`, then `storage sd host` and `storage flash host`, allowing Linux media detection to finish, then mounting the SD **partition** and flash **disk**. No firmware or host driver change was required. SD/default volumes remain host-owned while mounted; the panel remains in maintenance until safe unmount and application reclaim. Mount paths and USB device letters can change on another machine or session.

## SD content and the embedded fallback

ESP32-S3 and ESP32-C6 builds embed an immutable authored demo in the firmware (interface id `builtin:demo`, read by `firmware/components/sc_platform/storage/builtin_content.cpp`). The S3 embeds the 3D-printer demo with independently compressed members; the C6 embeds its compact demo. When SD content is absent or unavailable, the application can use this package without formatting, repairing or writing to the card. Most additional interface packages and user data remain on SD (FAT, label `SC-SDCARD`):

- `data/screens/src/<folder>/` is one interface (`interface.yaml` with `id` equal to the folder name, `package.yaml` with metadata only, and its screens, theme and icons). `demo` is the 3D-printer demo; the others are `universal`, `universal-small`, `universal-large`, `printer`, `cnc`, `plotter`, `laser`, `lathe`, `marlin`, `smoothie-glcd` and `prusa`. `data/screens/src/shared/` is the shared screen library (`shared/...` paths in screens). The panel names interfaces `sd:<folder>`, `flash:<folder>` and `builtin:demo`. Old cards (`interfaces/`, `revisions/`) are converted with `firmware/tools/migrate_sd_layout.py`; see `documentation/interface-installation.md`.
- `data/fonts/montserrat-<size>.bin` (sizes 12, 14, 16, 18, 20, 22, 24, 28, 32) are the LVGL binary fonts used for SD-hosted interfaces. `firmware/tools/generate_sd_fonts.py` generates them. Compiled faces remain available for recovery when SD fonts are unavailable. The current loader change and its memory use, card-replacement behavior and physical rendering are still under qualification.
- `firmware/tools/build_sd_content.py` stages this whole tree (folder by folder, leaving out generator and test material) so it can be copied to the SD card through `maintenance 1`, `storage sd host`.
- A shared `data/icons/` folder does not exist: every icon belongs to an interface folder (or to `data/screens/src/shared/`) and travels inside it.

When the SD volume is unavailable, firmware with an embedded demo can use that explicitly identified fallback and retain the storage failure for diagnostics. On a readable card the boot order is: the stored interface when valid, other valid SD folders by name, valid flash folders, then `builtin:demo`; each attempt succeeds when its home screen is displayed, and a failure or 10 seconds without display tries the next. When every attempt fails the panel shows the recovery screen. Invalid folders are listed with their error and never chosen automatically. (A round-panel reboot test of the older revision-based selection restored a selected SD demo with a repair warning; it was measured with the old revision-based firmware and the new boot order has not been physically qualified.) The chooser can offer valid discovered interfaces; see `documentation/interface-installation.md` for the current limits and qualification status. No fallback repairs or overwrites SD files. Targets without an embedded demo may show the full-screen data-copy message (`kSdDataDocumentationUrl` in `main/composition.cpp`).

The `interface` flash partition is host-filled only: the firmware never seeds it. Existing nonblank media is never automatically reformatted. Flash interfaces use the same folder layout (`flash:<folder>`) and the same validation when opened. SD is never automatically formatted. The original round S3 recovery layout puts its interface partition at `0xc20000` and has a 6 MiB first OTA slot and a 5 MiB second slot; the long-bar and 2.41-inch partition tables observed in flash have 0x7c0000-byte slots and an interface partition at `0xfa0000`. Check the selected board's actual table and slot capacity before updating.

For the original round recovery layout, the rescue client checks the held device's selected slot before transfer: an image larger than 5 MiB can only target the inactive 6 MiB `ota_0` slot when `ota_1` is selected. The rescue firmware independently checks the actual destination partition and validates the image. Confirm the installed layout before relying on these host limits. If an update reports an error, inspect held rescue status before retrying: a finish error can occur after boot selection changes.

## ROM download and reset recovery

From maintenance, after returning both volumes, `reboot download` detaches application USB and restores the Serial/JTAG PHY before requesting ROM download on reboot. The downloader enumerates separately from the composite application. The console is unavailable before its startup hook and cannot recover a board whose application has not reached that hook.

If application USB is unavailable, use the board's documented physical BOOT/reset download procedure. Application watchdog/reset recovery, USB re-enumeration after reset, and recovery from a broken application require physical verification. The source-level ROM transition is not proof that a host can reconnect and flash successfully. Never reset while host filesystems still have pending writes.

## Qualification status and commands

Remote ASan/UBSan host qualification passed with receipt `c0347176095347e0b072896b6db3eb44`; nine Python client regressions passed, including terminal cleanup after disconnection. Confirmed-board size-optimized target and SDK qualification passed with receipt `896c4442a4754b71b62669fc5edc9d7f`: application 6,213,200 bytes, 78,256 bytes spare in each 6 MiB slot. The performance-optimized build exceeded the slot; source defaults therefore select size optimization while retaining the 240 MHz CPU. The qualified image used the same effective size-optimization setting through its private override.

Physical flashing and image hash verification passed. The board enumerated CDC ACM plus two mass-storage LUNs; framed console, complete 360 × 360 BMP capture, runtime input admission/dispatch and finite trace retrieval passed. A normal-mode host claim correctly returned `maintenance_required`. Default flash storage exposed 87 seeded files and passed host write, unmount, application reclaim, host reclaim, remount and readback. No SD card was present, so physical SD I/O remains unverified. Physical theme editing was rendered after reboot and the original theme restored byte-identically. Software `reboot download`, ROM Serial/JTAG enumeration, esptool connection/stub/flash identification and `--after watchdog-reset` return to the composite console passed. Rewriting an application from that software-entered ROM session was not separately repeated; the initial migration write and hashes were verified. Settled input injection produced inspected home-focus and Print-from frames, with admission/dispatch trace records. One preceding transfer disconnected and the board restarted; the same navigation/capture sequence passed on retry. Independent source review found no matching timed reset path; the reset cause remains unknown, so sustained reset-free operation is not established. Physical BOOT/PWR button operation is distinct from injected input and remains unverified. Machine transports remain disabled; debug command acceptance does not establish a completed screen transition or physical button operation.

The remote runner supports `host --suite debug`, `host --suite all`, `target`, and `target --debug-usb`. Add `--size-optimized` for a private `-Os` build experiment; it overrides performance optimization only in that build snapshot, preserving source defaults. Use a distinct marked `--task-dir` per invocation through the project's detached/monitored workflow. All compilation runs on `ni-vm` through `ni-build`. The debug host suite includes protocol/client checks and storage bounds/source-consistency regressions. The full host suite includes the same storage regressions. Offline client checks are `PYTHONDONTWRITEBYTECODE=1 python3 firmware/tests/host/debug_client_test.py`.

A target build establishes compilation and measured image size for its snapshot. Host regressions exercise parser, capture, cursor, storage bounds and source-selection rules with fixtures. Neither establishes physical USB behavior, FAT persistence on real media, optical display output or recovery after a watchdog reset.

### Five-inch screenshot memory leases (under qualification)

CrowPanel framed diagnostics reserve screenshot memory only for an explicit `capture 1` lease; `capture 0` releases it and invalidates frozen generations. The host screenshot client negotiates this automatically, waits for a completed repaint and releases in `finally`, including uncertain acquisition or transfer failures. Legacy firmware reporting exactly `unsupported` retains the existing capture path. Other boards keep eager capture storage. A five-inch idle `hello` may therefore report `pixels=0` even though capture can be acquired; this alone is not an allocation failure.

Acquisition only invalidates the current renderer; it never changes focus or navigates. Capture remains unavailable until a full confirmed raster completes. Memory pressure rejects the optional capture instead of intentionally retiring application services. An abandoned five-inch lease expires after thirty seconds without valid capture traffic, including when an outstanding response cannot drain; unrelated commands and stale reads do not renew it. A stale generation cannot read detached storage. This addresses the 1,920,000-byte persistent debug footprint implicated in Settings navigation allocation exhaustion. Focused host checks pass, including lease expiry and client cleanup; target compilation and physical checks remain pending.

Read-only `info` includes `ext8_free` and `ext8_largest` in bytes to distinguish PSRAM capacity from fragmentation. A first five-inch lease image navigated Settings/Wi-Fi without retiring services, but screenshot acquisition always refused because the S3 compiler reduced the lock-free-only optional guard to false. The reviewed S3 correction uses explicit internal-RAM owner/failure state under a short critical section; no allocation or diagnostics occur while that lock is held. Focused host tests exercise both implementations, including isolated ISR/foreign-task fatal handling. Corrected SDK execution, actual target ISR/fatal handling and physical capture remain distinct verification stages; host mutex fakes cannot prove real interrupt masking.

Further five-inch qualification: corrected S3 SDK execution passes25 tests, and the corresponding target image builds. Physical Settings/Wi-Fi remain responsive until a later activation; capture rejects before allocation because largest PSRAM blocks are1,835,008/1,572,864 bytes against a1,920,000-byte combined block. Capture now separates live image, frozen image and coverage with all-or-nothing publication and partial-failure cleanup. The focused host debug suite passes both UART rates and25client tests, including fragmented-block admission and each allocation failure position; target integration and physical capture remain pending. A subsequent activation lost UART replies, so no scan success or cause is inferred; the original fallback was restored and verified before custody release.

Last-acquisition diagnostics (under qualification): `info` retains `capture_stage`, `capture_admission` and capability-matched free/largest samples before preflight/live/snapshot/coverage allocation. Client `capture 0` cleanup preserves this record. `ready` means successful allocation/attachment, not a completed raster; values describe the last attempt rather than current lease ownership. Each free/largest pair consists of separate observations. Optional-scope rejection distinguishes policy, unsupported atomics, interrupt, fatal latch, missing reserves/task, and same/foreign owner without exposing addresses. No NVS or per-frame log is written; fixed scalars are recorded before formatting status outside the allocator critical section.

Packed coverage update (qualification in progress): the five-inch diagnostic trial identified coverage allocation as the remaining refusal: both 768,000-byte image blocks succeeded, then the 384,000-byte byte-per-pixel mask failed against a 311,296-byte largest block. The candidate uses one bit per pixel (48,000 bytes at 800 × 480), for 1,584,000 capture bytes, without reducing resolution or relaxing complete-frame validation. Other boards retain their existing contiguous allocation capacity. Automated and physical checks of this candidate are pending.

## Serial SD file shell and firmware update from SD (CrowPanel 5-inch, UART only)

The CrowPanel Advance 5.0 has only a CH340 UART bridge (no native USB, so no mass-storage handoff). Its debug link runs on UART0 at 460800 baud (`CONFIG_SC_DEBUG_UART_BAUD_460800`, ESP-IDF console off). Files on the SD card are managed over the same framed console with `fs` commands (`firmware/components/sc_platform/include/sc_platform/sd_shell.hpp`) and the host client `firmware/tools/sd_shell_client.py`.

```sh
P=/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0
python3 firmware/tools/sd_shell_client.py --port $P df                          # card size and free space
python3 firmware/tools/sd_shell_client.py --port $P ls /interfaces
python3 firmware/tools/sd_shell_client.py --port $P cat /config.yaml
python3 firmware/tools/sd_shell_client.py --port $P get /config.yaml ./config.yaml
python3 firmware/tools/sd_shell_client.py --port $P put ./config.yaml /config.yaml   # CRC32-verified, skips identical files
python3 firmware/tools/sd_shell_client.py --port $P push ./stage /                   # whole tree, resumable
python3 firmware/tools/sd_shell_client.py --port $P mkdir /fw   # also: rm, rmdir, mv, stat, crc
python3 firmware/tools/sd_shell_client.py --port $P shell                            # interactive prompt
```

Rules: paths are absolute inside the card, at most 120 characters, with `[A-Za-z0-9/._+~-]` only and no `..`. Each request is one line of at most 256 characters, one request per scheduler turn, so transfers are stop-and-wait (about 3 KB/s for writes). The firmware can drop a request when the scheduler stalls for more than two seconds; the client therefore uses a short reply timeout, repeats idempotent operations, and compares the offset in every `put` reply with the offset it expected (a truncated but still decodable base64 chunk is otherwise accepted silently). The card is never formatted by the shell.

Since the compiled-screens plan (Task 1.8) every shell read and write goes through `ContentFiles`, the single SD writer, so shell and web-console edits invalidate caches and compiled packs like any other change (origin `shell` for the serial console, `web` for `POST /api/cmd`). `fs put` streams into a hidden temporary file; the file appears at its name only on `fs close` or on the next non-`put` command, never half-written. A `put` must start at offset 0 and continue at the exact end of the previous chunk (`ERR offset` otherwise); a chunk resent after a lost reply is acknowledged without being written twice. Resuming a partial file from an earlier session is no longer possible: restart it from 0. A multi-slice `fs cp` publishes its destination after the last slice. `fs rm` on a directory answers `ERR is_directory`, `fs rmdir` on a file `ERR not_a_directory`; missing paths still answer `ERR missing`.

Firmware update from the card: `fs ota PATH SHA256` copies the image into the inactive OTA slot through the normal update pipeline (digest, ESP image and project-name checks) and selects it; `fs ota-status` reports the state; `fs ota-reboot` restarts into it. The previous image remains the rollback; the new one must confirm itself after boot.

Interface switching on this board saves the chosen interface and restarts (the 8 MB PSRAM cannot import a second package next to the running one). The choice is stored in NVS key `interface` as `v2:<id>` (for example `v2:sd:workshop`); values saved by older firmware are ignored. The previous choice is kept in `interface_trial` until the new one has displayed its home screen; a failure within 10 seconds reverts and opens the chooser.

## Wi-Fi web console (CrowPanel 5-inch)

With `CONFIG_SC_WEB_CONSOLE=y` (set in the CrowPanel 5-inch overlay; default off elsewhere) the firmware serves one self-contained page on port 80 once Wi-Fi is connected: `http://<board ip>/` (the address is shown by `network`). The page has Files (browse, upload, download, edit, new folder, delete), Config (`/config.yaml` editor with save and reboot), Firmware (upload a `.bin`, SHA-256 computed in the browser, install with `fs ota`, reboot), Screenshot, and a raw Console. Source: `firmware/components/sc_platform/web/console.html`, embedded in the image.

Every action is a console command, sent as the body of `POST /api/cmd` and executed on the scheduler turn exactly like a serial command; the reply is the text after the request id (`OK ...` or `ERR ...`). Example: `curl -X POST --data "fs ls /" http://<ip>/api/cmd`. HTTP lines may be up to 4000 characters (serial: 256), so file chunks are 1152 bytes. Added for this: `reboot`, and `fs cat/put` accept chunks up to 1536 bytes.

Measured on the real board over Wi-Fi: 5.36 MB firmware upload 200 s (about 27 KB/s, serial is about 3 KB/s), 800x480 screenshot 19 s, 600 parallel requests without failure. There is no authentication; use it only on a trusted network. Only one command runs at a time and the server is single-threaded. Internal RAM free was about 15 KB with Wi-Fi and the server running.

Update: the Files tab is a lazy-loading tree with human-readable sizes and modification dates. `fs ls` items are `name:kind:size:mtime` (mtime in seconds since 1970; files written while the clock was unset show 1980 and the page hides those). `fs settime EPOCH` sets the clock once when it is unset (the page calls it on load). File-shell verbs (`ls stat df cat put mkdir rm rmdir mv crc close settime ota ota-status ota-reboot reboot`) work without the `fs` prefix. The screenshot paints progressively as chunks arrive (bottom rows first, the BMP row order).

### Human output and `--machine` (web console v3)

Over HTTP (`POST /api/cmd`) commands now answer in a human format like a Unix shell (`ls -l`, `-h`, `-a`, `-S`, `-t`, `-r`, `-R`, `-1`, `-F`, `-d`, `--color`; `df -h`; `cat -n`; `rm -rf`; `cp -r`; `mv`; `stat`; `free`; `uptime`; `cksum`; `help`). A `--machine` token anywhere in the line returns the raw `OK ...`/`ERR ...` reply instead; the web page appends it to every internal call. The serial framed protocol (`SCDBG1`) is unchanged and machine-format. `fs cp SRC DST OFFSET LEN` copies one slice (<= 65536 B) on the board and returns `copied=N size=S`; the page loops it with a progress bar.

Hang investigation (2026-11-20): the "files tab then no answer" event matched a USB/power dropout of the board (kernel log: CH340 disconnect and re-attach 2 s later), not a firmware crash. A 130 s stress run (648 folder opens plus concurrent uploads) did not fail; lowest internal free RAM 13.6 KB. The page now queues requests (one in flight), uses timeouts and shows a reconnecting banner.
