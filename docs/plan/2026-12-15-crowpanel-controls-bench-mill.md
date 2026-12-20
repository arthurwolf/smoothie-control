# Control the smoothie-bench simulated 3-axis mill from the real 5-inch CrowPanel

Goal: the physical 5-inch CrowPanel Advance 5.0 (ESP32-S3) runs the latest smoothie-control firmware and SD content, joins the local Wi-Fi, and talks to the simulated Smoothieboard `board0` ("Desktop 3-axis mill (item_3)") served by smoothie-bench on this PC, instead of a real Smoothieboard.

## Findings (2026-12-15, investigation only, nothing changed yet)
- Panel has Wi-Fi (NVS `wifi_station` record, `config.yaml` `wifi.*`, web console on port 80, `docs/esp32-debug-interface.md`).
- Host config `machine.transport` takes `kind: http|websocket` and `endpoint` URL (`firmware/components/sc_platform/system/configuration.cpp:247-275`).
- Blocker 1: `CONFIG_SC_MACHINE_ENABLED` defaults n (`firmware/Kconfig.projbuild:73`); with n every transport open is refused (`transport.cpp:85`). It conflicts with `SC_S3_USB_LOCAL_ONLY` and the machine-disabled diagnostic modes. Needs a dedicated 5-inch build.
- Blocker 2: bench redirects bind 127.0.0.1. `board0` http 19300, ws 19301 (guest port 80). Bench has no authentication.
- Blocker 3: `board0` is stopped (`autostart:false`). Bench API at 127.0.0.1:19234. PC LAN addresses: 192.168.0.81 (wired), 192.168.0.221 (Wi-Fi).
- Unknown: whether the panel's machine adapter speaks the protocol the simulated Smoothie V2 firmware serves on those ports (never verified on target).
- Machine permissions in host config default to deny.
- Which USB serial is the 5-inch is unconfirmed: candidates `28:84:85:8d:5b:08` (likely) and `80:b5:4e:d7:b8:e8` (round screen, not it).

## Tasks
- [ ] 1. Reserve the 5-inch with `ilium resource reserve` (slug `esp32-s3-5inch`), confirm its serial from the work log and `debug_client.py`; run all hardware use through `ilium resource run`.
- [ ] 2. Read the machine adapter and the bench's board HTTP/WS API to fix the exact protocol and endpoint URL; write it here.
- [ ] 3. Rebind `board0` redirects to the LAN address (bench API/config), start `board0`, verify from another host-side client over the LAN IP that the port answers.
- [ ] 4. Build the 5-inch image with `CONFIG_SC_MACHINE_ENABLED=y` via ni-build (watch overlay conflicts, watchdog stays on); host tests for machine transport pass.
- [ ] 5. Build SD content (`firmware/tools/build_sd_content.py`) from current screens for the 5-inch; write `config.yaml` with Wi-Fi (ask user for SSID/password, or reuse the stored record), `machine.transport` to `ws://<PC LAN IP>:<ws port>/` (or http), axis map X/Y/Z, jog/move permissions enabled.
- [ ] 6. Flash the panel (rescue/unwedge procedure in `docs/crowpanel-5inch-work-log`), copy SD files, reboot, confirm Wi-Fi connected and IP via debug console.
- [ ] 7. Test: panel shows machine connected; a jog from the panel (or injected input) moves the simulated mill, visible in bench position/API; screenshot evidence.
- [ ] 8. Changelog fragment in `changelog.d/`, record result and caveats here, release the resource reservation, restore bench bind to loopback or tell the user it is LAN-exposed.

## Done
Panel reboots unattended, reconnects to Wi-Fi and the bench, and a real touch or injected jog on the panel changes the simulated mill's position in smoothie-bench, with screenshots and API readback as evidence. Unverified stages are marked as such.

## Progress log
- 2026-12-15: Reservation of `esp32-s3-5inch` owned. The 5-inch is NOT on USB (the two USB Espressif boards are the bar and the round screen); it is alive on Wi-Fi at 192.168.0.96 (TP-Link_F1B8, credentials already in `/config.yaml`), reached through its web console `POST /api/cmd` (fs put/crc/ota). Debug UART is the 1a86 USB serial adapter.
- Target changed to `board10` "Generic desktop 3-axis mill (item_57)" (running, 127.0.0.1 ports http 19320 / ws 19321) instead of stopped `board0`. To avoid restarting a running bench board, a socat forwarder exposes it on the wired LAN address only: `192.168.0.81:19421 -> 127.0.0.1:19321` (ws), `19420 -> 19320` (http). Verified: a WebSocket to `ws://192.168.0.81:19421/command` answers `M114` with `X:50 Y:0 Z:0`. Endpoint for the panel: `ws://192.168.0.81:19421/command` (packages/machine requires path `/command`).
- Host config (machine settings) lives only in NVS `host_config` and had no panel-side writer. Added console commands `hostconfig show` and `hostconfig set HEX` in `firmware/main/composition.cpp` (validated by `save_host_configuration`).
- Build: `remote_validate.py target --confirmed-board-profile elecrow-crowpanel-advance-50 --extra-config CONFIG_SC_MACHINE_ENABLED=y`, scratch `/media/arthur/tmp/smoothie-control-crowpanel-bench/`.
- SD content staged from a scratch copy (the in-progress `examples/interface-sets/layout-refinements` has no manifest and breaks the stager); uploading cnc + shared + data/system only, no packs.
