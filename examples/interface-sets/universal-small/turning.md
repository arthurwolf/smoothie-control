# Turning setup — screen design history

**Source:** [turning.yaml](turning.yaml) · ID `universal-small-turning` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `89f391aea721aee778184cf8644abb9c5080b396131ff4af3728efe16525caef` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of lathe setup tasks (jog, spindle, tool, offsets, cycles).

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (36), `container` (32), `back` (6), `text` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Turning setup`, `X · Radial`, `Z · Longitudinal`, `Workpiece origin`, `Tool selection`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation > [Turning setup] Turning setup
- Machine dashboard > [Files] Files > [Review] Review job > [Turning setup] Turning setup
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Turning setup] Turning setup

Outgoing authored navigation targets (sample): `jog-axis.yaml`, `work-offset.yaml`, `tools.yaml`, `spindle.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md), [turning-preflight.md](turning-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1227/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2865/−443).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+347/−2297).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−35).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−10).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

Catalogue case 457. All five destinations are visible in the examples. The 800×480 full-width rows have room to align X · Radial with Z · Longitudinal. The 360 single column is already readable, and 256×144 has a serviceable 2+2+1 arrangement. The 640×172 3+2 layout fits every caption but uses small left-aligned symbols and type. These links open setup tasks, not direct movement or spindle output. Neither joystick nor axis_pad is a substitute for the axis-specific navigation, particularly on a lathe. The description mentions cycles, but no cycle action is supplied. Proposal 1: panel · accept | n6 | Use a plain filling panel at 800 with X/Z in one equal row, Workpiece origin/Tool selection in the next, and Spindle as a centered final destination when present. Try the same pairing against the 640 3+2 baseline only if all labels and minimum heights fit. Keep the round single column and compact grid. Grow visible children only. | Lets operators find both lathe axes together without embedding movement; an odd final tile requires intentional sizing. Proposal 2: stack · revise | n7 | Use stretch row stacks with small gaps, grow:1 and basis:0 on the enabled layout peers, and center each tall button's own icon-caption unit. Use independently verified axis assets only if consistent with the jog destinations; otherwise keep the current symbol and explicit X/Z terminology. Preserve lowercase axis arguments and configured-axis presence expressions. Keep the short bar 3+2 arrangement if three rows would reduce usable label or hit size. | The paired sizing and caption work are useful; a directional icon can imply a particular machine orientation or movement sign that the radial/longitudinal route does not establish. Stack alignment does not center a button's own icon and text. Checks/uncertainties: Render X-only, Z-only, X/Z, neither, custom mappings and spindle present/absent. Collapse the entire axis row when both are absent, not just its children. Keep Workpiece origin and Tool selection reachable. | Measure the common fitted role for X · Radial, Z · Longitudinal and Workpiece origin on the 256 grid and bar, including key badges, both themes and mirrored text. Compare the circle as an unchanged control. | Trace turning preparation, Review job and installed-peripheral callers; exercise touch, keyboard, encoder, joystick and two-button activation and Back. Check no navigation performs jog, reference, spindle or origin requests, and that the selected axis survives recovery appropriately. | The destination's remapping and availability behavior, directional asset inventory and alternate profiles are not visible. There is no evidence for adding a cycle command or axis telemetry to this menu.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/turning.yaml 7 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/turning.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/turning.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/turning.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — turning.md
Source: [turning.md](../../../docs/research/screen-reviews/universal-small/turning.md). Historic evidence; reconcile actual current revision before acting.

# Turning Source is `examples/interface-sets/universal-small/turning.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `42ff03973a1ae58c4756f8c6ce6e41baa2260e4cf0b6956523357c75afb2099d`). All six turning setup links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `0d954b5bdada1891256b434d375b70ca9f7f9415f7705748bbc39cbecc47639e` for universal-small. All six Turning setup links and the fixed footer fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `353ab87e18ab3587a87615a7c198850c37270606c938bc2e0e01db46c29b3844` for universal-small. Four turning setup destinations fit and Spindle starts at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
