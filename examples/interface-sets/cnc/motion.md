# Manual movement — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `cnc-motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `33974850074c4f4e95179a3bd685df0f15964a636243047640793b7e99f0c36b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Manual movement hub leading to jogging each axis, homing, work coordinates, Z offset and probe.

- Root kind: `container`.
- Component/node kinds in current source: `button` (147), `navigate` (138), `container` (90), `text` (63), `back` (9), `icon` (8), `axis_jog_steps` (3), `axis_pad` (3), `z_control` (3).
- Current visible labels from authored roots (sample, not a render): `Manual movement`, `Jog X`, `Jog Y`, `Jog Z`, `Jog A`, `Jog B`, `Jog C`, `Reference`, `Work system`, `Z offset`, `Probe`, `Exact preset`, `Fine · 0.01 mm`, `Coarse · 1 mm`, `Back`, `XY map`.
- Addressable binding references (sample): `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `(machine.configured_axes.X ?? "x")`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Exact Y" : "Exact"`.
- Current variant roots: 8 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_width": 720, "min_height": 360, "shape": "rect", "priority": 30}`; `{"min_width": 560, "min_height": 440, "shape": "rect", "priority": 31}`; `{"min_width": 720, "min_height": 440, "shape": "rect", "priority": 35}`; `{"max_height": 240, "min_height": 160, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 37}`.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Motion / offsets] Manual movement
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Move axes] Manual movement

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/z-offset.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/motion/motion-step-menu.yaml`, `shared/machine-v1/common/absolute-move.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+981/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−6).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4383/−537).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+234/−441).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−58).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+68/−62).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+155/−22).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3973/−4748).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - Source pointers named by the page: `examples/interface-sets/generate.py:1389–1396` (Exact from first available axis), `cnc/motion.yaml:2800–2815`, `shared-screens/machine-v1/common/motion.yaml:2673–2693`; `generate.py:1153` + `laser/laser-focus.yaml:97–115` (Z origin argument); `design_system.py:947–960` (Pause limited to cnc/printer/laser). Line numbers may have moved.
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - Source pointers: `generate.py:1389–1396` (Exact from first available axis), `cnc/motion.yaml:2800–2815`, `shared-screens/machine-v1/common/motion.yaml:2673–2693`; `generate.py:1153` + `laser/laser-focus.yaml:97–115` (Z origin argument); `design_system.py:947–960` (Pause limited to cnc/printer/laser). Lines may have moved.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 82. The 800×480 control root has a serious inconsistency: Waiting for status and No reading for X/Y/Z/A coexist with a numeric Z 30.00 mm. z_control's readout falls back to machine.axes regardless of freshness. Its XY wheel has tiny signed ring labels, and Jog X meets the lower scroll edge. At 360, 256×144 and 640×172 the screen is instead a navigation list with XYZ followed by a broad A row and independently fixed XY map. Do not replace those links with actuation. The historical joystick alternative changes release behavior and permits two requests; it is not equivalent. Proposal 1: key_value · revise | motion_position_x through motion_position_c; motion_z_control | Gate the entire z_control instance on a verified mapped current nonnull mm observation with positive timestamp, and supply its numeric value explicitly. Show a mutually exclusive disabled nonnumeric group with the reason otherwise. Keep its original additional enabled_when, feed, floor and limits. Use inline mono key_value for secondary readings only where they fit. Derive Exact's visible axis from the same guarded selection/fallback argument. | Binding null to z_control.value will still read the mapped machine.axes value; key_value cannot turn the Z control into an unavailable state. Exact's current label can omit its fallback axis. Proposal 2: alert · revise | n9 Active axis; n11/n14 Jog unavailable; motion_x_steps | Retain enclosing enabled_when and require effective descendant gating for every input. Evaluate both XY observations and Z independently, including null, stale and verified feed availability. Keep normal waiting quiet; use local warning alerts for established issues, not inferred denial. Verify radial X's own component gates. If parity is absent, block the affected control until corrected rather than weakening checks. | The expansion accepts Idle or Jog, despite prose saying Idle only. axis_pad and z_control disabled props are not bindable. Missing travel limits do not uniformly disable linear motion. The clearance text currently checks stale X but not Y. Proposal 3: scroll_area · revise | Jog X through Coarse · 1 mm | Keep the pad in a non-scrolling control region with its established square geometry, or compare a measured 200 px variant without sacrificing usable rings. Use one separately bounded, named vertical viewport for secondary links with fade:false when the runtime cue is present. Preserve Exact/XY map and exits; use distinct verified assets for Probe and Z offset. | Reducing right-column spacing alone cannot free vertical space below a 260 px square pad. The pad press event can send before a drag is recognized. Proposal 4: stack · accept | Jog X/Y/Z/A/B/C compact buttons | Use equal growing axis peers in a wrapping stack with minimum hit widths. For four axes compare a two-by-two grid against the existing 3+1; retain grouped primary axes where that yields more complete visible tasks. Keep Y suppression and radial/longitudinal labeling, and keep axis push arguments unchanged. | Balances A with the other choices without inventing extra axes or turning navigation into jogging. Checks/uncertainties: Compare data freshness, selected encoder axis and actual pad/step/Z requests for mapped identities, travel boundaries, 300/60 feed caps, 0.1/1/10 and no Home. Test idle, Jog, active jobs, session/epoch changes, stale Y and no numeric fallback. | Verify encoder adjustments only when intentionally focused, touch press versus scrolling, and no movement on navigation. Test 0–6 axes, lathe and hybrid rules, Probe absence and last-link focus restoration. | The cause of the Z discrepancy, effective ancestor interlocks, physical pad precision and configured floor/confirmation policy cannot be established from the render.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/motion.yaml 12 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/motion.yaml 23 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/motion.yaml 14 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/motion.yaml 23 5.0 x 5.0

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-1
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-1). Historic evidence; reconcile actual current revision before acting.

