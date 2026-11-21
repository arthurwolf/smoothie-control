# Smoothie Control Screen Context Menu Implementation Plan

> Work directly and minimize total token use. Consult an advisor only for work it can contribute that you cannot resolve directly. Avoid dynamic workflows and subagents unless they can help without significantly increasing token use. Check each step after verification.

**Goal** — Add a screen-wide menu that opens through touch hold, right-click, or an assigned physical button gesture.

**Architecture** — Keep menu state, origin ownership, safe shortcuts, and navigation in the shared C++ runtime. Reuse the shared authored utility screens and existing button recognizer. Browser and firmware adapters only translate device input.

**Stack** — C++, WebAssembly, TypeScript/Bun, and shared YAML screens.

**Spec** — [Screen context menu](../superpowers/specs/2026-11-21-screen-context-menu.md).

## Global constraints

- Keep existing item-level `context_menu` bindings and serialized preferences valid. Add the new `screen_context_menu` gesture action as a distinct choice. Append new enum/catalogue values without shifting persisted values.
- Use the active interface and current screen instance as the origin. Reuse native layout, focus, theme, and content resolution.
- The menu is read-only with respect to the machine. No new machine transport or commands. ESP32-S3 is the firmware target.
- Read the repository's applicable implementation, build, and test guides before execution. All compilation and test jobs use ni-build. Flashing or deployment follows the repository's authorization and device-custody rules.

## Review focus

- A second finger, scroll, canceled pointer, text editing, or repeat control must not open the touch menu.
- Right-click on blank panel space opens the same menu as a configured button, with the same rows. Right-click outside the panel remains native.
- Duplicate open, stale asynchronous load, and a modal owning input must not replace the wrong screen.
- Dismissal and return from status preserve focus, scroll, and draft state. Home follows the normal pending-edit policy.
- Invalid shortcut content and disconnected or incomplete machine telemetry leave the core menu usable and avoid machine effects.

## Task 1 — Add the shared menu and safe destinations

Files include `contracts/types/gestures.yaml`, `contracts/schema/gesture-settings.schema.json`, `native/core/src/gesture_configuration.cpp`, `native/core/src/gesture_context.hpp`, `native/core/src/runtime.cpp`, `native/core/qualification/runtime_cases.cpp`, and `examples/shared-screens/gestures-v1/`. Regenerate contract consumers using the existing generator. Follow existing shared-screen packaging references so the new templates resolve in browser, SD interfaces, and built-in firmware content.

- [x] Add native runtime cases that dispatch `CoreGesture` with `GestureAction::Kind::screen_context_menu` and assert Home, Machine status, and at most one optional row in that order. Exercise focused and unfocused origins, repeated requests while loading/open, stale load after origin retirement, active modal, and return with unchanged origin focus, scroll and drafts. Keep the existing item-menu and preference fixtures passing.
- [x] Add tests for a missing, malformed, cross-interface, or unsafe shortcut. Assert built-in rows remain available and no machine request or plugin effect is issued. Include a target with a machine action in a lifecycle hook and one with a command-bearing child action.
- [x] Add the new action to the generated contract and existing preference catalogue as **Screen context menu**. Route the action to `shared/gestures-v1/screen-context.yaml` and record the origin instance. Derive rows from the origin, avoiding item selection and unrestricted gesture descriptors. Make menu row IDs fixed runtime-owned choices and reject unknown selections.
- [x] Reuse the existing Home path and its pending-edit policy. Add `shared/gestures-v1/machine-status.yaml`, bound to the existing machine snapshot, with no machine effects or refresh intents. Replace the menu when opening status so Back returns directly to the origin. Test connected, disconnected, active-job, alarm, and missing telemetry cases.
- [x] Define the optional `smoothie:gestures.screen_shortcut` as exactly `{label, path}`. Validate the label and normalized path under existing limits. Resolve only to a screen in the same interface. Admit that screen through an explicit read-only check of its full effective content, including embedded content, actions, and lifecycle hooks, at the point of activation. Reject screens whose read-only behavior cannot be established and preserve the menu on failed admission. Include this field in the authoring reference.
- [x] Run the native qualification and contract generation check. Confirm the old item-menu fixtures and new runtime cases pass.

## Task 2 — Connect input and verify existing controls

