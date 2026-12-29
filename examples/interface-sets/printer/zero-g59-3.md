# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `printer-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4d818a6320f07799c1c905c874aca2b3382662e5cba7171e33f080e550e98c97` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `coordinate-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−431).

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

Catalogue case 254. At 800×480 the G59.3 target and XY/Z commands are legible, but the full-width Positions strip competes with the confirmation task. On the 360 circle the stack fits, although the muted consequence deserves more contrast. At 256×144 Z is partial behind the overflow cue; at 640×172 it reaches the bottom boundary with Positions below. The last valid frame index is 9, not a fallback for an unavailable active frame. Proposal 1: key_value · accept | n9 | Make Active system an inline, foreground, explicitly bound pair in the short roots; reserve width for No reading, distinguish stale and retain the integral range check including 9. | Keeps the final valid system index recognizable while eliminating a tall passive block. Proposal 2: stack · accept | zero_choices | Apply a stretched row with small visible gap and equal flexible peers at 640 and 800; use full-width column choices on the circle and 256. Let only visible children contribute. Keep Positions secondary and give disabled buttons visible themed edges. | Avoids the clipped second button without compressing axis names into ambiguous symbols. Proposal 3: alert · revise | locked_work_offset | Keep the existing capability condition; render concise nonclosable warning variants or compact wrapped text for missing timestamp, non-Idle, active/transitional job, pending and scope-z requiring known 9. Do not attach the scope-specific reason to all-scope buttons. Use only verified correlated delivery text, separate from the active-system reading. | Distinct blockers need a precedence rule and the session-level pending binding cannot establish target-specific success or refusal. Small alerts reserve at least 36 px. Proposal 4: empty_state · accept | zero_choices | When n10, n11 and n12 are all hidden, show a small No eligible axes message in their place, keeping Positions available. | Separates no compatible hardware from temporary command inhibition. Proposal 5: scroll_area · accept | Positions | Use a single vertical fill viewport for overflowing content with an affordance and fixed surrounding exits, not a nested scroller. | Retains access to coordinate-g59-3.yaml and expanded warnings. Proposal 6: label · additional | n6 | Keep a foreground consequence adjacent to the active pair: Zero G59.3 Z here in scope z, otherwise Zero chosen G59.3 axes here. Leave the full G59.3 and affected axes in each button's accessible name. | Clarifies the irreversible frame edit without a second picker or an arbitrary combined operation. Checks/uncertainties: Check indices 6–10, invalid negatives/fractions and stale values. Compare known 9, other known and unknown in both scopes. | Simulate zero, one and multiple eligible commands, X/Y/Z remapping, pure-lathe XZ and mixed profiles. Test missing configured ID versus a missing axis observation. | Verify Idle, timestamp, capability, host authority and pending guards and all seven job exclusions. Explicit activation alone may dispatch index 9 with the original zero_axes list; never combine XY and Z or use a jog control. | Check all root boundaries, touch spacing, physical hint gutters, wheel, encoder, joystick and two-button reveal; Positions pushes coordinate-g59-3.yaml and Back restores scope without sending. | The pictured gray buttons do not establish which eligibility check failed. No z-only or delivery-state rendering is available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
