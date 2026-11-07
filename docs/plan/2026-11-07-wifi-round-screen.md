# Wi-Fi fully working on the round 1.85" ESP32-S3 (first of four boards)

Board: Waveshare ESP32-S3-Touch-LCD-1.85, USB serial 80B54ED7B8E8, resource slug `round-screen-usb`.
Then repeat for long-bar (`long-bar-esp32-s3`), five-inch (`esp32-s3-5inch`), 2.41-inch (`2-41-inch`) in separate tasks.

Reported problem (2026-11-07): Wi-Fi settings screen is reachable, but Scan does nothing or crashes, and there is no
visible state (enabled? connected? error?). Earlier design: docs/wifi-setup/DESIGN.md; earlier open TODO lane list:
docs/TODO.md "Wi-Fi, settings, text entry". Code: firmware/components/sc_platform/transport/network.cpp (+ include/sc_platform/network.hpp),
firmware/main/host_services.cpp, firmware/main/composition.cpp, settings_store.cpp, the Wi-Fi/settings YAML screens, host tests firmware/tests/host/network.test.cpp.

## Tasks (work earliest unchecked; check off only after verification)
- [ ] 1 Claim the board (ilium resource reserve + chatroom claim); read docs/esp32-debug-interface.md and docs/emulator-guide.md; baseline: flash current image via rescue_client.py, navigate to Wi-Fi settings by serial, screenshot, press Scan, capture serial log / crash backtrace.
- [ ] 2 Root-cause scan failure or crash (systematic-debugging). Check: Wi-Fi/netif/event-loop init order, esp_wifi_start before scan, scan_done event handling, task stack sizes and heap/PSRAM headroom, local-only build excluding Wi-Fi, sdkconfig Wi-Fi options, SD absent. Write a failing host test first where possible.
- [ ] 3 Scan: non-blocking scan, results list (SSID, signal, secure icon), scrolling list, empty and error states, rescan, no reboot after 20 repeated scans.
- [ ] 4 Status visibility: Wi-Fi enabled/disabled toggle, state (off, scanning, connecting, connected, failed with reason), SSID, IP, RSSI, internet check; always shown on the Wi-Fi screen.
- [ ] 5 Connect: choose network, text entry for password (existing text-entry screen), connect, disconnect, forget; wrong-password and out-of-range handling; auto-reconnect after reboot.
- [ ] 6 Persistence: credentials and enabled flag survive reboot, stored where the round build can write (check NVS vs SD, local-only mode); never log or screenshot the password.
- [ ] 7 Settings: every other control on the Wi-Fi/settings screens works (hostname, DHCP/static if present, back navigation, round-display layout correct).
- [ ] 8 Hardware test by serial only: scripted button and touch injection plus screenshots for every screen and state; use my home Wi-Fi only if credentials are provided by the user, otherwise test connect with a phone hotspot or mock AP via emulator.
- [ ] 9 Host tests and ni-build target build pass; Tester agent verifies independently; flash with hash readback; boot 60 s healthy.
- [ ] 10 Docs: CHANGELOG [Unreleased], docs/wifi-setup/DESIGN.md update, checkpoint here, release board and chatroom, firmware size comparison per project rules.

## Definition of done
On the round board, from a fresh boot, using only injected inputs: Wi-Fi screen shows accurate state; Scan lists real nearby networks without crash or reboot (20 consecutive scans); connecting to a real network works, shows IP and RSSI, survives reboot; wrong password and disconnect are reported; settings persist; screenshots of every state saved; tests pass; independent verification passed; board released; unverified items listed honestly.

## Notes / checkpoint
(empty)
