# Changelog

History: see [CHANGELOG.archive.md](CHANGELOG.archive.md). Earlier Unreleased entries remain unreleased in that archive. Further unreleased entries: [CHANGELOG.unreleased-history.md](CHANGELOG.unreleased-history.md). Older unreleased blocks: [CHANGELOG.unreleased-history-part-2.md](CHANGELOG.unreleased-history-part-2.md). Continued fixes: [CHANGELOG.unreleased-history-part-3.md](CHANGELOG.unreleased-history-part-3.md). Entries split off on 2026-12-09: [CHANGELOG.unreleased-history-part-4.md](CHANGELOG.unreleased-history-part-4.md).

## [Unreleased]

### Added

- Extended the Job recovery comparison with Astra 6.3 at low reasoning effort alongside Terra and Sol.
- Added a four-column comparison of grouped and separate Job recovery reviews by Terra and Sol.
- Added an offline comparison of single-file Luna and Terra drafts across panel sizes.
- Screen comparisons now show the percentage of pixels changed and outline the changed regions on hover, keyboard focus or touch.

- A draft-only screen layout experiment compares local renderings and lets a free Kilo vision model select a bounded change. Drafts stay under `/tmp`.

- Layout `margin` can name a theme spacing size, like `padding` and `gap`; the screen schema accepts the names. New standard sizes `snug`, `roomy` and `wide`; library components use size names instead of fixed pixel paddings.
- The browser follows the theme's sound setting and volume as the firmware does; shipped themes now allow sound, so the device's sound switch decides. Input error messages appear in the browser, and the theme's `error_label` is the ESP32's short form.
- Displays with a known pixel density get a 7 mm minimum touch size (applied per screen only where nothing becomes hidden, pushed off or overlapping) and a touch in a gap goes to the nearest control; much denser panels (2.41-inch) also get larger text and padding. Browsers and unknown displays are unchanged.
- Translations: a catalogue (`strings`, `direction: ltr|rtl`) replaces on-screen text with English fallback, and right-to-left mirrors the layout. The ESP32 loads the language named in `i18n/selected` on the SD card, and the web app has a Language setting in Appearance (a long translated button label wraps inside its authored width instead of squeezing its neighbours); two catalogues of test data are in `examples/i18n/`.
- Screens adapt to the machine: one row per mapped fan or switched output (name button and on/off switch, up to 16), a Heaters list when there are several hotends or heaters, a Spindles list when there are several spindles, one tool button per extruder, homing and positions for A, B and C axes, and work systems G59.1 to G59.3.
- Screen format: a `repeat` field on child nodes; host mapping kinds `switch` and `laser` with optional `label`, `role` and `tool`; `machine.devices` lists.
- Wi-Fi, Sound and Live data in the 3D-printer demo and the device screens are on/off switches.

### Fixed

- Restored screen review previews for themes with control insets by rebuilding the review client with the current shared engine.

- Job recovery keeps its title. Machine panels distinguish tasks with destination icons, name missing readings and unavailable functions, and use spare height for controls. Work coordinate choices fit in a grid on roomy panels. Shared settings have clearer headings, and large workspace menus and short-display rails load their icons from the shared folder.

- Buttons with an icon above their caption are centred again: the icon and caption form one group centred in the button, a caption that fits is placed exactly under the icon, and centred buttons tall enough for icon-over-caption always stack, so neighbours in a row look alike (engine, shared by browser and firmware). Before/after review: `docs/component-set-gaps-review.html`.

- The ESP32 emulator build has a 6 MiB application slot again; the application had outgrown the 5 MiB one.
- The ESP32-S3 firmware compiles again (a label inset was used outside the block that declared it).
- Deeply nested screens now fit the ESP32 storage task stack when loaded (22932 of a 30720 byte budget at 15 levels).
- Disabled controls on the ESP32 were faded twice (about 30% opacity with the light theme instead of 55%); they now use the theme's disabled opacity once, like the browser.
- The ESP32 firmware compiles again: the screen-level `requires` field is a C++20 keyword, so the generated C++ contract member is now `requires_` (YAML and TypeScript keep `requires`); the contract generator now escapes any C++ keyword this way.
- The screen review runner builds its renderer on the local machine when the build machine is unreachable.
- Screen review model calls may take up to 5 minutes, and Kilo Auto is retried when it picks a text-only model.
- Kilo screen review runner: pointer screens that open shared screens now render, a closed capture browser is restarted, each shared screen is reviewed once (its other users are listed in `shared-screen-users.jsonl`), size-limited sets skip unsupported displays, and the rate-limited Particle 1 reviewer is replaced by Muse Ember 1.1.

