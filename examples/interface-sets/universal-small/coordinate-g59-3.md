# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `universal-small-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3f9d717d49b9a7172ffa36e65011fa5604a21e817f29941cb3de437bb05d7899` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (56), `container` (54), `button` (24), `navigate` (12), `back` (6), `icon` (6), `machine_request` (6), `set_work_offset` (6), `alert` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [G59.3] G59.3
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.3] G59.3
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3

Outgoing authored navigation targets (sample): `zero-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md), [zero-g59-3.md](zero-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2884/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+87/−69).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+411/−255).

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

Catalogue case 387. The G59.3 page already uses centered axis captions and values, unlike the neighboring G59.1 and G59.2 examples. At 800×480 there is ample space below the three dash cards; the 360 circle uses a two-plus-one arrangement. On 256×144 and 640×172 the current buttons and exits fit tightly. Select G59.3 is disabled and Set G59.3 origin… is navigation; preserving that distinction is more important than making them look like equivalent commands. Proposal 1: alert · accept | locked_work_offset / locked-work-offset | Use the nonclosable small warning for verified blockers of Select G59.3, distinguishing unavailable capability evidence, unsupported selection, alarm, busy job and permission denial. Preserve short text variants where a full alert consumes the micro action area. | Ties refusal to the specific command, not the separate origin route. Proposal 2: label · revise | n6, n15, n18, n21 and n8 | Retain centered primitive text within the existing position groups where necessary. Use measured larger numeric roles for known non-null samples with verified units, only when the valid integral active index is 9. Show the frame-level inactive or unknown reason once via n6/n7, and explicit Stale or No reading only on mapped active axes. Use a separate bound foreground label for shared delivery near Select, without claiming a correlated G59.3 result when none is provided. | The label component creates a row with a growing text child, not a centered numeric metric with configurable text alignment. Its props cannot guarantee the current centered appearance or wrap long signed measurements. Proposal 3: stack · accept | n8 and n10 | Measure the centered observation group with the active-frame line, then place the two actions in a spaced row on wide roots and a column on narrow roots. Grow readable values and peer targets before consuming the spare band. Keep the selection command and zero-g59-3.yaml push separate. | Reduces scanning distance while retaining the complete G59.3 identity on both actions. Checks/uncertainties: Exercise known 9, other active systems including 8 and 6, 0, 10, fraction, stale or missing frame. Verify no leakage of work_axes data from another coordinate system. | Compare XZ lathe, XYZ and malformed mapping cases, signed high-precision values, valid zero and missing units. Fit all primary observations before secondary material without shrinking the command names. | Test pending, not sent, uncertain and acknowledged without observed activation, Idle, missing timestamp, Alarm, capability and permission changes, all excluded job states and changed controller context. | Capture one authorized set_work_offset intent with index 9 only from Select. Confirm origin pushes zero-g59-3.yaml, Positions returns safely, and touch, wheel, keyboard, rotary, joystick and buttons do not cause unintended selection during focus or resizing. | The supplied view does not show the active system, command-ready state, actual alarm messages or request correlation. A stat would impose fixed units and at most three decimals; no lossless replacement is established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/coordinate-g59-3.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/coordinate-g59-3.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/coordinate-g59-3.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/coordinate-g59-3.yaml 2 53.6 x 3.8

### Historical comparison or proposal — panel-random-check.html #s11
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s11). Historic evidence; reconcile actual current revision before acting.

G59.3 coordinates: Detail · 252 pixels changed (0.25%) The compact view gains the same grid symbol. The three unknown readings are unchanged.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
