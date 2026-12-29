# Preparation library — screen design history

**Source:** [preflight-center.yaml](preflight-center.yaml) · ID `universal-large-preflight-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b74e07b77a50a89631c60482ee1f80ec1053c0edfaa99988343e746e42dcad1b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of the preparation screens for each machine type.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (29), `button` (24), `container` (24), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Preparation library`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for the machine profile.`, `Available tools`, `Print preparation`, `Milling preparation`, `Laser preparation`, `Drawing preparation`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Preparation library
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Preparation library

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `extensions.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1155/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3316/−300).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+75/−2902).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+154/−104).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+94/−18).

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

Catalogue case 346. At 800×480 the five preparation routes are well spaced with readable centered icon-and-caption groups. The 360 circle shows four complete choices and a continuation cue for Turning. The 640×172 bar fits only Print preparation and a fragment of the following row; 256×144 shows generic status. The duplicate clipboard imagery makes different processes less recognizable, but the labels remain clear. This menu is a filtered library of alternatives, not a wizard or a record of completed tasks. Proposal 1: empty_state · accept | n22 / n23 | Use centered conditional instances for waiting, profile error and ready with no operations, with only the last exposing Available tools → extensions.yaml. Retain the same ready-plus-five-flags predicate and task title; use short titles on compact roots. | Makes unavailable states intentional without mistaking a profile error for an empty capability set. Proposal 2: panel · accept | n24–n28 | Use a plain wrapping row panel where width supports two measured equal-growth buttons, especially short landscape. Retain the five fitting landscape rows and round single column where better. Match distinct operation icons to arrival screens. At entry, bypass a sole safe preparation link only after validating both callers, guards, history and destination state; never bypass n23's explanation. | Shows more relevant alternatives without adding a picker or making unsupported operations selectable. Proposal 3: scroll_area · revise | Preparation library | Keep the fitting landscape column and existing working round order. Where overflow occurs use one labeled vertical fill scroll_area with nonshrinking measured rows, fade false where there is a continuation cue, and the existing exits outside. Show only the resolved content, with the relevant fallback replacing—not following—an empty list. | A fill scrolling container is not needed for five fitting landscape rows. Its nonshrinking content wrapper can strand rows or prevent the intended height sharing, and the default fade risks cutting off the final caption. Checks/uncertainties: Test all five single flags, all-role and sparse mixed profiles, waiting, loading, error and ready/no-operation cases. Confirm only the last gets Available tools→extensions.yaml, with no automatic activation. | For a stable sole preparation destination evaluate bypass separately from workspace-guide and prepare callers, retaining its last_preparation lifecycle and one-Back return. Never redirect because an open list changes. | Check all five exact navigation targets, common measured icon/caption fit and distinct approved assets matching each arrival. No configuration query, homing, heating or job start occurs on these links. | Exercise touch, wheel, keyboard, encoder, joystick and button reveal through Turning preparation, resize and restoration, both themes and the supported family boundary. | Only the full simulated role set is shown. Caller guards, actual single-link redundancy and matching operation-specific assets require confirmation. A static listbox would add selection state and a 280 px cap without improving navigation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/preflight-center.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/preflight-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/preflight-center.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/preflight-center.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/preflight-center.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-18
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-18). Historic evidence; reconcile actual current revision before acting.

Preparation library: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #preflight-center-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preflight-center-2-1). Historic evidence; reconcile actual current revision before acting.

Five preparations in one glance: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Make the preparation type the immediate decision, with Back and Stop always available. Tighter row spacing and modestly lower minimum heights bring Turning into view on the 360-pixel square and both 800 × 480 layouts. Taller panels gain evenly expanding choices instead of unused space above the footer. The narrow portrait uses smaller, consistently stacked labels to recover Drawing preparation and exploit its spare height. Center the Large state reading while retaining job and progress context. Preserve the clean small square, pictured round display, 144p layout and landscape action rail. Unpictured short rectangles receive smaller row minima, and larger round layouts gain taller choices. Other unpictured round variants retain their conservative geometry pending edge checks. Verify conditional profile and tool states, narrow-label fit, focus reveal, round edges and companion rail frames after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress wording and bindings remain unchanged.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Preparation library: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — preflight-center.md
Source: [preflight-center.md](../../../docs/research/screen-reviews/universal-large/preflight-center.md). Historic evidence; reconcile actual current revision before acting.

# Preparation library Historical round browser first frame at 360×360 with the synthetic profile (JPEG `184656b09cc04b50ae1b17e497b293f48d90b0e9be93fd7c7ff429820ccdcecc`). The title ellipsizes. Print, Milling and Laser preparation fit. The Drawing and Turning links require scrolling. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `fedbce357ef8f9a1ddee14a48eb04d62117d5694e1b60795895ddfeb097ee584` for universal-large. All five preparation destinations fit. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c0c9cfeda38651129327ee2eab4d46e2ba685939757e9a9666afe93515c90aad` for universal-large. All five preparation links fit above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
