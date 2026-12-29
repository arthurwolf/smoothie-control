# Display — screen design history

**Source:** [display-settings.yaml](display-settings.yaml) · ID `shared-display-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Device settings for brightness, screen timeout and sound.

- Root kind: `container`.
- Component/node kinds in current source: `container` (71), `text` (64), `set_setting` (45), `button` (18), `number_input` (18), `set_state` (18), `switch` (18), `back` (9), `navigate` (9), `slider` (9).
- Current visible labels from authored roots (sample, not a render): `Panel · Display and sound`, `Panel settings · Display and sound`, `Settings storage unavailable. Changes last until restart.`, `Pi brightness settings do not change the display.`, `Brightness`, `Screen timeout (seconds, 0 = never)`, `Screen timeout seconds, zero means never`, `Screen stays on`, `Reduced motion`, `Sound`, `Sound volume (%)`, `Sound volume percent`, `Back`, `Stop`, `Bright`, `Timeout (s), 0 = never`.
- Addressable binding references (sample): `range_brightness`, `(screen.preview_brightness ?? false) ? screen.range_brightness : (settings.display.brightness ?? 80)`, `unit(((screen.preview_brightness ?? false) ? screen.range_brightness : (settings.display.brightness ?? 80)),"%",0)`, `settings.display.timeout_s ?? 0`, `settings.display.reduced_motion ?? false`, `settings.sound.enabled ?? true`, `settings.sound.volume_percent ?? 100`.
- Current variant roots: 8 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 20, "max_width": 799}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 359}`; `{"priority": 46, "shape": "round", "max_height": 200}`; `{"priority": 21, "max_width": 319}`; `{"priority": 47, "shape": "rect", "min_width": 480, "max_height": 200}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Display and sound] Display

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (12, not a reachability claim): [settings.md](../../../interface-sets/cnc/settings.md), [settings.md](../../../interface-sets/laser/settings.md), [settings.md](../../../interface-sets/lathe/settings.md), [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/plotter/settings.md), [settings.md](../../../interface-sets/printer/settings.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md), [settings.md](../../../interface-sets/universal-large/settings.md), [settings.md](../../../interface-sets/universal-small/settings.md), [settings.md](../../../interface-sets/universal/settings.md), [pi-recovery-setup.md](pi-recovery-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1426/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+49/−98).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+17/−3).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1362/−320).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 53764 examples/shared-screens/device-v1/responsive/display-settings.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 03:33 examples/shared-screens/device-v1/responsive/display-settings.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 517. The checked 800×480 preview already pairs Brightness with a clear 80% box and exact timeout entry, but Sound is bisected at the content boundary despite generous internal spacing. On 360 round Sound is also below the first view. At 256×144 Bright and its readout compete with Timeout, leaving the track visibly short and the timeout label tiny. At 640×172 both switches fit, but Screen stays on sits beneath brightness instead of timeout. The centered value box and controlled switches are worth retaining. A knob, time-of-day picker or secondary timeout stepper would weaken this simple task. Proposal 1: stack · accept | brightness / brightness_reading / timeout_field_label / screen_timeout / timeout_summary | Use a measured row for the slider and contrasting centered readout spanning label and track; reserve roughly a quarter of its usable width for the readout. Keep show_value:false and bind the box to the exact same preview expression. On 144p avoid the current competing half-width fields if the track cannot reach its 120 px minimum: place brightness above timeout. On 640 align the timeout summary with its own field. Keep timeout's exact 0–3600, step-15 number_input and a compact readable 0 = never label. | Makes the track operable and the timeout interpretation unambiguous without replacing exact entry or introducing a second setting source. Proposal 2: switch · accept | reduce_display_motion / sound_enabled | Use full named switch rows with compact spacing. On 800 place the two switches in an equal-growth horizontal row below the measured timeout group if translations fit; otherwise use two closely spaced rows. Retain one column on the circle and micro panel. Prefer Reduced motion over detached Motion and Reduced when possible. Preserve immediate settings.display.reduced_motion and settings.sound.enabled updates through the existing typed set_setting actions. | Makes Sound fully accessible and keeps both switches legible, unlike adding a separate modal preferences page. Proposal 3: alert · accept | display_card_note | Replace the unavailable-storage note with a small nonclosable warning reading Changes last until restart, visible only when settings.available is false. Keep the settings usable; use a short storage-unavailable title only on roomy layouts. | Prevents assumptions that settings survived a restart without consuming normal-state space. Proposal 4: scroll_area · accept | shared_title / sound_enabled | Use one labeled vertical settings viewport between the header and shell. Reduce excess interior margins before accepting overflow on 800; preserve complete labeled controls, a visible trailing cue and the right rail on the short bar. Keep both return_path semantics. | Makes offscreen Sound and timeout summary accessible without button-level scrolling or shrinking the input targets. Checks/uncertainties: Use the same screen.preview_brightness and range_brightness expression for track and readout. The slider minimum horizontal width is 120 px before allocating the readout and gaps. Check 5–100 in steps of five, genuine 80 versus fallback, and 100% fit. | Inspect drag versus scroll, release and cancellation, keyboard and encoder detents. change must only set preview; each intended commit writes display.brightness once and clears preview through the existing action ordering. Check delayed setting echoes and refusal. | Test timeout exact entry and 15-second steps from 0 to 3600, including 15, 60, 75 and 3600. Pair a concise zero-never label with the field, and format a nonzero subordinate second field with zero padding where shown. | Verify both full-row switch hit areas, reduced motion and Sound independently, immediate typed writes, storage false/missing/restored and no persistence claim while unavailable. | Compare menu/history entry and Back behavior, calling-package Stop, fixed bar rail, offscreen focus reveal on round and micro, resize with draft and all eleven operator consumers. Check native font sizes separately from Wasm. | The screenshot does not show storage failure, delayed or rejected writes, the history route or all shared host themes. The 80% fallback is authored, not evidence of a stored setting.

### Historical comparison or proposal — research-screen-comparisons.html #comparison-35
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-35). Historic evidence; reconcile actual current revision before acting.

Display: The shared Display route has a short-round layout that reserves more room for scrolling settings and keeps the timeout field compact. Earlier workflow shown on Display . Session transcript line 169666. Shared display settings reserve more room for their scrollable controls on small round panels. Before route demos/3d-printer/display-settings.yaml · source SHA-256 0fe9d5b48c2026a42f3ecf27b4a9c5fcb388ece6fdb528ab5bf084afd3f4182b After route examples/shared-screens/device-v1/responsive/display-settings.yaml · source SHA-256 5b17e3de21aa3d76fb1b130ff0d5b01e3d624f2b13027859a8a910e9a1c81a5f

### Historical comparison or proposal — panel-changes.html #ranked-12
Source: [panel-changes.html](../../../../docs/panel-changes.html#ranked-12). Historic evidence; reconcile actual current revision before acting.

Display: Preview brightness on the track. Release to save.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Panel settings · Display: Preview brightness on the track. Release to save.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S3 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R14-S3-F3: Display shows 80% brightness, zero timeout, Reduced off and Sound on; no settings changed.. See docs/research/shift-notes.html#ref-R14-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S6 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S6-F3: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S6-F4: Reduced motion switch visually on.; R17-S6-F6: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S6-F7: Readback and visible control retain changed preference on re-entry.; R17-S6-F8: Reduced motion switch visually off.. See docs/research/shift-notes.html#ref-R17-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S7 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S7-F3: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S7-F4: Sound switch visually off.; R17-S7-F6: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S7-F7: Readback and visible control retain changed preference on re-entry.; R17-S7-F8: Sound switch visually on.. See docs/research/shift-notes.html#ref-R17-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S9 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S9-F3: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S9-F4: Numeric entry keyboard displays typed 120.; R17-S9-F5: Timeout shows 120 s; Off after 2 min 0 s.; R17-S9-F7: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S9-F8: Readback and visible control retain changed preference on re-entry.; R17-S9-F9: Numeric entry keyboard displays typed 0.; R17-S9-F10: Timeout shows 0 s; Screen stays on.. See docs/research/shift-notes.html#ref-R17-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S10 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S10-F3: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S10-F4: Brightness reading and slider position show 55%.; R17-S10-F6: Display and sound view with brightness, timeout, reduced motion and sound; values shown.; R17-S10-F7: Readback and visible control retain changed preference on re-entry.; R17-S10-F8: Brightness reading and slider position show 80%.. See docs/research/shift-notes.html#ref-R17-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S14 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S14-F4: Display and sound view showing current timeout, brightness and switches.; R17-S14-F5: Reduced/Less motion switch visibly on.; R17-S14-F6: Sound switch visibly off.; R17-S14-F7: Reduced/Less motion switch visibly off.; R17-S14-F8: Sound switch visibly on.. See docs/research/shift-notes.html#ref-R17-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S15 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S15-F6: Display and sound view showing current timeout, brightness and switches.; R17-S15-F7: Changed setting retained in visible control and authoritative readback after navigation/reload.; R17-S15-F8: Reduced/Less motion switch visibly off.. See docs/research/shift-notes.html#ref-R17-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S16 actual operator navigation
Synthetic read-only browser preview cnc, 144p; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S16-F3: Display and sound view showing current timeout, brightness and switches.; R17-S16-F4: Actual scroll exposes intended control without activating it.; R17-S16-F5: Sound switch visibly off.; R17-S16-F6: Reduced/Less motion switch visibly on.; R17-S16-F7: Sound switch visibly on.; R17-S16-F8: Reduced/Less motion switch visibly off.. See docs/research/shift-notes.html#ref-R17-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S17 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S17-F3: Display and sound view showing current timeout, brightness and switches.; R17-S17-F4: Reduced/Less motion switch visibly on.; R17-S17-F6: Display and sound view showing current timeout, brightness and switches.; R17-S17-F7: Changed setting retained in visible control and authoritative readback after navigation/reload.; R17-S17-F8: Reduced/Less motion switch visibly off.. See docs/research/shift-notes.html#ref-R17-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S19 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845. R17-S19-F3: Initial Display timeout 0.; R17-S19-F4: Numeric keyboard displays 3600.; R17-S19-F5: Display reads 3600, Off after 60 min 0 s.; R17-S19-F6: Numeric keyboard displays 0.; R17-S19-F7: Display restores zero and Screen stays on.. See docs/research/shift-notes.html#ref-R17-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R22 astra-516-2: compact local preferences
At 800, both independent switches fit and preserve all other visible fields; bar unchanged. Actual local setting transitions and re-entry/restoration verified. No production edit, physical control, device detection or full locale/input qualification. Baseline dfbff33199882ee1b97cc72babc5b7c6fad76bdd87ed4130bbc7109e64dfc845; draft 6612dc82f2cdd49d0aafd6e922c1e56d3a1fc1820601a54e3c63071868337f8f. [Paired actual visuals and recordings](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r22-astra-516-2).
