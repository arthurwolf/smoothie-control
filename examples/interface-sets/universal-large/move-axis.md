# Move axis — screen design history

**Source:** [move-axis.yaml](move-axis.yaml) · ID `universal-large-move-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0cd1ba64cfc3f8233c0a876de1892a1ca85d584daf2d72058b6c047f50bf694d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis with fine or travel steps (both chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `container` (40), `button` (37), `jog` (24), `machine_request` (24), `text` (24), `navigate` (14), `menu_link` (4), `back` (3), `icon` (3), `divider` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Move axis`, `Axis unavailable.`, `Machine status`, `Back`, `Stop`, `Position unavailable`, `Jog rotary axis`, `X 0.01 mm`, `parameters.mode == "fine" ? "X 0.01 mm" : "X 1 mm"`, `Y 0.01 mm`, `parameters.mode == "fine" ? "Y 0.01 mm" : "Y 1 mm"`, `Z 0.01 mm`, `parameters.mode == "fine" ? "Z 0.01 mm" : "Z 1 mm"`, `A 0.01 mm`, `parameters.mode == "fine" ? "A 0.01 mm" : "A 1 mm"`, `B 0.01 mm`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `parameters.mode == "fine" ? "X 0.01 mm" : "X 1 mm"`, `parameters.mode == "fine" ? "Y 0.01 mm" : "Y 1 mm"`, `parameters.mode == "fine" ? "Z 0.01 mm" : "Z 1 mm"`, `parameters.mode == "fine" ? "A 0.01 mm" : "A 1 mm"`, `parameters.mode == "fine" ? "B 0.01 mm" : "B 1 mm"`, `parameters.mode == "fine" ? "C 0.01 mm" : "C 1 mm"`, `parameters.mode == "fine" ? "Coarse · 1 mm" : "Fine · 0.01 mm"`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.ax`; `{"when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"`.

Authored navigation examples:
- Universal workspace > [Coordinates] Axis positions > [X] Axis observations > [Fine movement] Move axis
- Universal workspace > [Motion] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis

Outgoing authored navigation targets (sample): `status.yaml`, `stop.yaml`, `shared/machine-v1/motion/jog-axis.yaml`, `move-axis.yaml`, `observe-axis.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (3, not a reachability claim): [motion-step-menu.md](motion-step-menu.md), [move-axis.md](move-axis.md), [observe-axis.md](observe-axis.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3502/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4272/−3443).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1745/−3654).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+743/−215).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+78/−82).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+28/−27).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+301/−260).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · User request, Codex 01a27836-ce75-71b0-9071-6a22e739ab47: - Title-fix replacement applied in: `lathe/jog-axis.yaml`, `universal-small/jog-axis.yaml`, `shared-screens/machine-v1/motion/jog-axis.yaml`, `lathe/move-axis.yaml`, `universal-large/move-axis.yaml`, `shared-screens/machine-v1/motion/move-axis.yaml`. Other jog-axis.yaml files in the interface sets have no "Wait for Idle" string.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 334. The X fine 800×480 view makes Work position 10 mm prominent and shows the two disabled 0.01 mm signed actions above Waiting for status, with Machine position and Reference below. At 360 the signs remain distinct in a vertical pair; 640×172 exposes only a cropped first movement, and 256×144 shows rail facts. Work and machine observations come from different maps and neither alone establishes jog eligibility. The title and mapped-axis expressions fall through to C for invalid tuples. Degree axes can currently retain misleading millimeter labels alongside rotary navigation. Proposal 1: alert · revise | n21, n37 | Resolve the same validated logical and mapped axis throughout. Preserve all current Idle/Jog, timestamp, capability, job exclusion, known-mm and representable-feed predicates; require a verified nonnull matched reading and service-side travel enforcement. Bind short nonclosable warning text to the first actual failure, including stale and feed unavailability, and keep it out of the degree-only route. Show a directional limit reason only when supported by verified limit data. | The blocker reads machine.axes while enabling uses machine.axis_slots and configured feed. The shown predicates do not explicitly test nonnull position or directional travel bounds. A warning cannot independently guarantee safety. Proposal 2: key_value · accept | n25–n29 | Use labeled Machine position and Reference pairs below the dominant centered Work position; preserve reported unit/sign and known_homed/known_unhomed/unknown distinctions. Show stale work and machine positions explicitly. For mapped A/B/C degrees show the rotary route and degree notice without misleading active mm controls. | Separates work and machine coordinates and prevents a missing reference from appearing confirmed. Proposal 3: stack · accept | n9–n20 jog buttons | Use equally growing, minimum-width signed peers in a row on short wide roots and a centered column where needed on the circle. Preserve filled rounded minus/plus icons, unsigned axis/amount/unit captions, signed accessible names and step-sign extensions. Keep the mode switch's replace semantics. | Makes both directions available without converting a calibrated one-shot jog into a value editor. Proposal 4: scroll_area · accept | Axis observations | Keep secondary readings, mode switch and Axis observations continuously scrollable. Reserve work position and both steps first where possible, with fixed exits and no nested scroll controls. | Prevents the bar from presenting a cropped movement target as its only option. Proposal 5: empty_state · accept | unavailable-reason | Use a small centered empty_state in the unavailable branch with bound Waiting for status or Axis not available and action_text Machine status pushing status.yaml. Retain a validated axis/mode title; reject invalid parameters instead of falling through to C coarse. | Gives an unambiguous recovery route without auto-opening a motion command. Checks/uncertainties: Cover the twelve valid axis/mode combinations and invalid or missing parameters. Confirm no fallback to C coarse, mapped legacy behavior, and X/Z lathe semantics where applicable. | For linear axes inspect exact signed deltas ±0.01/±1 mm and six-decimal floored feed caps: XY and linear auxiliaries 60/300, Z 30/60. Check both travel boundaries, null/stale readings, all excluded jobs and denied authority. | For A/B/C reporting degrees, preserve the shared rotary jog push with the same axis, no direct mm request. Ensure the mode toggle replaces move-axis.yaml rather than growing history; observe-axis.yaml receives the same axis. | Test sign names and extensions, swipe cancellation, keyboard/encoder/joystick/two-button traversal, Back, resize and interrupted context. | Only the blocked X fine branch is shown. axis_jog_steps has fixed step and feed properties, limited paired-row sizing and different source checks; it is not a drop-in replacement for these parameterized controls. Host travel validation and actual permission outcomes are unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/move-axis.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/move-axis.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/move-axis.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/move-axis.yaml 10 0.0 x 6.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/move-axis.yaml 8 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-41
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-41). Historic evidence; reconcile actual current revision before acting.

