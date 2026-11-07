# Changelog

History: see [CHANGELOG.archive.md](CHANGELOG.archive.md). Earlier Unreleased entries remain unreleased in that archive.

## [Unreleased]

### Fixed
- Five-inch CrowPanel white screen on the double-framebuffer image: the display is back on the 8/4/8 blanking at 12 MHz (the 40/48/40 and 13/3/32 blanking made the panel show white). After the first flip the display now samples both framebuffers and, if the one shown is blank, logs an error and restarts once into a single framebuffer.
- 3.49 bar board, RST button: the backlight pin is now driven dark as the first action of the application, the panel is blanked and put to sleep before a longer hardware reset (GPIO21 and, if the TCA9554 answers, EXIO5 for revision 2 boards) plus a software reset, with longer settle and sleep-out delays, so the panel is never lit while scanning stale memory.
- 3.49 bar board buttons: a dedicated 5 ms level poller (15 ms debounce) now backs up the GPIO interrupts and injects an edge whenever the settled pin level disagrees with what the interrupt reported (missed or bounce-misread edges).

### Added
- Waveshare ESP32-S3-Touch-AMOLED-2.41 board profile `waveshare-241-amoled` (600x450 landscape RM690B0 QSPI AMOLED, FT6336 touch, SD over SPI, BOOT key): panel driver variant in `display/sh8601.cpp`, FT6336 touch probe and orientation in `input/inputs.cpp`, `sdkconfig.waveshare-241-amoled.defaults`, `remote_validate.py target --confirmed-board-profile waveshare-241-amoled [--debug-usb]`, host profile test. The panel reset is pulsed on both GPIO21 and TCA9554 EXIO0 because this board is a V2-style revision that only resets through the expander (the screen stayed black with GPIO21 alone); EXIO1 (PWR_EN on V1) is never driven. Display and touch work on hardware; touch orientation still needs a careful eye check.
- On-device button event log (interrupt edges, poller corrections, edges consumed with latency, UI actions) in the `buttons` debug reply, and `firmware/tools/button_watch.py` to print it live.

- Added a `buttons` debug command (long-bar debug image) that reports live raw GPIO levels of BOOT (GPIO0) and PWR (GPIO16), interrupt edge counts, a gap histogram, the newest edge gaps, queue drops, edge-to-processing latency, the longest gap between input polls and the reset reason; with a host-tested lock-free edge statistics type.
- Fixed the physical button interrupt (all boards): the GPIO edge handler and its interrupt service now live in internal RAM (service installed with the IRAM flag, `CONFIG_GPIO_CTRL_FUNC_IN_IRAM` on the long bar), so a press is no longer deferred or reduced to a lone release while flash writes disable the cache; per-edge navigation log lines no longer print at info level.
- Fixed `bar_input_stress.py` reporting "trace records lost" at once: resuming with `trace 1` dropped the navigation filter and every scheduler turn flooded the 256-record ring; it now resumes with `trace navigation`.
- Fixed (five-inch CrowPanel) screen flicker and repeated copies of text on screen switches: the display now uses two full PSRAM framebuffers with LVGL direct mode and a flip at the frame boundary, standard 40/48/40 and 13/3/32 blanking at a 12 MHz pixel clock, the RGB refill interrupt pinned to core 0, and cache-line-aligned dirty areas. Each defence has a `CONFIG_SC_CROW_*` switch. Added vsync, long-frame, max-period and flip-wait counters (`scan ...` line on UART every 30 s and with the autoswitch diagnostic), plus host tests in `firmware/tests/host/rgb_scanout.test.cpp`.
- Fixed the long-bar touch panel never activating a tapped button: the AXS15231B lift event flag (report byte 2, bits 7..6) now reads as no finger, so the release arrives immediately instead of after the controller stops repeating the last point (which made every tap a long press).
- Fixed the long-bar showing green bars after the RST button: GRAM is now cleared to black right after the panel init, while the backlight is still off, and only then is the backlight switched on.
- Fixed the long-bar running out of PSRAM while navigating: its overlay now bounds the decoded-screen cache to two screens, disables decode-ahead and caps read-ahead (free PSRAM fell about 1 MiB per newly visited screen, 3.4 MB to 1.07 MB in five screens, then the board stopped answering). Added debug-trace records `nav_heap_int`, `nav_heap_psram`, `nav_turn_gap` and `nav_boot_backlight` (long-bar debug build), boot-time navigation trace on the long-bar, and `firmware/tools/bar_navigation_depth.py`. Physical verification pending.

