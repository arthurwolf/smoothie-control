# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `smoothie-glcd-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `49ff90383119a5563e7036971a549121fd2d08428b9aebbd32d5ab06d067095d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [Set G59.1 origin…] Zero G59.1
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−431).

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

Catalogue case 284. The GLCD G59.1 confirmation at 800×480 shows a small blue active-frame fact beside the consequence, two muted commands, and an overly prominent Positions helper. The 360 circle fits both choices and the helper. The 256×144 and 640×172 examples devote a tall panel to No reading; Z meets the scroll edge and Positions is offscreen. The confirmation must identify the frame and axes even when the active system is not reported. Proposal 1: key_value · accept | n9 | Use inline Active system with foreground mono value on 144p and the bar, retaining the validated 1–9 conversion and explicit stale/no-reading distinction. Promote the pair to body contrast on 800×480. Keep the target G59.1 in the title and command captions. | Recovers a line on short panels while emphasizing the difference between active and affected frame. Proposal 2: label · accept | n6 | Use a short foreground consequence such as Zero selected G59.1 axes here, with a Z-specific equivalent for scope z. Keep it adjacent to the frame context and before any commit. | Makes the persistent effect clearer without a procedural explanation. Proposal 3: stack · accept | origin_context / zero_choices | On 640×172 put the compact consequence and active pair in a measured row, then give visible zero actions equal grow and basis 0 side by side. Keep them separate from a more compact Positions link. Retain the circle's column; allow 144p to stack if complete captions will not fit. Size only for visible peers. | Exposes the Z alternative and inspection route earlier than the current tall active panel. Proposal 4: alert · revise | locked_work_offset | Use concise nonclosable titleless alert variants or compact wrapped text for the original snapshot/capability condition, non-Idle and excluded jobs, pending, and scope-z requiring known active 7. Show a result only from supported correlated data. Retain per-command mapping and readiness tests, including all-scope eligibility when the active reading is absent. | The capability condition and the scope-z active-7 restriction have different applicability. Session-wide pending is shown, but no reliable target-correlated denial or uncertain-result producer is supplied. Proposal 5: scroll_area · accept | Zero G59.1 Z / Positions | Use one labeled vertical overflow region for the choices and inspection link when needed, keeping context and fixed exits readable. Reveal full focused controls and retain offset after Positions. | Provides a reliable fallback for micro layouts and translated blocking reasons. Proposal 6: empty_state · additional | zero_choices | Use a small title-only No eligible axes fallback in the command region when the combined final visibility of n10/n11/n12 is false. Keep Positions and exits outside. | Explains missing mappings or scope exclusions without concealing temporarily disabled commands. Checks/uncertainties: Check both Prepare/Work origin and G59.1-detail callers, scope all and z, integral 1–9, stale and invalid frames. Retain the zero-here consequence with the appropriate axis scope. | Exercise pure-lathe XZ/Z, hybrid XY/Z, missing axis records, absent mapping object versus missing individual IDs and single Z. No combined XYZ request or automatic singleton activation. | Simulate positive timestamp, Idle, authorized capability, pending and all seven job exclusions. Only n10/n11/n12 may send set_work_offset index 7 with their original mapped arrays. No replay after session or epoch change. | Measure bar context width, micro first usable command, circle chords and 800 helper priority. Swipe, wheel and physically traverse to Positions, open coordinate-g59-1.yaml and restore scope, focus and offset on Back/resize. | Only a disabled scope-all fixture is supplied; effective blocker, alternate roots and host-result handling cannot be verified visually.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/zero-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