### Added

- Two themes: `verre` (frosted glass over a colourful gradient) and `vector-defense` (a cyan head-up display with grid, corner brackets and uppercase fixed-width labels), selectable in the browser and desktop theme pickers.
- Themes can set `letter_spacing`, `uppercase` and `mono` on text roles, `backdrop_blur`, `text_shadows` and `brackets` on parts and primitives, a `fields` corner radius, and a screen-wide `backdrop` (gradient, soft discs, grid). The ESP32 painter does not draw blur, text shadows or the fixed-width font.
- `roobot` and `roobot-dark` follow Material 3 more closely (baseline palette, type scale, text fields, pressed layer, switch and slider colours); `botify` has shadows a third deeper than Vuetify's own and uppercase button labels.
- Themes set a default padding for buttons, toggles, inputs and list rows (`insets`, overridable per size class); authored padding, including 0, still wins. A button's icon and caption are now placed by the shared engine, so the browser and the ESP32 use the same inset, alignment and line breaks, and left-aligned buttons keep their inset.
- Screens can read an axis directly as `machine.axis_slots.<letter>.axis`; generated screens use it, which makes them smaller.

- Themes can define `size_classes`: the first one matching the screen size overrides spacing and radius tokens, remaps text roles and can switch to short labels. Layout `gap` and `padding` accept theme spacing token names, and text and button nodes accept `short_text`.
- Two themes: `retro` (grey faces with two-pixel raised bevels, buttons that sink when pressed, sunken white fields and lists, navy accent, square corners) and `roobot` (a recent Android-style light look: tonal fills, fully rounded buttons and fields, panels rounded to at least 16 px). Both are selectable in the browser and desktop theme pickers and apply to every interface set.
- Two more themes: `roobot-dark` (the dark version of roobot) and `botify` (the default Vuetify 3 look: its palette, 4 px corners and elevation shadows on buttons and filled panels; buttons rise while pressed and lie flat when disabled). Both are selectable in the browser and desktop theme pickers.
- Themes can give primitives and component parts drop shadows (`shadows: [{x, y, blur, spread, color}]`, CSS `box-shadow` meaning, up to 4), including per state. The browser draws them as CSS shadows and the ESP32 with LVGL shadows; redraws cover the shadow area.
- Themes can style screen primitives (`primitives.<kind>`), draw bevel rings (`edges`), restyle parts while pressed, focused or disabled (`states`), and set a corner policy for everything (`corners: {mode: authored | square | rounded, radius, controls: <px> | pill}`). A theme that declares `primitives` is a complete look: layered over an interface set's theme, its component styles replace the set's instead of merging. The browser and ESP32 painters draw the rings; the compiled screen-pack compiler ABI is now 4.
- Screens can declare `requires`, an expression over the machine profile and capabilities. While it is false or unknown the engine shows one shared placeholder ("This screen is outside the current interface.", with Discovery and Available tools buttons) instead of the screen, and restores the screen when it becomes true. The generator uses it for gated screens (75 generated files), replacing per-screen placeholder roots; parametric and axis screens keep their own. Screen pack format is now 4.
- Screens can name an `icon`, and `title_bind` and `icon_bind` expressions for titles and icons that depend on parameters or live values. Frames read them as `page.title` and `page.icon`, next to `page.id`, `page.path`, `page.depth`, `page.can_back`, `page.is_root` and `page.embedded`. A node's `asset` can be bound. The package `frame` is now loaded and composed with each screen in the shared engine (native and Wasm); compiled screen packs use format version 3.
- `examples/interface-sets/frame_pass.py` can move a set's repeated page header and footer into one frame (`SMOOTHIE_FRAMES=1 python3 generate.py`); it is off by default because measured savings on the example sets are negative (`docs/research/frame-migration-savings.md`).

