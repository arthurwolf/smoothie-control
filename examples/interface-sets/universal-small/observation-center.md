# Readings and controls — screen design history

**Source:** [observation-center.yaml](observation-center.yaml) · ID `universal-small-observation-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4089dcb6c737ad75e5879222390ae37c9078510d5412b03546bb34118a96a7b8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of read-only machine observations (axes, temperature, fan, spindle, probe, configuration).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (49), `container` (42), `back` (7), `text` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Readings and controls`, `Axis positions`, `Temperature controls`, `Cooling fan`, `Spindle`, `Probe and reference`, `Detect machine`, `Back`, `Stop`, `Temperature`, `Probe`, `Machine readings`, `Readings`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls
- Machine dashboard > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Readings and controls] Readings and controls

Outgoing authored navigation targets (sample): `axis-info.yaml`, `temperature.yaml`, `fan.yaml`, `spindle.yaml`, `probe.yaml`, `discovery.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [health-center.md](health-center.md), [status.md](status.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+738/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2253/−335).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+57/−538).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−41).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+40/−30).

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

Catalogue case 425. The 800×480 six-tile grid is balanced and easily scanned, with distinct axis, thermal, fan, spindle, probe and discovery symbols. The 360 layout accommodates six complete rows below a two-line title; only Detect machine appears unusually bold. The 256×144 two-column grid and 640×172 three-column grid also show all six, using shorter Temperature and Probe captions. There is little evidence for replacing the working destination buttons. Although the screen notes call this read-only, several routes open control tasks. A navigation_rail, tabs, carousel or accordion would add state or conceal a direct choice, and a configurable_entry_list is for validated gesture descriptors rather than this menu. Proposal 1: heading · accept | Readings and controls / Machine readings | Use a centered task heading on rectangular and round roots with the existing observation symbol and full Readings and controls where measured to fit. Keep a concise compact equivalent such as Read & control where needed; preserve the rotated bar title placement and accessible full name. | Signals that this hub leads to control pages as well as observation, without adding explanatory prose. Proposal 2: panel · revise | n6–n11 | Retain the effective layouts and trial a plain filling panel only on roots with uneven filtered rows or inconsistent emphasis. Give visible cells explicit measured width bases, equal grow and minimums; use row stacks within a vertical parent where deterministic packing is needed. Preserve exact extruder-or-heated-bed, fan, spindle and probe guards. Keep compact Probe unless Probe & ref. actually fits, with a full accessible label. Use one vertical scrolling owner only for genuine overflow. | Rebuilding every already-balanced root as a wrapping panel may introduce new holes, clipping or typography changes. panel defaults to clip and does not guarantee column count or scrolling along a different axis. Checks/uncertainties: Compare two unconditional links, bed-only, extruder-only, all single optional capabilities and mixed profiles through all six links. Remove an optional item while it is focused and verify valid neighboring focus and stable order. | Verify axis-info.yaml, temperature.yaml, fan.yaml, spindle.yaml, probe.yaml and discovery.yaml pushes are preserved. Check controller profiles with several spindles against the intended default spindle destination, without silently rewriting the route. | Measure the 360 top chord, micro title and compact symbols, longest translated captions, page-fit roles and native key gutters. Check touch, keyboard, joystick, encoder, buttons and return from Job/Status, Health and All tasks. Stop must remain the original navigation action. | The renders show only the maximal simulated menu. Visibility owners, effective root selection, actual available spindle identity and whether the compact title variants need changing are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/observation-center.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/observation-center.yaml 8 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/observation-center.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../docs/research/screen-reviews/universal-small/observation-center.md). Historic evidence; reconcile actual current revision before acting.

# Observed machine state Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7fbd6b420ccab9d8d44e28bddb9eb455787b6e0b6347ad53942696219fa63e35`). The heading ellipsizes but all six observation links are fully visible. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `82cf8cbed57dfd84fcf21d6c866c5d88fca45e0a76bd411eba171d7211718b4f` for universal-small. All six observation links and both footer actions fit. The body takes the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `5a1ace5f87286bab22d2c82f167704348bc56013eb00b65f6144ff0fe48b58a5` for universal-small. The first four observation links fit. Probe input begins at the scroll edge above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R14 astra-424-1: isolated comparison
Trial compact heading text where constrained; preserve full root and wide header, short bar and existing icon. 3/3 matching static pairs. Read & control fits in one line instead of two; all six destinations remain visible. Candidate for constrained circle. Both titles fit. Short one does not gain a row; keep full title unless a translation needs space. Intentional unchanged large layout: full title and six equal cells stay intact. No production change or workflow approval. Baseline `4089dcb6c737ad75e5879222390ae37c9078510d5412b03546bb34118a96a7b8`; draft `eae9521f98927528265a74b3636aa76f4967622e594e9f555b491c85d2ceef56`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r14-astra-424-1).
