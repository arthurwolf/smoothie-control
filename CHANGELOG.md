# Changelog

History: see [CHANGELOG.archive.md](CHANGELOG.archive.md). Earlier Unreleased entries remain unreleased in that archive. Further unreleased entries: [CHANGELOG.unreleased-history.md](CHANGELOG.unreleased-history.md). Older unreleased blocks: [CHANGELOG.unreleased-history-part-2.md](CHANGELOG.unreleased-history-part-2.md).

## [Unreleased]

### Added
- Configure ESP32-S3 panel navigation and auxiliary controls from YAML, with stock wiring examples for all four supported panels.
- Raspberry Pi program transfer shows the controller file path for verification and recovery.
- Raspberry Pi rechecks the controller's installation identity before staging and publishing a program.
- Raspberry Pi ties the transfer confirmation to the reviewed program's checksum and byte count.
- Raspberry Pi adds a separate Select on controller action after verified publication.
- Raspberry Pi program review can send a reviewed program to a verified Smoothieware V2 network controller.
- Raspberry Pi controller setup can save and verify a provisioned Smoothieware V2 network installation ID.
- Raspberry Pi program review reports a whole-file digest and byte count even when endpoint analysis is partial.
- The Raspberry Pi image mounts FAT and exFAT partitions from USB storage read-only for the program picker.
- Raspberry Pi controller setup offers an explicit job Pause opt-in for a saved Smoothieware V1 USB profile.
- Raspberry Pi active-job screens show elapsed and estimated remaining time when Smoothieware reports those values.
- Job and software stop controls require the corresponding controller capability. Resume requires a known file paused by the controller.
- Controller file listings scroll continuously. Highlighting a file lets the operator review the path before requesting selection.
- The Raspberry Pi program importer can list candidate programs on mounted media. The panel can browse the list and import a selected file.
- Raspberry Pi Connection screens identify verified controller links as read-only.
- Raspberry Pi controller setup shows the latest request result and warns when the outcome is unknown. It also explains why a saved profile could not be loaded.
- Raspberry Pi controller profiles can opt in to Smoothieware homing and endstop observations for configured axes. Axis observation screens show minimum and maximum switches separately.
- Raspberry Pi controller profiles can declare the axes used for live work and machine position observations.
- Raspberry Pi controller setup includes Connect and Disconnect controls for the active profile. Disconnect suppresses automatic retry until the operator reconnects.
- Raspberry Pi mill, printer, and laser interfaces include a controller setup form that saves and applies a validated connection profile.
- The Raspberry Pi local program library includes a Review action for selected files, with programmed endpoint ranges or the first unsupported line.
- Raspberry Pi includes a console command to review declared units and absolute linear endpoints in a local program, including supported modal continuations, and verify the reviewed bytes against the import digest.
- Raspberry Pi program import can verify a SHA-256 checksum from the sending computer before publishing the file.
- Wasm plugins now run on the ESP32-S3 panel: a guest built with the C SDK loads by digest from the SD card, draws, handles touch, retires and reloads; sound and machine requests without a grant are denied with no effect; a guest that never returns is detected after 25 seconds and the panel restarts itself. The plugin demo and the C SDK test guest exercise this path (the emulator scenario covers load, input, retire and reload).
- The composite USB device gains a DFU runtime interface: `dfu-util -e` (detach) reboots the board into the ROM download bootloader, where esptool flashes it without a replug.
- The 3.49-inch bar profile now runs with Wi-Fi, the web console, SD firmware update and composite USB at once: the MTP device name comes from `usb.mtp_name` in `/config.yaml`, development builds carry the ten-minute recovery watchdog, and the bar log with screenshots is in `docs/bar349/`.
- Raspberry Pi mode and the emulated Pi now support a physical keyboard and mouse: arrow keys act as the "arrow keys" control scheme, Enter or Space activates, Delete and Escape go back once (pressing the screen's own Back button when it has no history), Home goes home, Alt+Left is history back, Tab and Shift+Tab move focus, + and - adjust, Page Up and Page Down scroll, the Menu key opens the screen context menu, and typing enters text in text and number fields (US layout, French AZERTY with `SC_KEYBOARD_LAYOUT=fr`). The mouse wheel scrolls the list under the pointer and the right button opens the context menu.

- Authored screen links can pass arguments computed from the originating screen, including forwarding the selected axis into movement controls. Invalid arguments leave the current screen active.
- The screen compiler can emit an adaptive pack that retains every viewport variant for resizable consumers.
- Browser builds can include trusted adaptive packs for built-in interfaces. Missing or stale packs fall back to the effective screen source, including saved edits.

- Interface sets and the printer demo share parameterized screens for movement, axis observations, tools, coordinates, overrides, outputs and filament guides. Existing screen paths retain their original targets through compatibility routes. Rebuild compiled packs when updating the app.

- The Raspberry Pi emulator starts with virtual Ethernet for outbound networking. Use `--offline` to boot without a network adapter.
- The Raspberry Pi emulator launcher defaults to the networking image and keeps settings across launches. Use `--ephemeral` for a fresh session.
- Raspberry Pi Settings includes password login for the `smoothie` account. Set a password to enable console and SSH login, or disable it from the same screen.
- Raspberry Pi Wi-Fi settings scan and connect through NetworkManager, with simulated networks in QEMU. Ethernet settings let the Pi use wired DHCP or share its upstream connection with a wired device.
- The Raspberry Pi app can load an explicit read-only Smoothieware connection from its service environment and display controller observations. The controller connection runs off the display thread.
- A Raspberry Pi controller profile can persist in `/data/state/machine.yaml`. A Smoothieware V1 read-only connection can also list controller-side files.
- Raspberry Pi serial profiles can require a specific USB serial number before starting a controller session.
- Raspberry Pi read-only controller connections retry after link loss. Expired readings lose their numeric display value until fresh readings arrive.
- Raspberry Pi controller profile loading rejects symlinks and special files without waiting for input, including if the profile is replaced while the app starts.
- Raspberry Pi serial connections leave the port available for a later retry when another process owns the cooperative lock or serial configuration fails.
- Switching Raspberry Pi interfaces drops controller requests still queued by the previous interface and asks the machine service to cancel work it already received.
- Raspberry Pi machine screens can distinguish a rejected controller profile from a missing profile. Requests return the configuration error when the profile was rejected.
- The Raspberry Pi image includes a local program library and a console command to stage externally prepared G-code without replacing existing programs.
- The Raspberry Pi mill, printer, and laser interfaces can open a scrollable list of programs staged on the Pi and refresh it after an import.
- The Raspberry Pi mill, printer and laser interfaces link to the local program library from their job screens.
- The Raspberry Pi mill, printer and laser Connection screens show the result of Smoothieware firmware verification and display the reported version when verified.
- The Raspberry Pi Connection screens show where the app reads its controller profile at startup.
- The Raspberry Pi program importer reports when a complete copy exists but its directory entry could not be confirmed durable.
- Raspberry Pi password login supports SFTP uploads for staging programs from a computer.

- Configurable screen editing with AI on browser and ESP32-S3, with isolated previews, per-version overrides, and revision-checked Apply and Undo. Browser review highlights YAML additions and removals. Generation includes the display dimensions and shape.

- Authored screens can declare named string parameters with fixed choices and defaults. Navigation can supply argument values, and Back restores the previous screen instance with its original values.

- Screen-wide context menu with Home, read-only Machine status, and an optional screen shortcut. Open it by touch hold, right-click, or a configured button gesture.

- Contract types are now written once in `contracts/types/*.yaml`. `bun run contracts:types` generates the C++ headers (`contracts.hpp`, `gestures.hpp`, `plugin_abi.hpp`), the `@smoothie-control/contracts` TypeScript modules and the plugin ABI constants for the C, AssemblyScript, Rust and TypeScript SDKs. `bun run contracts:types:check`, a bun test and native qualification fail when a generated file is stale.
- Linux host SD-card mode (`frame_dump --sd SDROOT STATEDIR ...`): serves the same installation layout as the panel (`data/screens/src/<interface>/` plus the shared library) with the ESP32's own interface catalogue, remembered selection, package theme chain and settings store, so Settings > Choose interface lists every installed interface and switches to the chosen one. The Pi image now ships the complete authored SD tree (demo, every interface set, shared library), not only the 3D-printer demo.
- Raspberry Pi emulator script (`distribution/pi-qemu/run.sh`): opens a QEMU window running the Pi image's own aarch64 userland (systemd, boot gate, Smoothie Control service) with a virtual GPU and a touch tablet, so the interface can be clicked as on a Pi. `--test DIR` boots headless, screenshots, clicks Print and checks the screen changed. Fixed along the way: the DRM backend now signals buffer changes (needed by virtio-gpu), and the evdev backend now ignores zero-range axes (virtio tablets).
- Raspberry Pi image recipe (`distribution/pi-image`): rootless assembly of a flashable image with a read-only root, writable data partition, Smoothie Control as the boot default, a desktop service that conflicts with it, and switch commands. Built but not booted on hardware.
- Linux host groundwork (`native/host-linux`): the ESP32 LVGL renderer builds and paints engine frames unchanged on x86_64 through a headless frame-dump backend, plus Linux serial/UART, HTTP and V2 WebSocket machine transports with sanitizer-clean contract tests and a machine-service replay against a pseudo-terminal Smoothieboard. Adds a DRM/KMS display backend, an evdev touch backend, an aarch64 cross-build, and a live demo render (icons and tap navigation) of `demos/3d-printer`. The `--drm`/`--touch` live loop compiles but is untested on hardware.
- Dependency-direction check (`tools/targets/check_dependencies.py`): fails when `native/core`, `native/machine`, `native/plugins` or `contracts/native` include a platform header or test a platform macro; known violations live in `tools/targets/dependency-allowlist.json` with a reason and expiry.
- Shared host-capability vocabulary (`contracts/capabilities/host-capabilities.json`) with generated `targets/schema.json`, `packages/contracts/src/host_capabilities.ts` and `contracts/native/include/smoothie_control/host_capabilities.hpp` (`tools/targets/capabilities.py`, `--check` for staleness).
- Target manifests: one `targets/<id>.yaml` per platform + device + distribution (nine targets: the six ESP32-S3 boards, browser, Electron on Linux and the planned Raspberry Pi), a JSON schema, `tools/targets/targets.py` (validation, board cross-check against `profiles.cpp`, generated support table; `--check` fails when stale) and `documentation/targets.md` with the vocabulary. Manifests carry no display geometry.
- Screen packs in the C++ engine (`screen_pack.hpp`, `screen_pack.cpp`, `frame_compose.hpp`): embedded screens and screen frames decoded and composed once for the ESP32 and the Wasm build, with qualification cases and a fuzz run.

### Removed

- USB mass storage, the `storage sd|flash host|host-readonly|app` console commands and the `rescue_client.py --allow-sd-write` option; USB file access is MTP.

### Fixed
- Delayed network requests from an old controller session no longer change or close the current connection.
- The Raspberry Pi network transport delivers complete WebSocket replies received just before the controller closes the connection.
- Starting a controller job requires a fresh selection after a failed attempt to select a replacement program.
- The Raspberry Pi mounted-media picker rejects a selected program if the scanned file identity changes before import.
- The Raspberry Pi program importer rejects a stale mounted-media path if the volume disappears before the importer opens it.
- Raspberry Pi cancels active touch gestures when the input stream overruns or reports a read failure.
- Raspberry Pi clears interrupted keyboard input and keeps modifier state separate for each connected keyboard.
- The Raspberry Pi mounted-media picker displays candidates returned by the importer.
- AI screen editing examples show how to place a read-only value in a corner while preserving the existing screen layout.
- Smoothieware idle playback reports preserve acknowledged selection and explicit completion. An unexplained stop clears stale job progress. V2 elapsed-time reports accept the firmware’s padded percentages.
- Raspberry Pi program imports serialize free-space checks and file publication. Imports interrupted by removal or replacement of the source file leave no staged entry.
- Raspberry Pi screen timers advance using elapsed time in the live app and during scripted waits.
- Raspberry Pi distinguishes firmware verification from USB device identity and displays a saved USB serial mismatch.
- Moving focus to the item reorder controls preserves the picked entry. The shorter action layout keeps Save and Cancel reachable on round displays.
- Raspberry Pi rejects malformed controller network origins and ports before opening a connection.
- Raspberry Pi clears the displayed controller verification and stale telemetry together when the link drops.
- Raspberry Pi program intake rejects invalid text encoding. Import and library scanning refuse symlinks in place of the program directory, and the list skips filenames with control characters.
- Raspberry Pi waits progressively longer between repeated controller firmware verification failures, up to 15 seconds.
- Retired plugin scopes are now unloaded when the navigation stack returns to the depth the plugin started at, and pruned before the retention check, so repeatedly opening and leaving a plugin no longer exhausts the plugin records (100 load/retire cycles verified on the round panel).

- Raspberry Pi emulator downloads report missing files before decompression and leave the existing cache usable when a download fails.
- Browser package re-import preserves saved screen edits and reports a conflict before replacing an incompatible edited screen.
- Compiled screen-edit previews reject packs built for a different display size or shape.
- Parametric screen icons announce the selected axis, coordinate system, tool, or other target to assistive technology.
- The printer demo's Raspberry Pi Settings links display icons for Ethernet and login.
- Cold screen loads avoid parsing YAML twice when the compact definition fits the cache budget. A screen that exceeds that budget still loads through normal source validation.
- Settings > Choose interface on the Linux host now switches to the chosen interface right away and remembers it (the switch was applied only in the live loop, after the touch event).

- Raspberry Pi images start only the selected fullscreen service and preserve the permissions required by the networking helper.

- The design qualification no longer relies on timeouts around Home/Back transitions (it waits on the runtime surface's lifecycle and pending state), and its draft-edit check turns the simulated control scheme off first, because with a control scheme active Enter opens the on-screen entry editor instead of committing in place.
- Reloading the web app no longer starts the remembered interface by itself: the stored interface is offered under Setup ("Select stored interface") and starts only when chosen. The desktop app still reopens its interface.
- The design qualification waits for the committed screen (exposed as `data-screen-instance`, `data-lifecycle` and `data-pending` on the display surface) instead of a fixed delay after Home and Back. Fixed type errors in the web test and tools typechecks.
- The debug console treated `reboot rescue` and `reboot download` as file-shell commands, which broke `rescue_client.py supervise`.
- MTP uploads whose size plus 12-byte header exactly fill the 4096-byte USB buffer (for example 4,084 bytes) no longer lose data.

### Changed
- Raspberry Pi Connection screens show the configured controller endpoint and generation separately from the firmware verification result.
- Raspberry Pi program lists show the size of the highlighted local file.

- ESP32 interface storage: the USB mass-storage backend is replaced by an interface-flash volume (`interface_flash.cpp`) exposed over MTP, with OUT-transfer handling (`mtp_out_transfer.hpp`) and host tests; the rescue client and remote validation tools were updated to match.
