# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `universal-large-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4b45bd0a0961d3221cad32a80ae402e93af34da871e76967171a6d2d652ca59f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `container` (27), `button` (18), `text` (18), `navigate` (14), `machine_request` (9), `set_work_offset` (9), `menu_link` (8), `divider` (4), `alert` (3), `back` (3), `icon` (3), `key_value` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Universal workspace > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.1 Z origin…] Zero G59.1
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `coordinate-g59-1.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md), [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1490/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+125/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+326/−194).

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

Catalogue case 372. The 800×480 G59.1 review clearly names the target and consequence, but the muted Active system caption and blue No reading resemble a selectable fact. XY and Z are disabled without a visible current blocker; Positions is prominent. On 360 both zero buttons fit and the continuation cue precedes Positions. The bar contains only consequence and frame, and micro shows generic State/File. The preview does not establish that G59.1 is active. Proposal 1: key_value · revise | n25 | Set n25 tone foreground for the bound value, retain the known integral 1–9 mapping and add a distinct stale branch. Where stronger caption contrast is necessary use a local row stack of foreground primitive texts with measured widths rather than changing every key_value consumer. Keep the fixed target G59.1 in the title and each command, and the consequence before activation. | key_value.tone changes its value only. The label part defaults to muted caption and there is no per-node label-tone property. Proposal 2: alert · accept | locked_work_offset | Use mutually exclusive local non-closable alerts for missing timestamp, Alarm, active or paused job, non-Idle, unsupported capability and scope=z without known active index 7. Preserve the capability predicate but do not equate it with host denial. Add separate persistent session.work_coordinate_delivery text for pending, not sent, uncertain and accepted; identify the target only if correlated. | Explains the currently silent disabled state and prevents unverified completion claims. Proposal 3: empty_state · accept | n26 | When n26–n28 are all filtered out, replace just the zero-command region with a short G59.1-specific mapping reason. Preserve Positions and the selected scope; do not automatically send a remaining lone action. | A missing axis produces a comprehensible fallback rather than an unexplained inspection-only page. Proposal 4: scroll_area · accept | n29 | Prioritize frame and consequence, then eligible zero commands and a smaller G59.1 Positions link in one continuous task viewport. Keep exits outside it; on micro layouts place generic workspace material later. Improve disabled command edges without making them look enabled. | Ensures safe inspection remains accessible while reserving attention for confirmation. Checks/uncertainties: Exercise scope all and z from the selector, laser Focus and coordinate inspection entry. Check active 7, adjacent 6/8, unknown, stale, fractions and out-of-range reports; z requires known active 7. Do not imply that all-scope inactive-frame support is verified. | Use labeled fixtures for missing status, Alarm, Idle with paused/transitioning job, missing capability, denied permission and changing mappings. Preserve separate delivery pending, accepted, uncertain and not-sent evidence, suppress pending duplicates and require re-review after session or epoch change. | Trace exactly set_work_offset index 7 with configured XY, Z or pure-lathe XZ as appropriate, rejecting malformed IDs. Positions pushes coordinate-g59-1.yaml only. Check return cycles without automatic navigation or dispatch. | Use touch and supported keyboard, rotary, joystick and two-button focus to reveal the final action. Inspect full G59.1 captions, disabled boundaries, short-bar columns and large-family cutovers. | The screenshots do not show a ready active frame, Z-only branch, command delivery or physical target fit. The scope and controller service's inactive-frame guarantees require verification; a generic sheet or additional gesture cannot supply them.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/zero-g59-1.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/zero-g59-1.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/zero-g59-1.yaml 10 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/zero-g59-1.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #zero-g59-1-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-1-10-1). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system a compact comparison strip: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The critical distinction is between the system being zeroed, G59.1, and the reported active system, G54 in the pictured fixture. Put the reported label and value on one centered line where width permits, and tighten excessive vertical gaps so the comparison is visible sooner without shrinking the axis buttons. Give the narrow portrait layout taller, equally sized axis controls to use its stranded space. Keep the round layout and compact square layout intact. Preserve the warning, disabled states, scrolling, Back and Stop. The narrow portrait review label still needs a wording or wrapping review, and its missing title symbol cannot be added through presentation fields. Verify unpictured sizes, long reported values, observation refresh, combined-axis support and rail consistency across destinations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