- Fixed the five-inch CrowPanel freezing after about ten screen switches: the decoded-screen cache was bounded in source bytes only (six entries, 1 MiB of YAML), so each newly visited screen kept about 1 MiB of PSRAM until the 8 MB ran out and the firmware retired its services. The board now keeps two decoded screens (160 KiB of source), a 128 KiB compact-document cache and a 256 KiB read-ahead cache, and no longer decodes neighbouring screens ahead; new Kconfig options `SC_DEFINITION_CACHE_ENTRIES`, `SC_DEFINITION_CACHE_SOURCE_BYTES` and `SC_DEFINITION_CACHE_COMPILED_BYTES` keep the previous values on every other board. Added a bring-up self-test (`SC_DIAG_AUTOSWITCH_MS`) that switches screens automatically and logs free memory and decoded-cache counters. Physical confirmation of the display glitch on the board is pending.

- Fixed long-bar touch producing no events: the AXS15231B reports X along the 640 px edge and Y along the 172 px edge (vendor `lvgl_port.c`), but the driver used them unswapped, so nearly every touch fell outside the 172 px width and was cancelled. Touch is now mapped to screen x = controller Y, y = 639 - controller X. Added a `button_edge_latency` trace record (edge to consumption, ms) for diagnosing physical button lag; physical verification pending.

- Documented in the bring-up plan: the debug build's `trace 1` followed by an input burst reboots the round S3 (reproduced); cause not yet found.

- Added a long-bar validation-worker stack headroom guard: the worker stack is raised to 68 KiB, free stack is traced as `validation_stack_free`, and worker validation is withdrawn below 8 KiB free; a long-bar `--debug-usb` build, a `touch_stats` trace record and `firmware/tools/bar_input_stress.py` (scripted 50-event button run with latency and reboot detection) support the bring-up. Not yet run on hardware.

- Changed the long-bar touch reader to use the manufacturer's single-point request and separate write/read transactions; physical touch verification remains pending.

- Moved built-in demo package-member validation off the long-bar input scheduler with a larger board-specific worker stack; other content retains the existing validation path. Physical input and crash behavior remain under qualification.

- Fixed long-bar touch remaining unarmed after a repeated idle filler report; physical touch verification remains pending.

- Registered the long-bar screen’s second onboard key for two-button navigation; physical button operation remains to be verified.

- Changed the five-inch CrowPanel's experimental RGB rendering buffers to leave more internal memory for scanout, and restored its 14 MHz pixel clock. A diagnostic boot used 16-row bounce buffers; visible screen-switch stability remains under investigation.

- Fixed corrupted images on the long-bar display by following its QSPI row transfer sequence.

- Fixed startup on the long-bar screen when its touch reset and interrupt pins are not wired; touch uses polling. Display and physical touch qualification remain in progress.

- Changed the CrowPanel display's experimental scan-out clock to 10 MHz to give framebuffer transfers more time during screen changes; physical stability remains under investigation.

- Added bring-up board support for the Waveshare ESP32-S3-Touch-LCD-3.49 (172x640 native AXS15231B QSPI panel, AXS15231B I2C touch, ESP32-S3R8, 16 MB flash, no SD). Builds with `--confirmed-board-profile waveshare-349-bar`; the panel driver reuses the vendor init table, and touch uses a fixed-command report read repacked into the existing decoder. Native portrait only; landscape, SD, touch INT/RST and rescue are not implemented, and the board has no rescue bootloader. Compilation and on-device behaviour are unverified until the build and a physical check are done.

- Fixed the square ESP32-C6 panel exhausting its internal memory when opening the About screen (event queue reduced from 16 to 8 entries, resolved theme chains shared between screens), and added its PWR key (read from the AXP2101 power-key input) as a select button beside BOOT.

