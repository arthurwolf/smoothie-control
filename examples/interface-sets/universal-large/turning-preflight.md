# Turning preparation — screen design history

**Source:** [turning-preflight.yaml](turning-preflight.yaml) · ID `universal-large-turning-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3fc20ea935f9a9c3e6559221649dbecac85059937983e7429d0ab1e03fc10864` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a lathe job, covering setup, tool, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Turning preparation`, `Machine type not detected`, `Detect machine`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Turning setup`, `Tool selection`, `Select work system`, `Choose file`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Turning preparation
- Universal workspace > [Tasks] Choose operation > [Turning] Turning preparation
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Turning preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `turning.yaml`, `tools.yaml`, `work-offset.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2129/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3244/−1084).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+620/−3842).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+125/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+205/−16).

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

Catalogue case 366. At 800×480 the four Turning preparation destinations already occupy balanced, legible rows with centered icon-caption groups. The 360 circle shows three complete rows and a partially visible Choose file at a scrolling edge. The 640×172 bar shows one complete Turning setup; 256×144 shows only the workspace preamble. The menu is not an ordered checklist: operators may enter tooling or work-system selection independently. Its session preparation marker gives it a state-owning role. Proposal 1: panel · revise | n22 | Keep the successful single column as baseline. Compare two explicit equal-growth row stacks on sufficiently wide task panes, with each button grow 1, basis 0 and measured minima. Reflow the remaining three choices without an empty slot when lathe is false; fall back to full-width rows for long translations. Preserve n22–n25 ordering and all original navigation. | A wrapping panel does not specify column count or equal row heights, and the current 800×480 layout is already successful. A three-item profile can make the last row falsely dominant. Proposal 2: alert · revise | prepare-machine-unknown | Keep the existing not-ready predicate, distinguish reading, failure and undetected profile from transport recovery, and retain the labeled Detect machine button next to a compact nonclosable reason. Use action_text only where its 16-character limit, focus target and width are verified; never expose both actions. | An alert action is always below the message in the actual expansion, even for small size. It uses text styling rather than the current full-width discovery button and cannot rearrange itself beside a long warning. Proposal 3: scroll_area · accept | n25 | Place the task pane first on constrained roots and keep a labeled vertical viewport for overflow; use the existing Turning prep short title when necessary. On the bar try two measured columns. Keep Back/Home/Stop outside, and preserve session.last_preparation including session_id and connection_epoch. | Makes file choice reachable from every layout while retaining the state-owned task route. Checks/uncertainties: Exercise ready lathe, nonlathe, mixed, loading and error profiles. Preserve session.last_preparation as lathe:session_id:connection_epoch at its existing lifecycle point. Do not skip the page or write fictitious task completion. | Check pushes to turning.yaml, tools.yaml, work-offset.yaml, jobs.yaml with file_mode pick and discovery.yaml. Select a file without starting a job and restore each caller's focus and scroll. | Compare four complete-target counts, alternate icon stacking, key gutters, continuous round and bar scrolling using touch, wheel and all physical inputs. Audit actual large-family eligibility including 800×600 and 1024×600. | The menu's parent guards, active selector and lifecycle timing cannot be reconstructed fully from node facts. No measured grid comparison or enabled discovery state is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/turning-preflight.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/turning-preflight.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/turning-preflight.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/turning-preflight.yaml 10 0.0 x 17.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/turning-preflight.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #turning-preflight-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-preflight-3-1). Historic evidence; reconcile actual current revision before acting.

Give the longest preparation step room to breathe: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Turning preparation is a four-way choice with Back and Stop always available. On the 256 × 144 display, give Work coordinate system more width by borrowing from Programs, and stack the icons consistently across the four tiles. On the narrow portrait display, use smaller lettering for the truncated coordinate label while keeping its full-height target. Center the four choices on the long landscape bar without changing its action rail. On both Universal Large roots, center the state and put the progress value beside its percentage label to free vertical space for navigation. Preserve the already readable square, round and normal panel layouts. The unpictured short rectangular and small round roots lack evidence for further changes, and the small round and narrow portrait headers lack a symbol that presentation edits cannot add. Verify label fit, round edges, hidden controls and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Unpictured sizes and live states remain unverified.

### Existing Markdown review (recorded at earlier revision) — turning-preflight.md
Source: [turning-preflight.md](../../../docs/research/screen-reviews/universal-large/turning-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Turning preflight Source is `examples/interface-sets/universal-large/turning-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `e58b4a4ab7c9b6924d3aaecc6a7126a206058e186f53c0c1ec43933649fdc33b`). The historical title truncates. Setup and Chuck fit. Tool begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2a9b82746ee8c65c4083b3e06217791aa566521c96d4eeb47f967cbc7c919eff` for universal-large. All three preparation checks and all four links fit above the fixed footer. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `ce4cc65aa97401e27fe9e81e2571da6507b95539b3e05ca6709c4dd00185b24e` for universal-large. Historical preparation guide repeats the title. The workholding reminder and chuck inspection step fit above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
