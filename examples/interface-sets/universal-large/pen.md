# Pen and media — screen design history

**Source:** [pen.yaml](pen.yaml) · ID `universal-large-pen` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `72a649fd964f1ef9bf63aa28f1cbbd682f063283c6b7ef701fcaf22fec934781` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pen setup for a plotter, with tool choice, movement and origin.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `text` (24), `navigate` (20), `button` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Pen and media`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Pen assignments not reported.`, `Drawing coordinates unavailable`, `Pen lift not configured`, `Drawing origin`, `Tool numbers`, `Back`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Drawing preparation > [Pen] Pen and media
- Universal workspace > [Job] Job > [Review before start] Review job > [Pen / origin] Pen and media
- Universal workspace > [Job] Job > [Review before start] Review job > [Media setup] Media setup > [Pen setup] Pen and media

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `work-offset.yaml`, `tools.yaml`, `stop.yaml`.

Direct incoming source references (4, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [job-review.md](job-review.md), [media.md](media.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1625/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3070/−697).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+616/−3591).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+126/−73).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+352/−97).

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

Catalogue case 343. At 800×480 three limitations precede Motion, Drawing origin and Tool numbers. They are clear but have equal visual weight and are separated from the corresponding route. On 360 Drawing origin is bisected at the scroll edge; at 640×172 only the first two facts appear. At 256×144 generic job information has displaced the task. The substantive observation is the active work frame and its mapped X/Y reports. Pen assignments not reported and Pen lift not configured are static limitations, not evidence that the current pen is raised or assigned. Proposal 1: key_value · accept | n23 | Bind Work to the validated integer offset conversion already present. Show mapped X and Y inline on wide layouts and stacked when necessary, with signed values and reported units only for valid readings. Distinguish stale, unavailable frame and absent axis mapping; do not synthesize coordinates. | An operator can identify the relevant frame and missing axis independently instead of parsing a sentence. Proposal 2: stack · revise | n22 / n25–n29 | Use small-gap stacks with the work-frame report and verified coordinate pairs near Drawing origin, Motion beside the manual positioning context, and the two compact pen limitations near the unchanged Tool numbers route. Preserve route order and distinction, with equal growing link cells only where the labels fit. Use visible surfaces or borders on actions but keep passive reports transparent. | Pairing Tool numbers with a missing assignment could imply that selecting a tool necessarily configures a pen assignment. A large collection of equally styled warnings would also obscure the more useful origin context. Proposal 3: scroll_area · accept | Drawing origin | Use one labeled vertical body for overflow, with task content before secondary workspace facts on compact fallback roots. Keep persistent exits and reveal the full focused link. | Makes Tool numbers reachable without reducing text or introducing pages. Checks/uncertainties: Exercise work offsets 1–9 and malformed/missing/stale offsets, independently remapped X/Y, a single mapped axis, zero, negative and high-precision values and missing units. Never show work numbers under an unverified frame. | Confirm n25 pushes motion.yaml, n26 pushes work-offset.yaml and n27 pushes tools.yaml. These are not pen lift, zero or tool-change commands. Preserve ordinary Back from all three caller paths. | Check missing versus populated tool lists separately and retain job-review selection or invalidate it after a real context change. | Measure chord fit and full action reveal on the round and bar views; test touch, keyboard, wheel, physical buttons, joystick and encoder traversal, resize and eligible large-family roots. | There is no supplied pen-assignment binding, lift output mapping or direct selection contract. The static limitations should not be converted into switches, completion markers or simulated values.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/pen.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/pen.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/pen.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/pen.yaml 9 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/pen.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-15
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-15). Historic evidence; reconcile actual current revision before acting.

Pen and media: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #pen-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#pen-3-1). Historic evidence; reconcile actual current revision before acting.

Three destinations, one pen-lift status: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the icon and label together on the spacious destination buttons, with the pen-lift availability message centered beneath them. Increase equal button height limits where the round and portrait layouts strand substantial empty space, while retaining inline labels on narrow displays. Give the small square layout more separation below its title and between destinations. On the large dashboard, place the progress value beside its label and center the machine state without disturbing the job filename or navigation. Preserve the compact landscape rails, shortest display and unpictured short-height variants where additional spacing could force scrolling. The narrow portrait title lacks a symbol and needs a source-level addition. Verify configured pen-lift controls, rail continuity across destinations, unpictured roots and the requested Universal Large eligibility threshold above 800 × 600 separately. Only the unavailable state is pictured.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Pen and media: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — pen.md
Source: [pen.md](../../../docs/research/screen-reviews/universal-large/pen.md). Historic evidence; reconcile actual current revision before acting.

# Pen Source is `examples/interface-sets/universal-large/pen.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `ff757adc526125657727205ca9920e1298518640bb0ecd2b31d5de4f01a1e908`). The historical title truncates. Media guidance and the first two links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `b42f1864667164357097c76e46b2846dd34c5b79d9992015f165b70cdace06b4` for universal-large. The preparation note, three manual links, unavailable pen motion row and mapping explanation fit. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `205fa8ec1b2a6e9213f27ad366fb34dc740891d6d70a6cc506b132c9da9dea5b` for universal-large. The loading guidance and three manual links fit. The unavailable pen motion row begins at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
