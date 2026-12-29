# Readings and controls — screen design history

**Source:** [observation-center.yaml](observation-center.yaml) · ID `universal-large-observation-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3677dcbdecdea4bf87095089ee864903ba848df8fa52e194c8a70011c287e005` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of read-only machine observations (axes, temperature, fan, spindle, probe, configuration).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (29), `container` (27), `button` (24), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Readings and controls`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Axis positions`, `Temperature controls`, `Cooling fan`, `Spindle`, `Probe and reference`, `Detect machine`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Machine observations] Status > [Details] Readings and controls
- Universal workspace > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Readings and controls] Readings and controls

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `temperature.yaml`, `fan.yaml`, `spindle.yaml`, `probe.yaml`, `discovery.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [health-center.md](health-center.md), [status.md](status.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1231/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2491/−421).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+56/−2107).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+157/−89).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+102/−39).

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

Catalogue case 335. The 800×480 view already exposes six distinct readable destinations with consistent symbols. The 360 two-column layout is unusually successful: Temperature controls and Probe and reference use complete multiline captions rather than clipping. At 640×172 Axis positions and Temperature controls are visible with continuation below; at 256×144 a long heading and generic rail push all task actions offscreen. Although the description calls the menu read-only, several destinations lead to operational controls. This distinction should remain explicit in the title and button names. Proposal 1: panel · accept | n22–n27 | Retain all six full-width rows at 800×480 and the working two-column round layout. Use a plain wrapping panel in constrained/filtered roots with only visible children contributing height, equal grow and minimum widths for actual translated captions. Use Readings short title where the long heading displaces an action. Preserve the temperature OR condition and separate fan, spindle and probe conditions. | Maintains the successful populated design while avoiding holes and clipped links when devices disappear. Proposal 2: scroll_area · revise | Readings and controls | Keep the current wide and round grids when all resolved labels fit. Use one labeled vertical fill viewport for actual overflow with nonshrinking measured rows and a visible continuation cue that does not mask the last item. Preserve a concise title acknowledging controls where space permits and external shell actions. Put task actions before generic facts on retained compact roots. | An unconditional scroll_area and fade may degrade the fitting round grid. The short title Readings alone can obscure the fact that some destinations contain controls. Checks/uncertainties: Exercise no optional devices, each single optional device, odd counts, all six links, extruder-only, bed-only and mixed profiles. Verify hidden actions do not leave holes or focusable hit boxes. | Check Axis positions→axis-info.yaml, Temperature controls→temperature.yaml, Cooling fan→fan.yaml, Spindle→spindle.yaml, Probe and reference→probe.yaml and Detect machine→discovery.yaml. Navigation must not send a command. | Check multi-fan and multi-spindle default targeting at arrival without silently altering these routes. Exercise touch, rotary, keyboard, joystick and button reveal, return to all three callers, filtering and resize. | Compare full round labels under translations, theme changes, badge gutters and eligible larger workspaces; audit alternate selection for unsupported displays. | The supplied fixture does not demonstrate filtered layouts or nondefault device routing. Static tabs, accordion headers and configurable_entry_list would introduce state or dispatch behavior without improving this direct menu.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/observation-center.yaml 8 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/observation-center.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/observation-center.yaml 12 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/observation-center.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-42
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-42). Historic evidence; reconcile actual current revision before acting.

Readings and controls: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #observation-center-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#observation-center-2-1). Historic evidence; reconcile actual current revision before acting.

One destination per row on narrow displays, live status at a glance on large ones: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The observation center should make choosing a machine reading immediate while keeping Back and Stop accessible. The narrow portrait grid wastes vertical space while truncating destination names. Turning each pair into two full-width rows gives all six destinations equal room, with centered stacked icons and labels. Large layouts get a compact horizontal state and progress readout, preserving the full job filename width and exposing more navigation. Inline destination icons and shorter minimum rows make all six destinations fit the pictured 800 × 480 layout without scrolling, while retaining scrolling for shorter panels. The unpictured large fallback receives the same treatment. The square, normal landscape, round and horizontal rail layouts retain their existing structure. The 256 × 144 grid still risks truncating long names, and the unpictured short rectangular and small round roots need rendered checks before changing their geometry. The narrow portrait title lacks a symbol, which requires a structural change. Verify rail continuity with companion destination frames, observation refresh and configured device coverage with populated and alarm fixtures, and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum. These presentation edits preserve bindings, wording, navigation and safety behavior. All changes remain unverified until rendered.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Readings and controls: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../docs/research/screen-reviews/universal-large/observation-center.md). Historic evidence; reconcile actual current revision before acting.

# Observed machine state Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c69abe4d884f6d73b3de535f0c3fc14a30659ef050bec40ceb8483c45251e61b`). The header ends at “Observed…”. Axis positions and reference, Thermal outputs, and Cooling fit. More observations require scrolling. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `1df320a86278f02c2951a8d62701c48cfd9cacffd715be7e4948182cacc9c3ab` for universal-large. All six observation links and both footer actions fit. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `0b40beb2513ac45a4fcccd361a03c95c0c20d489d38d7cb0e60cb07740a1e474` for universal-large. The first four observation links fit. Probe input begins at the scroll edge above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
