# Laser preparation — screen design history

**Source:** [laser-preflight.yaml](laser-preflight.yaml) · ID `universal-large-laser-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `89b656e6c90d1dee37a8e3c719a73dfc868f695b77a04fabef775e4feb8d89f5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a laser job, covering material, focus, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `navigate` (23), `button` (18), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Laser preparation`, `Machine type not detected`, `Detect machine`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Enclosure status`, `Focus`, `Choose file`, `Choose file and return`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Laser preparation
- Universal workspace > [Tasks] Choose operation > [Laser] Laser preparation
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Laser preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `laser-material.yaml`, `laser-focus.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2133/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2939/−1012).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+569/−3628).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+111/−61).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+4/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+204/−18).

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

Catalogue case 321. Laser preparation is an effective three-destination menu at 800×480 and 360: Enclosure status, Focus and Choose file are centered and immediately visible. At 640×172 only the enclosure link is complete; at 256×144 workspace status occupies the initial body. The first two routes are laser-filtered, the file route is unconditional, and the screen records the last preparation context. These are navigation choices rather than an ordered checklist or authorization to start a laser job. Proposal 1: stack · accept | n22 / n23 / n24 | Keep the three high-contrast centered choices on the large root with equal grow and measured gaps. Use an enclosure-specific icon matching the destination, and fit all captions by the same page role. Try a single row on short wide roots when all three captions and icons fit; otherwise retain full labeled rows. Preserve laser predicates and jobs.yaml file_mode=pick. | Retains the effective idle layout while improving consistency and first-view access. Proposal 2: alert · accept | prepare-machine-unknown / prepare-detect | When profile status is not ready use a small nonclosable warning with explicit Detect machine action pushing discovery.yaml. Preserve valid existing navigation. If ready but not a laser, explain the missing laser tasks; do not equate viewing the page with preparation success. | Provides a direct corrective route rather than an unexplained menu reduced to a file picker. Proposal 3: scroll_area · revise | Laser preparation | Retain the current fitting wide and round arrangement. Where geometry or a corrective alert causes genuine overflow, use one labeled vertical scroll_area with measured nonshrinking action rows, fade false when a runtime continuation cue exists, and Back/Home/Stop outside. In retained short roots prioritize the corrective action or first applicable task over generic facts. | A fill scroll_area always expands to a scroller with a nonshrinking content wrapper; applying it unconditionally may prevent the working three rows from filling their pane and introduce an unnecessary fade. Checks/uncertainties: Exercise ready laser, mixed-role, ready nonlaser, loading, error and profile changes while navigating. Keep a meaningful last-viewed state rather than auto-forwarding the remaining file link. | Check laser-material.yaml, laser-focus.yaml, jobs.yaml with file_mode=pick and discovery.yaml pushes. The Detect machine action must not issue an automatic configuration query; no selection starts work. | Verify session.last_preparation remains laser:session_id:connection_epoch at the original lifecycle point, and that a new context cannot inherit readiness. | Measure three across on 640×172 with translated Enclosure status and key gutters, test touch versus swipe, keyboard/encoder/joystick/button traversal, Back and resize. Audit eligibility at 800×600, 1024×600 and above. | The pictured laser profile does not establish filtered or unavailable-root behavior. The enclosure asset and the expanded warning action's touch bounds require inspection. A wizard or completion indicator has no supporting preparation-completion data.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/laser-preflight.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/laser-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/laser-preflight.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/laser-preflight.yaml 9 0.0 x 23.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/laser-preflight.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-31
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-31). Historic evidence; reconcile actual current revision before acting.

Laser preparation: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #laser-preflight-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-preflight-3-1). Historic evidence; reconcile actual current revision before acting.

Three preparation stations and a compact job readout: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Make Material / enclosure, Focus and Artwork read as three equally important preparation steps. Center their icon-label groups on spacious tiles, stacking icons on the exceptionally tall portrait bar to recover horizontal room for the longest label. On the 640 × 172 bar, give the longer first action more width and center Artwork across the second row while preserving the exit rail. On Universal Large, place the progress value alongside its percentage label and tighten the status groups to reveal more navigation without shrinking the preparation actions. Keep the filename on its own line. Preserve the compact 144p layout and round layouts where edge clearance and physical hints constrain alignment. The unpictured short rectangular variant receives only the wider first action and centered Artwork. The unpictured small round variant remains unchanged pending evidence of label clearance and the missing title symbol. The narrow portrait title also lacks a symbol, which presentation edits cannot add. Verify the unpictured Large fallback, long filenames, populated states, focus reveal and rail movement with companion frames. Check Universal Large eligibility against the requested above-800 × 600 threshold separately. No selector, binding, route or safety behavior changes.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Laser preparation: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — laser-preflight.md
Source: [laser-preflight.md](../../../docs/research/screen-reviews/universal-large/laser-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Laser preflight Source is `examples/interface-sets/universal-large/laser-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `4a2f5539b903a592243b4d3c863f456fc168ca5389fea83747dcba95dd287ce6`). The historical title truncates. Setup and Material fit, with Enclosure at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `f1e391a2ee3236259de8651ab95a35d3b9ff244f7aebb15f0aacb979f63e8f67` for universal-large. The historical title appears twice. All three preparation checks and four route links fit above the fixed footer. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `05b2df7e12d35969930aea1fd70c242fcc962b0601bc7fb188cef9d3ee3dbb80` for universal-large. The historical guide repeats its title. The introduction and first inspection card fit. The next card starts at the scroll edge above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
