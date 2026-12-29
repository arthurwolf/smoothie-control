# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `prusa-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `32740e049023859ffe4a81f4103cca6c70afd7104eebe48fce7ad951096accf0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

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

Catalogue case 269. The G59.3 confirmation is identifiable on every supplied Prusa geometry. At 800×480 both zero actions are side by side and Positions is a very large helper. The 360 circle accommodates the full column. At 256×144 the first view cuts through Z at the overflow cue, and the 640×172 central strip gives much of its height to the stacked unknown frame. The operator needs complete axis combinations and the correct fixed target, not a new selection step. Proposal 1: key_value · accept | Active system | Use an inline foreground Active system pair on 256 and 640, retaining existing mapping through index 9 and explicit No reading. Display stale distinctly when reported; never use the fixed target as the fallback value. | Frees a line for the Z action and keeps the current versus edited frame unambiguous. Proposal 2: stack · accept | zero_choices | On 640 use equal growing command peers with zero basis, minimum usable width and visible gap. Preserve the 800 row and full-width narrow/round alternatives when needed for complete text. Count only visible commands. Reduce the helper's visual dominance and improve disabled boundaries. | Fits more complete commands while preserving named axis combinations instead of adding a selector. Proposal 3: alert · revise | locked_work_offset | Use a nonclosable warning or compact wrapped equivalent for the actual blocking predicate, retaining the original capability-condition threshold. Explain known active G59.3 only in scope z. Preserve separate output for any supported correlated refusal/uncertainty; never infer acceptance or completion from the button press. | Capability, job readiness, pending and a frame mismatch are different conditions. The session delivery key alone does not show which index or axes an outcome concerns. Proposal 4: empty_state · accept | zero_choices | Show a small No eligible axes state only when the combined final n10–n12 visibility predicate is false, retaining the title and Positions navigation. | Distinguishes scope/mapping incompatibility from a temporary command lock. Proposal 5: scroll_area · accept | Positions | Use a single labeled vertical fill viewport for the overflowing body and a clear scroll cue. Keep the shell exits outside and preserve coordinate-g59-3.yaml as a push, restoring scope, selection and offset on Back. | Maintains readable access to the complete lower action and helper without paging. Proposal 6: label · additional | n6 | Use foreground body wording Zero chosen G59.3 axes here, or Zero G59.3 Z here for the z parameter, before the command group. Keep Positions visually separate. | Preserves the effect and frame while freeing space for the short-root actions. Checks/uncertainties: Compare active 8, active 9, invalid 10, fractional, absent and stale reports. Test scope all and z with the same machine state to prove the extra index guard remains limited to z. | Exercise mapped XY/Z, pure-lathe XZ/Z, hybrid roles, missing records, remaps and no eligible axes. Never automatically invoke the only remaining command. | Check original timestamp, Idle, all seven job exclusions, capability, authority and pending gates. Verify one explicit set_work_offset index 9 with its exact original zero_axes; no request on focus, Positions, Back or recovery. | Measure small and large button bounds and themed outlines, touch swipe, wheel, encoder, joystick and two-button traversal to coordinate-g59-3.yaml; preserve caller, scope, scroll and focus after resize. | Only an all-scope disabled idle simulation is available. Actual blocker, status delivery correlation and physical reach are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
