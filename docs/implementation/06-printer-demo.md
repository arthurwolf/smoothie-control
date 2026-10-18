# Thirty-screen printer demonstration

## Source

`demos/3d-printer/package.yaml` declares the entry `home.yaml` and exactly 30 digest-checked screen documents. The package README inventories screens and identifies the existing research records informing the familiar Print, Prepare, Tune and Settings organization. All navigation is ordinary schema-0.1 content with explicit parent Back routes and replacement transitions, avoiding unbounded history growth. No plugin or machine request is declared.

`web/src/demo_package.ts` imports the canonical YAML documents as Vite raw assets and constructs the existing bounded file-list package source. `web/src/components/PackagePicker.vue` exposes an explicit Load 3D printer demo action through the normal validation, staging, transactional publication and runtime activation path. There is no alternate renderer or bypass around package admission.

Screen roots keep the title, demonstration warning and Back/Home footer outside an independently scrolling content column. The original demonstration used 44-unit targets; the subsequent adaptive redesign adds distinct compact and very-short layouts. This supports narrow displays without squeezing long printer menus into unreadable buttons.

## Behavior and limits

Job selection, preset targets, filament status, homing status and explicit print progress milestones change session state. Number editors use the canonical core's screen-local draft/commit behavior. They are illustrative editors, not persistent firmware settings or a thermal/motion simulator. Preset buttons and screen-local editors have deliberately separate state; no control issues a machine command. Loading this content does not request connection permissions. The package uses the selected host theme and requires no research assets or external requests.

The standard single-extruder Cartesian printer categories are inspired by the partial local Marlin, Creality, Prusa and KlipperScreen research. This is original demonstration content, not a manufacturer clone, full firmware interface, calibrated machine profile or operating manual. Bed mesh and job estimates are explicitly illustrative. Session reset restores demonstrated presets; reload starts a fresh runtime session.

## Qualification

`packages/browser-platform/src/test/080-printer-demo-integration.test.ts` validates every screen through the canonical parser, checks exact lengths/digests, rejects machine/plugin actions and proves all 30 pages reachable from entry. `web/scripts/qualify-demo.ts` traverses all screens in actual Chromium at desktop and 390-pixel widths, checks labels/footer/page overflow, exercises numeric edits, 35 repeated parent-navigation cycles, presets and print/pause/resume/completion flows, and verifies explicit stored-package selection after reload. `web/scripts/qualify-remote.sh` includes these checks alongside existing browser tests, strict type checks and production build. Final remote receipt `7eed76bab9034d39bd4f2b621ac63814` passes all seven stages: 35 tests / 601 assertions, strict production/test/tool types, Vite production compilation, 14 existing browser checks and 72 demo checks across 1440- and 390-pixel viewports. All 30 routes render at both sizes; real wheel scrolling, numeric commits, parent navigation, presets, job pause/resume/completion and stored-package reload pass. Desktop and narrow captures were visually inspected. The dispatcher verified no source modification and remote cleanup. No hardware was connected.

The verified compiled assets are available in ignored `web/dist/`. `web/scripts/serve-preview.sh` serves them at `http://127.0.0.1:18474/` by default, bound only to loopback; it does not compile or install dependencies. Choose **Printer demo** in the host header. A local preview was started for user testing; reboot or stopping its process ends it. Restart with `PORT=18474 bash web/scripts/serve-preview.sh` after the port is free.

## Changelog

Added the 30-screen research-informed FDM demonstration, canonical package manifest, one-click browser loader, package/graph regression coverage and real-browser route/interaction qualification. Hardware and live telemetry remain outside this demonstration.

The qualification above records the original version-1 demonstration. The version-2 panel and host redesign, current display controls, additional coverage and final preview delivery are documented in `07-display-design.md`.
