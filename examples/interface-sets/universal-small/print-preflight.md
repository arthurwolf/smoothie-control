# Print preparation — screen design history

**Source:** [print-preflight.yaml](print-preflight.yaml) · ID `universal-small-print-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `16ba2ce31d5cbe6aac4e79a12af06872a2c6817f7243c27fd0efb52e903830e3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a 3D print, covering filament, temperatures and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (35), `container` (32), `text` (14), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Print preparation`, `Machine type not detected`, `Detect machine`, `Filament`, `Temperatures`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Print prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Print preparation
- Machine dashboard > [Tasks] Choose operation > [Printing] Print preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Print preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `filament.yaml`, `temperature.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1536/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2592/−665).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+210/−2166).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−15).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+313/−41).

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

Catalogue case 438. The 800×480 view gives three similarly sized destination strips but Temperatures is noticeably larger in type and icon. All three actions fit on 360 and 256×144; Temperatures has different font weight in those examples. At 640×172 the first row contains Filament and Temperatures, then a broad Choose file strip, with small left-aligned groups. This is navigation into preparation tasks, not a print authorization step. Filament depends on an extruder; Temperatures also serves a bed-only profile. A progress_steps, checkbox or wizard would wrongly translate visiting these destinations into completion. No valid temperature target, heater identity or history is needed just to choose an action. Proposal 1: stack · accept | Filament / Temperatures / Choose file | Use stretched equal-growth cells with a small gap for the visible upper pair on the bar, and center each icon and label together. Preserve the full-width folder action below. Keep the three comfortable rows on round and micro; on landscape fit all three captions and symbols to the same measured page role, revisiting the explicit temperature sizing and de-emphasizing no peer. Count only visible cells for height and width. | Makes the bar easier to scan and prevents Temperatures from appearing to be the sole primary action, without adding a decision step. Proposal 2: alert · revise | prepare-machine-unknown / prepare-detect | While the existing nonready predicate holds, display concise loading, read-failed or machine-type-unknown wording supported by the status. Use a small nonclosable alert with action_text Detect machine and events.action pushing discovery.yaml if measured action bounds are adequate; otherwise retain the original independently sized button directly after the reason. Keep the original feature gates, file picker and fixed exits; use one continuous body viewport for genuine overflow. | The small alert expands to a column of message and action, not a guaranteed inline button. Its caption-sized action may be smaller than the existing Detect machine target. A nonready status does not necessarily mean a failed profile read. Checks/uncertainties: Compare extruder-only, heated-bed-only, both and neither, including residual flags while nonready. Check there is no empty upper row, and the available picker does not expand into an isolated giant button without meaningful context. | Verify the three stable destinations by root, not their shifted IDs: filament.yaml, temperature.yaml and jobs.yaml with file_mode pick. Detection and selection are navigational here. Retain the original printer:session_id:connection_epoch visit write as metadata, never print readiness or a start command. | Check all four sizes, including 640 equal upper peers, the round bottom chord, hardware hints, consistent active type roles and long translations. Test touch, physical focus reveal, keyboard, encoder, joystick and buttons, Back to each caller and resizing. Audit a sole-file route only if state, history and explanation can be preserved. | Only the three-action state is shown. The profile-error presentation, actual selected variant, effect of filtering on the visit token and whether the downstream filament flow offers guarded load/unload are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/print-preflight.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/print-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/print-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/print-preflight.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #print-preflight-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#print-preflight-3-0). Historic evidence; reconcile actual current revision before acting.

Make print readiness readable at a glance: Layout changes · gap, padding Compact the large layout’s State and Progress into horizontal label/value pairs, retaining the full width for the job filename and exposing more navigation without shrinking preparation actions. Center the round display’s three icon-and-label groups. On the narrow portrait display, use smaller button lettering and stacked icons to recover space for the visibly truncated Filament preparation label. Increase separation around the compact rectangular menu and footer. Preserve the clean standard panels, micro landscape rail and short inline rows. The narrow label and round edges still need rendered verification. Unpictured compact variants remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, including its compact fallback. Verify rail continuity against companion destinations and confirm live job refresh separately.

### Historical comparison or proposal — screen-layout-trials.html #saved29
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved29). Historic evidence; reconcile actual current revision before acting.

Print preparation: Center each destination in its row and give the caption more weight. The longest name still fits.

### Existing Markdown review (recorded at earlier revision) — print-preflight.md
Source: [print-preflight.md](../../../docs/research/screen-reviews/universal-small/print-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Print preparation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `cb0ef137c5a266f04cccbcb5cc2cd6e33709efa26da7970775ee4a81d48749b5`). The full header and two checklist cards fit. Thermal setup starts before the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `ba2c1ec48179c3f8eb02b55341c41eba9ba68e6eb5da66348aba23baa41b5daf` for universal-small. All three preparation checks and four links fit. The historical title repeats. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `143447982398c8d88561c3292fe1084a20214291c854fad6fe4b3d61b398ed55` for universal-small. The historical title repeats. The introductory note and Build surface check fit. The next card begins at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R24 astra-437-1: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Temperatures now shares the bold inline peer treatment; no caption or chord loss observed. Centered stacks are more consistent but still use tiny text/icons inside large targets; reject as a final fit improvement. Temperatures now uses the same scale and inline placement as Filament and Choose file, and all three labels fit. No production change or workflow approval. Baseline `16ba2ce31d5cbe6aac4e79a12af06872a2c6817f7243c27fd0efb52e903830e3`; draft `d51813835c4777d69518826b54a6479b7a4edc808bd1448650c88764b0fe9750`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-437-1).
