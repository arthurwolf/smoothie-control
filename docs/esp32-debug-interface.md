# ESP32 USB console, screenshots and storage

The ESP32-S3 application exposes a composite native USB device: a CDC ACM serial console and one mass-storage function with two logical volumes. The volumes correspond to device filesystem paths `/sd` and `/flash`; the computer chooses its own mount paths. The console supports normal panel input injection, rendered screenshots, bounded RAM timing records, storage ownership and recovery commands. It is a local developer interface, not authentication or a machine-authorization bypass.

Input injection is off after boot and requires `enable 1`. Tracing requires compiled support and then `trace 1`. Injected events use the normal scheduler, dialogs, editors, wake handling and machine authorization. Use an isolated machine setup when exercising actionable screens. An `OK` input reply means admitted, not completed; never automatically retry an input after an ambiguous timeout.

## Configuration and connection

`CONFIG_SC_USB_COMPOSITE` defaults on for the supported ESP32-S3 configuration, subject to console conflicts. Composite mode includes the debug service regardless of the legacy `CONFIG_SC_DEBUG_USB` switch. `CONFIG_SC_DEBUG_TRACE` independently controls timing-record support and defaults off. The remote `target --debug-usb` build enables debug and trace in private defaults.

Select UART or no ESP-IDF console. Neither the primary nor secondary console may claim USB Serial/JTAG, and the USB CDC console must be disabled. Composite USB owns the shared native USB PHY; it cannot coexist with another application owner of that PHY. Application USB identity differs from the ESP32 ROM downloader, so the serial path can change across reboot or recovery. `/dev/ttyACM0` below is an example: identify the actual device explicitly. The host baud setting is nominal for native USB.

With composite mode disabled, the legacy optional `CONFIG_SC_DEBUG_USB` transport uses USB Serial/JTAG and does not expose mass storage or the composite console's maintenance commands. It refuses to replace an installed Serial/JTAG driver. Do not run a terminal monitor and the client on the same port.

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
| `storage sd host` / `storage sd app` | Hand SD to the host / return SD to the application; maintenance required |
| `storage flash host` / `storage flash app` | Hand flash to the host / return flash to the application; maintenance required |
| `maintenance 1` / `maintenance 0` | Persist maintenance/normal mode and reboot; host-owned volumes must be returned first |
| `reboot download` | Enter ROM download mode from maintenance; host-owned volumes must be returned first |

The screenshot client uses `snapshot` followed by `bmp` chunks. BMP offsets/counts are bytes; `pixels` offsets/counts are pixel indices. A new snapshot invalidates the previous generation. `not_ready` means no complete successful raster has been captured, not a black image. `pixels` remains available to compatible readers; the current screenshot client does not automatically fall back to it.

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

A touch click therefore uses:

```sh
python3 firmware/tools/debug_client.py --port /dev/ttyACM0 sequence 'enable 1' 'input down 120 180' 'input up-pointer 120 180' 'enable 0'
```

`input cancel` cancels a gesture. A `busy` reply means admission failed. After an ambiguous timeout, inspect state before considering another action.

## Exclusive storage ownership

Maintenance mode intentionally runs only the console: the panel UI does not run and the display can remain black while USB works. A black panel in this mode is not by itself a crash. To resume the panel, safely unmount both host filesystems, return any host-owned volumes with `storage sd app` and `storage flash app`, then send `maintenance 0`. Confirm `info` reports `maintenance=0` after reboot. Normal panel operation requires application ownership; do not leave maintenance enabled after storage work unless the user wants continued host editing.

Both volumes start application-owned. They appear as unavailable media to the host until explicitly handed over. Firmware-mounted FAT filesystems are never simultaneously exposed for host writes. Handoff checks active revision pins and detaches FAT before raw host access. Reclaim remounts FAT; a failure retains handles and is reported rather than allowing teardown underneath USB callbacks. An absent SD card does not make boot depend on SD availability.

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

Normal mode reconstructs and validates the package after reboot. It does not live-reload files while content is pinned. An operating system may create extra files on removable media; the package inventory is exact, so unexpected package files can cause admission failure.

### Verified Linux mount result (2026-10-15)

With a card inserted, both filesystems were verified simultaneously host-owned and mounted through UDisks. The SD disk contained a FAT partition: 15,927,345,152 bytes, filesystem UUID `3130-3138`, mounted from its `-part1` device. Default flash was an unpartitioned FAT filesystem: 4,022,272 bytes, UUID `0021-03D6`. Directory enumeration and file reads passed on both; both mounts were registered by the GIO UDisks volume monitor used by Nautilus. Existing contents were not formatted or edited.

The missing mount controls were resolved by `maintenance 1`, then `storage sd host` and `storage flash host`, allowing Linux media detection to finish, then mounting the SD **partition** and flash **disk**. No firmware or host driver change was required. SD/default volumes remain host-owned while mounted; the panel remains in maintenance until safe unmount and application reclaim. Mount paths and USB device letters can change on another machine or session.

## SD content and the embedded fallback

