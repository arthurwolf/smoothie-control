# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `cnc-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `267431525f8204d974e7b95160f643f6083af7a63e2deb77d3133ad6edae31c0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G59.2] G59.2
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.2] G59.2

Outgoing authored navigation targets (sample): `zero-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-2.md](zero-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+51/−68).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+479/−297).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 54. G59.2 is the inspected frame, not necessarily the active frame. At 800×480 the disabled Select and enabled origin link dominate three left-aligned, dash-only observations. The 360 circle has spare space below its 2+1 readings; 256×144 has almost none. The 640×172 rail preserves exits and leaves sufficient width for three observations. No supplied view explains the disabled selection. This is a command plus a separate review route, not a radio choice or editable offset table. Proposal 1: key_value · revise | n6 | Use label: Active system, bindings.value with the validated mapping and foreground tone inside a measured centered-width parent on roomy roots. Retain centered bound text on compact roots where the pair separates excessively. Distinguish explicit stale validity from missing data. | key_value supports a live value but its inline expansion uses space_between and its stacked expansion aligns to start. Neither supplies the existing centered line by itself. Proposal 2: tag · revise | n7 | Make the comparison null-safe. Use a neutral outlined tag with bindings.text for a known different frame, or a concise active indication when useful; let n6 alone report unknown/stale on micro. Keep the compact text alternative and accessible G59.2 context. | The existing marker is conditional and absent in the supplied unknown-state views. A second unknown message or an always-visible active tag would consume scarce height. Proposal 3: alert · revise | locked_work_offset | Derive local readiness wording from the existing timestamp, job, Idle and capability checks. Use a small warning alert for established failures and short text for waiting. Show delivery separately, naming G59.2 only with verified correlation; require controller readback for activation. Preserve n8's complete guard. | The alert is already nonclosable by default. Missing capability is not evidence of host denial, and the session delivery key alone does not identify the requested frame. Proposal 4: stack · accept | n14 | Use centered axis/value stacks with equal growth, retaining the round two-plus-one pattern and fixed exits. Replace n15/n18/n21 dashes with a shared inactive-frame explanation or individual No reading/Stale when active. Use only mapped work axes with known units and values. Keep Select and Set G59.2 origin… visually separate with persistent boundaries. | Provides useful missing-state information and room for actual positions instead of three ambiguous dashes. Checks/uncertainties: Simulate indices 1, 7, 8, 9, fractional, missing and stale; hide positions unless index 8 is known. Check mapped axes, zero and long signed units. | Check exactly one eligible set_work_offset index 8; no request while pending, already active or job-blocked. n10 only pushes zero-g59-2.yaml. | Check all three entry paths, reverse navigation, touch and physical focus reveal, compact warning overflow and fixed Stop. | No populated or delivery-state renders, request correlation contract or complete variant parents were supplied. Disabled appearance does not establish its cause.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/coordinate-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
