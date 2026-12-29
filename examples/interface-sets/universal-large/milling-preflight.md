# Milling preparation — screen design history

**Source:** [milling-preflight.yaml](milling-preflight.yaml) · ID `universal-large-milling-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5f22c053524dca0c44da8b0cc7fe65856a9d7ef59492feede01ce01ad174b347` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a milling or routing job, covering homing, origin, tool and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `navigate` (23), `button` (18), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Milling preparation`, `Machine type not detected`, `Detect machine`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Reference`, `Select work system`, `Choose file`, `Choose file and return`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Milling preparation
- Universal workspace > [Tasks] Choose operation > [Milling / routing] Milling preparation
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Milling preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `homing.yaml`, `work-offset.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2125/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2836/−919).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+565/−3612).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+116/−57).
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

Catalogue case 331. Reference, Select work system and Choose file already occupy three balanced, legible rows at 800×480 and 360. At 640×172 only Reference is fully exposed; the 256×144 body begins with the generic rail. The source does not contain a separate tool-selection action despite the description, so that omission should be audited against actual callers rather than silently adding a command. This preparation screen records a CNC last-viewed context; it does not verify that the machine is referenced or ready to cut. Proposal 1: alert · accept | prepare-machine-unknown, prepare-detect | For status != ready replace the separate notice/action pair with a small nonclosable warning alert, text bound to waiting versus profile-read failure when known, action_text Detect machine, action pushing discovery.yaml. Preserve existing visibility of every other link and the session last_preparation assignment. | Pairs the failure with its correction instead of making the operator infer why discovery is offered; uses some vertical space only when needed. Proposal 2: panel · accept | n22–n24 | Keep the ready-state vertical layout on wide and round roots; refit equivalent button roles together. On eligible short landscape roots use a plain wrapping row with equal growth and minimum widths sufficient for Select work system. Preserve Reference→homing, work-offset and jobs(file_mode=pick). | Shows more preparation choices without implying a mandatory sequence. Proposal 3: scroll_area · revise | Milling preparation | Leave the successful wide and round roots intact unless measurements show a gain. For retained overflowing short roots use a single labeled vertical scroll_area containing the conditional warning and nonshrinking action rows, with fade false if the runtime already indicates continuation. Keep Back/Home/Stop and the shared rail geometry stable. | Using a vertical fill viewport unconditionally can remove effective growth of the three fitting rows. A wrapping row panel's own scroll direction would also be horizontal. Checks/uncertainties: Test profile status unknown, loading, error and ready, including a role change during a detection detour. Retain the exact nonready guard and session.last_preparation assignment cnc:session_id:connection_epoch. | Inspect alert action expansion: Detect machine must fit its 16-character action-text limit, remain touchable and push discovery.yaml only. Preserve a separate guarded action if translation or hit size fails. | Confirm Reference pushes homing.yaml, Select work system pushes work-offset.yaml and Choose file pushes jobs.yaml with file_mode=pick. No homing, offset change or job_start request occurs here. | Check all three callers, keyboard/rotary/joystick/buttons and swipe reveal, rotated bar, mirrored layout and larger rectangular selection boundaries. | Only the ready three-link variant is shown. The historical dropdown_button and multiselect homing proposals do not fit these independent navigation routes; no evidence supports an authored multi-axis command or mandatory preparation sequence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/milling-preflight.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/milling-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/milling-preflight.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/milling-preflight.yaml 9 0.0 x 23.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/milling-preflight.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #milling-preflight-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#milling-preflight-3-1). Historic evidence; reconcile actual current revision before acting.

Give the coordinate step room to breathe: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Milling preparation is a three-way choice between referencing, setting work coordinates and selecting a program. Keep Back and Stop immediately accessible. On the narrow portrait bar, stack the icons and use smaller labels to address the visibly truncated coordinate name. On the landscape bar, center the three action groups within their existing rows while retaining the exit rail. Give the shortest panel a clearer title gap and taller exits. Add separation on the compact square and unpictured compact round layouts. On Universal Large, center the machine state and pair Progress with its reading horizontally to reclaim space for navigation. Preserve the clean standard panels and full-size round layout. The narrow label fit, unpictured roots and larger resolutions need rendered verification. Check the missing title symbols on narrow portrait and compact round, physical hint overlap on round Stop, and rail continuity with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings, routes or safety behavior changed.

### Existing Markdown review (recorded at earlier revision) — milling-preflight.md
Source: [milling-preflight.md](../../../docs/research/screen-reviews/universal-large/milling-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Milling preflight Source is `examples/interface-sets/universal-large/milling-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `fd2fb73a7a6fa09eb1db35f661631d00cb31d4aa37d0fb359a28efcb75b9dc85`). The historical title truncates. Setup and Workholding fit, with Reference at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2000161ea45111b18b93f5b147b8e61bf948256e168267d9ff1ddc5391616799` for universal-large. All three preparation checks and four links fit above the fixed footer. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `31e614ed76b5130c76aeb5a52a24df6cff8530aaeb27163c5dcbf3840aab6261` for universal-large. The historical title repeats. The introduction and first preparation check fit. Later checks continue below the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