### Changed

- Refined adaptive panel layouts across the example interfaces. Job recovery now uses full-width actions on tall narrow displays and centers labels under icons on larger tiles.

- Machine panels now group readings with controls, use larger menu labels, fit more complete job values and size the Home buttons to their axis rows. The draft comparison tool also checks narrow layouts and compares more layout alternatives.

- Example interface sets no longer write engine defaults, permanently disabled buttons or foreign size classes; identical screens and icons are shared under `examples/shared-screens/machine-v1/common/` and `icons/`; `universal-small` and `universal-large` keep only their own size classes. The example tree shrank from 62.0 MB to 38.4 MB (-38%) with 351 accepted render differences on 20 screens (disabled buttons removed).

- The screen generator no longer writes values the engine already assumes (default container direction, alignment and wrapping, accessibility labels equal to the text, always-true conditions, the generic disabled-reason sentence) and no longer emits permanently disabled buttons without an action, shrinking the generated interface sets by about 3%. `universal-small` and `universal-large` now hold only the size variants their displays can select (small: round displays and rectangles under 600 by 400 pixels; large: rectangles at least 600 by 400), which together cuts the example screens from 62.0 MB to 51.7 MB with identical rendering in range, and two screens that had fallen back to a reduced presentation get their full presentation back. Disabled buttons that never act (for example laser "Automatic focus / frame bounds") are no longer generated. A new scene-trace harness and census script live in `tools/screen-trace/`.

- Interface sets hold only the pages their machine can use: no extruder, flow or laser pages on a lathe, no permanently hidden buttons, no empty forwarding pages, and no "Turning cycles" dead end. Preparation pages are plain links without checklists, and a set with one kind of operation opens it directly.
- A machine declared as a lathe is no longer offered milling preparation just because it has a spindle.
- Axis, work-coordinate, tool, fan, setpoint, preset and override screens that were identical across interfaces now live once in the shared screen library. A moved screen's redirect passes the caller's choice (axis, output, percentage) through. Old direct paths that nothing links to were removed, so shortcuts or screen edits saved against them no longer apply.
- The screen review app shows each set on its own simulated machine first and no longer lists forwarding files as screens.
- Redesigning the interface-set screens group by group (in progress): shared card, button, icon and spacing rules so each display size uses its space and screens state their purpose without instructional text.

### Added

- The screen reviewer shows, under the display, what each screen is for and up to three routes to reach it. The same notes sit in a comment block at the top of every screen file and do not reset existing review verdicts.

### Added

- A `menu_link` library component (side-menu entry with icon, label, right-pointing triangle and a highlighted current state). The large workspace "Tune job" screen uses it and has a vertical divider between its menu and content; other screens are unchanged pending review.

### Fixed

- The Preparation library and Choose operation screens in single-machine interface sets now list the preparation guides matching the discovered machine, instead of one fixed entry, and explain when none applies. Library entries are drawn as buttons.
- "Preparation library" and "Guided preparation" now open the preparation checklist directly when only one applies to the machine; the menu appears only for several operations or none.

### Changed

- The side menu (divider, icons, right-pointing triangles, highlighted current section) now covers every large-workspace screen, including Motion, and the 3D printer demo's wide layout. The current work coordinate system and exact-move axis are highlighted instead of greyed out.
- Explain job-control prerequisites, distinguish unknown alarm and controller capability states, and keep reported numeric readings steady across machine screens.

- Give setup lists larger targets when vertical space permits and distribute jog increments and selected printer demo actions across available row width.

- Clarify work-coordinate readiness and why the current axis is disabled in Exact jog. Keep reported coordinates and override values steady with fixed-width figures where space permits.

- Use monospaced figures for job timing and network and power measurements where the display layout allows, and explain missing timing readings alongside the live values.

