# Jog axis — screen design history

**Source:** [jog-axis.yaml](jog-axis.yaml) · ID `lathe-jog-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c4b3464badf3f0ae9fcc2e1a5b9f571d4acdfe5ad11e249e0c6a7ad77e4492f0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis (given as a parameter) by fixed steps. Check the step choice, position readout and the reason shown when jogging is unavailable.

- Root kind: `container`.
- Component/node kinds in current source: `button` (131), `container` (85), `navigate` (70), `text` (38), `axis_jog_steps` (36), `set_state` (28), `jog` (24), `machine_request` (24), `number_input` (24), `back` (9), `icon` (9), `stack` (6).
- Current visible labels from authored roots (sample, not a render): `Jog axis`, `Jog unavailable.`, `Manual movement`, `Back`, `Stop`, `Exact X`, `Exact X, current`, `Exact Y`, `Exact Y, current`, `Exact Z`, `Exact Z, current`, `Exact A`, `Exact A, current`, `Exact B`, `Exact B, current`, `Exact C`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `screen.precise_delta_x ?? 0`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `screen.precise_delta_y ?? 0`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `screen.precise_delta_z ?? 0`, `((machine.configured_axes ?? null) == null ? "a" : machine.configured_axes.A)`, `(machine.axis_slots.A.axis.unit ?? "") == "degree" ? "Move A by (°)" : "Move A by (mm)"`, `screen.precise_delta_a ?? 0`, `((machine.configured_axes ?? null) == null ? "b" : machine.configured_axes.B)`, `(machine.axis_slots.B.axis.unit ?? "") == "degree" ? "Move B by (°)" : "Move B by (mm)"`.
- Current variant roots: 8 selector records, including: `{"max_height": 159, "priority": 20, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.axes, ((machine.co`; `{"shape": "rect", "min_width": 320, "min_height": 160, "max_height": 199, "priority": 26, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : para`; `{"when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? nul`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 28}`.

Authored navigation examples:
- Lathe operating modes > [Move] Manual movement > [Jog X] Jog axis
- Lathe operating modes > [Prepare] Turning preparation > [Turning setup] Turning setup > [X · Radial] Jog axis
- Lathe operating modes > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Jog rotary axis] Jog axis

Outgoing authored navigation targets (sample): `motion.yaml`, `shared/machine-v1/common/stop.yaml`, `jog-axis.yaml`, `homing.yaml`, `shared/machine-v1/common/absolute-move.yaml`.

Direct incoming source references (4, not a reachability claim): [coordinate-center.md](coordinate-center.md), [jog-axis.md](jog-axis.md), [motion.md](motion.md), [turning.md](turning.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2695/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4393/−2684).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+154/−186).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1049/−1151).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+59/−51).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+33/−26).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1991/−1532).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-09 · Agent report (not independent verification), Claude 959b3cc0-6075-4b02-8bfc-a0dfb63d9a3e item 935178da-a07e-4e8c-821a-db9bf8e11e4d: The parameters have defaults, so missing arguments don't explain the empty renders. I'm tracing what the engine does for `lathe/jog-axis.yaml` to see where it stops producing a frame.
- 2026-12-09 · Session input (authorship unverified), Claude 9ba034a7-866d-43b2-b5af-aaa5b0fc309c item c4bfabe4-763d-4159-96f1-b9ad0ee8ce67: Just applied the regenerated screens in the live tree with `python3 examples/interface-sets/generate.py` (exit 0), confirmed it matches the verified candidate ({'same': 548}, no new/diff), `cnc/jog-axis.yaml` gone and `lathe/jog-axis.yaml` retained, git status shows 88 D / 108 M / 11 ??. The C++ edit, spec and test are made but nothing has been compiled or tested yet.
- 2026-12-15 · User request, Codex 01a27836-ce75-71b0-9071-6a22e739ab47: - Title-fix replacement applied in: `lathe/jog-axis.yaml`, `universal-small/jog-axis.yaml`, `shared-screens/machine-v1/motion/jog-axis.yaml`, `lathe/move-axis.yaml`, `universal-large/move-axis.yaml`, `shared-screens/machine-v1/motion/move-axis.yaml`. Other jog-axis.yaml files in the interface sets have no "Wait for Idle" string.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 159. The X/steps fixture shows disabled 0.1, 1 and 10 mm pairs and No status yet. At 800×480 the pairs stop growing before Reference X; 360 shows all three pairs but hides the mode switch below the fold. At 256×144 only 0.1 is fully visible, and at 640×172 the first two pairs fit alongside Exact and XY map. Overflow is preferable to making live motion targets tiny. axis_jog_steps already implements direct requests, signed accessible labels and travel checks. Historical button_group or stepper_input would instead select or edit a value. A joystick or axis_pad would change axis and gesture semantics. Proposal 1: axis_jog_steps · revise | n18, n25, n32, n39/n40, n47/n48, n55/n56 | Keep the existing component, steps, mapped axis and feed settings. On the 800 root center the measured three-row group or use the spare space for a separate live reading and blocker. Use existing part-theme support for disabled boundaries only after checking other consumers. Preserve the signed extension, exact amount/unit and accessibility; do not exceed the internal caps by assumption. | The component's internal pair rows have max_height 72, minimum 28 and gap 6. Increasing the root's growth cannot distribute the wide blank band to those rows. Its internal button style and signed icons are not per-instance props. Proposal 2: segmented_control · revise | jog_distance_mode | Use literal steps/exact items, label Distance entry, bind a separate mode key, and bindings.value derived from screen.precise_jog ?? (parameters.entry != 'steps'). On change update precise_jog from that key only. Use measured vertical orientation on the bar or retain the existing toggle where necessary. Preserve exact inputs, replace navigation, per-axis drafts and XYZ-only preset seeding. | A permanently visible two-segment control is useful but a blanket substitution costs width and creates a second mode state unless controlled explicitly. On the bar the existing narrow auxiliary column will not necessarily fit both labels horizontally. Proposal 3: key_value · accept | n3 / n4 Jog axis status binding | Keep the heading short and show a separately measured position pair in the main region, using the corresponding slot for valid mm and the current mapped machine-angle observation for degree axes. Show a concise independent blocker for no status, job, capability, state, unit, fresh angle, missing limits or feed. Never show a null value as a valid mm/degree measurement. | Makes the actual position distinguishable from the requested relative delta and keeps safety reasons legible on the rotated bar. Proposal 4: scroll_area · accept | axis_jog_steps and Reference X–C body | Use one vertical fill viewport with a clear overflow affordance, accounting only for the active axis and mode. Keep mode switching and exits outside where possible. On the bar, allocate the central width to paired steps and retain the auxiliary column. Ensure the last Reference link can be fully revealed. | Retains usable physical step targets rather than shrinking every pair to show three rows on 144p. Proposal 5: empty_state · accept | unavailable-reason / Manual movement | In the unavailable-axis root only, show a centered task-specific reason for waiting versus absent axis and connect the single action to the existing motion.yaml push. Do not bypass this state or offer motion under an unknown mapping. | Provides a useful correction path while retaining the requested axis identity. Checks/uncertainties: Check all 18 axis/entry cases, unavailable roots and invalid axis fallback; never label an unsupported axis Jog C. Verify pure-lathe Y/XY exclusions and configured aliases. | Compare ±0.1/1/10 direct requests with exact ±10 nonzero drafts at 0.01 resolution. Preserve linear feeds 300, Z and degree feeds 60, six-decimal caps, job exclusions, Idle/Jog and machine authorization. Test missing numeric readings and rotary timestamp/limits explicitly. | Test touch swipe without jog, physical traversal to Reference, mode changes without requests, positive preset seeding only on null XYZ drafts, resize, Back and session replacement. | The supplied exact linear guard does not visibly check travel bounds or nonnull position. Verify machine-service enforcement independently. Exact, rotary and enabled renders are absent.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #jog-axis-1-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#jog-axis-1-6). Historic evidence; reconcile actual current revision before acting.

