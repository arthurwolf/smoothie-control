# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `universal-large-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `01b0f0fcef9b4ad1e40ca7e8c1f163b217e39a7d029932a6716f57c074a321c6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `button` (24), `container` (16), `text` (8), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `preflight-center.yaml`, `job-center.yaml`, `health-center.yaml`, `coordinate-center.yaml`, `observation-center.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [extensions.md](extensions.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1779/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3797/−806).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+59/−3804).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−35).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+48/−18).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 369. At 800×480 the first four destinations share one surface, while Readings and controls occupies a disproportionately tall separate strip. The circle presents four compact links and a lower continuation cue; 640×172 shows only Preparation library in a tall row. The micro fallback displays State/File rather than an index. The first destination is one of six mutually exclusive routed alternatives, not six choices for the operator. Proposal 1: menu_link · accept | n25 | Use normal menu links for the five task destinations on wide roots, retaining existing icons and each authored activate push. Keep n25–n30 mutually exclusive: name single-profile links Print preparation, Milling preparation, Laser preparation, Drawing preparation or Turning preparation using verified destination labels, and retain Preparation library for preflight-center. Preserve the current rail separately; use labeled buttons on chords where link markers cannot fit. | Signals navigation and makes the profile-dependent destination predictable without inserting an intermediate picker. Proposal 2: stack · accept | n34 | Lay out all five resolved destinations with consistent insets, row growth and gaps, removing the special tall final row. On wide short rectangles try two compatible columns with natural wrapping for the longest captions, without separating alternative preparation branches. | Makes Readings and controls a peer rather than a visually exceptional action; trades excessive whitespace for scan consistency. Proposal 3: scroll_area · accept | n31 | Provide one labeled task list, first on compact roots, with a visible overflow affordance and fixed Back/Home/Stop. Preserve the secondary workspace destinations without putting their state/file block ahead of the index on 256×144. | Restores a useful first choice and access to the fifth entry on a circle without pages. Checks/uncertainties: Check each ready single-role profile: printer, CNC, laser, plotter and lathe must push print-, milling-, laser-, drawing- or turning-preflight respectively. Mixed, unknown, incomplete and no-role profiles must retain preflight-center.yaml. Check exactly one preparation link and five logical destinations after each update. | Verify job-center.yaml, health-center.yaml, coordinate-center.yaml and observation-center.yaml pushes; preserve the Settings-current workspace rail independently. Check both Settings and More controls callers for correct one-step Back and no command. | Compare the 48-pixel menu_link expansion, 24-pixel icon, 10-pixel marker, two gaps and padding against full translated captions. The link text and icons are decode-time constants; assign each alternative separately. On the circle retain the original buttons if a marker or ellipsis loses the distinguishing word. | Inspect equal heights and visible gaps on wide roots, first complete row on the short bar, touch drag without activation, keyboard/wheel/encoder/joystick/two-button reveal to Readings and controls, and restored scroll through resize. Test active profile change without accidentally activating a replacement item. | Check the requested large-rectangle boundary and an alternative family for smaller panels before implementing fallback-only changes. | No populated single-profile destination comparison or actual family selection is shown. A navigation_rail would keep screen-local selection rather than the existing authored current route, and a static tree_view or configurable_entry_list would introduce unsupported hierarchy or gesture semantics. No extra disclosure or wizard is justified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/workspace-guide.yaml 11 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/workspace-guide.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/workspace-guide.yaml 11 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/workspace-guide.yaml 15 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/workspace-guide.yaml 14 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-01
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-01). Historic evidence; reconcile actual current revision before acting.

All tasks: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #workspace-guide-7-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#workspace-guide-7-0). Historic evidence; reconcile actual current revision before acting.

Five destinations at a glance: Now fully in view — Settings, Settings · Fixed workspace rail Make Observed machine state discoverable alongside the four guide topics. On standard squares and landscape panels it currently falls below the visible list despite generous spacing. Reclaim that space with slightly shorter rows and tighter group spacing. Give the narrow portrait and small square variants larger, more consistent touch targets instead of leaving a disproportionately tall final action and empty space. Fit the short landscape list beside its existing action rail while retaining scrolling for additional conditional entries. Keep Back and Stop fixed, preserve the successful Universal Small round layout, and place the live progress value beside its label on Universal Large. Unpictured sizes, conditional entries, round-edge clearance and focus reveal require rendering checks. The narrow portrait title lacks a symbol, which needs a structural edit. Request companion frames to verify rail consistency and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · All tasks: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/universal-large/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# Workspace guide Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4ef3ab6ff3f3062bbbd82e0cfe3b7f8a1f08cae5438003871ff76e2489c279b4`). Preparation library and Job lifecycle fit below the readable introduction. The historical title ends after Workspace and further destinations continue beyond the scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `b2fe19f51ddadb91b8a3e9645d1d62aafbc002376bcdca6d3dc863df2d419275` for universal-large. Ten links fit beside the status sidebar, with Output Reference below the scroll cue. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `6e0a46b0cdb472f81cd4507c27a72a1fc41c3a7fc5a2bb66ea6f807c51147a44` for universal-large. Opening guidance, Preparation library and Job lifecycle are visible above the scroll cue and footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