ESP32-S3 and ESP32-C6 builds embed an immutable authored demo package in the firmware. The S3 embeds the 3D-printer demo with independently compressed members; the C6 embeds its compact demo. When SD content is absent or unavailable, the application can use this package without formatting, repairing or writing to the card. Most additional interface packages and user data remain on SD (FAT, label `SC-SDCARD`):

- `interfaces/demo/` is the complete 3D-printer demo package (`package.yaml` plus exactly the files it lists, including its icons); every other interface set lives in `interfaces/<name>` (`universal`, `universal-small`, `universal-large`, `printer`, `cnc`, `plotter`, `laser`, `lathe`, `marlin`, `smoothie-glcd`, `prusa`). A revision named `interface-<name>` resolves to `interfaces/<name>`; host imports still use `revisions/`.
- `data/fonts/montserrat-<size>.bin` (sizes 12, 14, 16, 18, 20, 22, 24, 28, 32) are LVGL binary fonts for profiles that do not compile every size. The S3 profile compiles all nine Montserrat sizes and the generated SC Symbols fallback, so it does not need to load these font files from SD. `firmware/tools/generate_sd_fonts.py` generates the binary fallback fonts.
- `firmware/tools/build_sd_content.py` stages this whole tree (checking every package against its manifest) so it can be copied to the SD card through `maintenance 1`, `storage sd host`.
- A shared `data/icons/` folder does not exist: every icon belongs to a package and travels inside it.

If SD content is absent or cannot be selected, S3/C6 firmware can start its embedded demo and retain the SD failure for diagnostics. If the embedded package itself fails validation, startup reports that failure; it does not silently replace or repair SD files. Targets without an embedded demo may show the full-screen data-copy message (`kSdDataDocumentationUrl` in `main/composition.cpp`).

The `interface` flash partition (3.875 MiB FAT at `0xc20000`) is now host-filled only: the firmware never seeds it. Existing nonblank media is never automatically reformatted. A mounted flash package keeps revision identity `interface-flash` and goes through normal package validation. SD is never automatically formatted. Firmware images must still fit a 6 MiB OTA slot.

## ROM download and reset recovery

From maintenance, after returning both volumes, `reboot download` detaches application USB and restores the Serial/JTAG PHY before requesting ROM download on reboot. The downloader enumerates separately from the composite application. The console is unavailable before its startup hook and cannot recover a board whose application has not reached that hook.

If application USB is unavailable, use the board's documented physical BOOT/reset download procedure. Application watchdog/reset recovery, USB re-enumeration after reset, and recovery from a broken application require physical verification. The source-level ROM transition is not proof that a host can reconnect and flash successfully. Never reset while host filesystems still have pending writes.

## Qualification status and commands

Remote ASan/UBSan host qualification passed with receipt `c0347176095347e0b072896b6db3eb44`; nine Python client regressions passed, including terminal cleanup after disconnection. Confirmed-board size-optimized target and SDK qualification passed with receipt `896c4442a4754b71b62669fc5edc9d7f`: application 6,213,200 bytes, 78,256 bytes spare in each 6 MiB slot. The performance-optimized build exceeded the slot; source defaults therefore select size optimization while retaining the 240 MHz CPU. The qualified image used the same effective size-optimization setting through its private override.

Physical flashing and image hash verification passed. The board enumerated CDC ACM plus two mass-storage LUNs; framed console, complete 360 × 360 BMP capture, runtime input admission/dispatch and finite trace retrieval passed. A normal-mode host claim correctly returned `maintenance_required`. Default flash storage exposed 87 seeded files and passed host write, unmount, application reclaim, host reclaim, remount and readback. No SD card was present, so physical SD I/O remains unverified. Physical theme editing was rendered after reboot and the original theme restored byte-identically. Software `reboot download`, ROM Serial/JTAG enumeration, esptool connection/stub/flash identification and `--after watchdog-reset` return to the composite console passed. Rewriting an application from that software-entered ROM session was not separately repeated; the initial migration write and hashes were verified. Settled input injection produced inspected home-focus and Print-from frames, with admission/dispatch trace records. One preceding transfer disconnected and the board restarted; the same navigation/capture sequence passed on retry. Independent source review found no matching timed reset path; the reset cause remains unknown, so sustained reset-free operation is not established. Physical BOOT/PWR button operation is distinct from injected input and remains unverified. Machine transports remain disabled; debug command acceptance does not establish a completed screen transition or physical button operation.

The remote runner supports `host --suite debug`, `host --suite all`, `target`, and `target --debug-usb`. Add `--size-optimized` for a private `-Os` build experiment; it overrides performance optimization only in that build snapshot, preserving source defaults. Use a distinct marked `--task-dir` per invocation through the project's detached/monitored workflow. All compilation runs on `ni-vm` through `ni-build`. The debug host suite includes protocol/client checks and storage bounds/source-consistency regressions. The full host suite includes the same storage regressions. Offline client checks are `PYTHONDONTWRITEBYTECODE=1 python3 firmware/tests/host/debug_client_test.py`.

A target build establishes compilation and measured image size for its snapshot. Host regressions exercise parser, capture, cursor, storage bounds and source-selection rules with fixtures. Neither establishes physical USB behavior, FAT persistence on real media, optical display output or recovery after a watchdog reset.
