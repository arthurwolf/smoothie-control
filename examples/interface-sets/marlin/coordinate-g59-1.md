# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `marlin-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5c5eda6f0185597eb7e8317fcc0c7682641d3d2aea6177946e786cca21c813f0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [G59.1] G59.1
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.1] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+477/−295).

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

Catalogue case 182. Marlin's G59.1 route shows a clear target heading but no observed active system. At 800×480 the disabled Select and active-looking Set G59.1 origin… strips are each taller than the entire position group. At 360 X and Y share the top of the group, with full-width Z and considerable space below. At 256×144 and 640×172 all three dash cells are present but do not explain the missing frame. They cannot be replaced by machine-frame observations. This route serves both selection and inspection, including Positions from the origin confirmation. Proposal 1: empty_state · revise | n14–n21 | On roomy roots replace only the position group with a measured small empty_state when the frame is not confirmed as 7. Use G59.1 not active for a different valid frame, Active system stale for stale observation and a single unknown indication otherwise. Consolidate with n7 and n6; on 144p/bar use a short wrapping text equivalent if necessary. No automatic selection. | A small empty_state still includes wide padding, a two-line title and growing centered root. Within the current small position allocation it could clip or consume action space. Missing, stale and known-other frames are different conditions. Proposal 2: key_value · accept | n14/n15, n17/n18, n20/n21 | When index 7 is confirmed, place configured work axes together above the actions. Use stacked pairs on wide cells and inline pairs where measured to fit; retain exact signed values and units, Stale or No reading locally. Reclaim height from the large Select strip; use the round middle band. | Makes inspection useful from Positions without making readouts look editable. Proposal 3: alert · accept | locked_work_offset / locked-work-offset | Use small nonclosable warnings near Select for confirmed missing capability, and distinct readiness reasons for non-Idle or excluded job states. Keep a compact foreground text equivalent if 36 px cannot fit. Preserve n8 checks and n10 navigation independently. | Differentiates controller restrictions from an unknown active frame. Proposal 4: label · revise | n8 | Show separate supported delivery text and a discernible disabled outline, preserving n8's complete guard and index 7 request. Qualify the operation only when index, request type and session/epoch match. Keep pending separate from accepted and from the actual active-system observation; uncorrelated messages remain generic. | session.work_coordinate_delivery is reused for selection and zeroing. A local display that attaches all session outcomes to n8 would misidentify previous requests. Checks/uncertainties: Cross indices 1–9 with absent, fractional, stale and invalid values. Confirm that known index 7 alone unlocks the work-axis readings and indicates already active; a missing frame is not an invented selection blocker. | Use Marlin XYZ and reduced/remapped profiles, mapped missing values, long signed precision and nonempty units. Compare stacked mono pairs with the existing type so the 800 readout does not become less legible. | Check all three entry routes with touch and physical controls, separate origin push to zero-g59-1.yaml, Back and fixed Stop. Test timestamp zero, alarm, every job exclusion, pending, refusal, delayed readback and changed epoch without automatic replay. | The shown states do not establish why n7 is absent, which guard disabled Select, or whether request correlation is available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/coordinate-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