Move axis: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #move-axis-3-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#move-axis-3-2). Historic evidence; reconcile actual current revision before acting.

Keep the jog pair and its lockout together: Now fully in view — Settings, Settings · Fixed workspace rail The immediate decision is whether the displayed axis can move, in which direction and by what increment. The shared and lathe layouts reserve six rows even when only two are visible. Size the movement group for the visible pair so the job restriction follows the controls, especially on the shortest and narrowest displays. On wide panels, place the two directions side by side and give the position more emphasis. On the narrow portrait display, stack machine position and reference to avoid the truncated label. Give the small interface larger movement targets where space permits. Center unavailable explanations and their onward action horizontally while retaining scrolling, Back and Stop. The normal shared layout stays stacked because it also serves round displays. Unpictured fallback and compact round roots, rotary operation, longer signed values, enabled movement and other axis selections need rendered verification. Check observation refresh and combined-axis capabilities separately. Review the unavailable page for one-step Back to its meaningful parent. Request companion frames to assess navigation rail movement and check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. No selectors or behavior change.

### Historical comparison or proposal — screen-layout-trials.html #saved12
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved12). Historic evidence; reconcile actual current revision before acting.

Fine positioning: Hidden alternatives reserved space below the two directions. Sizing the visible rows brings machine position, reference and both links into view.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Move axis: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — move-axis.md
Source: [move-axis.md](../../../docs/research/screen-reviews/universal-large/move-axis.md). Historic evidence; reconcile actual current revision before acting.

# Fine axis movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `26160d1a1103809dd8e939129c2c47bdf4faf27d20fbb79c7e89cd6fc3e9be4b`). The captured parameter is A at 0.01. The historical two action captions truncate the configured unit, while the position readout gives it in full. See the [shared axis caption repair](../cnc/axis-move-caption-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `71d9dea4de01890a33d1862456f08f8ba1a036efb0643e82d2e5383eee7e3603` for universal-large. The signed A actions, configured-unit labels, observed position and unknown reference fit beside the sidebar. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `97fa57a8a26262a1b993ed74fde52436e6f4d59b6d9e647adc9ff2111d308b8c` for universal-large. Both fine movement buttons lose the bottom of the wrapped “units” line in the historical frame. The [shared movement caption repair](../cnc/axis-move-caption-fit.md) covers this caption pattern. The position and footer fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