- Added board support for the Elecrow CrowPanel Advance 5.0 HMI (ESP32-S3, 800x480 parallel RGB panel, GT911 touch, STC8H1K28 backlight and touch recovery, CH340 serial only, no native-USB rescue). Builds with `--confirmed-board-profile elecrow-crowpanel-advance-50`; screen, touch and SD behaviour on the purchased unit are unverified until flashed and observed; the pixel clock runs at 16 MHz (vendor: 21 MHz) with internal bounce buffers to stop the display drifting, and the bootloader hardware watchdog is disabled for this UART-only board. Display stability work: 14 MHz pixel clock, scan-out bounce buffers of up to 10 rows (with a free-memory fallback) and 8-row drawing strips. Flashed; whether the periodic glitch is gone is awaiting the user's visual check.

- Fixed debug firmware build variants overriding the selected board's partition layout; square-screen target and hardware qualification remain in progress.

- Extended reorder feedback with original positions and added sibling-button menu reordering; integrated native and rendered qualification is in progress.

- Added configurable extra presses for attached non-repeating Previous/arrow buttons, with device settings that explain unavailable and repeat-reserved controls.

- Fixed device special-press parameter edits and Favorite retries after a rejected destination, preserving accepted pending edits.

- Added validated package destination and macro pickers to the authored device gesture and Favorites editors; native storage-worker integration is under target qualification.

- Updated the display regression to enforce scheduler-tick rendering and coalescing, matching the existing event-batch rendering contract.

- Fixed gesture manifest refresh dropping device settings screens; both authored editors now remain in the nine-screen shared inventory across all twelve first-party packages.

- Added persisted reduced-motion preferences for device gesture help, verified through native settings save/reload tests.

- Added a native Favorites draft model and editable YAML template; integration and runtime qualification remain in progress.

- Added the firmware gesture-settings workflow with debounced validated drafts, asynchronous save/readback and one-gesture test capture. Package registration and device UI qualification are still in progress.

- Added an authored YAML gesture-settings template with continuous lists, physical control labels, timing fields and inert tester requests; firmware settings-service integration is still in development.

- Fixed list change handlers in both cores reading a missing selection draft when an authored settings picker chooses a new entry.

- Fixed wheel and directional-control gesture defaults to use the attached Back button capability; panels without Back use Enter-double for history Back and Next-long for Home.

- Fixed repeated debug-client cleanup after failed emulator reconnection so the original connection error remains visible.

- Resolved Ender-3 V2 Tune and Snapmaker 2.0 Select Mode as process settings from retained official sources; installed firmware, exact layout and usage demand remain unverified. Regenerated purpose coverage for all 2,107 states with zero rejected resolutions; 31 functional classifications remain uncertain.

- Fixed contextual and Favorites entry lists collapsing to zero height in scrolling gesture screens, restoring focus, selection and reorder interaction.

- Fixed native gesture-help animation frames to rebuild clock-driven drawings when an animated screen ticks.

- Accelerated interface-flash initialization by checking one sector before mounting; existing filesystems skip the 4 MiB scan, and a blank partition is checked in 4 KiB chunks before formatting.

- Avoided a duplicate SD mount attempt during automatic startup recovery; the embedded demo is selected immediately when the initial mount is unavailable, while the explicit recovery action can still retry.

- Fixed startup and recovery painting by explicitly scheduling LVGL refreshes for renderer-owned frame invalidations instead of relying only on the display event callback.

- Changed package frame presentation to render once in the scheduler's display tick, after queued UI events have staged their latest state; this avoids nested or premature LVGL refreshes and coalesces intermediate frames.

- Fixed recovery on an empty mounted SD card to launch the immutable internal demo when no selection or interface package exists; storage discovery errors and SD-backed packages retain their existing recovery routes.

- Enabled navigation tracing before application startup in trace-enabled emulation builds, preserving the first completed package frame when the QEMU host connects after boot begins; physical debug traces remain opt-in.

- Changed internal-demo recovery to reuse its decoded manifest while indexing content, avoiding a second parse on startup.

- Changed asset loading to repaint the current screen as each icon becomes available, so one slow read no longer keeps every other loaded icon hidden behind placeholders.

- Added per-gate boot-health details to the machine-disabled S3 USB diagnostics so a failed OTA trial can be localized without inferring from the aggregate confirmation flag. Target compilation and the 16-case QEMU renderer suite pass; physical confirmation remains pending board custody.

