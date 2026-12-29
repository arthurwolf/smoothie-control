# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `universal-small-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bdcd59f7160853d6fe13e8a7a71cdd59ea91f7cbd1614fa862cd4bb6ffb4fafd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Root kind: `container`.
- Component/node kinds in current source: `text` (114), `container` (72), `button` (54), `navigate` (42), `back` (6), `banner` (6), `machine_request` (6), `refresh_status` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Axis positions`, `Position is stale`, `X machine`, `Reference not reported`, `Y machine`, `Z machine`, `A machine`, `B machine`, `C machine`, `Refresh`, `Back`, `Stop`, `Axis readings`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Axis positions] Axis positions
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Axis positions] Axis positions

Outgoing authored navigation targets (sample): `observe-axis.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-center.md](coordinate-center.md), [diagnostics.md](diagnostics.md), [observation-center.md](observation-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1332/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3768/−883).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+258/−991).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2144/−305).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+162/−209).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+25/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+490/−164).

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

Catalogue case 378. At 800×480 the four simulated readings 10, 20, 30 mm and 40 degree are tiny and separated from their eye buttons by a large empty band. The circle cuts Reference not reported at the right edge; 256×144 and 640×172 similarly truncate reference status, with Refresh below the first view in the latter two. The visible Position is stale banner alongside apparently numeric values warrants a binding and fixture audit. These are machine-frame observations, not work positions or motion controls. Proposal 1: banner · revise | position_stale | Use one small nonclosable warning banner, a11y label and a short bound affected-axis summary from all displayed mapped machine_axes validity flags, including eligible ABC. Respect pure-lathe visibility, theme warning color and the safe chord. Add a verified information icon and help action only when the correct explanation route exists; do not fabricate it. | The current banner watches only XYZ, and its fixed warning color is not necessarily the requested orange treatment. The 100-character message and three-line cap constrain an all-axis summary. Proposal 2: key_value · revise | n9–n30 | Use a common Machine heading, explicit centered axis/value text stacks on 800 and appropriately measured rows on compact roots. Retain exact signed values and independently checked units. Remove the controller_length fallback that can bypass known validity; establish its actual display convention before showing it. Use inline key_value only where complete and readable. | key_value stacked mode aligns to start and uses caption/body or mono roles, not large centered metrics. Its literal label cannot dynamically supply coordinate-frame context. Proposal 3: label · accept | n11–n31 reference texts | Use foreground short bound reference labels, distinguishing Referenced, Not referenced and Unknown with accessible axis context. Place below the value or alongside it only when measured to fit. | Restores the distinctions currently clipped on three sizes. Proposal 4: stack · accept | n33–n38 | Place each eye button directly with its corresponding observation in a small-gap stack. Share width evenly among visible peers; center the measured group vertically on 800×480. Use compact complete rows on round and bar; prioritize configured primary axes on micro. Preserve original visibility guards and lowercase arguments. | Reduces visual searching and prevents the landscape blank band. Proposal 5: scroll_area · revise | n39 | Use one labeled fill scroll_area for overflowing axis groups, fade false with a verified continuation cue. Keep Refresh outside when it leaves room for primary readings; otherwise keep it reachable at the logical end. Preserve refresh_status and inhibit repeated pending activation through the actual delivery flag. | The optional fade is an unconditional 20-pixel bottom canvas and can obscure the last reference label or focus outline. Proposal 6: empty_state · accept | Axis positions | Replace only the empty filtered observation region with a small centered No axes configured state when mapping absence is established; distinguish unavailable configuration. Keep Refresh and exits. | Explains absence without hiding a mapped device with a missing sample. Checks/uncertainties: Compare machine_axes versus axes mapping, separate validity and homed keys, including stale non-null controller_length, known zero, signed extremes, degrees, unknown units, missing samples and 0–6 mapped axes. Verify the historical banner/reading discrepancy with a deterministic fixture. | Preserve n33–n38 observe-axis.yaml lowercase arguments and explicit Y/A pure-lathe exclusions without assuming identical B/C conditions. No motion request from inspection. | Exercise physical and touch traversal, return, resize and last-row readability. Check manual refresh pending, not_sent, uncertain, partial freshness and supported configurable observation updates separately. | The exact parent visibility, stale-help path, active job context described in the notes and automatic observation contract are not shown. definition_list and table require state-list writers absent from these direct bindings.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/axis-info.yaml 6 13.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/axis-info.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/axis-info.yaml 8 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/axis-info.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/axis-info.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../docs/research/screen-reviews/universal-small/axis-info.md). Historic evidence; reconcile actual current revision before acting.

# Axis observations Historical compact browser first frame at 256×144 (JPEG `98e3b0e7666a197c0b0bd8f6a0c69f0e3b8be3a9440a035914b5e480837d8be4`). All four reported-axis links fit. Coordinate values continue below the scroll boundary. ## Historical round alarm and axis review 360×360 engine viewport, historical browser preview, synthetic fixture. The full title and all four axis destinations fit. The X and Y unset readings are visible. Further readings extend below the scroll edge. [Shared title and scroll findings](../shared-causes.md). No control was activated. JPEG SHA-256 `b27ba98fd86b54890ffe29a99f47a327f8a73165675d14abd59f79b477bb94c8`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `8cf40da6dda21ee7930e74e89e56b345f5a503a510d33c4969a0434b81cba40e` for universal-small. All four axis links, the X/Y/Z machine observations and homing states, and Refresh axes fit. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R28 astra-377-3: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Reference states now larger and clearly readable without badges; all four fit alongside signed values. Reference text more readable, all four fit; Refresh remains beyond viewport. Reference states larger without redundant capsules, all visible. Large dead space persists independently. No production change or workflow approval. Baseline `249c6a0a5f60530f5a16897e1ee8a0b7c36e0e3a2721a83eb22d43ff55c3e5b8`; draft `374161c8a8b8aa946ac5d49caced628a8f025a84b3ff00359c7061e5af307577`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-377-3).
