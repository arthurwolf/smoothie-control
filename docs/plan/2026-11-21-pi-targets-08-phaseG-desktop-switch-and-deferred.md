# Pi targets, phases G and H: exit to desktop, hardware acceptance, deferred work

Part of `docs/plan/2026-11-21-pi-targets-00-index.md`. Depends on: F3, V12. G1-G4 are implementable at L0-L4 without a Pi; G5 is the user-run hardware checklist.

## G1: Switch between Smoothie Control and a desktop

Design: two mutually exclusive systemd units (`smoothie-control.service`, `smoothie-desktop.service`, `Conflicts=` each other). The desktop session is a minimal Wayland compositor kiosk-less
session: package `labwc` + `foot` terminal (Raspberry Pi OS uses labwc; check availability in the same suite, V11) launched by `smoothie-desktop.service` as user `maint` with `PAMName=login`
and its own seat (logind), `TTYPath=/dev/tty2`. Exact desktop package set is decided by checking what `rpi-image-gen` layers exist (V11); if no desktop layer exists, install `labwc foot seatd` by package.
The two units never run together: Smoothie Control holds DRM master; the desktop needs it.

Boot mode state: file `/var/lib/smoothie-control/boot-mode` with one word, `control` (default) or `desktop`. `smoothie-boot-mode` (root-owned helper, `/usr/local/sbin/`, `0755`): arguments `get`, `set control|desktop`, `switch control|desktop`, `maintenance|normal` (remount root rw/ro). Output JSONL (R7). Rules: validate the argument against a fixed set; write the state atomically; `switch` runs `systemctl start smoothie-desktop.service` (which stops the other by `Conflicts=`). A unit `smoothie-boot-mode.service` (oneshot, `Before=` both) reads the file at boot and starts the right one; default target stays `multi-user.target`; `WantedBy` of both units is removed and the oneshot starts the chosen one (so there is no race).
Permission: the unprivileged `smoothie` user may run exactly `smoothie-boot-mode switch desktop`, `set desktop`: a polkit rule limited to `org.freedesktop.systemd1.manage-units` for those two unit names for user `smoothie`, or a `sudoers.d` line `smoothie ALL=(root) NOPASSWD: /usr/local/sbin/smoothie-boot-mode switch *, /usr/local/sbin/smoothie-boot-mode set *` (the helper revalidates arguments, so wildcard args are safe). Pick polkit if `polkitd` is in the image and the rule syntax is verified in the container; otherwise sudoers. Record the choice.
Exit paths: (1) UI action: the host exits with code 76 (`SuccessExitStatus=76`); the unit has `ExecStopPost=+/usr/local/sbin/smoothie-boot-mode on-stop`, a no-op unless `$EXIT_STATUS` equals 76 (systemd sets `$SERVICE_RESULT`, `$EXIT_CODE`, `$EXIT_STATUS` for `ExecStopPost=`; crashes, SIGTERM and restarts never switch), otherwise it runs `systemctl start --no-block smoothie-desktop.service` (a blocking start of the conflicting unit from inside the other unit's stop can deadlock on the job queue; `--no-block` avoids it; record the verification result in findings); `+` runs it as root, so the app needs no privilege. (2) Maintenance: a file `desktop` on the boot partition at boot starts the desktop once. (3) From the desktop back: a launcher command `smoothie-boot-mode switch control` and a desktop menu entry; also `set control` is the default after reboot unless `set desktop` was used.
Verify (L4): unit-file graph test: `systemd-analyze verify`, and a script parses both units and asserts the `Conflicts=`/`Before=` relations and that neither is `WantedBy=multi-user.target`; the helper is tested in a temp dir with `SMOOTHIE_STATE_DIR` and a fake `systemctl` on `PATH`: rejects `set bogus`, atomic write, JSON output. (L4 does not prove DRM handover works.)

## G2: "Exit to desktop" in the UI and contract

Depends on V12. Add the operation to the host-action path chosen there: operation name `session.exit_to_desktop`, gated by capability `session.exit_to_desktop` (A3), available only on `native`
targets whose manifest says `yes`; the browser/ESP hosts ignore or hide it by capability. The engine knows nothing: the host executes the effect: Linux host flushes settings, stops machine transports, exits 76 (C9). Also `session.set_boot_mode` with value `control|desktop` calls `smoothie-boot-mode set` through the allowed helper (via `posix_spawn` of the absolute path, no shell).
UI: a settings entry "Exit to desktop" shown only when the capability is present, with a confirmation step if the machine is running a job (the machine state is in the service; use the existing confirm-dialog content pattern: read `docs/screen-design-rules.md` before designing the screen; overflow lists scroll continuously, no paging).
Contract path (if a new action kind is needed): `contracts/schema`, `packages/contracts`, `contracts/native/include/smoothie_control/contracts.hpp`, serialized-fields spec, manual `documentation/`, then Wasm rebuild through ni-build and committing `packages/core/generated/engine.*` as the root CLAUDE.md requires; keep the change in one reviewed unit.
Verify: contract tests (native + bun) for the new operation; headless E2E case: inject the UI action, the process exits 76; with the capability absent the entry is hidden (screenshot differs).

## G3: Header-UART and USB transport hardware checks (instructions for the user)

The checklist items live in G5; this task prepares `documentation/raspberry-pi-uart.md` (D3) and a self-test command `smoothie-control-host --serial-selftest DEVICE BAUD` (JSONL: opens the device, sends `M115`, waits for `ok`, prints the reply and timing; refuses unless the config confirms electrical safety for non-USB paths). Verify with D1's pty fake.

## G4: Boot-time and robustness measurement scripts

`native/linux/image/measure-boot.sh` (runs on the Pi over SSH or serial; JSONL): `systemd-analyze`, time to first frame (the host writes `first_frame_ms` in its `info` debug reply: add it, measured from process start), time to first touch event processed, RSS, CPU idle percent after 60 s. Verify on the headless host only (the script's parsing); numbers come from G5.

## G5: Hardware acceptance checklist (user-only; batch these in ONE message when F and G1-G4 are done)

Provide selectable results per row (pass / fail / notes). Hardware: Pi 5 or 4 plus Touch Display 2 and/or the original 7" with the right cable, SD card, a Smoothieboard with USB cable and a 3-wire header UART link.
1. Flash image with Raspberry Pi Imager "Use custom"; first boot reaches the Smoothie Control home screen (time it with a stopwatch; target recorded not promised).
2. Display orientation and size correct on Touch Display 2 (720x1280 portrait native) and on the 7" (800x480); try `display.rotation` 90.
3. Touch: tap, drag, long press, multi-touch ignored cleanly; touch axes match after rotation.
4. USB serial to the Smoothieboard: connect, jog, home, stop; unplug cable and see the UI recover when replugged.
5. Header UART: wired per documentation, same actions; confirm `serial_electrically_confirmed` was needed.
6. Ethernet HTTP/V2 WebSocket to a network board.
7. Exit to desktop from the UI, use the desktop, return; reboot keeps the chosen boot mode; default boot returns to Smoothie Control.
8. Power-pull test during use and during a settings write; boot after returns normally, data partition clean.
9. Audio if enabled; brightness/backlight behaviour (open question: DSI backlight control is not in the plan; record what happens).
Record each row with date, image id, hardware, and update the manifests' `hardware` qualification (A5) only after a pass, with evidence. Until then every claim stays "unverified".

## H: Deferred work (do not start without the listed condition)

| Item | Start condition | First step |
|---|---|---|
| OTA / A/B image updates | G5 passed and user asks | evaluate `rpi-image-gen` `ota` example (A/B layout) and signed updates; write a plan file |
| Wi-Fi setup on the Pi | G5 passed | decide NetworkManager vs `iwd`; UI screens via the existing network settings screens; port `Network` Wi-Fi methods |
| Electron macOS/Windows | user asks | add `electron-mac`/`electron-win` manifests with `qualification` unverified; serial via Web Serial in Electron already; packaging via electron-builder targets |
| Wasm `sc_machine` (single machine service) | user asks, and parity tests show divergence cost | design doc; contract and transport events are the interface (V7 table); do not start in this plan |
| WAMR AOT on Pi | plugin performance measured as a problem on Pi | measure first with interpreter; AOT needs `wamrc` build and signed modules policy |
| TLS (`https`, `wss`) | a user needs a TLS-fronted machine | add a vetted TLS library decision (mbedTLS already present on ESP: check), certificate store policy |
| Pi Zero 2 W | someone owns one | try the pi4 image; if it boots, add a manifest with real evidence |
| Splash screen and boot-time polish | G5 boot time is a complaint | `rpi-image-gen` `splash-screen` example, plymouth-free |
| DSI backlight/brightness control | G5 row 9 | sysfs backlight class via the Linux host config |
| `list_targets.py` viewport-key naming alignment | the other agent's compiled-screens plan is committed | rename in docs/code consistently with the "viewport key" vocabulary |

## Addendum: literal G1 files (adapt only where the findings say a name differs)

`/etc/systemd/system/smoothie-boot-mode.service`:
```
[Unit]
Description=Select Smoothie Control or desktop at boot
Before=smoothie-control.service smoothie-desktop.service
After=local-fs.target var-lib-smoothie\x2dcontrol.mount
[Service]
Type=oneshot
ExecStart=/usr/local/sbin/smoothie-boot-mode start-selected
[Install]
WantedBy=multi-user.target
```
`/etc/systemd/system/smoothie-desktop.service`: `[Unit] Description=Desktop session` `Conflicts=smoothie-control.service` `After=systemd-user-sessions.service` / `[Service] User=maint` `PAMName=login` `TTYPath=/dev/tty2` `StandardInput=tty` `TTYReset=yes` `TTYVTDisallocate=yes` `UtmpIdentifier=tty2` `ExecStart=/usr/bin/labwc` `Restart=no`; no `[Install]` section (the oneshot starts it). `smoothie-control.service` also loses its `[Install]` section when G1 is applied and gains `ExecStopPost=+/usr/local/sbin/smoothie-boot-mode on-stop`.
`/usr/local/sbin/smoothie-boot-mode` (POSIX sh, `set -eu`, root-owned 0755): state file `${SMOOTHIE_STATE_DIR:-/var/lib/smoothie-control}/boot-mode`; commands: `get` prints `{"type":"result","mode":"control|desktop"}`; `set control|desktop` validates with `case`, writes a temp file in the same directory, `sync`, `mv`; `switch control|desktop` runs `systemctl start --no-block` of the wanted unit; `start-selected` reads the state (default `control` when the file is missing or invalid) and starts that unit with `--no-block`; `on-stop` acts only when `${EXIT_STATUS:-}` = `76`; `maintenance|normal` remount root `rw|ro` with `mount -o remount,rw|ro /`. Any other argument: print `{"type":"error","code":"bad_argument"}` and exit 2. `SYSTEMCTL` may be overridden by env var only when `SMOOTHIE_TEST=1`, for the fake-`systemctl` test.
Sudoers file `/etc/sudoers.d/smoothie-control` (mode 0440, validated with `visudo -cf`): `smoothie ALL=(root) NOPASSWD: /usr/local/sbin/smoothie-boot-mode set control, /usr/local/sbin/smoothie-boot-mode set desktop, /usr/local/sbin/smoothie-boot-mode switch control, /usr/local/sbin/smoothie-boot-mode switch desktop` (exact arguments, no wildcards: simpler than the earlier wildcard idea, and it still revalidates).
- G3 Done when: the self-test command and the page exist and the D1 fake test passes. G4 Done when: the script parses sample `systemd-analyze` text in a test and the host's `info` reply carries `first_frame_ms`.
- If a G task fails: for the deadlock/handover questions, build a small systemd-nspawn or qemu-user-free container test only if V3/V11 show it is available; otherwise mark "unverified: needs a Pi or a VM with systemd" and list the exact commands in G5.
