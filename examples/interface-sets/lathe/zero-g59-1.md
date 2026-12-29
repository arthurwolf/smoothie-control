# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `lathe-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `89e3424068eafcfa6fe02de87b115d6caad5c1a273c88fdac3bb6e816e1c6cbe` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2580/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+558/−424).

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

Catalogue case 175. The G59.1 wide root already has a good three-command row and adjacent active-frame observation. Positions is as tall as the zero actions and dominates the remaining white area. On 360 all three actions and Positions fit, but the consequence is comparatively faint. At 256×144 the tall Active system tile leaves only XY fully visible; at 640×172 the same tile pushes Z toward the scroll edge and XZ below it. The pictured No reading is not a complete explanation for disabled controls. The target is fixed index 7, independent of the observed frame except on the Z-only route. Proposal 1: key_value · accept | n8/n9 Active system | Use one foreground inline Active system pair on 640 and 256 instead of a separate tall caption/value tile. Keep it near the G59.1 consequence on 800 and stack only where required on round. Preserve validated integer 1–9 mapping, differentiate stale and missing, and strengthen the active value and consequence to normal foreground. | Recovers space for Z and XZ while keeping actual and intended systems distinct. Proposal 2: alert · accept | locked_work_offset, locked-work-offset | Use one nonclosable local warning when blocked. Bind the actual immediate reason: waiting for status, alarm, excluded active job, unsupported work_offset, non-Idle, invalid mapped ID, or Z-only requiring active G59.1. Retain existing checks rather than assuming No reading explains every refusal. Small titleless treatment on short panels. | Makes the pictured unexplained disabled controls understandable without adding reconnect logic. Proposal 3: label · revise | n10–n12 request region | Show concise, persistent pending, accepted, not sent and uncertain feedback, using wrapping primitive text where a label would lose content. Match operation type, index 7, exact axis set, session and epoch before naming the target. Otherwise keep it generic. Preserve the separate Positions push, identifying unavailable work readings honestly when another system is active. Do not add automatic commands or change frame to verify. | The shared session delivery vocabulary does not establish that a particular result concerns G59.1, nor that Positions can read an inactive frame. An accepted request is not proof of a new origin. Proposal 4: stack · accept | origin_context, zero_choices, n13 Positions | Retain the 800 equal command row, enlarge its small gaps where measured and use a shorter centered secondary Positions action rather than a competing full-height strip. Try an inline context and equal three-command row at 640. Keep separate visible button bounds and original index=7 payloads; retain a column where labels cannot fit. Preserve coordinate-g59-1.yaml push. | Makes all relevant scopes and the verification route easier to reach without merging commands. Proposal 5: scroll_area · accept | zero_choices | Use a single vertical fill choice viewport for genuine overflow with clear scroll affordance and fixed exits, keeping target and active-frame context nearby. Reveal complete focused actions including Positions, not internal button scrolling. | Provides a reliable fallback on the micro panel without shrinking consequential targets. Proposal 6: empty_state · accept | zero_choices | When final command visibility yields none, replace just the choices with a small No eligible axes for G59.1 explanation. Leave Positions and exits available and distinguish absent configuration from temporary refusal. | Avoids an unexplained blank region when mappings disappear. Checks/uncertainties: Check all and z scopes, active 7 versus 6/8, stale, missing, fractional and out-of-range work_offset. Only the z scope requires known active 7; a different frame must remain visible without changing all-scope semantics. | Test X/Z-only, eligible hybrid XY, missing Z and no eligible combination. Verify each original set_work_offset index 7 and mapped XY, Z or XZ array; do not infer XYZ or add a picker. | Exercise absent status, alarm, Idle and every excluded job state, capability missing/false, host denial, pending lock, delayed acceptance and uncertainty. Require new review after changed mapping or controller identity. | Compare the 640 row with full measured labels against a column fallback. Check 256 physical reading and scrolling, round warning fit, touch separation, focus reveal and coordinate-g59-1.yaml push/Back without mutation. | Only scope all with disabled actions is pictured. Actual request correlation, feedback availability and the underlying 144p/bar scroll containers are not shown.

### Historical comparison or proposal — component-adoption-gallery.html #lathe-choices
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#lathe-choices). Historic evidence; reconcile actual current revision before acting.

Compare the three lathe zeroing choices: X and Y, Z, and X and Z share one row. The permission warning stays visible and Positions has a separate row below the commands. All three commands remained disabled. Simulated touch on Positions opened the coordinate page without a machine request.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/zero-g59-1.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/zero-g59-1.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/zero-g59-1.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/zero-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
