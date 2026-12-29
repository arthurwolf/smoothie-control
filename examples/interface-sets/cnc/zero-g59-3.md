# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `cnc-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dc7e7a33941ca23b1c96f47c3d6f8db84d764f28206547d793d5578620624cdb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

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

Catalogue case 113. On the 800×480 G59.3 confirmation the two write targets are evenly paired and the separate Positions route is overly tall. At 360 round the stacked actions fit but the consequence is small and muted. On micro and the landscape bar the stacked Active system/No reading panel absorbs height, with the Z operation crossing the lower scroll boundary and Positions absent from the first view. A missing active report does not universally prevent editing G59.3; the scoped Z path has the additional active-frame guard. Proposal 1: key_value · accept | n8/n9 | Use inline Active system on micro and bar, with the existing known integral index mapping and foreground No reading or Stale at the point of use. Retain G59.3 as the explicit target; do not render the observation as an editable field. | Returns vertical room to Z and Positions without hiding the active frame. Proposal 2: stack · accept | zero_choices | Use equal-growth stretched independent actions with a visible gap on 800 and the bar when measured labels fit. Keep the compact column elsewhere. Make disabled surfaces visibly bounded and let only visible alternatives contribute height. | Preserves axis distinctions while eliminating underused bar width. Proposal 3: alert · revise | locked_work_offset | Use a compact nonclosable warning or wrapping foreground reason derived from the current readiness failure. Preserve timestamp, Idle, all job exclusions, capability, pending and the scope=z known index 9 requirement. Keep actual host refusal separate. Show the delivery state with generic wording unless correlation to index 9 and the chosen subset is verified. | A session-wide work-coordinate result must not be presented as a verified G59.3 zero result. A small alert's caption type may also be weaker than the current context. Proposal 4: menu_link · accept | n13 | Render Positions as a normal navigational row after the Zero choices with its existing icon and activate→push coordinate-g59-3.yaml; preserve a full text button on narrowest roots if marker clearance fails. | Eliminates the oversized apparent third command but keeps direct verification available. Proposal 5: empty_state · accept | zero_choices | Replace the choices alone with a centered small explanation when their final visibility union is false. Distinguish absent Z in Z-only scope from no eligible axis combination. | A mapping problem is understandable even when Positions remains present. Proposal 6: scroll_area · revise | origin_context / zero_choices / Positions | First compact the context and measure the bar action row. Use one labeled sizing:fill vertical viewport for overflow, nonshrinking children and no gradient across the final focused row. Keep frame context visible when feasible and the existing title and exits outside. | A boundary fragment is expected in a continuous scroller; replacing the viewport alone does not fix excessive passive height or guarantee physical focus. Checks/uncertainties: Exercise index 9 versus other valid frames, invalid 0/10/fractional values and stale reports; check both scopes and both caller histories. | Verify exact mapped XY, Z and lathe-only XZ visibility and set_work_offset index 9 payloads; never synthesize an all-axes command or impose the scoped-Z gate on general editing. | Check complete captions and pressed/disabled/focused states on 800×480, 360 round, 256×144 and 640×172. Traverse by all supported physical inputs and swipe without requesting zero. | Confirm Positions→coordinate-g59-3.yaml and Back preserve context; verify denial, delayed acceptance, alarm, session change and no automatic retry. | The supplied fixture cannot establish the active-frame, no-axis, scoped-Z or delivery behavior. No dedicated readback of a zeroed coordinate is demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
