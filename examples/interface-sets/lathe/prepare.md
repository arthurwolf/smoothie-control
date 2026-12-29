# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `lathe-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `30e06ab8800fc98c8de062f0e612c970fe700d089b5726f4d3cc6f420bfb03d1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (64), `container` (40), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `Preparation`, `Reference`, `Move axes`, `Temperature`, `Work origin`, `Tool selection`, `Back`, `Stop`, `Prepare`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `turning-preflight.yaml`, `homing.yaml`, `motion.yaml`, `shared/machine-v1/common/temperature.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1846/−293).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+84/−246).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+59/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+91/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+305/−9).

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

Catalogue case 165. The first link Preparation repeats the task heading instead of identifying the distinct Turning preparation destination. At 800×480 five full-width links fit but Tool selection is not visible. At 360 and 256×144 four complete rows precede a partial next row; 640×172 also shows four and the scroll cue despite ample horizontal space. This is a collection of independent routes. A preparation wizard, checkboxes or completion markers would impose a false sequence and suggest verified setup. The profile-controlled Temperature link should not be inferred from the lathe family name alone. Proposal 1: stack · accept | n7 Preparation, Reference, Move axes, Temperature, Work origin, Tool selection | Rename the first link Turning preparation, matching turning-preflight.yaml. Use three equal-growth row stacks of two on 800 and 640, ordered as authored, giving the visible member of a conditional pair remaining width. Retain one column on round; trial paired micro rows only if full translated labels and tap boundaries fit. Refit formerly pinned peers together, preserving exits and rail geometry. | Makes the distinct turning route understandable and exposes the otherwise hidden tool link on wide panels without changing task order. Proposal 2: alert · revise | prepare-machine-unknown, prepare-detect | Use a compact nonclosable alert only where its complete message and action hit fit, with action_text Detect machine and events.action pushing discovery.yaml. Preserve the non-ready predicate. Bind short distinct profile-loading, read-failure and unidentified reasons only from reported status. Retain the separate measured button and wrapping reason on 144p and any bar/circle layout where the expanded alert reduces the first usable row. Do not hide other routes or add reconnect handling. | The small alert documentation suggests an adjacent action, but the expansion always places its action under the message in a column and supplies no minimum action height. The whole alert is not equivalent to the current independent Detect button on a short display. Proposal 3: scroll_area · accept | Prepare machine menu | Use a single vertical fill region with an overflow affordance below the heading and conditional reason, and fixed shell exits. Keep whole row hit boxes, inset the round list, and preserve destination identity through conditional reflow. | The lower Work origin and Tool selection remain accessible instead of needing smaller controls or pages. Checks/uncertainties: Compare 800×480 and 640×172 three-by-two navigation layouts with and without Temperature; keep the original sequence, centered peer units where appropriate and no hidden-row space. Test extruder-only, bed-only, both and neither. | At 360 preserve readable inline links and check the actual top/bottom chords. At 256×144 retain the list unless paired translated captions fit with full icon gutters and viable touch regions. Refit pinned peers as a page, excluding shell exits. | Exercise a non-ready profile transition while focused, Detect then Back, and offscreen Tool selection by swipe, wheel, arrows, encoder, joystick and two buttons. Verify the landing pages are turning-preflight.yaml, homing.yaml, motion.yaml, temperature.yaml, work-offset.yaml and tools.yaml, with no actuation on navigation. | No non-ready or temperature-hidden render is supplied. The actual active variant and inherited theme dimensions determine whether the proposed micro grid or inline alert action fits.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/prepare.yaml 5 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/prepare.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/prepare.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/prepare.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/lathe/prepare.md). Historic evidence; reconcile actual current revision before acting.

# Prepare Source is `examples/interface-sets/lathe/prepare.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `4c4590018429d3b63ab05fb2c1636c41acf7e574e4cae25254feecbb81e366b9`). The historical title truncates. Guided preparation, Reference axes and Move axes fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `9d48a1aa8669065590119b5ca7cab7b6d625c692c1cb8536ed67dfabb104bcf9`. Guided preparation, Reference axes and Move axes fit above the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `b34cc577440d387e009ba236514e92469ecc2e7d9d2ded8c6e08c8853d06dcaa`. The guided card and six setup links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
