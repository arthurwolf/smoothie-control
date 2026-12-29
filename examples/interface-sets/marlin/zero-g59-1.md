# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `marlin-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0f36ae1d2326c0164db76b25abea1f061117e485b385f198cf911e69400d784c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−431).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 212. The 800×480 G59.1 confirmation shows a clear consequence and separate XY/Z buttons, but the active-frame caption is small and Positions is as tall as the commands. At 360 the vertical choices fit. At 256×144 the stacked Active system block leaves Z partly beyond the scroll edge; the 640×172 bar similarly hides Positions. No reading does not itself explain why the pictured all-scope commands are muted. Proposal 1: key_value · revise | n8 / n9 | Use layout_mode:inline and tone:foreground on compact roots, retaining the known integer 1–9 conversion and explicit stale handling. If greater caption contrast is necessary, use separate authored foreground text in a row instead of globally changing key_value styling. Keep G59.1 in the title, consequence and each command. | key_value tone changes the value, not the muted internal label. Per-instance label-part styling is not documented as an authored property. Proposal 2: alert · revise | locked_work_offset / locked-work-offset | Preserve the capability warning; add a compact local reason for unavailable status, non-Idle, excluded job, missing eligible axes or z-only active-index mismatch. Show a generic work-coordinate pending lock separately. Attribute not-sent, refused, uncertain or accepted results to this confirmation only with verified identity and context. Keep unresolved outcomes visible. | session.work_coordinate_delivery is a shared channel, not proof of an outcome for G59.1 or a particular axis set. A pending state is not necessarily a warning. Proposal 3: stack · accept | origin_context / zero_choices / n13 | On 640×172 use a compact horizontal context and two equal growing action cells where the full axis names fit. On 800×480 reduce the visual dominance of Positions and strengthen disabled borders. Keep sequential action rows on round and micro if needed, with the effect sentence in normal foreground. Retain the XY-versus-pure-lathe-XZ filtering and Z-only scope. | Improves first-view visibility while retaining explicit independent commands rather than inventing Zero all. Proposal 4: scroll_area · accept | zero_choices / Positions | Keep the compact command body continuously scrollable below frame context when it overflows, with fixed Back/Home/Stop and complete focus reveal. Do not add page controls. | Makes the clipped Z and secondary Positions route reachable without shrinking their targets. Proposal 5: empty_state · additional | zero_choices when no command is visible | Use a small localized title only when the union of the original XY, Z and pure-lathe XZ visibility predicates is false. Differentiate missing Z configuration from unavailable axis observations where established; keep Positions and exits. | A missing command set should not look like an empty confirmation or silently imply a different axis. Checks/uncertainties: Test scope all and z, including active indexes 1,6,7,8,9, stale and fractional values. Only z scope requires known index 7. | Check Idle, timestamp, all active/transitioning job exclusions, capability, authorization and pending locks. Verify exactly one set_work_offset index 7 with the original configured XY, Z or XZ list; no combined all-axis operation. | Verify Positions pushes coordinate-g59-1.yaml, both entry histories restore scope and focus, and touch drag or physical traversal never triggers a write. | No enabled, lathe, z-only, expanded warning or delivery-correlation fixture is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/zero-g59-1.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #trial10
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#trial10). Historic evidence; reconcile actual current revision before acting.

Zero G59.1: My assessment Minor. Centering the active G54 value lines it up with the choices above. It was already paired with its caption, and the shorter display still hides it. I would prioritize bringing that value into view. Kilo Centers "Reported active system" with "G54" as a complete caption/value pair, making the active system reading more legible than the separated label in the original.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
