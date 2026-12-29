# Temperature controls — screen design history

**Source:** [temperature.yaml](temperature.yaml) · ID `universal-small-temperature` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b261a90c5edbb1d3b9584690419ca54264628703ed9989bf17b0463e41514e01` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Temperature controls hub, leading to hotend and bed presets.

- Root kind: `container`.
- Component/node kinds in current source: `button` (30), `container` (28), `navigate` (24), `back` (6), `text` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Temperature controls`, `Hotend`, `Heated bed`, `Heaters`, `Back`, `Stop`, `Temperature`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Print preparation > [Temperatures] Temperature controls
- Machine dashboard > [Files] Files > [Review] Review job > [Thermal controls] Temperature controls
- Machine dashboard > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls

Outgoing authored navigation targets (sample): `heater-presets.yaml`, `heaters.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [job-review.md](job-review.md), [observation-center.md](observation-center.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+981/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2249/−204).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+88/−2017).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+399/−126).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−40).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+24/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+385/−18).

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

Catalogue case 452. The two existing large buttons already communicate actual and reported target, including real zero targets: Hotend 24 → 0 °C and Heated bed 22 → 0 °C. The 800×480 strips have room to improve comparison; the 360 stacked targets and 256×144 rows are quite effective for direct navigation. At 640×172 both destinations fit but their text is unusually small. The controller snapshot supplied here explicitly has machine.targets despite the generic temperature_view description. Neither historical temperature graph/line/sparkline proposal has a series source here, and a gauge would invent a range. Proposal 1: temperature_view · revise | n6 | Pilot source:custom, unit:celsius, align:center with an explicit heater-specific a11y label only on roots where the source precision is representable. Validate the mapped observation and target independently, using separate target-present and show_target:false branches. Keep measured/target text alternatives for higher precision, missing mappings, stale and wrong-unit data. Retain combined buttons on 256 and on 360 if the separate controls reduce usable hits. | temperature_view supports custom numeric value and target but formats both with one fixed precision of at most two decimals and prints a slash rather than identifying a reported target. The current text preserves more precision and independent failure states. Proposal 2: card · revise | Heated bed | Compare equal growing cards at 800 and 640 with a clearly bounded full-width device-specific Presets button in children, not an implied card tap. Preserve hotend/bed arguments and the exact multiple-device OR predicate. Audit all three callers for direct entry to heaters.yaml when it is the sole safe link, and single-device presets only when no meaningful observation context is lost. Preserve one Back. | A card does not itself navigate, and its actions slot right-aligns buttons. Splitting the current large hit into a passive reading and a small Presets button can make the task worse. A one-device hub also needs route analysis. Proposal 3: empty_state · accept | heaters_link | Show a centered small empty_state only when none of the final heater destinations is visible. Distinguish confirmed no configured heaters from configuration pending or unavailable using a verified profile status; keep Temperature and exits. | Explains a blank hub without inventing a device or action. Proposal 4: label · revise | Hotend | Provide independently guarded local text for measurement and target failures, including unit mismatch and unmapped output. Use centered wrapping primitive text on constrained roots where the label expansion would clip. Keep every existing navigation eligibility condition. | The missing target must not erase a valid measured reading, or vice versa. A label alone does not center or guarantee wrapping. Checks/uncertainties: Exercise empty, single-bed, single-hotend, both, several and transient inventories; test zero, negative, fractional and long readings with independently stale targets. | Compare complete destinations and touch/physical focus on all four sizes; verify no preset navigation sends heat and Back restores the caller and correct device. | Check actual observation cadence and availability of mapped channels before proposing automatic updates. | Only the two-device idle example is visible. Target precision, caller history, multi-device routing and refresh support remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/temperature.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/temperature.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/temperature.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/temperature.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../docs/research/screen-reviews/universal-small/temperature.md). Historic evidence; reconcile actual current revision before acting.

# Temperature Historical round browser first frame at 360×360 with the synthetic profile (JPEG `569524593d0b4968d3426564a1a71396c31b4086d25c149a0af93c51a801fd81`). The heading ellipsizes, but Hotend and Heated bed are both fully visible with the simulated thermal fixture. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/temperature.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cf64b659ff99d6c4b78cf63c0fecaf68f66f227ee808ea9a5530648d9b85bd5d` for universal-small. Both temperature links fit above the fixed footer. The body uses the full width. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
