### Added
- The firmware startup warning for invalid interface folders can open the interface list directly.
- The firmware web console supports keyboard and touch file and folder copying through the Files tab.
- A private HTTPS staging listener for testing AI screen generation through the approved Kilo proxy.
- Configure ESP32-S3 panel navigation and auxiliary controls from YAML, with stock wiring examples for all four supported panels.
- Wasm plugins now run on the ESP32-S3 panel: a guest built with the C SDK loads by digest from the SD card, draws, handles touch, retires and reloads; sound and machine requests without a grant are denied with no effect; a guest that never returns is detected after 25 seconds and the panel restarts itself. The plugin demo and the C SDK test guest exercise this path (the emulator scenario covers load, input, retire and reload).
- The composite USB device gains a DFU runtime interface: `dfu-util -e` (detach) reboots the board into the ROM download bootloader, where esptool flashes it without a replug.
- The 3.49-inch bar profile now runs with Wi-Fi, the web console, SD firmware update and composite USB at once: the MTP device name comes from `usb.mtp_name` in `/config.yaml`, development builds carry the ten-minute recovery watchdog, and the bar log with screenshots is in `docs/bar349/`.

### Fixed
- The ESP32 emulator build has a 6 MiB application slot again; the application had outgrown the 5 MiB one.
- The ESP32-S3 firmware compiles again (a label inset was used outside the block that declared it).
- Deeply nested screens now fit the ESP32 storage task stack when loaded (22932 of a 30720 byte budget at 15 levels).
- Disabled controls on the ESP32 were faded twice (about 30% opacity with the light theme instead of 55%); they now use the theme's disabled opacity once, like the browser.
- The ESP32 firmware compiles again: the screen-level `requires` field is a C++20 keyword, so the generated C++ contract member is now `requires_` (YAML and TypeScript keep `requires`); the contract generator now escapes any C++ keyword this way.