- Clarify on override preset screens that the selected percentage is a draft and that the next step opens it for review.

- Add per-display input capability settings and use them to show keyboard instructions only on displays configured with a keyboard.

- Show a shared connection recovery screen when a machine interface loses its controller. Resume the active task after reconnecting and keep connection prompts out of operating screens.

- Use the compact Back, Home and Stop rail with sideways labels on 480 × 220 screen variants.

- Show the current jog step before the choices in Preferences, put Print from media first in Marlin, and separate laser controller readings from physical setup checks.
- Put CNC work position near Jog, Setup and Programs, link plotter instructions to their controls, and keep print readings close to Pause. Group Prusa Control and Universal Settings, and separate work-system selection from inspection.

- Show a shared orange help bar when Axis observations detects stale position data, with an explanation and recovery steps.

- Give override presets equal-width buttons, add a side-by-side layout for short wide panels, and keep operation names visible when a screen is unavailable.
- Put axis movement controls before guidance, use live telemetry on Axis observations, and give the long-bar Home Z offset editor a larger, centered value.
- Group tuning actions by override, list independently mapped cooling fans, and prefer compatible machine samples in screen review.

- Share Preferences and machine file browsing across nine interfaces. Keep each family's theme and job review, preserve the Pi-only program entry where provided, and continue opening the old screen paths.

- Share Inputs, Job timing, and Power observations across nine interfaces while preserving their existing links and display layouts.

- Use shared machine screens for alarms, maintenance, console, work systems, discovery, network status, output editors, and tool selection. Keep the existing interface-specific destinations and access rules.

- Use the same printer playback screen in Marlin, Prusa, and Smoothieware GLCD interfaces.

- Share connection review, diagnostics, machine setup, observed machine state, job recovery, and work-offset navigation across nine interfaces.

- Show operating guidance with the relevant controls, preparation checks, and job status across all eleven interface sets. Open the controls directly from the observation menu.

- Review one case per supported layout, adjust its viewport with size sliders, and save the exact dimensions with feedback.

- Expanded screen review to a full-window workspace with a compact feedback rail and automatic side-by-side or stacked live machine previews.

### Fixed

- Keep compact screen headings readable and make controls reachable by scrolling in the machine component labs.

- Disable Start, Cancel and recovery Refresh while their requests are pending, and distinguish stale job timing from missing readings.

- Use the matching machine fixture first when reviewing a dedicated workspace. The Plotter turning-cycles screen now points to the Lathe interface and links back to the plot workflow.

- Keep the active interface usable when another interface is missing a required shared task or local callback.

- Include screens authored as compact JSON-form YAML in the screen review catalogue.

- Expanded Smoothieware V2 reviewer configuration coverage and enabled the simulated discovery, homing, and job capabilities used by authored screens.

### Added

- Added twelve Smoothieware V2 machine fixtures and a live screen-review carousel that groups matching previews.

- Screen review links reopen the selected screen and display, with browser Back and Forward support.

- Added connected sample and disconnected live screen review modes with simulated controller replies and preview context in saved feedback.

- Added Up Arrow and a Skip button to advance screen review without saving feedback.

- Added a Review later verdict, Down Arrow shortcut, deferred-only review queue and screen grid filter. Added Ctrl+Space dictation with a live transcript and a Ctrl shortcut guide.

- Added a live screen-review workspace with a randomized queue, display matrix, keyboard verdicts and versioned notes, dictation and drawings.

- Generated interface screens use a vertical title and stacked navigation on the 640 × 172 display.

- Added quarter-turn text captions and a short landscape Power observations layout with side controls.

- The firmware startup warning for invalid interface folders can open the interface list directly.

- The firmware web console supports keyboard and touch file and folder copying through the Files tab.

- Move axes links to Filament setup in the printer demo and when a connected machine profile reports an extruder.
- The printer demo returns from Home axes to the Prepare or Move axes control that opened it.
- Viewing the printer demo bed mesh from a leveling corner preserves the selected corner on Back.
- Printer demo temperature and material presets preserve the opener when switching views or going Back.

