# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `plotter-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `43d147b729b9f40ca5a15b8e50977a0933b9c282866fc5780a7bc82a042c9e97` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (64), `container` (40), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `Preparation`, `Reference`, `Move axes`, `Temperature`, `Work origin`, `Tool selection`, `Back`, `Stop`, `Prepare`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `drawing-preflight.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/common/motion.yaml`, `shared/machine-v1/common/temperature.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1846/−293).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+100/−262).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+59/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+91/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+305/−9).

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

Catalogue case 229. At 800×480 Prepare machine displays five full-width entries through Work origin; Tool selection lies below. The 360 and 256×144 roots show four complete links and a partial next row. At 640×172 a narrow-font list uses only a fraction of each row's width and likewise hides the final tasks. The generic Preparation button points to the plotter's Drawing preparation, not print preparation. This is an independent launcher, not an ordered process. Proposal 1: panel · revise | Preparation / Reference / Move axes / Temperature / Work origin / Tool selection | Author measured column minimums and explicit equal-growing row peers for the fitting 800 and 640 roots. Compare 256×144 paired short labels with the current full-width list; retain a vertical list if the hit or caption threshold fails. Use Drawing prep with its full accessible name, preserve Reference as navigation and collapse conditional Temperature without leaving a hole. Keep the original plotter-specific motion.yaml and temperature.yaml links. | Two micro columns and three bar columns are plausible but not guaranteed by wrap:true; all-zero-basis children can collapse into a single line. The long Drawing preparation name and Tool selection need real width after key hints. Proposal 2: scroll_area · accept | Tool selection | Use one fill-height viewport for any remaining overflow, especially 360 round. Give it a visible trailing cue and sufficient safe insets; keep Back/Home/Stop outside and avoid same-axis nesting. | Maintains readable rows and complete access when the compact grid cannot fit. Proposal 3: alert · accept | prepare-machine-unknown / prepare-detect | Use a concise nonclosable alert while the profile is not ready, with a Detect machine action that preserves discovery.yaml push. Differentiate loading from failure when known. On micro roots retain a separate discovery button if the alert cannot fit without clipping. | Connects the profile problem and its remedy without disguising discovery as another preparation command. Checks/uncertainties: Compare all six routes in order with and without Temperature and with conflicting extruder/bed flags. Verify the thermal destination is meaningful for each qualifying plotter profile rather than adding Filament or calibration from unrelated families. | Simulate loading, error, unknown and ready states, manually activate Detect machine and confirm the relative discovery.yaml target. Inspect alert action height and return focus during a profile transition. | Check complete hit rectangles, rail widths and translated captions on all four sizes. Traverse to Tool selection by wheel, swipe, arrows, rotary, joystick and two-button inputs; verify scroll and focus restoration after resize. | No reference, tool, motion or thermal command may result from entering a link. | No non-ready capture, controller-specific thermal configuration or populated tool view is present. Historical Prepare stack and spacer proposals should serve the measured grouping only; a wizard or checklist would misrepresent independent destinations and completion.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/prepare.yaml 5 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/prepare.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/prepare.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/prepare.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/plotter/prepare.md). Historic evidence; reconcile actual current revision before acting.

# Prepare machine ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark and synthetic connected controller. Guided preparation, its explanation, Reference axes and Move axes are fully readable. The scroll marker signals more content above the fixed Back and Stop actions. This initial view verifies placement only. No machine action was used. Capture SHA-256 `370ca5d2ed25fe3e745ee2d4c1cf5e4e0e0152f9964d2aaa2463afeb9667c8ac`. Round browser initial frame at 360×360 (JPEG `4567bb1d032607623eb7d59c76a1eaf2d70104e8d2cdebb1a5256b460c04c1ab`). The historical heading is shortened to Prepare…. Guided preparation and the visible movement links fit. A lower scroll indicator touches the visible Move axes label. This capture predates the shared title and scroll-indicator repairs. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `739484263f252a013933a14575a4b8c5d7ba06535535fd95c093e979aa3ca080` for plotter. The Guided preparation card and the six remaining preparation links fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