Touch recognition belongs in the shared runtime input path, starting at `native/core/src/input.cpp`. Route open through the same gesture action used by physical buttons. Inspect the existing browser hold implementation in `packages/browser-platform/src/input/pointer_adapter.ts` and its wiring in `packages/browser-platform/src/composition/create_browser_application.ts`. Inspect firmware input delivery in `firmware/components/sc_platform/input/inputs.cpp` and `firmware/main/composition.cpp`.

- [x] Test a touch at 1,999 ms and 2,000 ms, successful release consumption, movement beyond 8 logical pixels, scroll, second contact, cancellation, origin retirement, repeat controls, and text editing. Implement recognition using existing timestamped pointer events and runtime ticks. Retire the older browser-only context hold path once the shared path is active, so one contact cannot invoke both menus.
- [x] Bind the browser surface `contextmenu` event to `{kind:'screen_context_menu'}`. Respect panel and editable boundaries and remove the listener at teardown. Test blank background, actionable targets, native editable elements, and events outside the surface. Forward secondary-click through the same gesture on any shipped native host that exposes mouse input.
- [x] Verify double/triple assignments through the existing settings and recognizer on browser and firmware. Cover persisted reload, other actions on the same button, and legacy preferences containing only item bindings. Reuse the current configurators and update any explicit action catalogue in `web/src/components/GestureSettings.vue` and `firmware/main/gesture_settings.cpp`.
- [x] Rebuild `packages/core/generated/engine.*` through the existing ni-build Wasm route. Run shared native/Wasm parity and existing gesture preference qualification.

## Task 3 — Qualify the feature through its normal entry points

- [x] Use the launcher documented in `native/core/qualification/README.md` with a fresh marked output folder, `--check-native`, and `--check-types`. Run the existing browser gesture qualification through its ni-build runner in `web/scripts/gesture-settings-remote.sh`. Require success for the new interaction and compare any existing-suite failure with an unchanged checkout. The dedicated feature gate passed. The separate item reorder timeout reproduces on the unchanged checkout.
- [x] Check real browser interactions at 390 px and desktop, using round and rectangular panel presets. Verify equal row order for the three triggers, visible dismissal, no underlying activation, and continuous scrolling with offscreen physical focus where needed. Inspect read-only status with and without telemetry.
- [x] Build the ESP32-S3 target using `firmware/tools/remote_validate.py` and the documented target profile. Check touch hold and button dispatch through the emulator or reserved hardware where authorized. Record physical acceptance separately from emulation and target compilation.
- [x] Update `documentation/button-gestures.md` and the `[Unreleased]` changelog. Record verification results and any unverified host/device behavior. Apply repository Git rules if committing the eventual implementation.


## Implementation ledger

