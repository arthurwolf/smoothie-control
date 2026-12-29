# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `smoothie-glcd-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d0ccae43bc07f40d31254ef142310676c799ce18e507b2dfd87b57420376c0d9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [Set G59.2 origin…] Zero G59.2
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−428).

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

Catalogue case 285. At 800×480 the two G59.2 zero actions have useful equal widths; the large white Positions strip deserves less emphasis. The 360 circle fits all three targets, with the consequence wrapping. On 256×144 the second action is partial at the scroll cue. At 640×172 the separate Active system/No reading lines use much of the center pane, leaving Positions below the fold. The page edits index 8 and only the z-only variant requires that frame to be known active. Proposal 1: key_value · accept | n9 | Use inline Active system with strong foreground value on 256×144 and 640×172, preserving the exact work_offset integer validation and G54–G59.3 conversion. Keep a distinct stale or No reading fallback and the G59.2 target in the heading. | Reclaims vertical space for the second action without hiding the frame comparison. Proposal 2: label · accept | n6 | Use foreground body text Zero selected G59.2 axes here, or the Z-specific consequence when scope is z. Do not imply that Positions, selection or homing itself is performed by this sentence. | Keeps the consequence immediately understandable above the final commands in less space. Proposal 3: stack · accept | zero_choices / origin_context | On the short bar put the measured context on one line where possible and use a stretched row of equal growing eligible actions, with Positions separate below. Keep the round column, and compact the 800×480 Positions link rather than making it dwarf the commands. Size the group only from visible children, including sole Z. | Moves the second command into view while leaving navigation visually distinct from a write. Proposal 4: alert · revise | locked_work_offset | Preserve the original positive-timestamp capability warning and use separate concise, nonclosable conditions for unavailable snapshot, non-Idle, excluded job and pending. Add the known-active-8 blocker only in scope z. Use compact text instead of a minimum-height alert when space requires it; restrict outcome messages to verified correlated results. | An active-frame mismatch is not the same as unsupported capability or job lock. A shared pending key does not demonstrate which origin request was refused or confirmed. Proposal 5: scroll_area · accept | Positions | Provide one continuous labeled vertical body for choices that overflow, preserving the fixed shell and current frame context. Keep a visible scroll affordance and restore focus at the link on return. | Ensures inspection remains accessible when extra warning text or translated labels increase height. Proposal 6: empty_state · additional | zero_choices | Bind visibility to the negation of the final n10/n11/n12 visibility union; show only a small No eligible axes title in their area, retaining the frame and Positions link. | Prevents an unexplained command gap without treating a temporary lock as absent hardware. Checks/uncertainties: Compare mapped 7, 8 and 9 and invalid/null/stale observations through both GLCD entry routes. Keep the target explicit and do not auto-select it. | Simulate missing and remapped X/Y/Z, pure-lathe XZ versus hybrid XY and scope-z single Z. Preserve the original nonempty axis ID checks and exact index-8 zero_axes list per button. | Verify Idle, timestamp, capability, host permission, pending and running/starting/pause_requested/resume_requested/cancelling/suspended/paused exclusions. Check refusal, uncertainty and recovery without an automatic resend. | Inspect actual 256 and bar focused-hit reveal, translated labels and circular clearance. Use touch, wheel, keyboard, rotary, joystick and two-button input; Positions pushes coordinate-g59-2.yaml and Back restores the caller and scope. | No z-only, active-frame, clear authorization or final scrolled state is pictured. Request response correlation is not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
