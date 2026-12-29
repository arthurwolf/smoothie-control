# Manual movement — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `machine-v1-common-motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2c7b379c048348579cefdb7e412a128c83bae33de314477ea77b421988e1a47e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Manual movement hub leading to jogging each axis, homing, work coordinates, Z offset and probe.

- Root kind: `container`.
- Component/node kinds in current source: `button` (138), `navigate` (129), `container` (89), `text` (63), `back` (9), `icon` (8), `axis_jog_steps` (3), `axis_pad` (3), `z_control` (3).
- Current visible labels from authored roots (sample, not a render): `Manual movement`, `Jog X`, `Jog Y`, `Jog Z`, `Jog A`, `Jog B`, `Jog C`, `Reference`, `Work system`, `Probe`, `Exact preset`, `Fine · 0.01 mm`, `Coarse · 1 mm`, `Back`, `XY map`, `Absolute move`.
- Addressable binding references (sample): `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `(machine.configured_axes.X ?? "x")`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Exact Y" : "Exact"`.
- Current variant roots: 8 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_width": 720, "min_height": 360, "shape": "rect", "priority": 30}`; `{"min_width": 560, "min_height": 440, "shape": "rect", "priority": 31}`; `{"min_width": 720, "min_height": 440, "shape": "rect", "priority": 35}`; `{"max_height": 240, "min_height": 160, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 37}`.

Authored navigation examples:
- Laser: Laser workflow > [Move] Manual movement
- Plotter: Plot workflow > [Prepare] Drawing preparation > [Media] Align media > [Motion] Manual movement
- Plotter: Plot workflow > [Prepare] Drawing preparation > [Pen] Pen and media > [Motion] Manual movement

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/motion/motion-step-menu.yaml`, `shared/machine-v1/common/absolute-move.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (6, not a reachability claim): [home.md](../../../interface-sets/laser/home.md), [prepare.md](../../../interface-sets/laser/prepare.md), [home.md](../../../interface-sets/plotter/home.md), [media-load.md](../../../interface-sets/plotter/media-load.md), [pen.md](../../../interface-sets/plotter/pen.md), [prepare.md](../../../interface-sets/plotter/prepare.md).

