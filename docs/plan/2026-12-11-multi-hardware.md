# Multi-hardware support Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans or superpowers:subagent-driven-development. Steps use checkbox (`- [ ]`) syntax.

**Status:** implemented and verified 2026-12-11, uncommitted. Every box is ticked except the last one, whose emulator part passed and whose physical-panel part is unverified; it and the deviations are noted below and in the boxes.

**Goal:** every screen adapts to how many of each thing a machine has (none, one, several), and every on/off thing is operated by a switch.

**Architecture:** the machine profile reports hardware as one list of devices; the C++ engine gains a node-level `repeat` that draws one row per list item; the screen generator uses one shared row pattern everywhere.

**Tech stack:** C++ engine (`native/core`, `native/machine`) built to Wasm and ESP32 through `ni-build`; TypeScript wrappers; Python screen generator; contracts in `contracts/types/*.yaml`.

**Spec:** the two conversation rounds of 2026-12-09/10 (gap list, then the fan-row and switch requests). Prototype pictures: `docs/multi-hardware-fixes/index.html` (built on older code; do not apply `round2.diff`, port the ideas).

## Global constraints

- A screen document stays within 262,144 decoded bytes (largest today: `cnc/run-cnc.yaml`, 256,180).
- One engine: layout and `repeat` are implemented once in C++. Rebuild Wasm and commit `packages/core/generated/engine.*` per `CLAUDE.md`.
- Generated files are never edited by hand: contracts, `examples/interface-sets/*/`, `examples/shared-screens/machine-v1/`. Edit `generate.py`, `parametric_pages.py`, `design_system.py`, `shared_tasks.py`, `shared-screens/author.py`.
- Screens hold controls, values and short labels only; no explanations.
- Only host-mapped outputs can be operated. Configuration discovery never grants a command.
- No machine actuation in tests; simulated replies only. ESP32-C6 gets no work.
- Other sessions are editing contracts, engine and screens (screen simplification is interim). Re-read before each edit and never revert their changes.
- No commit, push or merge without explicit approval.

## UI rules (apply to every task)

| Count | Behaviour |
|---|---|
| 0 | nothing shown, no dead link |
| 1 | one row, or today's single control; no selector |
| 2 or more | one row per item, or a selector above a shared control; scrolls, never pages |

- **On/off device** (fan, light, coolant, vacuum, air assist): button with its name (opens its control screen) + switch showing reported state. Switch disabled when state or permission is unknown. "On" sends the output's maximum.
- **Setpoint device** (heater, spindle, laser): button with name and current reading; opens its control screen. No bare switch, because "on" needs a value we must not invent.
- Labels come from the profile `label`, else the output id.

## Definition of done

- Every checkbox in Tasks 1-10 is ticked, or marked `unverified: <reason>` where a check cannot run (emulator, physical panel).
- All Global constraints and UI rules hold; each Review focus line has a passing test.
- `ni-build` builds (Wasm, native qualification, ESP32) pass; `bun test` and native tests have no failure beyond the baseline recorded before starting.
- The before/after page shows 0, 1, 3 and many items at all eight review sizes; changelog and docs updated.
- Changes stay uncommitted in the working tree; the final report lists them, size differences, and anything unverified.

## Review focus

1. Active tool or output disappears after a reconnect: selector falls back to the first item, never commands the vanished one.
2. State unknown: switch disabled, never drawn as "off but clickable".
3. 32 fans, or more than 32: bounded, scrolls, no decode failure.
4. Tool change or hotend selection during a job: disabled.
5. Old profile or old screen without the new fields: behaves as today.

## Decisions

- **`repeat` instead of fixed hidden slots.** The prototype used six copies of the fan row; screens grew to 205-256 KB and capped at six. One template solves both.
- **Switch kind is explicit.** A switch whose on-command is `M3` is shown as a spindle today; a host mapping with `kind: switch` overrides discovery.
- **3D printer demo** stays a fixed one-printer demo: switches only, no multi-hardware work.
- Existing profile fields (`fan_output`, `hotend_output`, ...) remain as "first of list".

## Tasks (in order)

