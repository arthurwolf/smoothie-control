# Smoothie Control screen coverage

History: see [coverage.archive.md](coverage.archive.md).

This records the authored route and programmatic surface inventories. Each base entry and listed conditional root still needs applicable target and state rows. A pending row records discovered scope only.

## Target evidence matrix

| Target family | Geometry to seed | Route for initial proof |
| --- | --- | --- |
| Round ESP32-S3 profiles | 360×360, exact chord by default; validate each profile and allowed input mode | Browser preview, then S3 framebuffer/emulator |
| ESP32-S3 long bar | 172×640 and supported 640×172 orientation | Browser preview, then firmware framebuffer |
| ESP32-S3 rectangular panels | 600×450 Waveshare and 800×480 CrowPanel | Browser preview or arbitrary-size native headless render, then firmware framebuffer |
| Raspberry Pi | 800×480 guest default and 1024×600 documented guest size. Add configured touch and HDMI modes plus breakpoint neighbors | Linux native headless and Pi guest |
| Browser and Linux desktop | Mobile-width host, supported presets, desktop and expanded sizes | Headless browser and desktop host |

For each applicable combination, record readiness, font/asset provenance, theme, fixture, input method, scene state, image hash and visual outcome. Include all effective breakpoint neighbors and default/focus/scrolled/empty/error states where relevant. Capture aliases with their argument values. Use the programmatic inventory for host surfaces and dialogs. It remains open until all applicable state rows have evidence.

For R40 decisions, include V08 typed home pending/idle/refused/other/reduced-motion states and the smallest affected authored roots; V13 prior-session unknown plus read-only status and no-clear paths; and V14 embedded temporary dock width, focus/hover expansion and restoration when applicable. Use [operator recording guidance](../../operator-recording-guidance.md) and [screen design rules](../../screen-design-rules.md) as authoritative requirements. Scope evidence to actual target and state, not an assumption that one plotter screen qualifies every interface. Capture real review before/after, preserve failures, and keep proposal evidence, actual navigation, and live machine acceptance separate counts.

The nine manifest entries reconcile to three software hosts, one firmware emulator profile and five physical panel profiles. The effective device profiles in `firmware/components/sc_platform/board/profiles.cpp` specify these qualification boundaries.

| Firmware profile | Effective geometry | Input and qualification boundary |
| --- | --- | --- |
| Original Waveshare 1.85 | 360×360 round | Touch and two-button scheme. The documented physical USB recovery qualification covers its installed image and recovery workflow |
| Waveshare 1.85B | Incomplete profile | Manifest retained. The firmware rejects this board as incomplete. Exclude from operational replay until a complete profile exists |
| Elecrow CrowPanel Advance 5.0 | 800×480 rectangle | Touch. One board key does not supply a full navigation scheme |
| Waveshare 3.49 long bar | 172×640 rectangle | Touch and two-button scheme. The short-rectangle emulator supplies a separate 640×172 landscape check |
| Waveshare 2.41 AMOLED | 600×450 rectangle | Touch. One board key does not supply a full navigation scheme |
| ESP32-S3 QEMU | 360×360 round or 640×172 rectangle with short-rectangle build option | Debug-injected pointer and input events, two-button default. No physical input device or panel |

Browser and Electron list pointer, touch, keyboard and gamepad. Native Pi lists touch, evdev buttons and encoder. The Pi manifest marks planned distribution and capabilities. The existing software renderer and isolated guest are in scope as implemented entry points with separate runtime evidence. External controls on a physical S3 panel apply when an installed configuration and pin validation enable them. ESP32-C6 is unsupported and excluded.

## Theme and input applicability

