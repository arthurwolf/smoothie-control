# Readings and controls — screen design history

**Source:** [overview.yaml](overview.yaml) · ID `machine-v1-information-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cee06aae10a6d2d2c6aab20bbe68565b07298a3d623044a997984a3b9633e169` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of read-only machine observations (axes, temperature, fan, spindle, probe, configuration).

- Root kind: `container`.
- Component/node kinds in current source: `button` (64), `navigate` (56), `container` (49), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Readings and controls`, `Axis positions`, `Temperature controls`, `Cooling fan`, `Spindle`, `Probe and reference`, `Detect machine`, `Back`, `Stop`, `Temperature`, `Probe`, `Machine readings`, `Readings`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Machine observations] Status > [Details] Readings and controls
- CNC: CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Readings and controls] Readings and controls
- CNC: CNC operating modes > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls

Outgoing authored navigation targets (sample): `axis-info.yaml`, `temperature.yaml`, `shared/machine-v1/outputs/fan.yaml`, `spindle.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (9, not a reachability claim): [workspace-guide.md](../../../interface-sets/cnc/workspace-guide.md), [workspace-guide.md](../../../interface-sets/laser/workspace-guide.md), [status.md](../../../interface-sets/lathe/status.md), [workspace-guide.md](../../../interface-sets/lathe/workspace-guide.md), [workspace-guide.md](../../../interface-sets/plotter/workspace-guide.md), [workspace-guide.md](../../../interface-sets/universal/workspace-guide.md), [status.md](../common/status.md), [workspace-guide.md](../common/workspace-guide.md), [health.md](../diagnostics/health.md).

Shared body for 9 explicit aliases: [cnc/observation-center.yaml](../../../interface-sets/cnc/observation-center.md), [laser/observation-center.yaml](../../../interface-sets/laser/observation-center.md), [lathe/observation-center.yaml](../../../interface-sets/lathe/observation-center.md), [marlin/observation-center.yaml](../../../interface-sets/marlin/observation-center.md), [plotter/observation-center.yaml](../../../interface-sets/plotter/observation-center.md), [printer/observation-center.yaml](../../../interface-sets/printer/observation-center.md), [prusa/observation-center.yaml](../../../interface-sets/prusa/observation-center.md), [smoothie-glcd/observation-center.yaml](../../../interface-sets/smoothie-glcd/observation-center.md), [universal/observation-center.yaml](../../../interface-sets/universal/observation-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2662/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+90/−261).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+75/−50).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+44/−33).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 84. The 800×480 six-item grid is a strong baseline, with distinct centered device symbols and complete captions. At 360 the single-column order fits, although Detect machine is heavier than the peers. The 256×144 grid sensibly shortens Temperature controls and Probe and reference. On 640×172 all six fit but their small left-aligned icons and captions occupy little of each tall tile. Despite the historical read-only description, several links lead to operating controls. This is neither an editable setting list nor a place for five device readouts with invented availability. Proposal 1: stack · accept | n6–n11 observation destinations | Preserve all six visibility conditions and push targets. Use wrapping equal-growth peers with usable minimums on wide roots; pack two, three, four or five visible links without empty rows. Keep the 360 single-column order and regularize Detect machine's weight. On 640×172 center icon and caption in each tall cell and refit all page peers together. Retain one-column or continuous overflow fallback when a translated caption cannot fit. | Makes sparse configurations and the short landscape layout as usable as the six-link reference without hiding tasks behind a menu. Proposal 2: heading · revise | n4 Readings / Machine readings | Retain complete existing titles on roots where they fit. Trial an explicitly centered h3 with the verified eye asset only on horizontal roots that currently lose the controls distinction. Keep the full task name in accessibility metadata when using a measured abbreviated title. Preserve rotated text on the bar and give shortened Temperature and Probe buttons their full accessible destination names. | The shown 144p and round titles already convey Readings and controls. A new h3 heading adds an 18 px icon and 8 px gap and cannot preserve the existing rotated title or short_text behavior automatically. Checks/uncertainties: Check all feature combinations, including no peripherals, extruder-only, bed-only, fan-only, probe-only, spindle-only and mixed profiles. Axis positions and Detect machine remain available; no false empty screen or bypass is justified. | Verify local axis-info.yaml, temperature.yaml and spindle.yaml resolve for each of the nine hosts. Preserve the shared fan, probe and discovery pushes. Confirm the fan route resolves a legitimate default slot when invoked without an explicit fan argument. | Compare sparse grids using measured minimum widths and source-order wrapping, including an odd final item. Inspect longest translations, icon fit, subtle borders, header clearance and round chords across all four sizes. | Test touch, keyboard, encoder, joystick and two-button activation, returning to the same route after capability changes and resize. Navigation itself must not issue output or movement requests. | Only an all-features CNC sample is visible. Host-specific route eligibility, implicit fan argument defaults and sparse layout behavior need verification.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observation-center.yaml: 2.41-inch cnc/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observation-center.yaml: 2.41-inch laser/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/observation-center.yaml: 2.41-inch lathe/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observation-center.yaml: 2.41-inch marlin/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observation-center.yaml: 2.41-inch plotter/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observation-center.yaml: 2.41-inch printer/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observation-center.yaml: 2.41-inch prusa/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observation-center.yaml: 2.41-inch smoothie-glcd/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observation-center.yaml: 2.41-inch universal/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observation-center.yaml: 1.85-inch round cnc/observation-center.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observation-center.yaml: 1.85-inch round laser/observation-center.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/observation-center.yaml: 1.85-inch round lathe/observation-center.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observation-center.yaml: 1.85-inch round marlin/observation-center.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observation-center.yaml: 1.85-inch round plotter/observation-center.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observation-center.yaml: 1.85-inch round printer/observation-center.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observation-center.yaml: 1.85-inch round prusa/observation-center.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observation-center.yaml: 1.85-inch round smoothie-glcd/observation-center.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observation-center.yaml: 1.85-inch round universal/observation-center.yaml 8 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observation-center.yaml: 3.49-inch bar, portrait cnc/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observation-center.yaml: 3.49-inch bar, portrait laser/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/observation-center.yaml: 3.49-inch bar, portrait lathe/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observation-center.yaml: 3.49-inch bar, portrait marlin/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observation-center.yaml: 3.49-inch bar, portrait plotter/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observation-center.yaml: 3.49-inch bar, portrait printer/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observation-center.yaml: 3.49-inch bar, portrait prusa/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observation-center.yaml: 3.49-inch bar, portrait smoothie-glcd/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observation-center.yaml: 3.49-inch bar, portrait universal/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s25
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s25). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observation-center.yaml: Observed machine state: A shorter axis label fits beside its icon without touching the opposite edge. The eye marks observation and the configuration label fits its column.

