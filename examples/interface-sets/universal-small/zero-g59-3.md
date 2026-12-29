# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `universal-small-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a532215dc35d0e1967c42f3ab7ef543c81684093930e9090e8dbfb3846a02738` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (36), `container` (30), `text` (24), `machine_request` (18), `set_work_offset` (18), `navigate` (12), `back` (6), `icon` (5), `alert` (2), `key_value` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.3 Z origin…] Zero G59.3
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `coordinate-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md), [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2226/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−16).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+511/−377).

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

Catalogue case 464. The G59.3 suffix is essential because this is the highest supported frame, not G59 or G59.2. At 800×480 the blue No reading is separated from its label and the enabled Positions link dominates the disabled commands. At 360 a one-column arrangement fits. At 256×144 only XY is fully visible; at 640×172 both zero captions fit but Positions is below the cue. The observation, target and actual delivery need independent presentation. No slider or grouped selection component should replace the explicit axis-scoped command branches. Proposal 1: key_value · accept | n9 | Use an inline foreground Active system pair across compact and wide roots, constrained to a readable central width on 800. Preserve the known integral 1–9 rule and the G59.3 suffix; display Stale or No reading without fabricating an active system. | Reduces scan distance and recovers one line from the compact stacked tile. Proposal 2: alert · revise | locked_work_offset | Use a concise capability warning under the actual predicate, distinguish status waiting, alarm, busy job and Idle requirements with wrapping text on compact roots, and name the G59.3 active requirement only in scope z. Derive no eligible axes from final visibility, not enabled state. Preserve Positions even when zeroing is blocked. | The current restriction predicate only identifies unavailable capability after a timestamp. The shown disabled states do not prove a host denial or missing axes; the alert actionless small form still takes at least 36 px. Proposal 3: label · revise | n6 | Display pending, accepted, not_sent and uncertain as independent coordinate-request status, with a verification cue after acceptance or uncertainty. Only identify it as G59.3 zeroing with proven operation, target and epoch correlation. Retain the exact destination consequence in foreground wrapping text. | The session delivery state is shared by different coordinate requests, so target-specific feedback cannot be inferred merely by opening this route. Proposal 4: stack · accept | n10 | Use equal-growing, small-gap command peers on the wide bar where full G59.3 XY/XZ and Z labels fit, with Positions separately beneath. On 800 give the reported context and actions a compact aligned group; retain one-column round layout and a clear disabled border. Count only visible commands. | Can recover the currently hidden Positions route without shrinking the action captions. Proposal 5: scroll_area · accept | n13 | Use one bounded vertical viewport for overflow under the active context, leaving persistent exits outside. Keep the trailing cue clear of the fully focused Z action. | Guarantees access to the lower navigation and avoids squeezed partially legible scopes. Checks/uncertainties: Compare frames 6, 7, 8, 9 and invalid 10, fractions, unknown and stale data with both scope values. Test the active-index-9 restriction for Z-only and intentional inactive targeting in all. | Check explicit index-9 set_work_offset payloads including configured IDs and ordered XY, Z and lathe-only XZ lists; no extra origin or selection request. Test all exclusions, mapping changes and pending suppression. | Verify clear separation of enabled/disabled controls, complete captions and decimal suffixes, touch and physical focus reveal to Positions, correct coordinate-g59-3.yaml push, return, resize and recovery without replay. | Only the all-scope waiting example is visible. Controller-specific frame behavior, alert resolution and the provenance of session outcomes remain unresolved.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/zero-g59-3.yaml 4 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/zero-g59-3.yaml 6 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/zero-g59-3.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/zero-g59-3.yaml 2 53.6 x 3.8

### Historical comparison or proposal — panel-random-check.html #s19
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s19). Historic evidence; reconcile actual current revision before acting.

Zero G59.3: Identical · 0 pixels changed (0.00%) The coordinate warning, choices and active system readout match.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
