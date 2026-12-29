# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `plotter-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f13c5bb73ca91ee703d63ab898bf855be98ad08fb168293f80121766e585d697` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G59.3] G59.3
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [G59.3] G59.3
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3

Outgoing authored navigation targets (sample): `zero-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-3.md](zero-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+96/−71).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+482/−300).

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

Catalogue case 217. G59.3 already centers all axis captions and dashes, unlike the neighboring plotter coordinate views. Preserve that alignment. On 800×480 two large stacked actions dominate the observation area, on 360 there is spare space beneath Z, and the 256×144 and 640×172 versions use narrow one-line cells. The target is index 9, while the active-frame display currently says No reading. The inactive tag is not visibly present. Proposal 1: alert · revise | locked_work_offset / locked-work-offset | Use the original nonclosable capability warning and independent, prioritized timestamp/Idle/job reasons. Show Work coordinate request pending generically while the existing pending gate applies. Keep a compact text alternative on 144p, retain host authority and report specific refusal or uncertainty only with verified request association. | The only supplied delivery field is shared across work-coordinate operations. Pending can be shown as a generic lock, but not as verified selection of G59.3. The original warning also does not cover missing timestamp. Proposal 2: label · revise | n14–n21 | Keep authored centered text with a larger safe metric role on fitting roots, exact signed values and actual units. Gate on known integral index 9 and the configured work_axes entry's known, non-null, unit-bearing observation. Use explicit Stale, No reading or Unit unavailable states; replace inactive/unknown groups with one appropriate explanation. Do not add unconfigured axes. | label does not expose centered text alignment; the growing internal text node would lose the intentional centered presentation. Missing work-axis and invalid-frame states require different handling. Proposal 3: stack · accept | Select G59.3 / Set G59.3 origin… | At 800×480 and 640×172 arrange the existing buttons as separate, equal-growth peers with a gap and distinct command treatment. On 360 center the compact information/action group within the safe chord; keep 144p vertical when labels need the width. | Reclaims space for the positions without combining activation events or hiding the origin route. Proposal 4: tag · additional | n7 inactive-frame indication | Use an explicitly null-safe predicate for a known integral frame other than 9 and a small neutral outlined Not active tag only where it adds information. Retain the actual reported frame in n6 and avoid repeating unknown status. | Clarifies why G59.3 work coordinates are absent without implying a failed selection. Checks/uncertainties: Test active 8, 9, invalid 10, fractional and stale reports plus partial XY/Z and alias mappings. | Check n8's unchanged eligibility and simulated set_work_offset index 9 without zero_axes; n10 pushes zero-g59-3.yaml, never selecting or zeroing on entry. | Inspect warning insertion, long unit strings, label baselines, real hit separation and Back/focus restoration across all four sizes and entry paths. | Test physical and touch input during pending operations and reconnect without replay. | The currently absent tag, permission result source and actual populated numeric sizing cannot be verified from the unknown fixture.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