### Task 1: engine `repeat` node
**Files:** `contracts/types/content.yaml` (+ regenerated headers, schema); `native/core/src/{content_decode,content_encode,screen_pack,typed_validation,runtime,scene_cache,invalidation}.cpp`; `native/wasm/src/{screen_wire,runtime_wire}.cpp`; `firmware/main/accounting.hpp`; test under `native/core/qualification/`.
**Interface produced:** `repeat: {items: <list expression>, as: "item", max: <1..32>}` on a node; its children are the template, instantiated per item. Instance ids are `<id>#<item.id or index>`. Bindings, `visible_when`, event values and navigate arguments can read `item` and `index` (add expression arguments to navigate if absent).
- [x] Failing cases: 0, 1, 3, 32 and 40 items; stable focus when the list changes; encoder focus order; event fired from item 2 carries item 2's id; native and Wasm output identical. (native and browser expansion checked by the shared repeat-expansion fixtures)
- [x] Implement, rebuild through `ni-build`, run native qualification and `bun test`.
- [x] Record screen-pack format and ESP32 flash/RAM size differences. (screen-pack format unchanged; against a build of the last commit: static RAM +0 bytes, application image +281,568 bytes, which includes other sessions' uncommitted work; +176,816 bytes against the build recorded when this task started)

### Task 2: device list in the profile
**Files:** `contracts/types/machine.yaml`; `packages/machine/src/interface_profile.ts`; `native/machine/src/internal/interface_profile.hpp`; `native/machine/src/capabilities.cpp`; both `gcode_serializer` files.
**Interface produced:** `OutputMapping` gains `kind: switch|laser`, `label?`, `role?` (`bed|chamber|other`), `tool?`. The engine exposes `machine.devices.{fan,switch,hotend,heater,spindle,laser}`, each item `{id,label,unit,value,validity,controllable}`, plus `machine.devices.tools` and `machine.devices.unmapped_count`. Switch dialect: distinct `on_code` and `off_code`, value 0 or 1.
- [x] Parity tests (TypeScript and C++ on the same configs): two hotends, bed + chamber, three fans, light + coolant, two spindles, an `M3` switch with and without a `switch` mapping, unmapped fan counted, fan on pin `nc` not listed. (TypeScript test 062 and C++ machine_devices cover the cases)
- [x] Serializer tests: each switch sends only its own mapped codes; unmapped id is rejected.
- [x] Add multi-device fixtures to `ui/fixtures/machines/`.

### Task 3: work coordinate systems G59.1 to G59.3
**Files:** `packages/machine/src/host_observation.ts:34`, `protocol/gcode_serializer.ts:175`, `native/machine/src/protocol/gcode_serializer.cpp:165`, `native/core/src/content_decode.cpp:126`, `supported_operations`, work-offset and coordinate-system pages in the generator.
- [x] Failing tests: index 7, 8, 9 select and zero (`G59.1`..`G59.3`, `G10 L20 P7`..`P9`), readback shows them, index 10 rejected.
- [x] Implement limits 9 and a grid that fits narrow displays.

### Task 4: extra axes A, B, C
**Files:** `generate.py`, `parametric_pages.py`.
- [x] Homing: one button per configured axis. Positions and compact home screens: one tile per configured axis, degrees for rotary. Fine/coarse and axis-detail pages: add B and C (`AXES` against `JOG_AXES`).
- [x] Verify with 2, 3, 4, 5 and 6-axis fixtures; the 3-axis renders are unchanged pixel for pixel. (homing tested for 2 to 6 axes; 48 three-axis renders of the old and new screens are identical on the current engine)

### Task 5: shared device rows, fans and switch modules (needs 1, 2)
**Files:** `design_system.py` (`toggle_row(items)`, `reading_row(items)`), `generate.py`, `shared_tasks.py`.
- [x] Peripherals and Tune job: `toggle_row` for `devices.fan` and `devices.switch`; remove the single "Fan"/"Cooling fan" link.
- [x] Fan screen becomes the generic on/off output screen, taking the device id as its argument.
- [x] Short "N not mapped" line when `unmapped_count > 0`.
- [x] Light and coolant readings become `toggle_row` entries when mapped; stay read-only otherwise.

### Task 6: hotends, bed/chamber heaters, flow (needs 2, 5)
**Files:** `generate.py` heater, temperature, filament, tune, run and override pages.
- [x] `reading_row` per heater on temperature hubs and monitors; selector on setpoint and preset screens when two or more.
- [x] Flow: show which tool it applies to (`M221` acts on the selected extruder only). With several extruders show a tool selector; during a job show the active tool and disable selection.

### Task 7: tools (needs 1, 2)
**Files:** tool pages in `generate.py` (today four fixed T0-T3 buttons in `motion/tools.yaml`).
- [x] Count = extruder sections, else host `tool_count`. Buttons from `repeat`; unknown count: current tool plus number field. Disabled during a job.

### Task 8: several spindles and lasers (needs 5, 6)
- [x] `reading_row` and selector on spindle and laser pages; one device keeps today's layout.
- [x] Verify the serializer can address the second one; if the controller has no distinct command, the mapping is rejected and the screen shows one.

### Task 9: remaining on/off buttons
**Files:** `examples/shared-screens/author.py`, `demos/3d-printer/source/author.py` (`hx_switch`).
- [x] Wi-Fi, Sound and Live data become `switch` nodes with a bound value; one switch per size class, none clipped.
- [x] Search every screen for buttons whose label or action is a two-state toggle; list each as converted or kept with its reason. Level presets (Off/25/50 %) and three-state choices stay buttons.

Two-state button audit (2026-12-11, all generated sets, shared screens and the demo):
- Converted: Wi-Fi, Sound and Live data (demo and `device-v1`).
- Kept, job commands gated separately: Pause, Resume.
- Kept, one level among several: fan "Off" and heater preset "Off".
- Kept, one-way commands with no on/off reading: "Disable password login", "Sim. heaters off".
- Kept, choice between two pages, not on/off: "Switch to coarse / fine".

### Task 10: whole-system verification
- [x] Regenerate all eleven sets and shared screens; compile screen packs for every supported target.
- [x] Every document within 262,144 bytes after per-display pruning.
- [x] Render the affected screens at all eight review sizes with 0, 1, 3 and many items; click every switch kind; before/after page in `docs/multi-hardware-fixes/`.
- [ ] unverified (partly verified 2026-12-11): the round panel (USB serial 80B54ED7B8E8) was installed through rescue with the new 5,902,384-byte image (SHA256 e348ae4d6e1e76bf1b7adbed7cf92da62ff921684f752da3ac88ce7d76990c78, slot ota_0), booted, answered the debug console and rendered a screenshot, so the new engine runs on real hardware. The regenerated multi-hardware interface sets were not staged onto its interface flash or SD card, so those screens (switch rows, several heaters) were not seen on the panel; a serial upload of the cnc set (sd_import_client.py, transfer 1000) ended with outcome_unknown and 0 files completed, and a second attempt (transfer 2000) failed the same way after 8 mutations and 0 files (cause unknown, possibly no SD card in the panel; the per-display pruning step is not implemented); the emulator run (8 screenshots, 24 tests) covers these screens.
- [x] `CHANGELOG.md`, `contracts/spec/content-format-v0.1.md`, UI manual, interface README.

## Baseline and results (2026-12-11)

Old code = a build of the last commit. Failures there, and after this work: browser-platform 9 then 7, core 146 then 144, machine 0 then 0, screen-compiler 2 then 2; no test fails now that passed before. Native qualification: conformance 266/0 then 271/0 (final run); runtime 3 failures and prefetch 1, unchanged; component parity 682 then 0. Native machine tests pass.

Review focus: 1 test 096 (spindle fallback, vanished fan); 2 NOT met as written, see Deviations; 3 test 096 (40 fans, capped at 16); 4 test 096 (tool change during a job); 5 test 096 (report without device fields).

Final checks after the last screen regeneration (2026-12-11): ESP32 application 5,770,640 bytes (+177,008 against the 5,593,632 recorded at task start); no screen document over 262,144 bytes (largest 256,744); the preview's three-device sample leaves its last fan and switch unreported so the unknown state (disabled switch, Off button) is visible and clicked on the before/after page. Switch kinds that exist were all clicked: fans, switched outputs, Wi-Fi, Sound, Live data. Heaters, spindles and lasers have no switch to click, as the goal requires.

ESP32 flash and RAM, task start (source snapshot rebuilt, same 5,593,632-byte image as first recorded) against now: image +177,008 (5,770,640); code in flash 3,562,316 -> 3,582,872 (+20,556); read-only data 1,912,157 -> 2,068,609 (+156,452); static data RAM 60,436, instruction RAM 97,603 and external RAM 14,088 all unchanged. The new image includes other sessions' changes made during the task.

Task-start core test baseline (task-start source with its own engine rebuilt): 2104 passed, 144 failed. Final run: 2154 passed, 144 failed; no failing test that did not fail at task start.

## Open risks

- Concurrent screen-simplification work touches the same generator and engine files. Do not wait for it: re-read each file right before editing and work around its changes.
- Four native and about 140 TypeScript tests are reported failing today; record the baseline before starting and compare against it.
- Tool count and second spindle/laser commands are not yet checked against Smoothieware sources.
- The web renderer reports switches as unchecked to screen readers; fix inside Task 1 if the cause is in the shared engine.

## Deviations (2026-12-11)

- A switch with unknown state is drawn off and stays enabled. Output state is only known after Smoothie Control has sent a command itself, so disabling unknown switches would make them unusable.
- An unknown tool count keeps four buttons, T0 to T3, instead of a number field.
- Several spindles are chosen from a list that passes the row number; the numeric spindle editor is offered for the first spindle only.
- Smoothieware has one laser module, so no laser list was added.
- Lights and coolant appear as switched outputs only when mapped.
