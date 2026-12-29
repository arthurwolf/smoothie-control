# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `lathe-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `296d4fa05a8e36a42046cf83801563fc69286e552af5418bb3cf7a8c39aeb22c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G59.3] G59.3
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Inspect work systems] Inspect work systems > [G59.3] G59.3

Outgoing authored navigation targets (sample): `zero-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-3.md](zero-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3341/−0).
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

Catalogue case 149. This version already centers its X/Y/Z captions and values, unlike the preceding two lathe coordinate pages. Preserve that advantage. The 800×480 action strips dominate an otherwise useful inspection surface; the circle leaves unused space below the centered two-plus-one group. At 256×144 the three columns are particularly narrow, and at 640×172 the two long action strips compete with the data. The pictured active system is unknown, so the three dashes should not be interpreted as failed axis sensors. Only a confirmed active index 9 permits G59.3 work readings. Proposal 1: label · revise | n14, n15, n17, n18, n20, n21 | Retain centered primitive text for captions and signed value-plus-unit strings, using a measured metric role on roomy roots. Resolve each configured ID without filling partial-map holes. Show Stale or No reading locally only for a confirmed active frame; otherwise use a single frame-specific reason and suppress duplicate n7 copy. Keep X/Z prominent without inventing Y. | label is a row containing a growing text child and has no text_align prop for that child. Its metric role alone does not preserve the intentional centered treatment. The value precision and unit are live. Proposal 2: stack · accept | n6, n8, n10 and position group | Group comparison and configured positions ahead of actions. Use equal grow/basis-zero axis columns with measured minimum widths. At 360 round let X/Z share the central chord when they are the only axes. On wide panels place the two distinct actions alongside one another if both text labels fit; preserve fixed exits. | Improves visibility of the data used to decide whether to change the frame rather than enlarging the origin link. Proposal 3: alert · revise | locked_work_offset / locked-work-offset | Use one nonclosable titleless warning for the current blocker, plus separate short delivery text tied to the actual request where identifiable. Preserve Idle, positive timestamp, all seven job exclusions, work_offset capability, pending and already-active checks. Do not declare an unknown active frame a new interlock; only known index 9 indicates activation. Use wrapping compact text if the alert would crowd exits. | Readiness, outstanding delivery and observed activity are independent. A single mutually exclusive warning could conceal a new alarm or wrongly attribute a prior operation to G59.3. Checks/uncertainties: Compare known 8, 9, invalid 10, fractional, unavailable and stale frame reports. Test mixed-validity work axes, high precision, zero and long signed units with no numeric ellipsis. | Check all four roots, especially central chord X/Z widths and a translated Set G59.3 origin… label. Keep navigation visually separate from Select even when side by side. | Exercise touch, arrows, encoder, joystick and buttons from selection, inspection and Positions. Verify exactly index 9 without zero_axes from Select, only a push to zero-g59-3.yaml from origin, no replay after recovery and restored focus. | Neither the active-frame render nor actual controller delivery correlation is shown. The parent conditions explaining the missing n7 indicator are unavailable.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
