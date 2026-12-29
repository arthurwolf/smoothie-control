# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `lathe-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `df6a89fca13a3e13dab3078708b18ea02d2edbb3f632c7cd75e84f8e1cfc4649` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2580/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+558/−421).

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

Catalogue case 176. The G59.2 consequence and actual frame must remain distinguishable. At 800×480 three gray zero choices share one row but an equally tall white Positions control appears more important. At 360 the whole sequence fits just above the shell. On 256×144 only Zero G59.2 X and Y is initially complete, while on 640×172 Z reaches the scroll edge. The large stacked Active system tile is an obvious source of recoverable height. These are final command scopes, not a default selection for a multi-axis widget. Proposal 1: alert · revise | locked_work_offset, locked-work-offset | Use a nonclosable warning with bindings.text for the actual failed predicate on roomy roots. At 256 and 640 use compact wrapping foreground text when the measured alert displaces the first complete command. Preserve the distinction between unreported and unsupported capability, host denial and scope-z requiring active G59.2. Keep the pending lock and delivery text independent. | The small alert has a minimum height of 36 px and expands for wrapped copy. Mandating it on both constrained roots can consume most of the usable confirmation window. A nonempty delivery must not hide a current blocker. Proposal 2: key_value · accept | n9 Active system | Use inline foreground Active system/value on the short bar and micro instead of the tall two-line panel. Preserve known integer 1–9 mapping and No reading, distinguish stale, and retain the exact G59.2 consequence in normal foreground next to the pair on 800, immediately above it on round. | Keeps the target and active frame separately legible and recovers valuable first-view height. Proposal 3: stack · accept | origin_context, zero_choices, n13 | Use the 800 equal-growth row pattern on 640 when all three captions and hit minima fit; otherwise use measured paired rows with XZ fully reachable. Scale Positions as a secondary navigation button, not a button as tall as the principal zero choices. Keep a clear gap and outlined disabled surfaces. Preserve its coordinate-g59-2.yaml route and all index=8 command gates. | Retains the full scope on each command while reducing the dominance of the helper link. Proposal 4: label · revise | n10–n12 | Show the supported delivery states as separate short status text, targeted only with matching index 8, axis set, operation and session/epoch. Otherwise use generic work-coordinate wording. Keep acknowledgment separate from an observed change; never select a frame to obtain a reading. Preserve the explicit coordinate-g59-2.yaml push. | The proposed verification wording can imply that Positions always shows the requested frame and that a generic session result is this zeroing request. Proposal 5: scroll_area · accept | zero_choices and Positions | On overflow use a single vertical window with the target context retained, clear lower-edge affordance and stable external shell. Include Positions after the actions, and allow physical focus to reveal its full bounds. | Avoids losing the verification route at 256 and 640 without compressing the entire command area. Proposal 6: empty_state · accept | zero_choices | Show a small centered No eligible axes for G59.2 in place of an empty final command set, leaving verification and Back available. Do not trigger a remaining single command automatically. | Separates missing eligible hardware from an unexplained disabled state. Checks/uncertainties: Compare both scopes, known active 7/8/9, malformed and missing indices, and all-scope while another frame is active. Verify only z requires active index 8. | Test XY visibility under each qualifying profile, ordinary X/Z lathe, Z-only and no mapped combination. Confirm exactly index 8 and the intended mapped zero_axes, with no extra axis from split or focus changes. | Exercise status zero, Alarm, active/pending jobs, missing capability, authority refusal, uncertainty, controller change and no replay. Verify physical and touch access to XZ, Positions and fixed exits after scrolling, returning and resizing. | The active-index, enabled-action and delivery-result views are not supplied. A card's current height and an actual request-target association cannot be established from the excerpts.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/zero-g59-2.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/zero-g59-2.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/zero-g59-2.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