- Fixed panel-research audit publication to refresh the live summary while preserving archived snapshots; the current generated requirement audit reflects 33 active classification uncertainties after the source-backed Prusa Area Fill purpose resolution.

- Fixed the SD-independent compiled font path to include the licensed SC Symbols fallback for middle dots, superscripts, multiplication, dashes, ellipsis and minus at matching sizes. Static owners preserve fallback lifetime without modifying LVGL global fonts. The 17-case SDK suite passes, including loading all compiled Montserrat faces without SD files; full-app qualification of this exact source remains pending.

### Added
- Bring-up diagnostics (off by default): `CONFIG_SC_DIAG_AUTOSWITCH_MS` injects a screen switch every N ms and logs internal and PSRAM heap on the console; `CONFIG_SC_DIAG_FBDUMP_EVERY` (CrowPanel only) dumps the RGB framebuffer run-length encoded on UART0; `remote_validate.py target --extra-config CONFIG_NAME=VALUE` overrides a Kconfig value for one build.

- Added a source-cited Haas NGC Rev T monthly Emergency Stop inspection instruction to the panel task atlas; it remains manufacturer guidance, not an observed-use frequency, and modeled task scores are unchanged.

- Added configurable long, double and triple presses across browser and ESP32, with scheme-specific bindings, a non-actuating tester, YAML contextual/Favorites/help screens, registry-derived reduced-motion-aware help, safe authored-screen editing, and manifest-verified browser YAML downloads.

- Added explicit unknown-demand holds to panel-research scoring, keeping documentary screens unscored while preserving safety significance and separate machine applicability. All110 current generated projections remain byte-identical without holds; nineteen focused tests pass. Strictly unallocated documentary roles pass six tests. Historical source links and image originals now receive source/manifest-bound offline verification; eighteen focused tests pass. Current coverage is displayed separately from preserved historical chapters, with six publication tests passing. Five source-documented Brother settings pages now extend the catalogue to 2,107 states; all 58,875 existing result rows remain exact, with 150 new unknown rows and no original gap closed.

- Added a source-verified mapping proposal for all28 Brother Settings Key callout groups, exposing missing embroidery task applicability and preserving unresolved owners without invented demand. Added readable mobile cards and a source-bound proposal for seven applicability extensions and ten distinct tasks; Application Check remains withheld. Integrated seven explicit embroidery applicability extensions and ten source-supported task units with unknown demand; all existing numerical results are conserved. Preserved a source-bound five-screen catalogue proposal and five individually inspected direct-PDF screen crops, pending catalogue integration.

- Added a nonquantitative Brother PR1000e Settings Key control-to-task crosswalk for all 28 manual groups, linking 15 existing embroidery-applicable task definitions while leaving Close and Application Check unassigned and adding no routes, demand rows, frequencies, durations, prevalence or importance scores.

- Accepted the retained Klipper Tune edit family as printing process settings, correcting the historical non-realtime Z-offset claim while preserving leveling overlap, native-entity uncertainty and unchanged numerical demand.

- Added emulator-only virtual Ethernet with real address acquisition, DNS, HTTP, certificate-validated local/public HTTPS and failure/recovery checks: all32 real-firmware QEMU network cases pass. Full-app navigation and real IP display are verified; shared gesture-library admission is repaired with path isolation preserved. Simulated Wi-Fi does not qualify radio behavior.

- Accepted manual-defined Haas Alarms and Settings family purposes with exact historical bindings; Diagnostics, native identity and numerical-demand uncertainty remain separate.

- Added a source-bound inventory and original manual figures for all five Brother PR1000e Settings Key pages, distinct from the seven-state embroidery tutorial; catalogue and numerical integration remain explicit follow-up work.

- Accepted source-bound Smoothieware Configure and Creality Info purpose resolutions after independent review; historical uncertainty, entity/image/runtime limits and numerical scores remain preserved. Klipper Tune stays unresolved pending an explicit editor-state scope.

- Added primary Brother machine-settings counter evidence, correcting an unsupported absence claim and distinguishing that missing comparison surface from embroidery preparation; existing scores remain unchanged.