| Axis | Supported choices | Coverage boundary |
| --- | --- | --- |
| Bundled appearance | Light, Material Dark, Cyberpunk Dark and Blueprint Dark from `themes/*.yaml` | Most route captures use the default Material Dark theme. The desktop Appearance capture shows the four choices. The [round printer demo](demo/home.md#browser-theme-comparison) verifies all four on one browser scene. The [600×450 native demo](demo/home.md#native-theme-comparison-at-600450) verifies all four on one software-rendered rectangular scene. The [native Pi settings](host/pi-settings-software.md#cyberpunk-dark-and-wi-fi-scroll-at-800480) cover all four themes for the initial Wi-Fi, Ethernet and Login views at 800×480. Other targets and states remain open |
| Browser and desktop input | Pointer, touch and keyboard. Simulated schemes are Encoder, Cross, 2 buttons and Off, as listed in `web/src/components/ControlsCard.vue` | [Browser and Electron control checks](host/simulated-controls.md) cover simulated schemes and focus-owned gamepad input with injected readings. Real panel input availability follows its hardware profile |
| Panel input and decorations | Profile-supported touch and physical controls. Apply optional controls only when the profile permits them | Screen geometry qualifies layout, and a separately replayed event qualifies input behavior. Supported key hints, focus rings and touch scroll still need evidence on the corresponding target and state |
| Shared input states | Empty, populated, masked, focused, validation error and cancelled draft, where the field supports them | [Entry keyboard](host/entry-keyboard-long-bar.md) and [field painting](host/native-input-padding.md) cover selected native and browser cases. Remaining state and theme combinations are open |

All bundled themes share the same top-level text metrics, spacing, sizing, radii, border and state tokens. Blueprint Dark overrides the text role of 16 component parts. The authored route scan found one of those component types, Z control, in the Motion route of all eleven bundled interfaces. Across those eleven routes at 172×640 and 600×450, 88 Chromium captures produced identical node rectangles and text in all four themes, with no clipped initial action captions. Component fixtures, paint contrast and other state-specific evidence remain separate.

The [constrained contrast replay](shared/gesture-help.md#press-indicator-contrast) reconciled 30,588 connected-idle frames to current authored source digests, including the shared Gesture Help repair. It found zero remaining contrast candidates in enabled text with an opaque backdrop that the replay could resolve. Chromium pixel sampling separately verified the repaired key caption at three opacity levels in all four themes on round and narrow portrait displays.

## Authored routes

The [rectangular painted-caption review](inventory/geometry-boundaries.md#compact-caption-and-focus-checks) reconciled all 7,647 idle Chromium cases to their current sources. The three rectangular presets each covered 2,549 route and argument cases with zero clipped or shortened action captions. The same comparison passed 5,098 initial Chromium cases across 360×360 round and 256×144 with no clipped captions after refreshing 1,480 changed cases.

### Research-led inventory reconciliation (2026-12-02)

The first research-led catalogue enumeration via `docs/research/kilo-screen-review/inventory.py` found 2,057 authored route files: 1,999 across eleven interface packages, 37 printer demo routes, 20 shared library routes and one plug-in demo. The 2,056-route historical checkpoint below predates the [printer demo Absolute move page](inventory/demo.md), which has since had an initial and editor-open render pass and simulated entry, editing, cancellation, map and return checks at all 20 exact presets. Target manifest validation returned nine entries.

Expanding declared route parameters produces 2,478 route/argument cases per preset across 20 viewport entries, or 49,560 authored case/preset pairs before geometry and host applicability checks. These are discovery counts. They omit conditional-root, machine-state, input, and host-surface coverage. Eight manual example roots and twelve auxiliary component, wrapping and change-trigger roots were also found outside the catalogue. Separate shipped examples from fixture-only scenes using their real entry points and record the disposition of both sets.

The [research-led pilot](research-led-pilot.md) structurally verified 34 alarm roots and 34 job review roots across eleven bundled packages. Matching-engine software replay passed 220 alarm cases and 220 job review cases at the twenty catalogue presets. Twelve Chromium alarm captures cover four synthetic states at three geometries. Remaining host, theme, input and route acceptance are tracked separately.

A subsequent census found 2,090 authored routes and 2,533 route/argument cases, or 50,660 raw case/preset pairs at twenty presets. The 33 newly discovered package routes are `absolute-move.yaml`, `jog-b.yaml` and `jog-c.yaml` in each of the eleven bundled packages. Jog B and C resolve to the shared jog route with the named axis argument. All 33 are in scope. Review the absolute-move workflow and the present, unavailable, and configured-unit states for both new axes before marking any new row verified. The demo Absolute move is a separate route. Each package index and the demo index now lists the added routes as open. All 2,090 current route documents fit the 262,144-byte input limit. Universal Large’s output setpoint is the largest at 260,638 bytes. The current bundled WebAssembly decoder accepted all 2,090 route documents and their 5,374 declared variants under the default limits and component registry, with zero decoding failures. This establishes authoring format and limits coverage. Effective variant selection, renders and interactions remain separate checks. A static traversal checked 24,968 literal navigation occurrences across the same route set, including adaptive roots and route aliases. Every target resolved to an existing package or shared file. A parameter audit found 3,669 parameterized occurrences. Literal arguments matched their declared values in 2,871 occurrences, 1,002 occurrences contain at least one evaluated argument, and no required argument was missing. Occurrences can count in both groups. The check leaves edge activation, evaluated argument values, return and recovery to the workflow review. Starting each package traversal at its manifest entry, 1,413 authored routes are reachable by literal links. Of the 657 package routes outside that authored graph, 577 are explicit aliases and 80 are standalone routes. The separate shared library contributes 20 sources. The 2,090 source documents fall into 1,195 source-and-theme groups when the package-specific top-level screen ID is removed. Of these groups 357 repeat. This reduces candidate visual comparisons after matching assets, effective roots, inputs and fixture state. Package-specific edge and return checks still apply. Keep aliases in browser graph, favorites and direct-entry coverage. The standalone set includes the alarm, connection and job readiness review pages, plus process-specific, media and operation pages. Record their direct-entry and availability behavior individually before closing coverage. The [guide link follow-up](shared-causes.md#guidance-links-with-unclear-destinations) documents a first direct-entry batch covering all eleven packages and three geometries.

A new remote screen-compiler snapshot built 10,450 packs across 2,090 authored sources. Each of the adaptive, round 360, rectangle 800×480, rectangle 172×640 and rectangle 600×450 pack targets compiled 2,090 unique sources with matching output lengths and zero failures. All five compiler CLI tests passed in ni-build receipt `12c256d6b20746b1877e39f07af6bb24`. This qualifies packing for the dispatcher snapshot. Later source changes require their own freshness and consumer checks.

The current 2,091-route inventory passed the same five compiler tests and all 10,455 packs with verified lengths in ni-build receipt `9d0edfde67a6497c8b3293d5715e949a`. Eleven parametric Jog source files changed after that snapshot. All 55 replacement packs passed with the same compiler in receipt `c9b8d51e23a24b9d95ba6b66f30d3aac`. Both dispatches verified cleanup.

The later full compiler receipt `ec63678f5b7548e88634f973223db5e7` passed five CLI tests and all 10,455 packs across five targets with verified lengths and dispatcher cleanup. Source readback matched 2,079 of the 2,091 current documents. The twelve Absolute move documents changed after dispatch. The first targeted build rejected a changing input snapshot before execution. The fixed-source retry passed all 60 replacement packs and five CLI tests in receipt `162204f17f6b4dfb9c9b260d101d7e92`. One demo axis source changed after the full dispatch. The first dispatcher reuse attempt failed because the snapshot did not preserve the returned compiler’s executable bit. The retry copied the verified compiler into the job’s writable directory, restored its executable bit and passed all five demo axis packs in receipt `24d53c0acf9744f1b90ccddcd66f9c33`. The three source manifests reconcile to all 2,091 current documents and all five target outputs per source. Dispatcher cleanup was verified for each passing job.

The subsequent [full authored geometry baseline](inventory/geometry-boundaries.md#full-authored-engine-geometry-baseline) produced 50,660 initial matching-engine frames at the twenty exact presets, with zero structural failures or engine diagnostics. Each route or alias was loaded with its declared parameters. This covers the synthetic idle fixture and leaves visual, conditional and workflow dispositions open.

The [round browser source reconciliation](inventory/geometry-boundaries.md#round-browser-source-reconciliation) flagged two Absolute move captures that required a regenerated engine. Both routes now render. The [Absolute move footer review](inventory/geometry-boundaries.md#absolute-move-footer) verifies the matching engine and updated label in 55 initial Chromium cases across all 11 packages and five geometries.

The current route count remains 2,090. The printer demo now declares a menu and history return path for its Absolute move and three axis-move argument cases. Eight cases replace four, raising the expanded inventory to 2,537 cases per preset and 50,740 case/preset pairs. The earlier geometry baseline retains its original 50,660 count. The current [compact focus audit](inventory/geometry-boundaries.md#compact-caption-and-focus-checks) includes the four additional cases.

The next inventory contains 2,548 cases per preset and 50,960 case/preset pairs. In each of the eleven packages, Job Review now has distinct File list and New list return arguments. Twenty-two cases replace eleven. This accounts for the complete difference from the compact focus inventory.

The subsequent census has 2,091 authored routes and 2,549 cases per preset, or 50,980 case/preset pairs. The sole addition is [shared Display settings](inventory/shared.md), with four alternate roots and links from all eleven package Settings menus. No earlier case was removed. A fresh source-to-ledger comparison found 2,091 distinct inventoried paths, each with exactly one authored-route row and with zero stale or missing paths. That check covers catalogue membership. Its brightness rejection fixture reproduced a submitted draft masking the authoritative setting. The shared editor lets the optimistic value and host reply drive the display after submission. The [Display replay](inventory/shared.md#shared-display-settings) passed all 220 authored settings journeys, including refusal and return.

The [refreshed full authored geometry baseline](inventory/geometry-boundaries.md#full-authored-engine-geometry-baseline) verified all 50,980 frames from those current cases. Readback matched all 2,091 YAML sources and the bundled engine, with zero structural failures and zero engine diagnostics. Individual visual dispositions and workflow evidence remain separate.

An authored-name scan covered 7,508 roots across the 2,090 documents, including 5,418 alternate roots. All 40,798 buttons, 666 number inputs, 133 text inputs, 68 lists and one toggle outside statically hidden nodes had an authored accessibility label, text or text binding. Effective name quality, visually clipped text and dynamic empty names still need runtime checks.

The current geometry and priority census classifies 5,422 declarations in the 2,091 routes as 889 permanently disabled, 4,511 possible winners at a named display preset, and 22 possible only between named presets. The 4,511 include 2,728 whose selection is certain under the census without resolving a state expression. The 22 off-preset roots are all covered by the [short rectangular panel replay](inventory/geometry-boundaries.md#short-rectangular-panels-between-catalogue-presets). Dynamic predicate reachability and per-state visual dispositions remain open. The later Controller setup fallback adds one capability-only declaration, bringing the totals to 5,423 alternates and 4,512 possible winners at named presets. The route and route-argument totals are unchanged. A new source-to-ledger comparison confirmed exactly one row for each of the 2,091 paths, including routes recorded as relative links. The generated family inventory then checked the declared alternate counts on 1,449 non-alias rows and refreshed 234 summaries from the current source, including 231 whose counts had drifted. A selector shown as `when=expression` has its exact predicate in the linked YAML. The [inline-dialog census](inventory/inline-dialogs.md) reconciles 45 current Read alarms declarations with their existing workflow and host evidence.


### Authored route reference census

The short-round refresh reconciled 2,091 source files, 2,574 argument cases and 51,480 raw pairs across twenty presets. Of 6,503 adaptive declarations, 1,079 are literal-false, 5,274 can win at a named preset and 150 can win at 240×240 round. The [short-round review](host/round-header-fit.md) links evidence from 110 updated route rows.

The eleven bundled interface packages, demo and Plugin Hello contain 2,070 package-local screen documents. Across default roots, authored alternates, lifecycle actions and aliases, they declare 25,951 navigation references. All 25,614 package-local references resolved. The other 337 resolved to eight screens in the `shared/` library mounted by the host. The resolved reference census has SHA-256 `6906a6b19709fd58249daff6a223c47aafc8ea4a67f29457d47d9161c07279e3`.

Following references from manifest entry reached 1,424 local screens. Adding all 21 shared-library documents resolved every outgoing shared reference reached by that walk and did not add any local destinations. The other 646 local screens consist of 577 parameter aliases and 69 ordinary screens across nine route names. The ordinary screens are Alarm review and Before start in eleven packages each, Choose operation in eight, Media and four run-centre variants in seven each, and Run printer in four.

The browser and desktop destination picker admits decoded package files through the interface graph, including files with no incoming authored link from Home. Favorites and special presses can store those paths. The shared runtime opens a saved path and follows a compatibility alias with its fixed arguments. Retain the paths as entry points and verify activation in the saved-shortcut and preview workflows. The census includes declarations from all variants. Availability and return through a particular control still need interaction evidence.

The Favorites pilot used eight otherwise unlinked Universal destinations at 256×144, 360×360 round and 800×480. Opening the saved destination worked. All 24 returns instead failed at the root because opening the destination replaced the originating Home after dismissing Favorites. The shared runtime now pushes a screen selected in Favorites so Back can restore the original screen and focus. The rebuilt engine passed 676 native component fixtures, 55 runtime transactions, 1,596 WebAssembly tests and the cross-language trace (ni-build receipt `c9e20f648c5548f8b14961b606dea9da`). All 24 pilot journeys then restored the original screen and exact focus. The receipt-verified engine then passed all 1,938 journeys covering 577 aliases and 69 ordinary destinations at 256×144, 360×360 round and 800×480. Each shortcut followed the declared route and alias arguments, reached the expected screen, and restored the original Home instance and exact focus on Back. No journey issued a machine or plugin request or an engine diagnostic. The replay used the real Favorites list and simulated list selection and Back. Result SHA-256 `abd02a967c099fc33e741095f6666a9fa4733e49d2e6ed12986310c0e2b9cb5f`. The current checkout has since been rebuilt with the subsequent Cancel and focus contrast changes. The older production Chromium bundle independently reproduced loss of focus context in all three presets after adding a saved favorite in Setup. The rebuilt host (ni-build receipt `9753b02b96304c3a92f4bb5f649b560b`) passed all three. Selecting the About shortcut and pressing Escape restored the original printer demo Home with Prepare focused. In the Linux desktop host, the actual Universal About Back button restored the same Home instance and focus at the same three presets. A separate round desktop case also returned with Escape. Eight synthetic deep-history journeys used the real Favorites list and a scrollable editor body at 256×144, 360×360 round, 172×640 and 800×480 with cross-button and encoder schemes. Back from the shortcut restored the original editor, offscreen field’s revealed geometry, exact focus and dirty text. A second Back canceled the draft, and a third returned to the prior entry.

### Navigation label collisions

A source scan checked 20,735 literal push and replacement controls in 6,624 eligible roots across all 2,091 documents. It grouped repeated visible labels with different destination, arguments or navigation mode inside the same root. All 45 candidates were the Numeric setpoint controls in Heater presets, across the eleven interface families. The 45 pairs each require the same heater parameter to equal hotend and bed respectively. Only one can be available in a single screen instance, and both lead to the same setpoint editor with that heater selected. Keep the existing caption. The scan omits dynamic text and permanently hidden or disabled controls. It establishes absence of a simultaneous collision in the literal candidate set.

### Authored Back navigation

See the [authored Back navigation evidence](coverage.archive.md#authored-back-navigation) for active-root, round and focus restoration results. The override caller extension is tracked below.

### Authored state fixtures

See the [state fixture methods, measured coverage and gaps](coverage.archive.md#authored-state-fixtures). Route evidence remains subject to each host, controller state and active variant.

## Recorded coverage by shipped target

| Target | Verified software evidence | Open or unavailable evidence |
| --- | --- | --- |
| Original Waveshare round panel, 360×360 | [Full embedded demo boot and navigation](demo/round-emulated-navigation.md), plus round browser replays of the shipped interfaces | Physical touch, buttons, panel painting and production SD behavior require target evidence. Browser round previews cover the common geometry. |
| Waveshare 1.85B round profile | Shared 360×360 browser scene coverage | Firmware profile is incomplete and the validator rejects it with `board_profile_incomplete`. Board-specific display and input qualification require confirmed wiring and reset evidence. |
| Waveshare 3.49-inch long bar, 172×640 and 640×172 | [Portrait keyboard and entry states](host/entry-keyboard-long-bar.md), [short landscape focus and breakpoint neighbors](inventory/geometry-boundaries.md#applied-shared-spacing) | Full firmware landscape Home and Settings were captured. Return Home passed in the native renderer and remains open in the firmware emulator. Portrait panel input and real rotation need board evidence. |
| Waveshare 2.41-inch AMOLED, 600×450 | [Native field and masking coverage](host/native-input-padding.md) and [initial mode and utility views](inventory/geometry-boundaries.md#exact-size-initial-frames) | Native software evidence covers shared layout. AMOLED drawing, touch, and remaining routes and states lack board evidence. |
| Elecrow CrowPanel Advance 5-inch, 800×480 | [Exact-size native views](inventory/geometry-boundaries.md#exact-size-initial-frames) and 800×480 browser preset | Touch, parallel scan-out and remaining routes and states lack board evidence. |
| QEMU virtual ESP32-S3, round and short rectangular fixtures | [Round application framebuffer and two-button navigation](demo/round-emulated-navigation.md) | The short rectangular fixture rendered Printer status at 640×172 (PNG SHA-256 `9ec8330fd2d38dbfec2faaa0291c20ed00498bb5b00ab3f9025ea4089bb54f4d`, remote receipt `508629d3158f463a9fb7098d4c205fe6`). The scenario log rejected the signed bitmap height before navigation despite a successful dispatcher exit. Physical touch is unavailable in QEMU. |
| Raspberry Pi, 800×480 and 1024×600 | [Native settings, theme and wheel replays](host/pi-settings-software.md) and packaged guest keyboard navigation between Printer status and Print from media at 1024×600 | Packaged guest did not reach interactive Settings. The recorded attempts stalled during guest boot, including device startup and NetworkManager. Physical display, touch and live network checks remain separate. |
| Browser | [Initial corpus reconciliation](#authored-route-review-checkpoint), [simulated input](host/simulated-controls.md) and [host preview controls](host/web-preview-toolbar.md) | Remaining theme, viewport and interaction-state combinations need targeted review. |
| Electron desktop | [Desktop dialogs, native menus, compact job states, interface import and reload, and graph recovery](host/desktop-windows.md) | Desktop runtime coverage is limited to the recorded routes, windows and states. The shared browser corpus supplies engine-layout coverage for its listed previews. |

### Physical input on long reading screens

The [reading-region review](shared/about-provenance.md) reconciles thirteen source documents and 65 compiled packs. The source-matched engine passed 1,120 simulated reading cases across twenty display presets and encoder, directional buttons, two-button and touch input. A separate 80-case replay entered Item help through the shipped gesture route and restored its caller and focus. These results establish engine traversal, scroll extent and text exposure with synthetic measurement. Chromium painted the focus outline at 256×144 in all four themes using injected focus. The native renderer painted the outline following Arrow Down at 256×144 and 640×172 in all four themes. Both checks used the current shared engine. The native renderer also painted the focus ring on the 360×360 round CNC About fixture in all four themes after Arrow Down input. Physical input verification remains open.

### Firmware web console

The [firmware web console inventory](inventory/programmatic.md#firmware-web-console) tracks five embedded tabs and two page-owned dialogs as host surfaces outside the authored route matrix. The [console review](host/firmware-web-console.md#create-file-and-folder) records the current Files tab result. Chromium verified create and rename at 320 and 390 CSS pixels with touch and at 1280 CSS pixels with keyboard, including simulated lookup refusal and deliberate retry. Earlier copy, nested layout and focus-return checks retain their own source fingerprints. The exact transfer outcome revision is embedded in the verified machine-disabled Waveshare 3.49-inch and Elecrow 5-inch builds. Each passed all 24 emulated firmware tests. Physical storage verification remains open.

## Profile qualification boundaries

- Both Waveshare 1.85-inch profile records use the nominal round geometry. The 1.85B configuration deliberately lacks a qualified wiring profile. Keep its supported common-engine geometry separate from incomplete deployment and physical checks.
- The virtual ESP32-S3 target supports the round fixture and a configuration for the 640×172 rectangular fixture. A landscape fixture does not prove rotation on the physical long-bar panel.
- The original round board and long bar define touch and the two-button scheme in `firmware/components/sc_platform/board/profiles.cpp`. The CrowPanel and 2.41-inch profiles define touch with controls disabled. The square 480×480 is a browser preset in this review. The firmware profile with that geometry is the excluded ESP32-C6.
- Browser host width and panel viewport size are independent axes. The preset seed below follows `web/src/display_presets.ts`.
- Use profile controls, legal configuration overrides and browser-simulated controls as different evidence. Do not assume a physical profile exposes every simulated input scheme.
- Raspberry Pi is marked planned in `targets/pi.yaml`; the existing Linux and guest routes are the proof paths for implemented behavior. Keep packaging and physical-display claims separate.

Target manifest validation returned nine entries with no errors using `python3 tools/targets/targets.py`.

[Authored viewport boundaries](inventory/geometry-boundaries.md) list the exact neighboring pixel sizes for variant checks.
[Physical panel observations](host/physical-panel-checkpoint.md) record the read-only probes before the software-first capture decision. [Current embedded round firmware evidence](demo/round-emulated-navigation.md) is independently qualified.

[Inline dialog actions](inventory/inline-dialogs.md) retain their source route. All parameterized alias rows include their authored arguments and have a corresponding destination file.

## Browser and desktop preset seed

See the [retained browser and desktop preset seed](coverage.archive.md#browser-and-desktop-preset-seed).

## Authored route review checkpoint

After the compact round Drawing setup repair, all 2,576 named browser cases still resolve to 2,091 distinct YAML sources. The catalogue audit matched every authored and resolved digest, including 577 alias cases, and checked that every inventory reference points to its source row. The file census covers the eleven interface packages, both demos and both shared libraries, excluding package, interface and theme descriptors. These counts establish source coverage for the catalogue presets. State and interaction evidence is tracked in the workflow ledgers.

After the shared utility and Universal Small guide refresh, all 2,091 source digests match the 2,576 catalogue cases. The 1,509 adaptive sources declare 9,314 alternate layouts. Of these, 5,307 are unconditional, 2,928 conditional and 1,079 literal-false. Shape filters are unrestricted on 5,341 declarations, rectangular on 999 and round on 2,974. See [named capture recovery](inventory/catalogue-capture-recovery.md) and [inspection evidence](inventory/machine-inspection-guides.md).

A current authored-source digest check of the 2,576 browser catalogue rows found 229 rows referring to 65 changed source files: 64 demo rows and 15 in each of the eleven bundled interface families. The stale rows include 66 Jog axis keys that the current parameter census replaces, 88 Move axis rows, 13 Motion rows and 62 other demo rows; changed route names overlap between packages. Their stored captures require source and visual reconciliation before reuse; this check does not assess resolved dependencies or image digests. Earlier statements below about fully matching source fingerprints describe historical checkpoints.

After that catalogue refresh, a current authored-source digest audit found 156 stale case rows across 52 files: 57 demo rows and nine rows in each of the eleven interface families. The audit does not check alias targets, theme or image digests, and these rows need source and visual reconciliation before reuse.

The latest source-key comparison now matches 2,650 catalogue keys to the current authored parameter inventory with zero missing or extra keys. The final twelve printer-demo axis-entry keys replaced six old keys after 24 source-, theme- and image-verified browser captures at 256×144 and 360 px round. Representative X step and exact frames were inspected. This is initial-frame and membership evidence only; it does not close adaptive-state, interaction or physical acceptance gaps. Earlier counts below are historical checkpoints.

The browser catalogue now contains 2,644 case keys after 270 current-renderer captures verified the 135 changed Jog and printer-demo cases at 256×144 and 360 px round. Each new record matched its current authored digest, assigned theme and image digest. A follow-up inventory found a concurrent change to printer-demo `demo-move-axis.yaml`: twelve current argument keys replace six catalogue keys, giving 2,650 current keys and six net additions. Those twelve still need capture and reconciliation. The original 229 stale-row count also predates this update and must be recalculated. Images and catalogue membership do not prove state, interaction or physical acceptance.

A later independent enumeration using `docs/research/kilo-screen-review/inventory.py --count` produced 52,880 case/preset pairs across 20 named display presets (2,644 expanded cases per preset). This script expands declared parameter values and counts three review requests per pair; those 158,640 requests are workload estimates, not completed reviews. A key-by-key comparison found 135 current-only and 67 catalogue-only keys, a net increase of 68. Across each of the eleven interface families, six old Jog axis keys without an entry argument are replaced by twelve explicit steps/exact keys (132 current, 66 old). In the printer demo, two File details return-path cases replace one default-argument case and Print confirmation adds a details-origin case (three current, one old). The current browser catalogue has not yet been updated or visually qualified for these keys, so neither count establishes complete coverage. The comparison parsed route parameter and alias declarations independently and was cross-checked against the full inventory enumerator for the demo and CNC family.

The current catalogue and route indexes reconcile to 2,091 distinct YAML sources. Each source appears once in an inventory row, with zero missing, stale or duplicate entries. The historical table below counts the 2,056 routes with a note before 35 sources were added. A note records an observation or a specific gap. Individual variant, theme, interaction and target dispositions remain tracked in the linked review evidence.

The catalogue points to one matching inventory row for each of the 2,091 source documents. The audit verified all 22 referenced inventory files with no missing, duplicate or stale pointers. The current row labels include 1,223 Partial review, 674 initial-image or initial-browser, 34 partial native, browser or alias, and 107 Route review. The remaining 53 have narrative or specifically named replay, review or comparison evidence. The labels describe the linked evidence. Verify applicable variants, states and host interactions before recording a final disposition.

After the Pi Mounted media feedback change, the catalogue again matches every authored and resolved digest. A fresh file enumeration found zero missing or extra YAML screens, and all 2,091 source pointers across 22 inventory files matched their rows. The 1,257 rows labelled partial account for 1,620 catalogue cases in 151 resolved route groups. Move axis is the largest group, with 83 partial rows across its detail screens and aliases. The [Move axis return audit](inventory/motion-workflow.md#move-axis-return-evidence-audit) verifies which current cases can reuse the retained navigation evidence.

| Source group | Authored routes | Routes with notes |
| --- | ---: | ---: |
| CNC | 181 | 181 |
| Printer demo | 36 | 36 |
| Laser | 181 | 181 |
| Lathe | 181 | 181 |
| Marlin | 184 | 184 |
| Plotter | 181 | 181 |
| Printer | 181 | 181 |
| Prusa | 183 | 183 |
| Shared | 20 | 20 |
| Smoothieware GLCD | 184 | 184 |
| Universal | 181 | 181 |
| Universal Large | 181 | 181 |
| Universal Small | 181 | 181 |
| Plugin hello fixture | 1 | 1 |
| **Total** | **2,056** | **2,056** |

The initial browser capture corpus has 6,657 rows across eleven families. Authored aliases retain their original bound argument. A single review note may cover several reproduced geometries or may record only one initial frame. Treat a missing note as an outstanding review even when the image is available.

For the six supplementary browser families, the [initial-capture reconciliation](inventory/six-families-browser.md#initial-capture-reconciliation) tabulates capture hashes linked in individual route notes by geometry.

The retained Printer, Universal, Laser and Lathe archives each contain 201 captures per preset, including canonical shared routes and authored aliases. The table counts retained JPEG SHA-256 values already stated in the corresponding route note, requiring a family label for shared notes. The Laser and Lathe counts use the archive with unsettled rows replaced by their targeted replay. The outstanding column is a reconciliation queue and can include previously inspected frames with indirect references.

| Family | Compact hash links | Round hash links | Desktop hash links | Outstanding links |
| --- | ---: | ---: | ---: | ---: |
| Printer | 201 | 201 | 201 | 0 |
| Universal | 201 | 201 | 201 | 0 |
| Laser | 201 | 201 | 201 | 0 |
| Lathe | 201 | 201 | 201 | 0 |
| **Total** | **804** | **804** | **804** | **0** |

All 2,412 retained capture references for these four families now resolve to reviewed route notes. This closes the historical archive queue for these presets. The target and state matrix above still tracks additional runtime and interaction evidence.

The [CNC capture reconciliation](cnc/browser-capture-matrix.md#initial-capture-reconciliation) verifies all 603 retained hashes and records review evidence for each exact initial frame, including six documented browser support boundaries.

| Initial browser evidence group | Capture references reconciled | Outstanding initial references |
| --- | ---: | ---: |
| CNC | 603 | 0 |
| Printer, Universal, Laser and Lathe | 2,412 | 0 |
| Marlin, Plotter, Prusa, Smoothieware GLCD, Universal Large and Universal Small | 3,642 | 0 |
| **Total** | **6,657** | **0** |

These counts include exact-image reuse and documented support boundaries. The target matrix and programmatic inventory track the remaining states.

The 640×172 firmware attempt stopped during dependency preparation. The downloader timed out negotiating TLS for the pinned Python toolchain archive (remote receipt `b00a20b4913948f9b48aa991e34f2c07`). No firmware or framebuffer was returned. Retry through the documented pinned dependency route, and use geometry-appropriate navigation for the rectangular fixture.

The short-landscape firmware retry booted the full app and returned a 640×172 Home framebuffer (remote receipt `508629d3158f463a9fb7098d4c205fe6`, PNG SHA-256 `9ec8330fd2d38dbfec2faaa0291c20ed00498bb5b00ab3f9025ea4089bb54f4d`). The capture shows the Printer status title, four readable actions in two rows, and Local demo beneath them. The Settings route remained untested in that attempt: the scenario incorrectly rejected the negative height used by top-down BMPs. The scenario now validates the absolute height. The corrected navigation replay is submitted and has a live monitor. This evidence qualifies only the initial virtual Home frame.


### Browser capture source drift

See the [retained browser source-drift checkpoint](coverage.archive.md#browser-capture-source-drift).

### Current evidence labels by source group

The inventory label describes the evidence linked from the row. Route reviews, targeted replays and narrative records still need a state and host applicability check before closure.

| Source group | Partial | Initial | Route review, replay or narrative | Total |
| --- | ---: | ---: | ---: | ---: |
| 3d-printer | 34 | 0 | 3 | 37 |
| cnc | 0 | 180 | 4 | 184 |
| laser | 78 | 65 | 41 | 184 |
| lathe | 77 | 69 | 38 | 184 |
| marlin | 128 | 52 | 7 | 187 |
| plotter | 123 | 54 | 7 | 184 |
| plugin-hello | 0 | 0 | 1 | 1 |
| printer | 112 | 66 | 6 | 184 |
| prusa | 118 | 61 | 7 | 186 |
| shared | 0 | 16 | 5 | 21 |
| smoothie-glcd | 127 | 54 | 6 | 187 |
| universal | 144 | 32 | 8 | 184 |
| universal-large | 161 | 13 | 10 | 184 |
| universal-small | 161 | 12 | 11 | 184 |
| **Total** | **1,263** | **674** | **154** | **2,091** |

Universal Large and Universal Small each have 184 authored sources. Fifty-two pairs share the exact alias document after normalizing the package-specific top-level ID. They alias twelve destinations. The other 132 pairs differ in source and need separate review. Keep the 52 alias definitions for their matching targets and arguments, with destination behavior reviewed independently in both packages. The current source hashes for both the alias and the loaded destination matched all 1,248 constrained connected-idle contrast frames across the two packages. That replay found zero contrast candidates in its scope. All 104 alias routes also passed 520 simulated entry and panel Back journeys at five geometries (256×144, 360×360 round, 800×480, 172×640 and 640×172). Each returned to the exact caller frame and focus, with source-digest matches for all consumed documents and no machine or plugin request. The caller was a synthetic history entry. A current scan found zero literal navigation targets into these aliases from within either package. Each package instead has 34 distinct caller and destination pairs across 29 documents that link directly to the twelve canonical destinations. Keep direct-entry evidence for the aliases. A current shared-engine replay loaded the authored caller routes for 114 route and argument combinations across both packages and three presets. It activated 180 eligible push controls covering seven canonical destinations, with no failures. Back restored the caller instance and activating control's focus. With a synthetic connected-idle controller snapshot, the same replay passed 342 authored push-and-Back journeys, 171 in each package. Each package reached all twelve canonical destinations, including heater presets, jog, axis move, axis observation and output setpoint. Back restored the caller and activating control's focus. Navigation emitted no machine or plugin requests. A second connected-idle replay passed another 342 journeys on the 640×172 long bar, its 172×640 portrait orientation, and the 600×450 compact AMOLED preset. Each package and preset covered 57 activating controls and all twelve destinations, with exact caller and focus restoration. Current-source reconciliation matched 520 Chromium initial caption captures for the twelve destinations and their arguments across both packages. At 640×172, 172×640 and 600×450, 312 captures showed no initially visible action-caption clipping or shortening and 50 caption wraps in portrait. Another 208 captures at 256×144 and 360×360 round showed no initially visible action-caption clipping. These are first-view caption checks in the idle fixture. A fresh shared-engine directional focus replay also passed 5,824 input frames for all 104 destination and argument cases across seven presets, with no focus visibility findings or diagnostics. All consumed source hashes matched. A separate sequential replay passed 1,248 focus paths across both long-bar orientations, compact AMOLED and the Raspberry Pi touch preset with two-button, encoder and cross controls. It checked focused-control visibility and visitation of all initially visible enabled buttons. The replay emitted no machine requests and all consumed source digests matched. A fresh simulated controller-state replay passed 2,496 frames across all 104 destination and argument cases, six states and four display presets. Current source digests matched, state updates emitted no machine requests, and the control check found no enabled visible buttons that performed only unavailable machine operations in the disconnected, connecting or error fixtures. Twelve simulated hotend setpoint journeys across both packages and six presets committed a 185 °C editor value, cancelled a replacement draft, disabled Apply on disconnect, restored Apply and the committed editor value on reconnect, and returned to caller focus. The journey used a synthetic caller and did not invoke Apply. An additional 48 journeys covered bed, fan, RPM spindle and normalized spindle across both packages and six presets. They repeated draft cancellation and disconnect/reconnect, then verified that Apply emitted exactly one in-memory intent with the expected mapped identifier, unit and editor value before returning to caller focus. The fixture has no machine transport. A follow-up in-memory replay reproduced a pending feedback gap in all twelve hotend cases across both packages and six presets. Apply stayed enabled and a second activation emitted a second request before the first resolved. An explicit not-sent refusal produced a diagnostic, and an acknowledgment produced no diagnostic. The authored editor has no delivery-state binding. Improve shared setpoint delivery feedback at the owning engine and authoring layers, keeping acknowledged delivery separate from controller readback. Forty-eight more isolated journeys reproduced the pending duplicate on bed, fan, RPM spindle and normalized spindle. In each journey Off remained available and emitted a separate zero-output request for the same mapped identifier and unit. The command service queues mutations and rechecks authorization when dispatching them. A pending rule keyed only by the set-output intent kind would group independent outputs, Apply and Off together. Preserve Off admission during a pending Apply under the existing host authority policy. Bind feedback to the originating editor request and guard repeated Apply without claiming measured output. Verify both completion orders when Apply and Off are outstanding, and verify that leaving the editor cannot put an old result on an unrelated screen. Native painting remains open.

## Short-landscape firmware navigation

The corrected ESP32-S3 emulator run at 640×172 reached Printer settings and captured it (PNG SHA-256 `b97898af54d473b958266f119fbbd3b8521d8c8e314d8299e3cb2eaf07c3091d`, remote receipt `73dd1d38c2244e71bf3c9c6e2d05b3b2`). The scenario recorded an error on return to Home despite the successful overall dispatcher exit. Its health check still reported Settings and the telemetry recorded gaps. In the disconnected native replay of the same Printer demo, the identical taps at (480,112) and (480,154) changed Home to Settings and returned to a byte-identical Home frame (SHA-256 `159be029a2f95ea443e26f871dc00cbf8b4b8fc1a4d515e74af3e1137bf1732e`). This rules out a missed Home target in that native replay. Firmware touch delivery and return remain unverified.

The authored inventory integrity check matched all 2,056 rows to a current YAML source and a review Markdown file. Every source and review link in the route rows resolves. This checks the inventory links and does not establish state or target coverage.

## Output setpoint feedback

See [output setpoint, spindle mapping and caller evidence](coverage.archive.md#output-setpoint-feedback) for the completed focused checks and outstanding host acceptance limits. The short-landscape compile receipt’s source manifest still matches all eleven output editors, and all eleven inventory rows now link to the focused evidence. Each of the 55 direct aliases has a matching source digest and keeps its recorded Back and focus disposition, with links in the inventory.

## Override delivery feedback

The [retained coverage](coverage.archive.md#override-delivery-feedback) records delivery states, compatibility aliases and caller focus for Feed, Flow and laser scale.

## Home and Live Z delivery

The [retained coverage](coverage.archive.md#home-and-live-z-delivery) records the Z delivery checks and the source and catalogue checkpoints that followed. See the [current source inventory](inventory/programmatic.md#current-disconnected-authored-navigation-replay) for route reconciliation.

## Short rectangular workflow menus

See the [retained review](coverage.archive.md#short-rectangular-workflow-menus).

## Printer demo desktop XY jog wheel

The [desktop wheel review](inventory/demo.md#desktop-xy-jog-wheel) records five Chromium renders, sixteen simulated pointer checks and two source-matched compact and round catalogue captures. The three enlarged variants use the original view-box coordinates. All five target packs matched the source and artifact digests in ni-build receipt `b02fc1e2664a4c4b9a1401538939b1bf`. The current browser catalogue reconciles 2,564 cases to 2,091 source digests with zero mismatches. The review still has 1,223 lines marked Partial review across its inventory documents.

The [wheel alignment follow-up](inventory/demo.md#desktop-xy-jog-wheel) verified 60 label presses, five current Chromium frames and five rebuilt packs. Compact and round catalogue frames were reused after exact variant comparison. The [coordinate delivery reconciliation](inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) linked 44 inventory records to 220 retained packs whose embedded source digests match current files.

## Reused compact and round dispositions

All 2,576 browser cases resolve to 2,091 source rows across 22 inventory files. Identical images permit a shared visual disposition for a matching theme and fixture. Image review covers 1,100 cases in 25 route groups. The [Manual movement and Work coordinate refresh](inventory/motion-workflow.md#work-coordinate-detail-active-readback) reconciled 143 entries to 154 fresh frames. The [Output setpoint review](inventory/output-setpoint-catalogue.md) verified 45 images across 110 cases. The [Zero work origin refresh](inventory/coordinate-round-dispositions.md#zero-work-origin-catalogue-review) verified 264 captures. [Jog, Tool detail and Axis readings](inventory/jog-tool-catalogue.md) cover 122 images across 308 cases.

[Job workflow review](inventory/job-named-catalogue.md) adds 40 images across 55 cases. Twelve inspected PNGs cover 28 cases in Marlin, Printer, Prusa and Universal. Job workflow and Cancel job have 100 verified packs and 40 fresh captures. Work origins has 55 verified packs and 22 refreshed captures. [Tune and temperature](inventory/tune-temperature-catalogue.md), [setup](inventory/setup-catalogue.md). [Adjustment capture recovery](inventory/adjustment-catalogue.md) restored 400 references, including 110 fresh captures.

| Route | Current initial view disposition at 256×144 and round 360×360 |
| --- | --- |
| Datum review | Keep. The machine-reference distinction, Work coordinates link, Back and Stop fit. |
| First-layer review | Keep. The observation instructions, Live Z controls link and footer fit. |
| Before homing | Keep. The link and movement warning fit together. |
| Cancel a job | Keep. The review entry, effect of cancellation and emergency-stop guidance fit. |
| Job workflow | Keep the continuous list. The first links are visible and the lower links are signalled at the scroll boundary. See [job workflow interaction evidence](inventory/job-workflows.md). |
| Review job, empty | Improve. Start is subdued and the missing-file instruction is visible, but a direct entry provides no visible link to the file picker. The existing Choose another file control follows the readiness blocks. It goes Back for a file-list entry and opens a fresh list for a standalone entry. Bring the recovery action into the first view for an empty selection while preserving both return paths. Verify saved and menu entry separately. |

The [empty Review job recovery](inventory/job-workflows.md#empty-review-job-recovery) now shows Choose file in the first view. All 660 simulated navigation journeys, 55 packs and 25 browser frames passed. The short, wide variant shows the missing-file status with the action. Its final evidence includes 154 navigation journeys, 231 other state checks, eleven 640×172 browser renders and 55 source-verified packs.

The [motion workflow](inventory/motion-workflow.md) and [machine health workflow](inventory/machine-health-workflow.md#axis-observations) records now link from 55 inventory rows across all eleven interface families. The current Axis observation, Motion step guide, Tools, Tool detail and Homing sources match their respective 55-pack build receipts and browser catalogue entries. Host input and state gaps remain recorded per route.

The [motion workflow review](inventory/motion-workflow.md) links the exact-entry focus and tool-layout repairs from 143 canonical and compatibility inventory rows. The simulated workflows and packed targets passed. The compact and round browser catalogue is current for 132 jog and 99 tool entries.

The current authored census found 2,091 source documents, 2,564 expanded keys and 6,368 alternate declarations, with no uncatalogued bundled YAML screens. All 2,564 browser catalogue entries match current authored and resolved sources. The refresh reconciled 176 Move axis, 55 positioning and axis menu, and 11 printer demo entries.
