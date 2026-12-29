# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `universal-large-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `17800e17cc35db78c816e9f9d445cfe8c4788e5c418bba4c67f92e68d8274d95` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `container` (39), `text` (36), `navigate` (14), `button` (12), `menu_link` (8), `divider` (4), `alert` (3), `back` (3), `icon` (3), `machine_request` (3), `set_work_offset` (3), `tag` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G59.3] G59.3
- Universal workspace > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.3] G59.3
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `zero-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md), [zero-g59-3.md](zero-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1806/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+132/−61).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+278/−140).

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

Catalogue case 298. At 800×480 G59.3 is identifiable, but the disabled Select G59.3 lacks an immediate explanation. Set G59.3 origin… is a separate navigation decision, not an alternative selection command. Three dashes under X/Y/Z convey little when the active frame is unknown. The 360 circle retains both actions but little room for real coordinates. At 640×172 Select is bisected by the viewport; at 256×144 only workspace facts appear. These are simulated examples, not evidence of controller readiness. Universal Large eligibility needs separate review before treating any pictured size as a shipping target. Proposal 1: tag · accept | n23 | Use an explicit known/integer/range predicate with null defaults before testing equality to 9. Place the relationship tag immediately next to n22, with Active, Not active or Unknown wording that fits the panel. | Makes the last extended frame unmistakable without using selection styling as confirmation. Proposal 2: alert · revise | locked_work_offset, n24 | Use a small nonclosable warning alert with bindings.text and visible_when derived from timestamp, alarm/job restrictions, capability and Idle checks. Retain n24's pending and already-active exclusions, with separate explanatory states. Show denial only from a verified delivery result. | Capability absence, unsupported operation and host denial are not equivalent. The supplied lock expression only establishes a reported timestamp and lack of affirmative capability. Proposal 3: heading · accept | n30, n33, n36 | For verified active index 9 use one centered Work · G59.3 heading and prominent X/Y/Z labels for configured axes only. Keep centered alignment, reserve space for signs, decimals and units and remove repeated position suffixes. | Makes use of the narrow round cells for values rather than repeated words. Proposal 4: label · revise | n31, n34, n37, n24 | Keep centered primitive values and wrapping fallbacks. Show one frame-level reason when index 9 is not confirmed, and independently validate each mapped work_axes value and unit when it is. Use a separate bound label for delivery only with verified target/session context; otherwise report the generic request outcome. | The supplied session delivery key has no demonstrated target correlation. Label expands to a row containing growing text, not a centered numeric readout. Proposal 5: scroll_area · revise | n22–n37 | Retain the fitting wide layout. On genuinely overflowing retained roots use one labeled vertical scroll_area with nonshrinking action groups, fade false where the runtime continuation cue is present, and fixed shell exits. Prioritize frame and selection over ancillary rail facts. | A full-height scrolling content wrapper can sacrifice the existing growing action layout; default fade can obscure the last control. Checks/uncertainties: Exercise known offsets 1, 8 and 9, fractional, null, stale and out-of-range values; ensure only observed 9 exposes G59.3 coordinates. | Check each excluded job state, permission changes and pending delivery. Inspect exactly one set_work_offset index 9 request in an eligible simulation; origin navigation pushes zero-g59-3.yaml without a request. | Check touch drag cancellation, wheel, encoder, joystick and two-button reveal, signed units, both themes and Back through all three callers. | The missing relationship tag in the sample may reflect variant selection or nullable expression evaluation. | No populated active-frame, request-correlation or eligible large-workspace render is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/coordinate-g59-3.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/coordinate-g59-3.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/coordinate-g59-3.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/coordinate-g59-3.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-25
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-25). Historic evidence; reconcile actual current revision before acting.

G59.3: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — screen-layout-trials.html #saved47
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved47). Historic evidence; reconcile actual current revision before acting.

Wide coordinate frame: Promote the active system above the frame choices in the task pane. Preserve the job rail.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · G59.3: Job progress stays visible in the workspace while this page is open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
