# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `cnc-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dba70f51d7bce1c09ce3a8df045926671779b711971f31cd43a08fabbb7a7c33` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G59.3] G59.3
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.3] G59.3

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

Catalogue case 55. The 800×480 G59.3 observations are already centered, unlike G59.2. Keep that advantage. Select G59.3 is pale while Set G59.3 origin… has strong emphasis, potentially directing attention to the wrong operation. At 360 the lower blank band permits taller readings; 256×144 needs compact status; 640×172 already has the appropriate fixed right rail. All four show No reading and three dashes, not evidence that G59.3 is inactive or unsupported. Proposal 1: tag · accept | n7 | Retain a neutral noninteractive outlined relation marker, null-safe for absent validity and values. Distinguish G59.3 active, Different frame and unknown without repeating n6. Preserve n6 as the actual reported frame. Use compact placement beside or under status within the round safe band. | Makes the target-versus-applied distinction visible without presenting a switch. Proposal 2: alert · revise | locked_work_offset | Use a nonclosable warning alert for verified blocked or failed conditions, and compact foreground text for ordinary waiting and acceptance. Match the existing job exclusions, positive timestamp, Idle and work_offset capability. Keep pending suppression and already-active index 9 guard. Do not infer denial or apply acceptance locally. Use separate delivery text when correlation is unavailable. | Capability, authorization and delivery are distinct; the shown session-wide key cannot establish which frame a previous request concerned. A small alert has a 36 px minimum before wrapping. Proposal 3: label · revise | n15 | Keep centered caption/value primitives with the existing per-root IDs. Bind each value to the mapped work_axes observation only for known integral index 9, nonnull value and valid unit. Use Stale or No reading locally; replace the whole inactive reading group with one concise reason. Preserve configured-axis filtering without treating missing telemetry as absent hardware. | Library label expands to a row with growing text and no centering or wrapping prop. Replacing these centered primitives wholesale risks losing their strongest feature. Proposal 4: stack · accept | n10 | Group the frame status, selection and separate origin-review action with measured gaps; center the origin icon-caption group in roomy roots and preserve a visible disabled border on Select. Use saved height to enlarge numeric readings, not another decorative row. | Balances attention between selection and review, retaining a clear distinction between a request and a navigation link. Checks/uncertainties: Compare G59.2 versus G59.3 actual reports, invalid 0/10/fractional/null, and changing validity. Verify n7 or its compact equivalent paints as intended without duplicating n6. | Capture simulated requests for index 9 only, including repeated activation, denial, uncertain delivery and recovery; no origin change or automatic resend. | Check origin push to zero-g59-3.yaml, Positions detour and Back from inspection. Measure centered values, disabled boundaries, translations and focus gutters on all four sizes using touch, encoder and buttons. | The current frames do not demonstrate an active index, reading precision, authorization state or how extended-frame requests are correlated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