Move axes workspace: Move axes gains a direct XY wheel and vertical Z steps on roomy panels. The operator can perform a routine jog immediately without first choosing a numeric editor. Session transcript line 585. On roomy rectangular displays, generated machine interfaces show the XY jog wheel and vertical Z control directly on the movement screen when the required axes and jog capability are available. Before route examples/interface-sets/cnc/motion.yaml · source SHA-256 5a205b975430209dee491bdb8d2b422be0eb68e637f7b616df2daeb310797d5d After route examples/interface-sets/cnc/motion.yaml · source SHA-256 06ac17bbcdffb3574c11f0935c754ecbfeb18f29ac59f014e245a16a0e6649cf Selected rendered-source diff

### Historical comparison or proposal — astra-screen-design.html #motion-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#motion-2-0). Historic evidence; reconcile actual current revision before acting.

A compact jog grid with a readable setup list: Now fully in view — Fine positioning, Travel positioning Manual movement starts with choosing an axis. Center the paired jog tiles and tighten their grid so setup actions appear sooner on square displays. Use smaller inline labels for the longer setup actions to avoid the awkward stacked Work coordinates icon and clipped positioning labels. On narrow portrait displays, let the action rows absorb unused space above Back, Map and Stop. On wide panels, reduce list gaps while retaining button height and left-aligned scanning. Keep round, micro landscape and dedicated action-rail layouts unchanged. The large sidebar gets a centered state and an inline progress reading. The supplied frames do not establish live axis values, conditional movement-pad visibility, focus reveal, alarm states or rail continuity between destinations. Check companion frames and populated fixtures, including additional configured axes. Verify unpictured roots and the Universal Large eligibility threshold above 800 × 600 separately from the generator minimum of 600 × 400. Related wide-screen columns would require structural changes beyond this patch.

### Historical comparison or proposal — screen-layout-trials.html #saved10
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved10). Historic evidence; reconcile actual current revision before acting.

Manual movement: The axes use the same icon. Make the distinguishing words easier to read in both columns.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../docs/research/screen-reviews/cnc/motion.md). Historic evidence; reconcile actual current revision before acting.

# CNC Motion Reviewed the initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). Round truncates Manual movement to “Manual…”, and the marker crosses Jog Y. Compact marker is next to Jog Z. Landscape shows all observed movement categories and actions. See the [shared findings](../shared-causes.md). Alternate themes, focused, scrolled, disabled and native states remain open where applicable.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S5 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 33974850074c4f4e95179a3bd685df0f15964a636243047640793b7e99f0c36b. R19-S5-F2: Manual movement, lower list obscured by scroll.; R19-S5-F3: Scroll reveals jog options.; R19-S5-F4: Scroll reveals Reference.; R19-S5-F5: Scroll reveals Z offset.; R19-S5-F9: Back to scrolled movement list.; R19-S5-F14: Back to manual movement.. See docs/research/shift-notes.html#ref-R19-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 33974850074c4f4e95179a3bd685df0f15964a636243047640793b7e99f0c36b. R19-S13-F2: Motion menu includes Probe.; R19-S13-F5: Movement.. See docs/research/shift-notes.html#ref-R19-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S3 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 33974850074c4f4e95179a3bd685df0f15964a636243047640793b7e99f0c36b. R22-S3-F2: Movement menu includes Probe.; R22-S3-F5: Back to movement.. See docs/research/shift-notes.html#ref-R22-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S4 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 33974850074c4f4e95179a3bd685df0f15964a636243047640793b7e99f0c36b. R22-S4-F2: Manual movement, jog not permitted.; R22-S4-F3: Scroll through axis links.; R22-S4-F4: Scroll reveals reference and work system.; R22-S4-F5: Scroll reveals Probe.; R22-S4-F8: Back to movement.. See docs/research/shift-notes.html#ref-R22-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S10 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 33974850074c4f4e95179a3bd685df0f15964a636243047640793b7e99f0c36b. R22-S10-F2: Movement menu.; R22-S10-F5: Back to movement.. See docs/research/shift-notes.html#ref-R22-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S11 actual operator navigation
Synthetic read-only browser preview cnc, long-bar-landscape; staged YAML SHA-256 33974850074c4f4e95179a3bd685df0f15964a636243047640793b7e99f0c36b. R22-S11-F2: Movement list above Probe.; R22-S11-F3: Bounded scroll seeks Probe; no machine commands.; R22-S11-F4: Bounded scroll seeks Probe; no machine commands.; R22-S11-F5: Bounded scroll seeks Probe; no machine commands.; R22-S11-F6: Bounded scroll seeks Probe; no machine commands.; R22-S11-F7: Bounded scroll seeks Probe; no machine commands.; R22-S11-F8: Bounded scroll seeks Probe; no machine commands.; R22-S11-F9: Bounded scroll seeks Probe; no machine commands.; R22-S11-F10: Bounded scroll seeks Probe; no machine commands.; R22-S11-F11: Scrolled list exposes Probe.; R22-S11-F14: Back to movement.. See docs/research/shift-notes.html#ref-R22-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.
