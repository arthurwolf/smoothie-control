# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `universal-small-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5e5e62373d41a13a50edb46697d6e07174c4277ff86ab30e04b619685a22ee10` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (56), `container` (54), `button` (24), `navigate` (12), `back` (6), `icon` (6), `machine_request` (6), `set_work_offset` (6), `alert` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [G59.2] G59.2
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.2] G59.2
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2

Outgoing authored navigation targets (sample): `zero-g59-2.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md), [zero-g59-2.md](zero-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2884/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+52/−70).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+408/−252).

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

Catalogue case 386. G59.2 displays a disabled selection action and an independently active origin-review link at all four sizes. The wide preview devotes two nearly full-width rows to those actions while the position values are three small dashes. The circle places Z below XY; the 256×144 and 640×172 views fit but offer no obvious selection blocker. No reading is not a frame mismatch and neither establishes a safe origin operation. Proposal 1: alert · revise | locked_work_offset / locked-work-offset | Use mutually exclusive readiness copy beside n8 from the existing Idle, timestamp, job-exclusion, work_offset capability, pending and same-target tests. Use the small warning only for blocking conditions that fit, otherwise a readable short text line. Mark known active 8 as already active rather than an error; separately display a verified not-sent or denied outcome. | The warning has a 36-pixel minimum at small size and is not a compact replacement for every text-only root. Host denial cannot be derived from the capability Boolean. Proposal 2: key_value · accept | n14–n21 | Replace the dash tiles with compact mono axis/value pairs in a G59.2 work group only for a valid active index 8; render explicit frame mismatch or unknown-frame text otherwise. Distinguish mapped missing data, stale observations and unsupported units; omit unconfigured axes. | Makes the evidence for a G59.2 origin decision more useful than three indistinguishable dashes. Proposal 3: label · accept | n8 | Show the actual shared work-coordinate request outcome next to the button without treating accepted as active. Use neutral request wording when target attribution is unavailable and retain pending inhibition. | Communicates the state of an attempted selection instead of silently disabling its control. Proposal 4: stack · accept | n6, n8 and n10 | Group active-system text and readings tightly before action controls; use a measured two-column action row on wide roots. On micro and round preserve the measured order, target separation and full captions with a compact readiness line. Keep the existing origin push independent. | Uses the spare 800×480 band and avoids the bar's oversized rows without merging consequences. Proposal 5: tag · additional | n7 | Preserve the neutral inactive marker for a known integral system other than index 8, subject to the actual parent branch. Replace the three dash placeholders with one frame-level reason when G59.2 is not active. Let n6 alone describe unknown/stale active identity. | Avoids duplicate status and prevents a mismatched frame from appearing to have three failed sensors. Checks/uncertainties: Compare system 7, 8, 9, unknown, stale and nonintegral values with valid, invalid, zero and long signed work_axes samples. Omit Y for unsupported mappings and preserve the reported unit and exact digits. | Check all excluded job transitions, status loss, missing capability, authority denial and acceptance while the observed system remains unchanged. No duplicate pending selection or automatic reactivation after reconnect. | Trace only set_work_offset index 8 from Select and only the push to zero-g59-2.yaml from origin review. Verify returning through Positions restores the right caller and target. | Compare wide paired action spacing, short bar with fixed rail, 360 chord and compact physical navigation and focus restoration. | Active-frame data, narrow tag suppression, real permission responses and the destination's inactive-frame zeroing semantics cannot be established from the supplied idle example.

### Historical comparison or proposal — component-adoption-gallery.html #work-tag
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#work-tag). Historic evidence; reconcile actual current revision before acting.

Inspect an inactive coordinate system: Earlier version. The screen source has changed since this capture. The round panel identifies G59.2 as inactive while G59.1 is selected. This distinguishes a frame mismatch from permission to change frames. Matched browser captures. Checked action order, guard expressions and outgoing intent definitions against the source snapshot.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/coordinate-g59-2.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/coordinate-g59-2.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/coordinate-g59-2.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/coordinate-g59-2.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-2-9-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-2-9-0). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Layout changes · gap, text align, text role Center the active system beneath the destination title so operators can compare G54 with G59.2 before selecting or reviewing a zero request. Center the review action alongside Select on roomy displays. Give the narrow portrait display three full-width work readings with larger values, and fit all three readings across the 144-pixel display to bring Z into view. Keep the existing action rails, confirmation flow, disabled states, scrolling and exits. Center the large dashboard state and put progress beside its percentage label. The narrow portrait trades vertical space for signed-value width. Populated coordinates, unavailable states, conditional explanations, unpictured roots and rail transitions still need companion renders. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
