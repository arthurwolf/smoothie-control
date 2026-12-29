# Choose operation — screen design history

**Source:** [operation-center.yaml](operation-center.yaml) · ID `universal-small-operation-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `74f002638d28b4663286a01b0917d8d8eab0f7289d81548fb73861d41007cccc` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which kind of work to prepare (printing, milling, laser, plotting, turning), filtered by detected machine.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (49), `container` (28), `text` (14), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Choose operation`, `Waiting for the machine profile.`, `Available tools`, `Printing`, `Milling / routing`, `Laser`, `Plotting`, `Turning`, `Back`, `Stop`, `Operation`, `Reading machine profile.`, `Operations`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 359, "priority": 40, "shape": "round", "min_height": 160, "max_height": 359}`; `{"shape": "round", "min_width": 320, "min_height": 320, "max_width": 479, "max_height": 479, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation

Outgoing authored navigation targets (sample): `extensions.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+717/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2287/−200).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+57/−529).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+14/−14).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−10).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+6/−12).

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

Catalogue case 427. The chooser has five complete simulated operations, all marked by the same clipboard. On 800×480 this is a legible but repetitive five-strip menu; the 360 Operations column uses wider rows and retains all five. The 256×144 rows are approximately 18 px high and the 640×172 list uses roughly 28 px rows despite broad available width. Operation choice opens preparation, not execution. Static tabs or select would obscure individual profile guards, and a wizard would impose nonexistent ordering. Readiness and the count of final eligible routes must drive the fallback, not just the presence of flags. Proposal 1: panel · revise | n8–n12 | On 640 trial two or three measured columns with equal-width visible peers and a balanced final row; retain the existing 800 list if faster to scan. Keep the round column. Use verified destination symbols rather than generic clipboards where available. At the originating Tasks activation only, bypass the chooser for exactly one ready, safe eligible preflight after comparing all guards, arguments and entry behavior. Leave direct entry stable and never redirect on a live count change. | An unconditional wrapping-panel replacement has no guaranteed column count, and bypassing from a changing live profile risks stale decisions or extra history. The packaged availability of distinct symbols is unconfirmed. Proposal 2: empty_state · accept | n6 / n7 | In the ready-zero branch center No operations reported with a single Available tools action navigating to extensions.yaml. Use small size on constrained panels, preserve the page title and fixed exits. | Makes the fallback useful without automatically leaving the explanatory state. Proposal 3: alert · accept | n6 profile error branch | Show a nonclosable concise profile-read failure alert only for status error. Keep ordinary exits, no invented reconnect or controller request, and no tools action unless its existing predicate is true. | Makes failure distinct from waiting without implying a machine fault or false retry capability. Proposal 4: label · revise | n6 waiting branch | Use centered primitive text or a measured label wrapper: Reading machine profile only for a reported loading state and Waiting for machine profile otherwise. Keep the original nonready/nonerror guard and preserve the title and exits. Do not add an animated loading component. | The waiting branch includes absent and unfamiliar profile status, not necessarily an active read. A label cannot guarantee centered alignment through a text_align prop. Proposal 5: scroll_area · accept | Choose operation choices | When minimum physical target size or measured captions exceed the available body, use one vertically scrolling window with a trailing affordance and permanent exits, rather than squeezing all five rows or adding pages. | Retains usable targets on small panels while permitting the normal full-fit case. Checks/uncertainties: Exercise all five individual roles, combinations, ready-zero, unknown, loading and error, including retained flags during a failed read. Only ready-zero offers Available tools→extensions.yaml; avoid stale operation focus. | Verify exact pushes to print-preflight.yaml, milling-preflight.yaml, laser-preflight.yaml, drawing-preflight.yaml and turning-preflight.yaml. Check bypass history, direct-entry cycles and one Back to the last meaningful caller; no machine action or automatic preparation confirmation. | Compare four sizes, long Milling / routing text and physical key clearance. Test swipe versus activation, wheel, keyboard, joystick, rotary and two-button focus reveal, selection, return and resize. | Only the maximal profile is rendered. Caller implementation, preflight entry state, selected assets and physical row usability have not been established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/operation-center.yaml 5 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/operation-center.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/operation-center.yaml 7 12.4 x 4.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/operation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/operation-center.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — operation-center.md
Source: [operation-center.md](../../../docs/research/screen-reviews/universal-small/operation-center.md). Historic evidence; reconcile actual current revision before acting.

# Choose operation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0a8870658b5892f9f846cebddc15262d9886076836793e8eda7902a5028365c4`). The full heading, five operation destinations and discovery and permission explanation all fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `74b17a12b4a2862bd062fb7bf47400ad989ab399ac6ac3aa20fae978a8d5705d` for universal-small. Five operation links and the discovery explanation fit above Back and Stop. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `8b3cec00cedce1c50a2a00802fd64e05bd7261f5bfc2ae517de562e58e19d41e` for universal-small. Four operation links fit. Turning starts at the scroll edge above the fixed footer. No control was activated. ### Current medium round disposition Improved and verified at 320–479 px round. The visible Operations heading leaves room for larger choices. The heading retains its complete accessible name. See the [render, navigation and pack evidence](../inventory/catalogue-capture-recovery.md#universal-small-medium-round-guides).

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