Give signed jog steps the full height of the bar: Now fully in view — Home X On the 640 × 172 jog screen, move Exact and Map into a compact left column beside the signed steps. This recovers vertical space for Home while retaining the separate Back and Stop rail. On regular panels, give the step groups a share of spare height so Home and shortcuts no longer dominate the round screen. Center unavailable messages and their onward buttons without centering overflowing scroll containers. Keep the 144p layout and short rectangular variant unchanged because their movement area is already constrained. The supplied renders show only active-job X jogging. Verify step-widget growth, narrow portrait labels, large panels, exact-entry mode, other axes and unavailable states in companion renders. Check rail continuity across destinations, one-step Back from unavailable screens, live position refresh and configured step limits separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../docs/research/screen-reviews/lathe/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

# Lathe jog axis ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/babystep.md). SHA-256 `c51238e7074b5898f69e6d78f7e429556d59aba57226e530ed10951291c1988f`. Alternate states and interactions need separate evidence. Historical round Lathe browser replay JPEG SHA-256 `e7428b3995b6230ef312e54cd50b7de57aba0620fdf5459f64e8e76c46b804cd`. The capability-gated screen shows the unavailable explanation, Available tools, Back and Stop. Historical desktop Lathe browser replay JPEG SHA-256 `79ae5bde4ac56bec4a07446782524d268efff30b607fdb15d04a2c14fbf17268`. Unavailable explanation and Available tools fit above Back and Stop. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.

### 2026-12-29 · M182 exact editor focus geometry
27/27 across Universal Small, shared laser and lathe, nine sizes each: numeric field and Move both visible after focus, Move enabled only after explicit commit (never activated). Combined area exceeds unrelated control; individual priority remains unresolved in 12 compact cases overall. [Native evidence](../../../docs/research/shift-notes-iris-20261224/M182-EXACT-GEOMETRY-CLOUD-20261229.json). Pixel review open; no source changes.
