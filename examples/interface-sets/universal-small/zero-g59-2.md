# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `universal-small-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d35155edcd5e5235066aeee9911ae5b97d65df59ee41d011d8ca6b52a269660b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (36), `container` (30), `text` (24), `machine_request` (18), `set_work_offset` (18), `navigate` (12), `back` (6), `icon` (5), `alert` (2), `key_value` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.2 Z origin…] Zero G59.2
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md), [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2226/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+21/−15).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+511/−374).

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

Catalogue case 463. G59.2 is a fixed target, not an inferred current frame. At 800×480 two pale 96 px command strips sit above an equally tall Positions link, while Active system and No reading are far apart. The 360 chord accommodates all three actions. The 256×144 stacked report consumes much of the working area; the 640×172 version also stacks the pair despite ample width and leaves Positions beyond the first view. A bounded comparison of context and commands is worthwhile. No reported offset array supports replacing confirmation with a coordinate table. Proposal 1: key_value · accept | n9 | Retain the validated active-frame expression with a foreground value and explicit stale/No reading handling. Keep label and value within a measured pair on 800; replace stacked compact n8/n9 with inline Active system where it fits and use a short label at 256. | Releases vertical room and makes comparison with G59.2 easier than scanning the full width. Proposal 2: alert · revise | locked_work_offset | Use one nonclosable capability warning where the timestamp is positive and work_offset is not true, with an accurate unavailable reason. Show compact independent reasons for status, alarm, job exclusion, non-Idle, missing eligible mapping and scope-z active-frame mismatch. Respect the compact text branch and preserve all existing visibility and command gates. | Capability absence, permission denial and unknown profile data must not be collapsed into Work system change not permitted. Multiple simultaneous warning boxes could hide the decision. Proposal 3: label · revise | n6 | Keep the foreground consequence and separately display the actual general coordinate-request lifecycle until operation, index and session correlation are established. Give accepted and uncertain results a short coordinate-check prompt; do not mark Zero complete. On micro allow wrapping text and a single body scroll owner rather than a permanently reserved large alert. | The shared delivery field alone does not identify a G59.2 zero request. A label does not automatically wrap or preserve a fixed location under status changes. Proposal 4: panel · accept | n10 | Use a plain small-gap row panel on the 640 bar with measured context on one side and full-caption zero actions plus Positions in a growing column on the other. At 800 reduce the disproportionate secondary link height and strengthen the disabled surface edge. Preserve round chord and compact column roots. | Makes use of bar width to surface Positions without sacrificing a zero action; may require switching back to a single column for long translations. Proposal 5: scroll_area · accept | n13 | Provide a single continuous vertical overflow viewport on small and translated roots, retaining Back/Home/Stop independently. Keep focused content clear of the trailing affordance. | Makes hidden Z and Positions reliably reachable rather than relying on tiny buttons. Checks/uncertainties: Compare all and z with index 8 reported, indices 7/9, stale, missing, zero and invalid fractions. Assert the scope-z match requirement is never extended silently to all or removed from z. | Validate typed index 8 and exactly mapped XY, Z or pure-lathe XZ for each deliberate activation; check every job exclusion, Idle, timestamp, capability, pending and host authority. Exercise unavailable and changed mappings. | Compare bar split versus full-width column with long labels and physical key hints. Reach Positions via touch, wheel, arrows, encoder, joystick and two buttons; verify coordinate-g59-2.yaml, Back, resize restoration and no replay. | No populated frame, active delivery, scope-z render or proven scroll interaction is supplied; the split remains a layout trial.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/zero-g59-2.yaml 4 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/zero-g59-2.yaml 6 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/zero-g59-2.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/zero-g59-2.yaml 2 53.6 x 3.8

### Historical comparison or proposal — panel-random-check.html #s5
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s5). Historic evidence; reconcile actual current revision before acting.

Zero G59.2: Identical · 0 pixels changed (0.00%) The warning and three axis choices still fit above the reported system.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