- The browser and desktop display selectors include both long-bar orientations, the small AMOLED panel and the Pi touch display.

- Compact axis editors share a six-button jog component with one negative and one positive button per step size.

- Configured A, B and C rotary axes offer degree steps and exact entry when the connected controller and profile support bounded rotary jogging.

- Connection includes a firmware check on hosts where the configured controller supports it. The screen reports whether the check has enabled configured rotary or coordinated movement.

- Reference axes, machine status, dashboards, job monitors, probing and calibration use configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units.

- Work coordinate screens show mapped readings for the active coordinate system and explain how to view readings for an inactive system. Zero-origin confirmation follows the configured axis identifiers.

- On roomy Move axes screens, the reusable Z control places direct Raise and Lower steps around the reported height.

- Cancel confirmation checks that the reviewed job still matches controller playback when the command is sent.

- The interface chooser opens Screen storage on panels that can recheck compiled screens.

- Tool selection shows the controller-reported tool alongside compact choices and enables changes only when the controller is idle and supports tool selection.

- Move axes includes B and C jog shortcuts when those axes are reported. The controls show steps in the configured axis units when the controller supports jogging that axis.

- Absolute move offers a focusable coordinate editor for selecting a target without touching the map.

- Absolute move offers a focusable Move control and one-shot armed tap for eligible controllers. The map shows delivery status and uses newer position readings to confirm arrival.

- The Absolute move preview lets operators select and inspect a target on the work-area map.

- Bundled movement screens link to an Absolute move preview for the reported XY work position.

- Screen design rules and the authoring manual now cover small-panel task flow, touch and physical input, machine-state feedback and recovery.

- Raspberry Pi can request selection of a reviewed program imported from a pinned Smoothieware V1 controller’s USB media.

- The Raspberry Pi desktop image includes a Return to Smoothie Control application launcher.
- Raspberry Pi console command `smoothie-panel-diagnostics` reports the installed panel build digest, service states, storage capacity and device presence without including raw logs or settings.
- The Raspberry Pi program library explains that starting playback is a separate step after controller selection.
- Public guide to screen files, compiled packs, errors and compiling on a computer (`documentation/screen-files-and-compilation.md`), linked from the README.
- ESP32-S3 can generate AI screen edits using Kilo Gateway directly over TLS.
- The screen compiler builds as a WebAssembly module (`native/compiler-wasm/build.sh`, output `data/system/screen-compiler-v1.wasm`) that produces the same packs as `sc-compile`. On ESP32-S3 firmware built with `CONFIG_SC_SCREEN_COMPILER_WASM`, the panel compiles and customizes screens with this module from the SD card. The firmware checks the module's SHA-256 before running it, and a missing or different module reports `compiler_missing`. The option is off by default: on the round panel the module took about 9 s to load and crashed the panel on the largest demo screen, so released firmware keeps the built-in compiler.
- `storage status` reports the compiler backend (`compiler=wasm` or `native`), the module's load and compile times, its memory, and free PSRAM (`psram_free`, `psram_min_free`). `compile PATH` logs its wall time, and `compile_last_ms` and `compile_max_ms` report it.
- `bun run screens:compile` compiles screen packs on a PC with the same files and output as `sc-compile`, without a native build.
- Browser: saving a screen edit of an interface opened from an SD folder now writes the YAML back to the folder with its compiled packs, and shows compile errors. The folder picker asks for write access.
- `build_sd_content.py` stages compiled screen packs for every supported board (needs bun; `--no-packs` omits them).
- Compiled screen packs: the panel compiles each screen once, opens it from the pack afterwards, checks sources in the background and reloads a displayed screen after an edit. The packs of up to two linked screens are read ahead.
- A private HTTPS staging listener for testing AI screen generation through the approved Kilo proxy.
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

- Unused internal code left over from the revision store: the legacy package manifest types, the embedded demo revision string, an unused import header and a host-test staging fixture.
- USB mass storage, the `storage sd|flash host|host-readonly|app` console commands and the `rescue_client.py --allow-sd-write` option; USB file access is MTP.