Shared body for 2 explicit aliases: [laser/motion.yaml](../../../interface-sets/laser/motion.md), [plotter/motion.yaml](../../../interface-sets/plotter/motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+4488/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−58).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+63/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+145/−21).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3870/−4540).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 19:16:48.6502807600 examples/shared-screens/machine-v1/common/motion.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n11 'Move' [grow=1 basis=0] ['shared/machine-v1/common/motion.yaml']

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 129. The 800×480 handwheel view has a consequential inconsistency: Waiting for status and four No reading rows coexist with Z 30.00 mm inside a disabled Z control. The XY pad, its small corner selectors and the Z step bank occupy most of the body, leaving only part of Jog X above the fixed Exact/XY map utilities. The round and 256×144 roots instead show navigation buttons; the 640×172 bar has XY map at the top and a partial Work system row at the scroll edge. Preserve these different interaction models, not just their appearance. Proposal 1: key_value · revise | motion_position_x through motion_position_c | Use direct validated axis_slots bindings for configured X–C pairs with signed values and actual units. For Z, render the control only in the valid mapped current-mm branch or correct its reusable fallback behavior; render a noninteractive Z stale/no-reading replacement otherwise. Never substitute zero. Keep the separate visibility and safety gates, including travel, feed and min_z checks, and name the frame only when verified. | z_control expands its readout to bound value ?? at(machine.axes, axis).value. Binding null cannot suppress an unvalidated numeric fallback. key_value's mono value also caps at 80 characters and does not choose a coordinate frame. Proposal 2: alert · accept | Active axis / Jog unavailable | Use small nonclosable local alerts for blocked XY and Z, replacing duplicate reason text. Distinguish absent mapping, stale axis by name, invalid mm reading, waiting status, job lock and denied capability. Keep active-axis text when permitted. Require non-null known readings and verified freshness in addition to existing guards; preserve all request-side checks. | Explains why movement is blocked without implying all axes are unavailable. Proposal 3: stack · revise | motion_xy_wheel / motion_z_control / Current position | Keep the large 260px or medium 200px pad square at its authored size, with the Z column centered in a separate group. Compact passive reading gaps and reserve a usable navigation viewport. Derive Exact's caption from the same eligible axis expression as its push, preserving entry=exact, disabled missing-Y behavior and no invented fallback. Maintain hidden Home hubs and the fixed utilities. | Stretching a fixed square axis_pad can distort hit correspondence. Exact's selected-Y expression takes priority even if Y disappears; its gate currently disables the route rather than authorizing a fallback. Proposal 4: scroll_area · accept | Jog X through Coarse · 1 mm | Use a single labeled filling area for the overflow links, with visible scroll cue; keep fixed controls outside and avoid a second same-axis scroller. Compact rows depend on visible axes only. | Reaches later preparation links without paging or shrinking touch targets. Checks/uncertainties: Use laser and plotter fixtures for XY, X/Z-only, missing/remapped axes and rotary A–C, zero, negative and stale X/Y/Z. Verify outer gates require non-null fresh known mm readings, timestamp, Idle/Jog, job exclusions and jog capability. | Check pad rings ±0.1/1/10, feed 300 and encoder detent limits; Z direct steps feed 60, max 10, confirm_above 10. Verify capped configured feed and travel bounds. Arm-only or missed presses are not movement outcomes. | Keep pad presses isolated from scrolling gestures. Check XY map, all axis links, Reference, conditional Probe, Exact preset, Fine and Coarse; test key/rotary/joystick focus, Back and resize. | Actual freshness, service guards and panel hit geometry are unverified. The historical joystick proposals for absolute movement and Motion use release-to-jog semantics and literal axis IDs, not an equivalent replacement.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion.yaml: 3.49-inch bar, landscape laser/motion.yaml 10 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion.yaml: 3.49-inch bar, landscape plotter/motion.yaml 8 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion.yaml: 2.41-inch laser/motion.yaml 21 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion.yaml: 2.41-inch plotter/motion.yaml 19 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion.yaml: 1.85-inch round laser/motion.yaml 12 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion.yaml: 1.85-inch round plotter/motion.yaml 10 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion.yaml: 3.49-inch bar, portrait laser/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion.yaml: 3.49-inch bar, portrait plotter/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion.yaml: 5-inch laser/motion.yaml 21 5.0 x 5.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion.yaml: 5-inch plotter/motion.yaml 19 5.0 x 5.0

### Historical comparison or proposal — astra-screen-design.html #motion-3-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#motion-3-0). Historic evidence; reconcile actual current revision before acting.

