# Turning preparation — screen design history

**Source:** [turning-preflight.yaml](turning-preflight.yaml) · ID `universal-small-turning-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b8037b2bbc184415d2fdde68bf9df8501ff1900bc010708a2535c3a0bf7d85d8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a lathe job, covering setup, tool, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (34), `text` (14), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Turning preparation`, `Machine type not detected`, `Detect machine`, `Turning setup`, `Tool selection`, `Select work system`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Work system`, `Lathe prep`, `Turning prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation
- Machine dashboard > [Tasks] Choose operation > [Turning] Turning preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Turning preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `turning.yaml`, `tools.yaml`, `work-offset.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1533/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2886/−739).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+202/−2197).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+18/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+317/−31).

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

Catalogue case 456. This is a four-way lathe preparation launcher, not a mandatory sequence. At 800×480 all four names and symbols are already centered and readable in equal strips; a 2×2 alternative is a comparison, not a proven fix. The 360 list uses the chord well. At 256×144 and 640×172 the upper two icon stacks contrast with left-aligned lower tiles; the latter has spare room for larger captions. The historical preparation stack/spacer idea favors grouped equal peers, not artificial gaps; wizard or progress_steps would imply completed machine checks. Proposal 1: panel · revise | Turning setup | Trial two measured stretch row stacks in a plain column panel at 800 with matched height allocation. Let the remaining first-row route grow when Turning setup is absent, or use a measured three-choice arrangement without padding out a missing task. Keep the existing 800 strips if the grid worsens scan order or translations. Preserve the round list and compact grids, original guards and last_preparation action. | A wrapping panel with zero-basis children does not itself define a two-column grid, and a permanently paired row can leave a hole after the lathe-only button disappears. Proposal 2: stack · accept | Select work system | Use small-gap stretch row stacks and equal child grow/basis for both paired rows. Center symbol and label together in both lower tiles on the bar and micro panel; keep the shorter Work system text where required and remeasure fixed button typography. | Consistent scanning and hit geometry without introducing a stepper or extra heading. Proposal 3: alert · revise | prepare-machine-unknown | Use a small nonclosable warning with a status-specific short text and events.action pushing discovery.yaml on roomy variants. Retain a separately bounded Detect machine button if localized length, focus targeting or the micro height fails; never add a duplicate. Use one continuous body viewport when the extra status displaces choices. | Detect machine fits the 16-character alert action limit in English, but the actual alert expands the action below its message and provides no explicit touch-height minimum. Non-ready includes loading and error, not just failed detection. Checks/uncertainties: Compare ready lathe, ready other, hybrid, loading, error and absent profiles at all four sizes and cutovers; check both lower tiles and full Select work system accessible wording. | Trace all three entry paths; verify turning.yaml, tools.yaml, work-offset.yaml and jobs.yaml with file_mode:pick. Preserve the original lathe:session_id:connection_epoch visit write and its timing, not a readiness assertion. | Exercise keyboard, touch, joystick, rotary and two-button navigation, focus after discovery, Back, resize and system recovery; no route activation should start a job. | Only the four-link fixture is shown. The detection group's parent, lifecycle trigger and effect of the proposed large grid on physical navigation remain unseen.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/turning-preflight.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/turning-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/turning-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/turning-preflight.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — turning-preflight.md
Source: [turning-preflight.md](../../../docs/research/screen-reviews/universal-small/turning-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Turning preflight Source is `examples/interface-sets/universal-small/turning-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `3a9108beae364c4e3053125182386808c9569ac9e90a69c974080000e9a51175`). The historical title truncates. Setup, Chuck and Tool fit. Coordinates reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `72c5aebaf8c15f345f9623e29e33893f9c0341e3de214b80f39c0259af9dc758` for universal-small. All three preparation checks and all four links fit above the fixed footer. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `38b56adbe4c7f4a823bc44dd7b2c8948d58dad6328ff70bb38c5ffbf57a38343` for universal-small. Historical guide repeats its title. The workholding reminder and first inspection step fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
