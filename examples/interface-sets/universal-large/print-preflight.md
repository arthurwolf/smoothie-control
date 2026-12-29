# Print preparation — screen design history

**Source:** [print-preflight.yaml](print-preflight.yaml) · ID `universal-large-print-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `984a5ce72cc7b7024c9d4b78ec2579d2848a630aec3233076ff639034f4867b6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a 3D print, covering filament, temperatures and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `navigate` (23), `button` (18), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Print preparation`, `Machine type not detected`, `Detect machine`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Filament`, `Temperatures`, `Choose file`, `Choose file and return`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Print preparation
- Universal workspace > [Tasks] Choose operation > [Printing] Print preparation
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Print preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `filament.yaml`, `temperature.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2133/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2961/−1020).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+573/−3648).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+117/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+205/−19).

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

Catalogue case 348. At 800×480 and 360 Print preparation already offers an effective balanced sequence of independent links: Filament, Temperatures and Choose file. At 640×172 only Filament is visible initially; at 256×144 setup is displaced by State/File. The first two choices are not equivalent capability gates: bed-only machines must retain Temperatures without Filament. Choose file is always a picker. The session's last_preparation write is a record of viewing this task, not confirmation of heat or filament readiness. Proposal 1: stack · accept | n22 / n23 / n24 | Use a small-gap horizontal stack with equal grow and zero basis on the short wide root, allowing only visible children to contribute. Keep the successful round column. Center icon and label together, with clear borders on pale backgrounds. Preserve extruder/bed guards and jobs.yaml file_mode pick. Keep last_preparation's session and epoch write at its existing lifecycle point; do not auto-bypass a single link until that state is preserved. | Makes file selection directly discoverable without collapsing the meaningful preparation context or implying start. Proposal 2: alert · accept | prepare-machine-unknown / prepare-detect | Use a small persistent nonclosable alert with separate waiting/error copy and Detect machine pushing discovery.yaml while the profile is not ready. | Provides an actionable reason for missing heater links without inventing a failed readiness check. Proposal 3: scroll_area · revise | Choose file | Retain the fitting column and measured short-bar row as appropriate. For genuine overflow use one labeled vertical fill scroll_area containing a nonshrinking conditional alert and action groups. Keep exits outside, leave the final target clear of the continuation indicator, and place task links first on any retained micro root. | A permanently installed scrolling wrapper is unnecessary on the good roots and could make a working three-row layout less balanced. Checks/uncertainties: Test extruder only, bed only, both, neither, mixed printer and nonready profiles, including flags changing while the operator is on a detour. | Inspect filament.yaml, temperature.yaml and jobs.yaml with file_mode=pick. Verify no direct heater, feed, file-start or profile query request from this menu. Confirm the nonready alert's Detect machine action pushes discovery.yaml and fits its literal action-text limit. | Check session.last_preparation remains printer:session_id:connection_epoch at the existing lifecycle point, with changed context invalidated. Do not bypass the one remaining link if this context would be lost. | Exercise all three callers, translated and mirrored labels, centered icon-and-caption placement, touch scrolling, keyboard/encoder/joystick/two-button focus through the picker and Back, resize and actual family eligibility. | Only the populated ready fixture is pictured. The alert's compact action height and restored focus need runtime checks. Historical checkbox, badge, chip, stepper, wizard and segmented preflight proposals have no supporting verified checklist or selected-mode data here; adding them would imply readiness unsupported by this menu.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/print-preflight.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/print-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/print-preflight.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/print-preflight.yaml 9 0.0 x 23.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/print-preflight.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-02
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-02). Historic evidence; reconcile actual current revision before acting.

Print preparation: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #print-preflight-4-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#print-preflight-4-1). Historic evidence; reconcile actual current revision before acting.

Make print readiness readable at a glance: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Compact the large layout’s State and Progress into horizontal label/value pairs, retaining the full width for the job filename and exposing more navigation without shrinking preparation actions. Center the round display’s three icon-and-label groups. On the narrow portrait display, use smaller button lettering and stacked icons to recover space for the visibly truncated Filament preparation label. Increase separation around the compact rectangular menu and footer. Preserve the clean standard panels, micro landscape rail and short inline rows. The narrow label and round edges still need rendered verification. Unpictured compact variants remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, including its compact fallback. Verify rail continuity against companion destinations and confirm live job refresh separately.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Print preparation: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — print-preflight.md
Source: [print-preflight.md](../../../docs/research/screen-reviews/universal-large/print-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Print preparation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `f4c63286b2be2692384c03ace25e8919588f2e52bf35f47d0d39e29d2bd96429`). The first checklist card fits, the second continues at the scroll boundary, and the header hides its distinguishing word. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `681b04044eda80ea996c17af547c65ed574e2c0cbfa7d94917a155593338ddc8` for universal-large. All three preparation checks and four links fit. The historical title repeats. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `6f5cf3fc2f3be2cc250a5bffc87e1298a7f8f57856c76a6680b8ae1ae1b7d665` for universal-large. The historical title repeats. The introductory note and Build surface check fit. The next card begins at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
