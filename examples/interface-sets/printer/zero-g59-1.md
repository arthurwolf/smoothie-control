# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `printer-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e93b352dd6fbec90185d2d1b39dbeffb1666732337619a12707a552be034675e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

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
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 252. This is the final G59.1 origin decision, not a work-frame picker. At 800×480 the disabled XY and Z actions read clearly but Positions receives an equally tall full-width strip; the active frame is small blue No reading. The 360 circle fits all three actions. At 256×144 the tall Active system panel leaves only part of Z visible; 640×172 similarly loses the bottom of Z at an overflow cue. Missing active-frame telemetry alone does not explain the disabled all-scope controls. Proposal 1: key_value · accept | n9 | Use an inline foreground Active system pair on short rectangles, retaining the integral 1–9 mapping; distinguish reported stale from No reading. Keep the target in the title and every command. | Recovers a line without implying that G59.1 is active. Proposal 2: stack · accept | zero_choices | At 640×172 put the visible command peers in one stretched row with equal grow and zero basis; retain a column on round and micro if full captions cannot fit. Compact n6 to the consequence and give Positions a smaller but usable navigation row. Strengthen disabled borders. | Shows both choices earlier without replacing their independent guards with a picker. Proposal 3: alert · revise | locked_work_offset | Keep a nonclosable warning alert using the existing observed capability condition. Add mutually exclusive, short reasons for missing snapshot, non-Idle, excluded job and pending, and a Z-specific active-G59.1 requirement only in scope z. Use compact wrapped text if the alert's 36 px minimum displaces the first action. Show other outcomes only with a verified correlated result. | The capability alert cannot be generalized to all causes as a single global denial. Z-only requires active index 7; all-scope Z does not. The supplied session delivery binding demonstrates pending only. Proposal 4: scroll_area · accept | Positions | Use one labeled vertical fill viewport for overflowing body content, replacing any equivalent outer scroll rather than nesting it; preserve the footer or right rail. | Makes the last navigation action discoverable without shrinking zero buttons. Proposal 5: empty_state · accept | zero_choices | Replace only an empty command group after final visibility filtering with a short local reason such as No eligible axes; retain Positions and exits. | Separates missing mapping from a temporary lock. Proposal 6: label · additional | n6 | Bind short foreground consequence text to scope, e.g. Zero G59.1 Z here for z, otherwise Zero chosen G59.1 axes here. Retain the target in every original command. | Uses the available heading band for the effect of confirmation rather than extra explanatory copy. Checks/uncertainties: Check valid integer frames 1–9, invalid fractions, stale and absent; scope all versus z, inactive 7 versus known active 7. | Check mapped XY plus Z, pure-lathe XZ plus Z, hybrid profiles, missing IDs and no visible choices. Keep visibility separate from eligibility; never bypass a single command. | Simulate Idle, positive timestamp, capability, host authority, pending and running/starting/pause_requested/resume_requested/cancelling/suspended/paused exclusions. One explicit activation must request set_work_offset index 7 with only the existing configured axis array. | Test touch, wheel, rotary, joystick and button reveal of Positions, push coordinate-g59-1.yaml, Back and resize with scope retained; no request on navigation or recovery. | The supplied scope-all fixture does not identify the controlling blocker, demonstrate successful reads/writes, or prove scroll and focus behavior.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/zero-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
