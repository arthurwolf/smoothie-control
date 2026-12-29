# Laser setup — screen design history

**Source:** [laser-setup.yaml](laser-setup.yaml) · ID `universal-laser-setup` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0417bacaf59edf1961dddfc4f02afab525647d585a90ed16a0adfcbcf0cdd2ee` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of laser setup tasks (focus, material, power override, origin, file).

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (39), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Laser setup`, `Enclosure status`, `Focus / Z`, `Work origin`, `Feed override`, `Select file`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Laser controls] Laser setup

Outgoing authored navigation targets (sample): `laser-material.yaml`, `laser-focus.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `override-overview.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1161/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2849/−388).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+508/−2164).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+56/−55).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+18/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+20/−21).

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

Catalogue case 483. At 800×480 Enclosure status is visibly shorter and differently aligned from Focus / Z. The 640×172 bar has a crowded three-choice first row with Enclosure status nearly touching the edge, while the lower two have room. The 360 list is readable and the 256×144 2+2+1 grid has complete captions. The source actually routes Feed override to override:feed, not a laser power editor despite the description. Both laser-specific first choices share a guard, while origin, feed and file are unconditional. Direct menu buttons are preferable to a dropdown, tabs or speed dial. Proposal 1: panel · revise | n6–n10 | Keep the current 360 list. Use explicit measured stretch rows for the 800 and micro grids, sizing visible children equally with basis:0 and usable minima. Collapse the entire first pair when laser is false; redistribute the remaining three routes without empty rows. At 640 compare the balanced three-plus-two arrangement with a measured two-column fallback. Set one vertical overflow owner if translations exceed the available region. | A plain wrapping panel with zero-basis cells does not define a fixed two- or three-column layout. A minimum width alone may allow an unintended column count or clip at a breakpoint. The first two buttons can disappear together. Proposal 2: stack · accept | n6 / n7 / n8 / n9 / n10 | On 800×480 stretch Enclosure status and Focus / Z to the same row height, center both icon-caption groups and refit peer type together. On 640×172 use two measured horizontal stacks, with equal growth for the top three subject to the longest safe minimum. If Enclosure status cannot fit, use the same compact Enclosure wording as its destination rather than clipping. Keep the right rail unchanged. | Fixes visible alignment and edge crowding while retaining two usable rows and distinguishable destination names. Checks/uncertainties: Compare the two first-row painted surfaces and their actual hit boxes at 800. Check Enclosure or its full accessible name, Focus / Z, Work origin, Feed override and Select file with translated text and hardware key gutters on the bar. | Test actual laser, hybrid, detected nonlaser and unknown profile changes. Preserve local enclosure/focus pushes, shared work-offset, override-overview with feed, and controller-files with file_mode:pick. No navigation issues a feed request, changes an origin, starts a file or fires the laser. | Exercise both incoming histories, touch boundaries, arrows, rotary, joystick and two-button activation and return. When reached from job review, preserve the captured review and invalidate it normally if file/controller context changes. | The first-row height discrepancy requires parent and child bounds to diagnose. No filtered, translated or active-job version is shown, and no independent laser-power route is evidenced.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/laser-setup.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/laser-setup.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/laser-setup.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #laser-setup-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-setup-0-6). Historic evidence; reconcile actual current revision before acting.

Five setup steps, one uninterrupted scan: Material and enclosure · 162 × 64 → 217 × 72 px Laser setup should let the operator choose a preparation step or select a file while keeping Back and Stop visible. Tighten the square list so all five 48 px actions fit at 360 px. Give tall portrait lists room to grow, and let wide tiles fill their rows with centered icon-label groups. On the shallow landscape variants, reconcile button minima with row heights and give the longest label more width. Compact the large dashboard's setup column so five actions fit at 800 × 480, center the state and bring progress beside its percentage label. Keep the round layout and compact landscape rail intact where already effective. The 256 × 144 and narrow portrait material labels may still truncate, and the portrait title lacks a symbol that presentation edits cannot add. Verify physical hint clearance, rail movement across destinations, unpictured roots and populated states after rendering. Review Universal Large eligibility separately against the requested threshold above 800 × 600, including its compact fallback and current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #laser-setup-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-setup-0-4). Historic evidence; reconcile actual current revision before acting.

Five setup steps, one uninterrupted scan: Work origin · 166 × 60 → 166 × 113 px Laser setup should let the operator choose a preparation step or select a file while keeping Back and Stop visible. Tighten the square list so all five 48 px actions fit at 360 px. Give tall portrait lists room to grow, and let wide tiles fill their rows with centered icon-label groups. On the shallow landscape variants, reconcile button minima with row heights and give the longest label more width. Compact the large dashboard's setup column so five actions fit at 800 × 480, center the state and bring progress beside its percentage label. Keep the round layout and compact landscape rail intact where already effective. The 256 × 144 and narrow portrait material labels may still truncate, and the portrait title lacks a symbol that presentation edits cannot add. Verify physical hint clearance, rail movement across destinations, unpictured roots and populated states after rendering. Review Universal Large eligibility separately against the requested threshold above 800 × 600, including its compact fallback and current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #laser-setup-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-setup-0-2). Historic evidence; reconcile actual current revision before acting.

Five setup steps, one uninterrupted scan: Work origin · 380 × 90 → 380 × 104 px Laser setup should let the operator choose a preparation step or select a file while keeping Back and Stop visible. Tighten the square list so all five 48 px actions fit at 360 px. Give tall portrait lists room to grow, and let wide tiles fill their rows with centered icon-label groups. On the shallow landscape variants, reconcile button minima with row heights and give the longest label more width. Compact the large dashboard's setup column so five actions fit at 800 × 480, center the state and bring progress beside its percentage label. Keep the round layout and compact landscape rail intact where already effective. The 256 × 144 and narrow portrait material labels may still truncate, and the portrait title lacks a symbol that presentation edits cannot add. Verify physical hint clearance, rail movement across destinations, unpictured roots and populated states after rendering. Review Universal Large eligibility separately against the requested threshold above 800 × 600, including its compact fallback and current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved28
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved28). Historic evidence; reconcile actual current revision before acting.

Laser setup: Make the material and focus labels easier to scan in their existing full-width rows.

### Existing Markdown review (recorded at earlier revision) — laser-setup.md
Source: [laser-setup.md](../../../docs/research/screen-reviews/universal/laser-setup.md). Historic evidence; reconcile actual current revision before acting.

# Laser setup Source is `examples/interface-sets/universal/laser-setup.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `cdf54293fd56cb893fb2c2723de633a3c3257690fa205830cd9527517c51ea51`). The material, focus and origin links fit. A further link begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `fbde77c5b8b790aa1f94a0d259e6c1887c3d4f54c92080d6beaeb1d878f1c152`. All five setup destinations fit. Historical desktop Universal browser replay JPEG SHA-256 `53004bb86055cfd18b52a31007242aeb5b587cf08b0d66f3e8b6f94f94e7d98d`. All five setup links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