### Historical comparison or proposal — astra-screen-design.html #observation-center-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#observation-center-0-3). Historic evidence; reconcile actual current revision before acting.

One destination per row on narrow displays, live status at a glance on large ones: Temperature controls · 81 × 186 → 166 × 91 px The observation center should make choosing a machine reading immediate while keeping Back and Stop accessible. The narrow portrait grid wastes vertical space while truncating destination names. Turning each pair into two full-width rows gives all six destinations equal room, with centered stacked icons and labels. Large layouts get a compact horizontal state and progress readout, preserving the full job filename width and exposing more navigation. Inline destination icons and shorter minimum rows make all six destinations fit the pictured 800 × 480 layout without scrolling, while retaining scrolling for shorter panels. The unpictured large fallback receives the same treatment. The square, normal landscape, round and horizontal rail layouts retain their existing structure. The 256 × 144 grid still risks truncating long names, and the unpictured short rectangular and small round roots need rendered checks before changing their geometry. The narrow portrait title lacks a symbol, which requires a structural change. Verify rail continuity with companion destination frames, observation refresh and configured device coverage with populated and alarm fixtures, and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum. These presentation edits preserve bindings, wording, navigation and safety behavior. All changes remain unverified until rendered.

### Historical comparison or proposal — screen-layout-trials.html #saved33
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved33). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observation-center.yaml: Machine observations: A two-column grid had left-aligned text floating in tall cells. Stack each icon and label in the center.

### Historical comparison or proposal — screen-layout-trials.html #saved33
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved33). Historic evidence; reconcile actual current revision before acting.

