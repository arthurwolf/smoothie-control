# Smoothie Control screen review

[Coverage inventory](coverage.md) records the known authored routes and target capture routes. The model benchmark is recorded in the [screen review and repair plan](../../plan/2026-11-28-screen-review-and-repair.md).

The [research-led census](coverage.md#research-led-inventory-reconciliation-2026-12-02) covers **2,091 authored routes** and **2,564 route and argument combinations** across 14 source groups. The [historical route review checkpoint](coverage.md#authored-route-review-checkpoint) records initial observations and gaps for 2,056 routes. It includes a 172×640 native software review of the original 36 printer demo routes. The [demo inventory](inventory/demo.md) and [CNC inventory](inventory/cnc.md) link the current evidence and open cases. The [cause ledger](shared-causes.md) records shared repairs. Use the [research-led execution plan](../../plan/2026-12-02-research-led-screen-improvement.md) for current workflow, geometry, theme, input and host verification.

The [current structural geometry replay](inventory/geometry-boundaries.md#full-authored-engine-geometry-baseline) verified every authored route and argument case at all twenty exact presets. The exact-preset baseline covers 51,280 frames. See the geometry ledger for the latest source replacements.

## Current browser captures by route

The [current case ledger](inventory/current-browser-cases.tsv) contains one row for each of the 2,576 authored route and argument combinations. Each row identifies the authored and resolved sources, their SHA-256 digests, the assigned theme, both verified PNG digests and the corresponding inventory evidence row. Inventory references are relative to this screen-review directory. The captures use Chromium, a source-matched WebAssembly renderer, and the synthetic connected-idle fixture at 256×144 and 360×360 round.

| Assigned theme | Cases at each preset |
| --- | ---: |
| Material Dark | 1,223 |
| Blueprint Dark | 903 |
| Cyberpunk Dark | 225 |
| Light | 225 |
| **Total** | **2,576** |

The [capture reconciliation](inventory/catalogue-capture-recovery.md) verified all 5,152 frame references. The ledger has 1,667 distinct images and 941 distinct compact-and-round pairs. All 2,091 source paths map to an authored inventory entry. The current review also tracks navigation, accessibility, controller states and host-specific evidence. See [Home screen visual dispositions](inventory/geometry-boundaries.md#home-screen-visual-dispositions) for the initial Home review and the [coverage inventory](coverage.md) for additional dispositions.

The [job workflow state review](inventory/job-workflows.md) records the populated file list, disconnected recovery and controller-reported Start states.

## Target manifests

- Browser (web app, engine as Wasm) (`browser`)
- Electron desktop app on Linux (web platform in a shell) (`electron-linux`)
- Elecrow CrowPanel Advance 5 inch (`esp32-s3-elecrow-crowpanel-advance-50`)
- QEMU virtual ESP32-S3 board (emulator, no hardware) (`esp32-s3-qemu-virtual-360`)
- Waveshare ESP32-S3 2.41 inch AMOLED (`esp32-s3-waveshare-241-amoled`)
- Waveshare ESP32-S3 3.49 inch long bar (`esp32-s3-waveshare-349-bar`)
- Waveshare ESP32-S3 1.85 inch round touch (original) (`esp32-s3-waveshare-original-touch-185`)
- Waveshare ESP32-S3 1.85B touch (not interchangeable with original) (`esp32-s3-waveshare-touch-185b`)
- Raspberry Pi (native Linux host, DSI or HDMI display) (`pi`)

## Programmatic and fixture discovery still to reconcile

[Programmatic surfaces](inventory/programmatic.md) list the host, runtime and recovery entry points inspected so far.

- Native runtime opens context, favorites and gesture utility routes programmatically. Trace all runtime-injected and plugin-session destinations and capability branches.
- Inventory web/desktop app views, embedded host text and number editors, overlays, package install/open surfaces, and status/error/recovery screens by actual route and support.
- Enumerate parameter value classes and finite route aliases, then reconcile bundled experimental examples against actual distribution manifests. Legacy ESP32-C6 and documentation-only tutorial assets are excluded.

## Current capture checkpoint
The [Printer and Universal browser corpus](inventory/printer-universal-browser.md) returned all 1,206 initial frames. The run also exposed a shared wheel-then-focus reveal failure which is undergoing repair and verification.
The [Laser and Lathe browser corpus](inventory/laser-lathe-browser.md) returned all 1,206 initial frames after targeted recovery of unsettled rows. The [round firmware emulator](demo/round-emulated-navigation.md) has eight reviewed frames and 24 passing tests for the embedded demo.

The [six supplementary browser families](inventory/six-families-browser.md) returned all 3,642 initial frames after a targeted retry. All 3,642 historical initial frames now link to a per-screen visual review through direct inspection or an exact JPEG match. Interaction and alternate-state verification have separate coverage.

The initial browser attempt reported a missing desktop shared module in the build snapshot. The corrected attempt returned the bundle and a local build receipt (`020f89be09d54c0d97697edf9e28c7b7`). Its remote monitor looked for a remote receipt after the dispatcher had already transferred results and removed the remote job directory. The returned `result.json` records build exit 0 and browser exit 1. The browser report records 5,274 checks, 1,999 decoded family routes, 363 captures produced and zero page errors before the stop. The returned selection contains 57 PNG files. The harness counts and decodes only family-local files, while the runtime merges 20 shared routes into each family. This explains the 201 versus 181 graph count mismatches and the failure resolving `shared/device-v1/responsive/controller-profile.yaml`. The pilot is partial; reuse the recovered bundle for direct captures and reconcile the harness inventory before the next exhaustive qualification.

The harness now decodes mounted shared routes and checks the loaded graph against both inventories. The targeted rebuilt browser qualification passed 4,219 checks, including graph membership and all 80 bundled-interface Controls cases (receipt `396ce43ce5e44875ad39791b94bb1978`). The [CNC browser capture matrix](cnc/browser-capture-matrix.md) records all 603 retained initial frames across three geometries (receipt `c2008bfec5e64592a46a9ebba4575826`). Six empty scenes came from direct graph navigation to two Raspberry Pi-only routes. The ordinary menu applies the Pi guard. The [browser Controls repair](host/simulated-controls.md) passed 128 rebuilt pointer and overlap cases. The [compact printer demo scroll repair](demo/compact-scroll-instruction.md) has native software and rebuilt browser comparisons plus 280 compiled packs with zero diagnostics.

The CNC initial visual review has a recorded disposition for all 201 route entries across those three geometries. There are 199 reviewed initial routes and two historical empty Pi-only browser routes that have a later browser fallback verification. Thirteen reviewed routes reused exact matching images at all three sizes. The new batch confirms round title truncation in [About](cnc/about.md), [Alarm review](cnc/alarm-review.md), [Alarms](cnc/alarms.md) and [Cancel confirmation](cnc/cancel-confirm.md). Four other routes in that batch showed their expected capability-gated Unavailable state. Their active states still need evidence. The review also confirmed repeatable scroll-marker interference in [Clearance review](cnc/clearance-review.md), [Connection review](cnc/connection-review.md) and both coordinate selection screens.

The [printer demo small-panel text repair](demo/small-panel-text-fit.md) records the common advisory and footer changes and the long-bar Timeout and simulated heater labels. The current native renderer confirmed fit in the reported geometries, and the updated demo and shared routes compiled into 280 packs with zero failures.

The [native field-padding repair](host/native-input-padding.md) uses the pinned upstream LVGL 9.2.2 source. Its native build, demo smoke and fixture run completed on the worker, but the dispatcher rejected the return archive because it exceeded 512 MiB (receipt `22ea04ad41bc43ed8169a08e637427eb`). The bounded rebuild returned the current renderer and passed compilation, live smoke, demo and fixture checks (receipt `af6a7c7ba242492d860bc6c174609f25`). The rebuilt shared Wi-Fi render passed the field-inset check. The other consumer and editor checks are tracked in the repair notes.

A fresh browser build and Controls qualification passed 4,219 checks (receipt `12b0e7727d56460aaf7664d6c51943b0`). Controls-only mode exits before the exhaustive branch, so its corpus audit is empty and supplies no Raspberry Pi fallback verification. A focused replay of the returned bundle is needed for the two fallback routes.

The interactive screen graph now requests a history entry so shared fallback pages can return to the previous preview. The existing programmatic navigation mode remains available for the corpus capture harness. The rebuilt browser verified return to the original printer demo preview for both fallback routes at compact, round and landscape sizes (build receipt `ca6feac0158f44b5be017e264010293d`).

The historical corpus also supplied an initial round home capture for [Printer](printer/home.md), [Marlin](marlin/home.md), [Prusa](prusa/home.md), [Smoothieware GLCD](smoothie-glcd/home.md), [Universal](universal/home.md), [Universal Small](universal-small/home.md), [Universal Large](universal-large/home.md), [Laser](laser/home.md), [Lathe](lathe/home.md) and [Plotter](plotter/home.md).

The [numeric preset repair](host/numeric-preset-fit.md) records 18 enabled browser comparisons across the two tested families and 275 verified pack outputs. The [Running adjustments repair](cnc/tune.md) distinguishes override overview links from numeric editors in all 11 families. The [program-library layout repair](shared/program-library-layout.md) covers both shared routes and their ten packs, plus an isolated Pi host replay with populated data, review, import, and a missing-helper error. Physical Pi and firmware evidence remain separate.

The [rectangular and long-bar software captures](inventory/geometry-boundaries.md) add 20 native initial frames from current authored content. The [compact-width title pilot](host/portrait-title-fit.md) reproduces the same single-line constraint on three different routes and tests a shared generator repair for the portrait bar. Browser corpus review now reuses 213 byte-identical route/geometry frames across Laser, Lathe, Printer and Universal.

The shared [portrait keyboard repair](host/entry-keyboard-long-bar.md) now has native and browser renders through the width transition, plus Wi-Fi and console draft checks. The rebuilt [explicit-focus repair](host/focus-after-wheel.md) cleared the 18 historical browser failures. The rebuilt [display toolbar](host/web-preview-toolbar.md) passed 28 combinations of viewport widths and panel shapes. The current screen-pack run compiled all 10,150 outputs, including the corrected [Raspberry Pi login placeholder](shared/raspberry-login.md).

The six supplementary family inventories now link the compact, round and wide initial capture evidence for all 1,094 authored family routes. The [supplementary browser corpus](inventory/six-families-browser.md) tracks visual inspection independently. Its latest round menu batch covers 20 initial frames using 14 distinct images. The [utility footer review](host/utility-footers.md) tracks seven shared layouts, and [Special presses](shared/gesture-help.md) tracks its illustration, selected preview and remaining input checks.

The latest rebuilt browser qualification passed 6,722 checks and delivered 220 control audit cases. Of 1,232 audited controls, 1,221 had full visible bounds after reveal. All 11 partial bounds belonged to disabled start or zero actions on Printer, Plotter, Prusa and CNC. Their disabled status explains their absence from focus reveal. Manual scrolling to see the full disabled label still needs a dedicated replay. No machine action is needed to check it.

Wheel replay reached the full 48 px height of the disabled Start selected job control on the round Printer, Plotter and Prusa Job review screens. All three stayed disabled. The first replay timed out waiting for an exact CNC text label from a different controller fixture. The CNC and compact checks are pending a replay matched to the current fixture.