- Implemented and qualified with the platform limits below. The existing item menu keeps its serialized action identifier.
- Ruling: read-only shortcuts opt out of interface frames and allow only Back actions. This lets the runtime check the complete effective screen before activation. The selected shortcut is validated when its content arrives, and errors leave the menu open.
- Ruling: menu and status navigation suspend and restore the origin without rerunning its lifecycle hooks. Home uses the ordinary route from the restored origin, with machine or plugin side effects rejected from that transition.
- Generated contract staleness check passes. The rebuilt browser engine matches the current engine source hash. The ni-build receipt for the browser engine is `938cb3875f9a4e549e695e6190fd7671`. Native/runtime and browser interaction gates are separate.
- Firmware host input and button recognizer suites passed 435 and 106 checks respectively, including both configured click counts. The ni-build receipt is `cdd01f825abc40c58c0e9333139392da` with verified remote cleanup.
- Browser qualification reached the new menu and exposed a clipped Close control on a compact display. The menu now gives its list the available height above a fixed Close row. Machine status uses a scrolling details area above Close as well.
- The native test-first run failed the new menu case at the expected missing action. Existing native cases and all Wasm-backed tests in that snapshot passed. The ni-build receipt is `21157de3c5874ceab31f9630d287c377`.
- Strict TypeScript checks passed after fixing the pre-existing capability-test matcher types without changing its assertions. The ni-build receipt is `051869cde1bd4bb7952440b7edf90c20`.
- The no-exceptions production compile surfaced a pre-existing misleading-indentation warning in corner layout. Split the statements with no behavior change and rerun the production check and browser engine build.
- The rebuilt browser engine remains byte-identical after the formatting-only native compiler fix. Final engine build receipt `85d1bc2b9a7645a3b43d985958d72c0f`. Production native compilation with warnings as errors passed under receipt `c5304d7057264e12b66861a5c3e289a8`.
- Focused WebAssembly tests passed 12/12 under receipt `c36dc9b3b12144a391cee869238cb43d`. Verified the existing item menu, new action catalogue, modal and stale-load handling, read-only job/alarm bindings, and retained draft and focus.
- Live Chromium passed all three opening methods with the expected rows on four presets/viewport combinations. The browser receipt `aaa47807cc084fc7aeb3234b843dddd3` logs the dedicated screen context pass, then reports a timeout in the separate item reorder scenario. The next entry records the baseline comparison.
- The full browser gesture suite reaches the isolated, successful context-menu result and then times out at the item reorder Move up assertion. A clean snapshot of repository HEAD reproduced the same timeout at the same assertion, under receipt `7e77b1416d794dc9a3d4b34667081747`.
- The first combined native qualification exposed three fixture/schema updates. Corrected the required node ID in the scroll cancellation test, synchronized the authoring gesture enum, and updated the shared-library inventory with the two new utility paths. A rerun uses the same compiler flags and qualification suites, with shared objects compiled once instead of twice.
- The focused final browser-adapter and shared utility test run passed strict browser type checking and 37 tests under receipt `6e2863fcfd6f412baf38e92e8f4e1668`. It includes blank-space drag cancellation and native editing context boundaries. Dependencies were installed in a separate remote working directory after an initial successful test run encountered a dispatcher packaging error with workspace dependency symlinks.
- Native qualification receipt `c9add75b579942f0bbe4f64dd348419b` passed all native cases, including 40 runtime cases, 676 component parity fixtures, and the native-to-WebAssembly trace comparison. The WebAssembly portion passed 1,562 cases and failed one schema-regeneration check. The check caught an extra gesture token in the generated component-kind enum. Removed the extra token and reran the affected schema, action, shared-library, and menu suites. All 24 passed under receipt `0cf1bfc62956448eb7605d0fe56aa4aa`.
- The first ESP32-S3 emulator run built the application and reached the Home capture. Its scenario used the memory statistics command to read the screen ID. The emulated transport supplies that field through its health command. The remote emulator rerun uses the health command.
- The focused final WebAssembly run passed all 11 context tests and 66 assertions, including Home, scroll and draft restoration, missing content, and unsafe child actions (ni-build receipt `3a643ca8103141479b929070e871f5f3`). An earlier dispatch failed source inventory validation before running. The isolated snapshot rerun used the same tests with a frozen dependency install.
- The original ESP32-S3 Waveshare round target built through `firmware/tools/remote_validate.py target --confirmed-board-profile waveshare-original-touch-185 --debug-usb --s3-usb-local-only`. All 25 firmware tests passed with verified remote cleanup (ni-build receipt `858b55902fa642568b5dbc215810b38e`). The target snapshot predates the final compact utility YAML adjustments. The emulator build uses the updated content.

- The full ESP32-S3 application with the final utility content passed the QEMU display scenario and all 25 SDK tests, with verified remote cleanup (ni-build receipt `4dcf9e82393b421c81400142c54f3ad9`). The injected touch queue opened the screen context menu from Home, the release left it open, and Back restored Home. The event is recorded as `context_menu_touch_passed`.
- The double/triple dispatch was checked with firmware host GPIO doubles and in the browser binding path. Physical touch sensing, button wiring and contact timing remain unverified because the qualification used QEMU and host input doubles, with no board reserved or flashed. Full-screen plugin sessions retain their existing input ownership.

## Verification entry points

- Contract and generated engine integrity: `bun run contracts:types:check`, `bash native/wasm/source_hash.sh` compared with the generated stamp, and `git diff --check`.
- Shared C++ qualification: `native/core/qualification/run_remote.py` with `--check-native` and `--check-types`, plus the combined `native/core/qualification/run.sh` suites through ni-build. The final runtime pass reused common object files and retained the same suites and flags.
- Browser qualification: `web/scripts/gesture-settings-remote.sh` through ni-build, including the four-size Chromium interaction check. The isolated strict type and focused test check used `bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit` and `bun test` on the surface adapter and authored gesture, shared screen, and context runtime suites.
- Firmware qualification: `firmware/tools/remote_validate.py host`, `target`, and `emulate --internal-demo --emulate-scenario firmware/tools/emulate_scenario_context_menu.py` through ni-build.
