# Drawing preparation — screen design history

**Source:** [drawing-preflight.yaml](drawing-preflight.yaml) · ID `universal-small-drawing-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `969fcd5476eeb1ee084d8b8384f2b0e08a219a021e21fd77cfb19fcf358de7ef` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a pen plotter job, covering media, pen, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (34), `text` (14), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Drawing preparation`, `Machine type not detected`, `Detect machine`, `Media`, `Pen`, `Drawing origin`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Drawing`, `Drawing prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Drawing preparation
- Machine dashboard > [Tasks] Choose operation > [Plotting] Drawing preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Drawing preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `media-load.yaml`, `pen.yaml`, `coordinate-systems.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1533/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3130/−739).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+265/−2483).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+43/−31).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+33/−20).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+319/−34).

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

Catalogue case 392. At 800×480 the four navigation links are evenly distributed but unnecessarily wide. The 360 circle's four-row list is readable; Choose file is slightly less prominent than its peers and near the footer. The micro grid shows all four labels, and the 640×172 grid is strong except for Choose file's left alignment. Media and Pen depend on the plotter flag; Drawing origin and Choose file remain independent routes. The preparation context belongs to the screen. Proposal 1: stack · accept | n6–n9 | Use two equal-growth rows of two at 800×480, preserving Media/Pen then Drawing origin/Choose file. Center symbols with captions as a unit, fit all four together including Choose file, and correct its bar alignment. Retain the readable round column and compact grid. Reflow only visible children when plotter links vanish; avoid an empty first row. | Uses landscape width for balanced task targets while keeping the full task order and file-picker semantics. Proposal 2: alert · revise | prepare-machine-unknown and prepare-detect | Bind one compact, nonclosable local reason for each not-ready state and retain the existing separate Detect machine push to discovery.yaml where supported. If using action_text instead, measure its actual expanded button and remove the duplicate original only after equivalence is established. Do not introduce detection copy for ready nonplotters. | The source says only profile status is not ready; a read failure, loading and an undetected machine need different wording. The alert's action is a text button underneath the message, with a 16-character limit, so it may not match the current discovery target's usability. Proposal 3: scroll_area · accept | Drawing preparation | Allow the full visible task group, including the conditional detection affordance, to overflow one vertical body viewport. Keep its top accessible, use a small gap above the fixed footer and preserve the rail on 640×172. | Protects the last file-selection target from the round bottom chord when extra content appears. Checks/uncertainties: Compare the proposed landscape grid with the existing four centered strips and the already complete micro grid. Preserve Media/Pen followed by Drawing origin/Choose file in logical order, including when the first two disappear together. Check gap above exits and the bottom chord, long translations and bar pins of 21/26 pixels. | Trace media-load.yaml, pen.yaml, coordinate-systems.yaml and jobs.yaml with file_mode pick. No homing, pen operation or start may occur merely on navigation. | Exercise direct Tasks, operation chooser and preparation-library callers. Preserve the existing last_preparation session value containing plotter, session_id and connection_epoch, and verify system recovery invalidates stale context without replay. | Check touch drag, wheel, keyboard, encoder, joystick and two-button focus reveal, return and resize with detection messages present. | Only a ready plotter fixture is pictured. The parent guards for partial profiles and actual lifecycle timing are unseen. A wizard, stepper or progress_steps would falsely imply an ordered checklist or completion state absent from the source.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/drawing-preflight.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/drawing-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/drawing-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/drawing-preflight.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #saved44
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved44). Historic evidence; reconcile actual current revision before acting.

Drawing preparation: Center the four short destinations. Inline icons keep each compact row legible.

### Existing Markdown review (recorded at earlier revision) — drawing-preflight.md
Source: [drawing-preflight.md](../../../docs/research/screen-reviews/universal-small/drawing-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Drawing preflight Source is `examples/interface-sets/universal-small/drawing-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `a207e948cc32b6cb3b0241a6ba1d93f457ff3e7f652c9f250c365a50b347d98c`). The historical title truncates. Setup, Media and Pen fit. Origin reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7c85987d38d905d91fb23365347539812581707f53360b998b8d429b16fd7d91` for universal-small. The media alignment and drawing-origin guidance and first preparation card fit. Later steps start below the scroll cue. The historical heading repeats in the body. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `5570f17e22528c12d37aa721de0fb5db57f7890b5c6f93aebea99758daf94e19` for universal-small. The alignment guidance, Media, Pen and Origin steps and four destination links fit. The historical title repeats. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R24 astra-391-1: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Choose file now matches the other text and icon scale. Existing column/chord and exits preserved; modest fit-only improvement. Choose file moves toward the peer alignment, but the lower row still does not center both captions as cleanly as the upper row. Full captions visible; partial improvement. Choose file uses common text role and slightly larger icon; original already fit. No geometry or route improvement. No production change or workflow approval. Baseline `969fcd5476eeb1ee084d8b8384f2b0e08a219a021e21fd77cfb19fcf358de7ef`; draft `440d03f469294babe4381d3e32165f32ca38478fa248f80e6f85f0b4bffc127f`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-391-1).