### Fixed
- CrowPanel Advance 5.0: the scan-out bounce-buffer chooser now reserves the first buffer and requires a second contiguous block before picking a row count. On a fragmented internal heap (largest block 47104 bytes, two 32000-byte buffers wanted) it picked 20 rows, the second allocation failed and the display never started; it now falls back to 16 rows or fewer.
- Square ESP32-C6 screen: an idle all-zero CST9217 touch report is now a valid "no finger", and the controller's vendor command-mode configuration read at startup is restored, so touch presses are reported again instead of being delayed or lost.
- Square ESP32-C6 screen: screens and render frames now share one resolved copy of the theme instead of each holding a full copy, freeing about 15 KB of internal RAM; previously the first touch exhausted the heap, the scheduler retired its services, and touch and buttons stopped working (the About button stayed selected).
- Fixed offline portability of archived panel-task research figures by keeping their image paths inside the document’s own asset bundle.

- Preserved unrelated edits when contextual screen customization is saved against a newer revision of the same package; native and browser commits now report both the opened base revision and the revision actually read. Firmware sanitizer regression and remote target qualification are pending.
- Fixed gesture screen destinations staying empty when package activation committed selection metadata before the runtime revision was visible; the picker now waits for both revision views, including reselects. Tightened special-press help spacing so its full 360px round layout leaves a visible bottom margin while retaining the 44px Back control.
- Fixed ESP32 navigation buttons losing debounced press edges when regular scheduler polls advanced the gesture clock before the recognizer received those timestamped edges.

### Changed

- Touch long-press now opens the contextual actions for the touched screen item using the configured hold duration; moving to scroll cancels it and the held release does not activate the item.
- Consolidated agent instructions in CLAUDE.md, preserved project-specific recovery/research/design guidance and removed duplicate global monitor/chatroom procedures.
- Component library pass (Goal D): doc/behaviour corrections in alert (close action order), banner, kbd, tooltip clearance, sheet, spacer, status_bar, divider, bar/pie/donut charts, tables, autocomplete (caret hidden when readonly), listbox and pin_input (readonly/disabled block activation). Every kind now has 6 to 8 documentation shots (small, round, portrait, states, panel context): 1,146 screenshots regenerated with the web renderer; fixtures regenerated.

- Accepted Marlin Configuration’s source-bound organizing purpose while preserving historical uncertainty and unverified entity, visual, installed and usage claims; numerical models stay unchanged. Chapter91 preserves90 historical bodies and passes434 Python tests plus42 browser tests/859 assertions.

- Fixed the entity-reference builder test fixture to include optional fluid-scenario input while retaining exclusion and budget assertions.

- Added a data-only research completion-audit update mode that preserves historical HTML chapters; three focused publication tests pass.

- Added source-bound Bambu speed-mode values and Klipper numeric-input bounds, keeping shared-editor field purposes and installed behavior qualified.

- Fixed firmware runtime and package admission to use the generated shared component registry, so authored library components in the internal demo are decoded consistently. The emulator runner now fails background package rejection instead of accepting screenshots of an unnavigable Home screen. Qualification is pending.

- Added a source-bound diagnostic description of Prusa Support’s Belt status destination, preserving firmware differences, measurement limits and unresolved aggregate purpose. Research chapter90 preserves89 historical bodies and passes desktop/mobile qualification.

- Changed the current adaptive-input demos to continuous scrolling lists in chapter 12, including password styles, settings and GPIO routes; physical focus reveals offscreen rows. Added project-wide screen design instructions that prohibit list pagination. Historical chapters remain preserved.

- Added research chapter89 with the Siemens802S/C manual’s Alarms destination and source-bound support/alarms description. Conflicting priority/chronological ordering statements stay explicit; primary classifications and numerical models remain unchanged.

- Added a source-scoped Siemens 808D Tool list description and original manual figure in research chapter 88. Tool-management labels are distinguished from the broader OFFSET area; unresolved purpose, enabled-control state and importance remain explicit.

- Added adaptive-input chapter 11 with isolated text/icon fitting, whole-row pagination, optional licensed French word assistance, direct G-code editing, borderless source-specific configuration controls and a zoomable Prime2660 GPIO picker. Motor coils remain informational; conflicting documentation pin-fixture data is explicitly qualified. Historical chapters and assets are preserved.

