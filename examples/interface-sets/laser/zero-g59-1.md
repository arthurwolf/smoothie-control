# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `laser-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a898e2e34f2c65e54c04021426cdfcd56c87a3f8fdb0290581eda83ea6e66bea` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Set G59.1 Z origin…] Zero G59.1
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md), [laser-focus.md](laser-focus.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+594/−431).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 141. The laser G59.1 confirmation is reached both from general work-system actions and from Focus with scope=z. The pictured all-scope 800×480 row has two balanced disabled commands and a much heavier Positions strip than necessary. At 360 round the consequence wraps and is muted but all choices fit. At 256×144 and 640×172 a tall Active system tile leaves Zero G59.1 Z at the scroll boundary and Positions outside the first view. No reading is not proof that G59.1 is active, nor a universal all-scope block. Proposal 1: key_value · revise | Active system / n9 | Use inline key_value with literal Active system, tone:foreground, a measured-width parent and the existing known integral 1–9 mapping, with explicit stale and missing alternatives. Retain a custom wrapping text pair if caption contrast or the round chord fails. Keep target G59.1 in every command. | key_value tone changes its value, not its muted caption. There is no per-instance body-contrast label prop, and inline layout can push the value far from the label. Proposal 2: alert · accept | locked_work_offset / locked-work-offset | Use a nonclosable warning for the actual blocking reason, including waiting status, non-Idle or excluded job, capability denial, missing eligible axes and scope=z requiring known active G59.1. Keep scope=all's distinct existing gate. Preserve permission, delivery and freshness checks at dispatch. | Explains why a command is unavailable without changing which work system the operator can edit. Proposal 3: stack · accept | origin_context / zero_choices | On 640 use a compact context row and two equal-growth command buttons in a stretch row when full captions fit. Keep round and micro vertically ordered if needed. Retain separate XY, Z and conditional lathe-only XZ requests, with Positions visually secondary and distinct. | Makes both scopes and the inspection link easier to reach without inventing Zero all. Proposal 4: label · revise | n6 | Use concise foreground consequence text such as Selected G59.1 axes become zero here; name Z specifically under scope=z. Keep wrapping text where needed. Display generic pending, not sent, uncertain or accepted work-coordinate status unless the request is correlated to this subset. Do not claim zero is confirmed by active-frame telemetry. | label's child does not promise centering or word wrapping, and session.work_coordinate_delivery is shared between coordinate selection and zero operations. Proposal 5: scroll_area · accept | zero_choices / Positions | Place overflow actions in one continuous viewport, preserving visible frame context and fixed shell. Keep Positions pushing coordinate-g59-1.yaml and fully reveal focused rows. | Restores access to the cut Z command and inspection link on micro without shrinking targets. Proposal 6: empty_state · additional | zero_choices when no visible subset exists | Replace only the absent choices with a small centered Z axis unavailable or No eligible axes message derived from final XY/Z/XZ visibility. Retain Positions and the shell. | Distinguishes absent mappings from a temporarily disabled zero operation. Checks/uncertainties: Check Focus scope=z requires known active 7 and offers no XY/XZ; general all preserves its existing target behavior. Test missing/remapped axis identifiers, mixed and pure-lathe profiles. | Verify set_work_offset index 7 and exact mapped subset, Idle, positive timestamp, all job exclusions, capability, pending and host authority. No write from Positions→coordinate-g59-1.yaml. | Check all four sizes, full focused row reveal, touch scroll cancellation, wheel, keyboard, joystick, encoder, buttons, Back and changed-controller recovery without replay. | Only all-scope blocked data is shown. The Positions detour's return scope, request attribution and actual position freshness need verification.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/zero-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
