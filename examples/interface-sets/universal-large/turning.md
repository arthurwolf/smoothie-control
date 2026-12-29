# Turning setup — screen design history

**Source:** [turning.yaml](turning.yaml) · ID `universal-large-turning` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ababdbd206d4bf5cc45f5e431319cb9f1438b3e73a3443f1333226aa52069802` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of lathe setup tasks (jog, spindle, tool, offsets, cycles).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Turning setup`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `X · Radial`, `Z · Longitudinal`, `Workpiece origin`, `Tool selection`, `Spindle`, `Back`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Turning preparation > [Turning setup] Turning setup
- Universal workspace > [Job] Job > [Review before start] Review job > [Turning setup] Turning setup
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Turning setup] Turning setup

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `shared/machine-v1/motion/jog-axis.yaml`, `work-offset.yaml`, `tools.yaml`, `spindle.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md), [turning-preflight.md](turning-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1721/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+24/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3264/−716).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+697/−3816).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+140/−90).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+72/−12).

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

Catalogue case 367. The 800×480 Turning setup list is well spaced and displays X · Radial, Z · Longitudinal, Workpiece origin, Tool selection and Spindle together. X and Z share an indistinguishable movement symbol. On the circle the lower Tool selection row meets the scroll boundary and Spindle is not yet visible. Only X is complete on 640×172; 256×144 shows State/File instead. The task is navigation to individually guarded operations, not immediate jogging or an unverified cycle launcher. Proposal 1: stack · accept | n22 | In wide and short rectangular roots group n22/n23 and their compact equivalents in an equal-growth row with a real gap and usable minima. Keep one column where Z · Longitudinal cannot fit. Give the two buttons visually distinct radial and longitudinal symbols if matching assets are verified. Preserve configured-axis visibility and the existing x/z arguments. | Exposes the axis pair together before origin and tooling; retains the full-width labeled row as the safer narrow alternative. Proposal 2: scroll_area · accept | n26 | Make the setup links the first compact task viewport, with continuous scrolling and a visible overflow cue. Keep Workpiece origin, Tool selection and profile-gated Spindle in source order. Move secondary workspace content after the task on micro layouts; leave fixed exits accessible and do not add an unsupported Cycles link. | Restores access to the actual menu on 256×144 and the last task on round screens without page controls. Proposal 3: key_value · additional | n22/n23 axis navigation groups on roomy roots | If a populated comparison demonstrates benefit, place a short directly bound signed position and reported unit adjacent to each corresponding navigation button. Resolve the configured X/Z identifiers consistently and identify the frame only if verified. Show Stale or No reading locally, with no diameter conversion, and omit an absent axis group. | Allows a turning operator to check radial and longitudinal position before opening the correct jog editor without sending motion. Checks/uncertainties: Compare both, one and neither configured axis, custom mappings, pure lathe and hybrid profiles, spindle present/absent and readiness changes. The current fallback x/z names apply only when the configured axes object is absent. | Check both links push shared/machine-v1/motion/jog-axis.yaml with axis x or z and retain the shared screen's exact-entry and confirmation behavior. Verify work-offset.yaml, tools.yaml and spindle.yaml remain separate pushes, including default spindle resolution. | On 640×172 measure two complete adjacent targets with key gutters; on 360 compare translated Longitudinal text against actual chords and the pinned 18/26-pixel variants. Traverse the final item via touch, encoder, joystick, keyboard and buttons and return after resize. | Audit Universal Large eligibility before treating micro and circle as shipped workspaces. | No populated position, frame definition or verified alternative directional assets are supplied. The component library's axis_pad, axis_jog_steps, z_control and joystick all introduce motion requests and are not substitutes for these navigation buttons. No cycles action is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/turning.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/turning.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/turning.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/turning.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/turning.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-11
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-11). Historic evidence; reconcile actual current revision before acting.

Turning setup: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #turning-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-3-1). Historic evidence; reconcile actual current revision before acting.

Five turning choices in one glance: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Turning setup is a destination picker. Keep both axes easy to compare and Spindle visible above Back and Stop. Tighter spacing fits all five choices on the 360 px square and the 800 × 480 split panel. Taller portrait lists can use the space currently stranded above the footer. Center the paired axes and full-width actions on generous grids, preserving left-aligned scanning on narrow lists. Put progress beside its percentage value and center the state in the large interface. Keep the round layout, shortest display and landscape rails intact. The narrow portrait title lacks a symbol, which needs a structural edit. Unpictured roots and sizes remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and compare companion destinations for rail consistency.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Turning setup: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — turning.md
Source: [turning.md](../../../docs/research/screen-reviews/universal-large/turning.md). Historic evidence; reconcile actual current revision before acting.

# Turning Source is `examples/interface-sets/universal-large/turning.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a5caa89fbe8ae9100e50b883b6a4988f291fc06076c86b484fac6046bca00371`). The historical title truncates. The X and Z links and Workpiece origin fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `ff3a8d24aac193da7df3c5ea336c183a5ec3be07e0b64a289ce81c6f93c34ac8` for universal-large. All six Turning setup links and the fixed footer fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `36afe1a353d51514bb8b611abb9ea680f7face0f804550ea042213f18415af53` for universal-large. Four turning setup destinations fit and Spindle starts at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