Machine observations: A two-column grid had left-aligned text floating in tall cells. Stack each icon and label in the center.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/cnc/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observation-center.yaml: # CNC Observation Center Reviewed the historical initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). The round header truncates to “Observed…” and the historical marker covers part of Spindle. The compact marker overlaps the edge of Probe input. Landscape shows all six navigation actions. See the [shared findings](../shared-causes.md). Alternate themes, focus, scrolled, disabled and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/laser/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observation-center.yaml: # Observation center The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `3bd1f5d8f267fdbe2a7d99ba1834478bb73d7a54e2a97ec13ac01a6b4f9fb8ce` | [Reviewed frame](../plotter/observation-center.md) | Historical 144p browser replay JPEG SHA-256 `c9f58cbfce253aeb9b14376b5d3ef819389350b4a7f2b43e9fca942ab3882d41` for laser. The initial viewport is byte-identical to the frame documented in the [plotter observation-center review](../plotter/observation-center.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `a55dd5423512438392ff23dcf070642328ff1658190ee6f97079fdc1f76ef6b3` for laser. The initial viewport is byte-identical to the frame documented in the [marlin observation-center review](../marlin/observation-center.md). Interaction is tracked separately.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/lathe/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/observation-center.yaml: # Observation center Source is `examples/interface-sets/lathe/observation-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `b8928ed16adb402bdf20ac17251fe5c13729dbd9c5b41b4481213b4498040b5b`). The historical title truncates. The axis reference, thermal and cooling links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `2148e3a090471cd1a753b7792465e5d3a7b348c9ede9187712a68d6579ec94eb`. Four observation destinations fit. Probe input starts at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `e2d17d90c7d9769f4b122e1d18b8c0f00d882a54d6278bcfb1d3263e03024d20`. All six observation destinations fit.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/marlin/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observation-center.yaml: # Observed machine state Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2dca4ec7115bd2d84e4f3504641cbddb9a539dd89ffb2858aae369d54734879a`). The header ends at “Observed…”. Axis positions and reference, Thermal outputs, and Cooling fit. More observations require scrolling. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. Four observation destinations fit, with Probe input at the lower clip and a visible scroll cue. No control was activated. JPEG SHA-256 `425c2ba538626e9729acafe186de2e3bba19746deecd5e1845b0cebb749051af`. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/observation-center.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `a55dd5423512438392ff23dcf070642328ff1658190ee6f97079fdc1f76ef6b3`.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/plotter/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observation-center.yaml: # Observed machine state Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3bd1f5d8f267fdbe2a7d99ba1834478bb73d7a54e2a97ec13ac01a6b4f9fb8ce`). The header ends at “Observed…”. Axis positions and reference, Thermal outputs, and Cooling fit. More observations require scrolling. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/observation-center.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `a55dd5423512438392ff23dcf070642328ff1658190ee6f97079fdc1f76ef6b3`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c9f58cbfce253aeb9b14376b5d3ef819389350b4a7f2b43e9fca942ab3882d41` for plotter. The first four observation links fit. Probe input begins at the scroll edge above the fixed footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/printer/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observation-center.yaml: # Observation center Source is `examples/interface-sets/printer/observation-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2aff7dd22737a33a59c14725be0caa1274e1b1f82b7e791f02ec4de9ccc09163`). The two-line title and first three links fit, including the wrapped axis reference link. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `1910231fbfaa1e488ab495685e82e65ea14f7438637d7b0c3b4dfb7aece7ff9b`. Four destinations fit. Probe input begins at the scroll cue. Historical desktop Printer browser replay JPEG SHA-256 `05c95b40e64e217d856da60e6c06763790b38d113861c71998dcd44324a7cc85`. All six observation destinations fit.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/prusa/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observation-center.yaml: # Observed machine state Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e4ce7394748478e06dcaa88f2be7ca85064f10232214a2654de150f9e38f1b12`). The header ends at “Observed…”. Axis positions and reference, Thermal outputs, and Cooling fit. More observations require scrolling. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../marlin/observation-center.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `425c2ba538626e9729acafe186de2e3bba19746deecd5e1845b0cebb749051af`. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/observation-center.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `a55dd5423512438392ff23dcf070642328ff1658190ee6f97079fdc1f76ef6b3`.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/smoothie-glcd/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observation-center.yaml: # Observed machine state Historical round browser first frame at 360×360 with the synthetic profile (JPEG `9f152d9b9afc5a5b539d228f441a67822ad78a926d91031a3d373d970332907c`). The header ends at “Observed…”. Axis positions and reference, Thermal outputs, and Cooling fit. More observations require scrolling. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. All six observation destinations fit with the footer. No control was activated. JPEG SHA-256 `a55dd5423512438392ff23dcf070642328ff1658190ee6f97079fdc1f76ef6b3`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `834414f8bfe2095a564530780bd458f200d5380ea0540a94beb3042cd8a0aea8` for smoothie-glcd. The first four observation links fit. Probe input begins at the scroll edge above the fixed footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../../docs/research/screen-reviews/universal/observation-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observation-center.yaml: # Observation center Source is `examples/interface-sets/universal/observation-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `70f23171db262f6f4043b11c524d559e7f4b02c02dafd578c4fc58e24fff9186`). The two-line title and first three links fit. The axis reference caption wraps cleanly. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `2e7d5497b7762123bc585d812d4045cd3d03bd237245d09fd998089cbfc75cb6`. Four destinations fit. Probe input begins at the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `05c95b40e64e217d856da60e6c06763790b38d113861c71998dcd44324a7cc85`. All six observation destinations fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