- Added adaptive-input chapter 10 with 61,934 licensed English source words, 50,835 rule-generated additional forms and 112,880 total editor entries; includes reproducible generation, word lists, eligible-word groups, provenance and license notices. Historical demos remain unchanged.

- Added two advanced adaptive-input documentation chapters: dictionary-driven text, orthogonal keyboards, icon controls, screen-filling actions, password examples, descriptive configuration editors and a source-based Smoothieboard v2 pin studio.

- Fixed six CNC-fluid task cards claiming no frequency or duration estimates were available. The cards now show their existing 54 conditional analytical estimates, including small nonzero frequencies, while keeping panel attention, prevalence, screen bindings and importance unknown. The document now versions the viewer asset by its content hash so cached scripts cannot hide this correction.

- Added a reproducible research audit separating configuration compatibility from task eligibility for all 600 unresolved score rows: 75 eligible, 150 compatible but excluded, and 375 incompatible. A recurring-attention example explains partial contributions without changing importance scores or numerical models.

- Added an appended adaptive-input design chapter covering fitted button labels, weighted text and full keyboards, compact numeric presets, Wi-Fi styles, G0/G1 movement entry and typed Smoothieboard v2 configuration drafts. Documentation prototype only; no product or machine changes.

- Fixed research status conflating six missing canonical demand owners with missing task estimates: their 54 separate conditional frequency/duration contexts remain available. Added a reconciliation chapter separating alternative waterjet results from the 600 original unresolved screen rows; historical chapters and numerical models are preserved.

- Added physically qualified USB-only ESP32-S3 recovery: independent factory rescue, persistent host hold, verified inactive-slot updates, startup watchdog, rollback and host-heartbeat supervision. Real supervisor loss returns held rescue in 46.20 seconds without physical intervention. The restored, SDK-confirmed local-only application disables machine control; standalone boot and retained user-storage checks pass. Host launch handoff keeps USB control lines stable. Unrestricted firmware and hardware failures remain outside the recovery guarantee.
- Added an explicit, default-off S3 USB-only local-health build for intentionally SD-free development, with persistent machine denial and missing-only immutable configuration. Remote and physical qualification remain pending; full-mode SD checks are retained.
- Fixed native gesture-action serialization required by the integrated S3 build; preserves all descriptor parameters when plugin scenes are validated.

- Restored the round ESP32-S3 internal demo fallback for missing or unreadable SD cards. The existing authored package is embedded with per-file compression and checksum verification; compiled antialiased font sizes preserve text roles without SD font files. Qualification is in progress.
- Added research-only descriptions for all 42 purpose-held screen identities: 103 source-scoped claims, with explicit unknown evidence for Creality Tune. Chapters81–83 preserve classifications and numerical models; independent source/publication reviews and 26 focused/offline tests pass. Desktop/measured390px publication, images, Escape and keyboard scrolling are verified. Corrected source edition/caption precision. Chapter85 corrects our subsequent Haas interpretation: the 2020 manual explicitly names the disputed tabs; their native layout remains unverified.
- Fixed the panel navigation capture client sending unsupported trace commands on trace-disabled firmware; screenshot/input capture and input cleanup remain available, with trace coverage explicitly unverified.
- Changed the research classification of Siemens HMI Embedded 2004 configured channel selection to a narrow operating-channel overview type, with no invented task demand. Added chapter 80 with source evidence, six before/after rows, preserved historical chapters and 402 passing research regressions; desktop/mobile publication and keyboard table scrolling verified.
- Added inert action-type metadata and distinct result labels to the shared special-press help illustration on browser and native runtimes.
- Fixed screen-customization candidate readback ordering so a failed storage check cannot report failure after publishing edited content.
- Fixed configurable entry selection so authored change actions run consistently in the TypeScript and native runtimes, including choosing and reordering entries in the YAML utility screen.
- Added configurable-button gesture contracts and deterministic recognizers, with long/double/triple exclusivity, default bindings, isolated gesture previews, browser/device preference storage and authored YAML gesture actions. Browser controls now consume persisted per-scheme bindings, and authored context/help templates include origin-aware actions and inert animated binding previews. Firmware integration, favorites and persistent screen customization remain in progress; this is not yet a complete end-user feature.

