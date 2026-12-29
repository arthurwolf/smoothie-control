# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `universal-large-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `36878597dd4c9d336290ec2e901bd7b686ecac6d81670e05cfa690ff6f99c85d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `container` (39), `text` (36), `navigate` (14), `button` (12), `menu_link` (8), `divider` (4), `alert` (3), `back` (3), `icon` (3), `machine_request` (3), `set_work_offset` (3), `tag` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G59.2] G59.2
- Universal workspace > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.2] G59.2
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `zero-g59-2.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md), [zero-g59-2.md](zero-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1806/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+114/−61).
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

Catalogue case 297. At 800×480 the G59.2 workspace identifies Coordinates in the sidebar, but presents disabled Select and an origin-review link before three dash readings. The 360 round example squeezes three cells across its lower chord. At 640×172 Select is only partially visible and at 256×144 the only body content is generic State/File information. The active frame is unknown in these simulations. There is no evidence of actual index-8 telemetry or the specific reason Select is disabled. Proposal 1: key_value · accept | n22 | Render Active system as a foreground, directly bound inline fact, stacked when necessary. Preserve validated integer mapping 1–9 to G54–G59.3; distinguish stale and absent from an actual system. Keep the G59.2 title independently visible. | Makes the current frame easier to compare with the intended target. Proposal 2: tag · revise | n23 | Inspect the selected root and null-safe validity evaluation. Show a short outlined G59.2 inactive tag only for a known valid non-8 frame; leave active, stale or absent state to the explicit n22 fact. Use compact integrated wording where necessary. | A second tag saying Active or Active system unknown duplicates the existing fact and consumes space. The supplied n23 visibility already appears inconsistent with the missing-reading render. Proposal 3: alert · accept | locked_work_offset, n24 | Bind concise nonclosable prerequisite messages for status unavailable, job active, non-Idle state, unsupported or unknown capability and actual permission denial. Keep n24 disabled under all existing exclusions and during pending delivery. | Explains why selection is blocked rather than directing attention prematurely to origin review. Proposal 4: label · revise | n31, n34, n37, n24 | Use centered measured text for configured mapped work_axes under known integral active 8. Preserve exact signs and units and expose stale, missing or unit-missing locally. For an unverified frame show one frame-specific reason. Keep pending separate; require verified correlation before adding other delivery outcomes. | The only evidenced delivery condition is session-level pending, not a target-correlated applied result. The generic label does not expose centered inner text. Proposal 5: scroll_area · revise | n24, n26, n30–n37 | Lead with frame comparison, Work · G59.2 observations or reason, then actionable blocker, guarded Select and separate origin navigation. Use a single labeled vertical fill viewport only for genuine overflow on supported rectangles, preserving stable menu_link rail and exits. Resolve smaller-family selection separately. | The proposed ordering still buries the observations for Positions and inspection callers. Universal Large eligibility is unresolved. Checks/uncertainties: Exercise all nine frames, adjacent 7/9, invalid 0/10/fractions, stale and absent reports. Check mapped XZ and XYZ, known zero, long signed precision, unit changes and no previous-frame leakage. | Preserve Idle, timestamp, seven excluded jobs, capability, authorization, pending and already-active suppression. Verify one explicit set_work_offset index 8 without zero_axes. n26 only pushes zero-g59-2.yaml; the current Coordinates rail link still opens axis-info.yaml. | Check direct selection, Drawing origin inspection and Positions histories, touch, wheel, keyboard, encoder, joystick and two-button reading and focus reveal, return, resize and recovery without replay. | Audit 800×600, 1024×600 and larger eligibility, both themes, rail geometry and complete first-view axes. | No qualifying large-workspace render, selected frame, n23 visibility explanation, request-target correlation or physical interaction evidence is available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/coordinate-g59-2.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/coordinate-g59-2.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/coordinate-g59-2.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/coordinate-g59-2.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-2-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-2-10-1). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the active system beneath the destination title so operators can compare G54 with G59.2 before selecting or reviewing a zero request. Center the review action alongside Select on roomy displays. Give the narrow portrait display three full-width work readings with larger values, and fit all three readings across the 144-pixel display to bring Z into view. Keep the existing action rails, confirmation flow, disabled states, scrolling and exits. Center the large dashboard state and put progress beside its percentage label. The narrow portrait trades vertical space for signed-value width. Populated coordinates, unavailable states, conditional explanations, unpictured roots and rail transitions still need companion renders. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
