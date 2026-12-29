# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `marlin-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `70b4ecce71d9145cf154a71f69d7aea76eb9fa9aa1f5ae8fb8f25be08e24cb8e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `coordinate-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−24).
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

Catalogue case 214. The G59.3 review retains the correct destination name throughout the displayed effect and commands. At 800×480 the Positions strip is visually as important as the two gray origin commands. At 360 the vertical layout fits; at 256×144 and 640×172 the stacked context consumes enough height to move Positions below the first view. A separate active-frame observation is useful, especially for the upper valid index 9. Proposal 1: key_value · revise | n8 / n9 | Constrain the pair width beside the consequence on 800 and the bar, set layout_mode:inline and tone:foreground, and preserve authored text where the label needs stronger contrast. Validate known integer 1–9, mapping 9 to G59.3, distinguishing stale and absent reports without substituting the destination. | key_value's inline layout uses space_between and a muted caption; adjacency and stronger caption contrast cannot be assumed from tone. Proposal 2: alert · revise | locked_work_offset / locked-work-offset | Use a nonclosable local alert for a verified controller or job blocker, compact wrapping text if the alert cannot fit, and a scoped reason when z requires active G59.3. Keep the shared pending lock generically labeled. Show correlated outcomes separately only where supported; do not infer zeroing from acknowledgement. | No target-specific work-coordinate response binding is supplied. A single warning for absent axes must not be attributed to a machine-state failure. Proposal 3: stack · accept | origin_context / zero_choices / n13 | At 640×172 trial a shared context row and two equal growing command cells, using the full G59.3 and axis names. Keep the complete vertical choices on round when narrower. At 800×480 let Positions read as a smaller navigation link and strengthen the consequence and disabled-action borders. Do not generate a combined all-axis request. | Improves visibility of Z while preserving the correct conditional action sets and separation from navigation. Proposal 4: scroll_area · accept | Zero G59.3 Z / Positions | Keep a single vertically scrollable body for overflowing choices and Positions, with fixed exits and a visible trailing cue. Preserve selection and scope after temporary navigation. | Retains reachability at 256×144 without compressing the button captions or obscuring their consequence. Proposal 5: empty_state · additional | zero_choices | When the final union of XY, Z and the exclusive-lathe XZ alternatives is empty, show a small title such as No eligible axes, or a verified Z-specific mapping reason. Keep Positions and the shell usable. | Explains the no-command branch without presenting a misleading disabled completion control. Checks/uncertainties: Compare all and z with known 9, known 8, 10, fractional, stale and null active values. Preserve all-scope independence from active selection. | Check remapped XY/Z IDs, missing axes and pure-lathe versus mixed-role restrictions. Require index 9 and exactly the chosen axis IDs for each eligible set_work_offset. | Verify capability, Idle, positive timestamp, all excluded job phases, pending and host authorization. No write on inspection, scrolling, Back or reconnect. | Use physical focus and touch to reach Positions on micro and bar; verify coordinate-g59-3.yaml and scope/focus restoration. | Enabled, z-only, alternate-profile and delivery states are unseen. Neither multiselect nor a grouped selector supports the live per-command conditions without changing confirmation semantics.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