- Added a separately identified hypothetical WAZER recovery-clearance research specification, preserving documentary uncertainty and historical scores while declaring finite owner exclusions and attention-budget assumptions. Separate normalized results, timelines and accounting are qualified by398research regressions and independent score review; illustrated desktop/mobile comparison is available.

- Added an exhaustive census of600unresolved panel-importance rows, retaining exact scope, reason and missing-owner fields while distinguishing repeated coverage gaps from screen importance.

- Fixed the separate panel-demand overview omitting qualified FluidDial estimates:18existing cells now retain their alternative sensitivity scopes, unknown accepted-command counts and unresolved complete importance.

- Added illustrated Prusa alternative-fan task qualification, separating intentionally unallocated analyst parameters from actual screen demand and preserving source applicability limits.

- Improved full-app emulator qualification: capture Wi-Fi focus/navigation through debounced serial button commands and run the existing 16 SDK cases against the same snapshot. Real demo Home/Print/Settings rendering is now available; emulation does not qualify physical hardware.

- Added a source-qualified FluidDial Tools participation review and18 explicitly hypothetical usage cases separating Idle tool-selection attempts from physical exchange, with joint-workload and fixed-host sensitivity views; complete importance remains unresolved.

- Fixed panel research coverage omitting existing Brother partial contributions:69 reference contexts now preserve allocated task episodes, attention minutes and unknown owners without inferring complete scores or physical visits.

- Added illustrated partial attention estimates for four more canonically unscored panel screens, preserving unknown accepted-action counts and complete-score gaps.

- Added a source-fingerprinted supplemental demand overlay for panel research, attaching conditional Siemens estimates to retained screen identities while preserving complete-score gaps and canonical results.

- Added illustrated Siemens optional final-thread infeed research estimates:18 explicitly hypothetical cases across three profiles and two phases, checked against existing action budgets without changing canonical scores or navigation.

- Fixed partial-route research qualification totals to include all six models:24 conserved result records and81 states with unresolved complete scores; model values and HTML remain unchanged.

- Added current-input replay of six partial research models for four canonically unscored screens, with illustrated conditional estimates and a keyboard-scrollable mobile results table. Complete scores remain unresolved.

- Added a reproducible all-screen importance-coverage audit and illustrated gap inventory, distinguishing identities unscored everywhere from unresolved scenario-specific results without changing scores.

- Added a source-bound BTT print-summary reporting-purpose resolution without numerical changes, and explicit data-only research generation that preserves historical HTML.

- Added a documentation-only adaptive input interaction lab with six scenarios, screen/control switching, retained Smoothieware YAML, guided G-code and local review flows.

- Fixed offline research validation for source-declared local primary citations, retaining runtime-asset restrictions and rejecting undeclared, missing, traversal and symlink-escape targets.

- Corrected two source-qualified Siemens tool/spindle forms to manual-operation classification; generic proxy redistribution is explicitly audited, with unmet demand retained as unknown and individual-screen numerical results preserved.

- Added a research-only multifunction screen review:48 individually triaged identities, two complete semantic proposals and explicit separation of organizing purpose, secondary features, whole-screen membership and numerical attention.

- Added a source-bound PanelDue Setup organizing-purpose resolution with explicit secondary functions, conditional persistence and reconstruction limits; numerical outputs remain unchanged.

- Added a source-bound LulzBot Configuration purpose resolution and manual-map comparison to panel research, preserving entity/reconstruction uncertainty and all numerical outputs.

- Fixed research regression fixtures to test the Brother baseline independently of the selected published overlay, while retaining separate enabled-route and numerical-oracle checks.

- Added a source-bound MakerBot General Settings purpose resolution to panel research, preserving reconstruction and physical-behavior limits and all numerical outputs.

- Added a source-bound calibration procedure selection type to panel research, with the QIDI example, explicit unknown demand and a comparison of all50 held classifications.

- Fixed repeated UI renders flooding the storage queue with duplicate icon reads. Outstanding reads are shared by pinned asset identity and complete against the latest requesting frame; queue limits remain bounded.