A compact jog grid with a readable setup list: Now fully in view — Travel positioning Manual movement starts with choosing an axis. Center the paired jog tiles and tighten their grid so setup actions appear sooner on square displays. Use smaller inline labels for the longer setup actions to avoid the awkward stacked Work coordinates icon and clipped positioning labels. On narrow portrait displays, let the action rows absorb unused space above Back, Map and Stop. On wide panels, reduce list gaps while retaining button height and left-aligned scanning. Keep round, micro landscape and dedicated action-rail layouts unchanged. The large sidebar gets a centered state and an inline progress reading. The supplied frames do not establish live axis values, conditional movement-pad visibility, focus reveal, alarm states or rail continuity between destinations. Check companion frames and populated fixtures, including additional configured axes. Verify unpictured roots and the Universal Large eligibility threshold above 800 × 600 separately from the generator minimum of 600 × 400. Related wide-screen columns would require structural changes beyond this patch.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../../docs/research/screen-reviews/laser/motion.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion.yaml: # Motion Source is `examples/interface-sets/laser/motion.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `f026f7b4046a6ed4a237a18de811bd7dd9e1a1b8bf04abd79fbeccd5ee9caf75`). The historical title truncates. Fine positioning, Travel positioning and Jog X fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `b3389f8e94a04037b342fb1deb7cba9ac668852d386443083e46d9826b9b4e65` for laser. The initial viewport is byte-identical to the frame documented in the [plotter motion review](../plotter/motion.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `655dc57e6e0a2f32a76a990dd383deee79c552f640a0a8a1141be721925c7224`. Four movement destinations fit, and Jog Z starts at the scroll cue.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../../docs/research/screen-reviews/plotter/motion.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion.yaml: # Manual movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d2f7420608a45b91298798a95a22eb948e5b30c09d920e2fdcd3d509f79e01a3`). The heading truncates. Fine positioning, Travel positioning and Jog X fit. The following link meets the historical marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `b3389f8e94a04037b342fb1deb7cba9ac668852d386443083e46d9826b9b4e65` for plotter. All nine manual movement links fit above Back and Stop. No control was activated. The [isolated browser text-width replay](../shared-causes.md#compact-review-job-reported-state) checks this route at 256×144 and 1280×720. Its visible initial labels remain legible with the shared rounding correction. ### Historical compact initial viewport Browser replay JPEG SHA-256 `ff0e120c2b8655c6baf3cde87195790c769bb359a56632d700e4dc9bc5e5921d` for plotter. The first four movement links fit. Jog Z reaches the scroll edge above the fixed footer. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 2c7b379c048348579cefdb7e412a128c83bae33de314477ea77b421988e1a47e. R19-S4-F2: Wide manual movement; jog disabled.. See docs/research/shift-notes.html#ref-R19-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S10 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 2c7b379c048348579cefdb7e412a128c83bae33de314477ea77b421988e1a47e. R19-S10-F2: Manual movement with jog disabled.; R19-S10-F9: Movement.. See docs/research/shift-notes.html#ref-R19-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S12 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 2c7b379c048348579cefdb7e412a128c83bae33de314477ea77b421988e1a47e. R19-S12-F2: Movement list, reference link.; R19-S12-F5: Movement list.. See docs/research/shift-notes.html#ref-R19-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S2 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 2c7b379c048348579cefdb7e412a128c83bae33de314477ea77b421988e1a47e. R22-S2-F2: Movement menu, two axes.; R22-S2-F5: Back to movement.. See docs/research/shift-notes.html#ref-R22-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S8 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 2c7b379c048348579cefdb7e412a128c83bae33de314477ea77b421988e1a47e. R22-S8-F2: Manual movement.; R22-S8-F5: Movement.. See docs/research/shift-notes.html#ref-R22-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S9 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 2c7b379c048348579cefdb7e412a128c83bae33de314477ea77b421988e1a47e. R22-S9-F2: Manual movement three axes.; R22-S9-F5: Movement.. See docs/research/shift-notes.html#ref-R22-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M177 safety-sensitive laser swipe replay
Original synthetic 800 × 480 coordinates, exact native engine and exact browser pointer adapter. Normalized core scroll 4/4 and adapter geometry/wheel targeting 8/8, stable Jog Y and Back, zero movement intents. Direct raw-core bypass and forced blank DOM-target counterfactual do not scroll; a subsequent fresh tap emits an intercepted synthetic jog, never delivered. Actual frame start target is Jog X button n36. Real compositor hit testing remains open and no physical machine test is authorized. [Exact replay and limitations](../../../../docs/research/shift-notes-iris-20261224/M177-LASER-RAW-HOST-CLOUD-20261229.json). No shared source changes.

### 2026-12-29 · M179 Exact eligibility
Twenty-one passive native runtime cases preserve Exact slot and enable guard across fresh, stale, unavailable, unmapped and recovered observations. Six disabled cases currently show generic Exact. Isolated candidate makes reason visible (Exact · no axis data) without moving the slot or changing guards; selected Y-specific branch not exercised. No motion or navigation activation, source adoption and pixels pending. [Replay and exact patch](../../../../docs/research/shift-notes-iris-20261224/M179-EXACT-ELIGIBILITY-CLOUD-20261229.json).

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.
