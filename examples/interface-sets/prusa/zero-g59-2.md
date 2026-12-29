# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `prusa-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `64eb54af1b0104ec95d47b7c3e45c3ead0448cb9b03b0842f5d6b838f489974e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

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

Catalogue case 268. Prusa Set G59.2 origin presents a useful two-column pair at 800×480, but Positions is disproportionately tall and the active frame has weak visual weight. All three actions fit on the 360 circle. At 256×144 Z is partly visible below the tall Active system panel and at 640×172 Positions is below the scroll boundary. The distinction between scope all and scope z is operationally important even though only the former is illustrated. Proposal 1: key_value · accept | n9 | In the compact roots replace stacked Active system text with an inline foreground pair. Retain the 1–9 integral conversion and distinguish stale from missing. Keep G59.2 in the title and full command captions. | Returns room to the second axis action while preserving an independent observed frame. Proposal 2: stack · accept | zero_choices | At 640 place visible peers in a single equal-width row with safe gaps, matching the useful 800 arrangement. Keep a column at 256 and on round when labels need it. Give disabled commands defined edges, reduce the 800 Positions strip to secondary height, and compact the consequence without losing here. | Improves first-view coverage and separates consequential requests from inspection. Proposal 3: alert · revise | locked_work_offset | Use short, nonclosable, conditionally visible warning alerts with a clear precedence for snapshot, non-Idle/job lock, capability and pending. Apply known-active-8 wording only to Z-only scope. Keep compact text where alert expansion would displace the first complete choice. Display refusal/uncertainty only against verified result data. | A single warning must not imply that every gate failed or that missing frame telemetry disables scope all. The source does not specify a target-correlated result model. Proposal 4: empty_state · accept | zero_choices | Replace just the empty command region after final profile/scope filtering with a concise No eligible axes condition; retain the Positions link. | Explains hardware or scope exclusions distinctly from unavailable permission. Proposal 5: scroll_area · accept | Positions | Use one vertical fill viewport for excess content, keeping title and exit rail/footer stable and avoiding a nested same-axis scroller. Restore the original selection and scroll on return from coordinate-g59-2.yaml. | Maintains access to the helper and complete lower control across small variants. Checks/uncertainties: Check indices 7, 8 and 9, invalid 0/10/fractions, stale and missing. Keep the current frame separate from the target and retain the consequence that the selected axes become zero here. | Exercise both Prusa entry paths, XY plus Z, pure-lathe XZ plus Z, hybrid roles, absent axes, remapped IDs and single Z. Preserve the distinction between a hidden group and a visible disabled command. | Verify that the typed request contains index 8 and exactly the configured XY, Z or XZ set. Retain Idle, positive timestamp, job exclusions running/starting/pause_requested/resume_requested/cancelling/suspended/paused, capability, pending and host authorization. | Check the bar peer widths with translated captions, micro and round full-width alternatives, touch spacing, focus gutters, wheel, buttons, joystick and rotary reach to Positions. Returning from coordinate-g59-2.yaml must preserve scope and scroll; no automatic replay. | No enabled commands, z-only case, host result schema or final scrolled frame is shown. A picker, axis_pad or z_control would change the operation from origin confirmation to selection or motion.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
