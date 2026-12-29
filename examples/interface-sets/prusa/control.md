# Control — screen design history

**Source:** [control.yaml](control.yaml) · ID `prusa-control` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a58e138587f6f097305d2b5688150a260943b7cfcc2e1ac89b2197839f8673a4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Prusa-style control menu leading to motion, temperature, fan and calibration.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (35), `container` (28), `text` (28), `back` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Control`, `Motion`, `Move axis`, `Temperature and fan`, `Temperature`, `Fan`, `Calibration`, `Calibration and tests`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Control] Control

Outgoing authored navigation targets (sample): `shared/machine-v1/common/motion-alt.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/leveling.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+612/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1548/−132).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+82/−196).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−35).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+17/−4).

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

Catalogue case 255. Prusa Control shows three headings for four links. At 800×480 Calibration and tests reaches the bottom of the scrolling region despite ample horizontal room. At 360 round all four links fit in a readable column. At 256×144 and 640×172 the first view ends near Fan; Calibration is below the cue. The task is choosing a destination, not changing a mode. The historical grouping is useful only if it adds information beyond the labels. Proposal 1: heading · revise | n4 | Preserve the current centered title and rotated primitive. Use heading only if a measured comparison proves equivalence or improvement. Remove redundant Motion and Calibration introductions and the conditional Temperature and fan heading where the links themselves suffice, never leaving an orphaned heading. | The existing title already identifies Control and matches the gamepad-style entry symbol. Replacing it everywhere with heading can change font, icon and chord clearance without helping the task. Proposal 2: stack · accept | Move axis | Arrange n7, n9, n10, n12 in existing logical order as two equal growing rows of equal-width peers on 800 and, if measured captions fit, 640; reflow only visible children. Keep one readable column on round and narrow panels. Center icon/caption units in tall cells, use inline on short cells and refit all four together rather than retaining stale pixel pins. | Makes Calibration available sooner and improves hit areas without converting the links to a selector. Proposal 3: scroll_area · accept | Calibration and tests | Use one vertical labeled fill viewport with an overflow affordance for the action group when needed; keep Back, Home and Stop… outside. Avoid duplicate scroll parents. | Preserves complete offscreen actions rather than compressing text or adding pages. Checks/uncertainties: Compare four visible thermal/fan combinations, including bed-only and neither. Preserve Move axis first and Calibration and tests last in logical focus order, with no empty grid row or falsely dominant last item. | Check the two-row grid at 800×480 and 640×172, including the long calibration label and any 22.4/32 pins. Compare against the single-column 360 and 256 targets, full accessible labels, translated widths and key gutters. | Verify pushes to motion-alt.yaml, temperature-alt.yaml, outputs/fan.yaml and common/leveling.yaml. Fan is a direct link without a supplied index; confirm intended behavior for multiple fans rather than adding one silently. | Exercise touch and wheel scrolling, encoder, arrows, joystick and two-button offscreen focus, activation and return to the same link after resize. Back/Home/Stop must remain stable and no menu activation sends a machine request. | No filtered profile, scrolled calibration view, arrival screen, measured physical target or actual focus trace is supplied. A collapsible section or accordion would add a focus step without a demonstrated need.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/control.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/control.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/control.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/control.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #control-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#control-0-0). Historic evidence; reconcile actual current revision before acting.

Bring Calibration above the fold: Now fully in view — Calibration, Calibration and tests The Control menu is a destination picker. On the square display the Calibration heading is visibly cut off, and on the landscape panel the entire destination is hidden. Tighten list spacing and modestly reduce minimum row heights so all four destinations can fit together more often, while retaining equal growth and continuous scrolling. Raise row caps on taller rectangular displays to use the empty space above Back and Stop. On the narrow portrait display, give the four destinations more height and breathing room without sacrificing label width. On the short landscape bar, tighten the list to bring Fan into view beside the existing action rail. Keep the well-fitted round layout and the already dense 144-pixel layout unchanged. The unpictured short rectangular variant gets a smaller header to preserve menu space. Exact fit, focus reveal, rail consistency across destinations and the largest unpictured displays remain unverified. Related columns on wide displays would require structural changes beyond the allowed fields.

### Historical comparison or proposal — astra-screen-design.html #control-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#control-0-2). Historic evidence; reconcile actual current revision before acting.

Bring Calibration above the fold: Now fully in view — Calibration The Control menu is a destination picker. On the square display the Calibration heading is visibly cut off, and on the landscape panel the entire destination is hidden. Tighten list spacing and modestly reduce minimum row heights so all four destinations can fit together more often, while retaining equal growth and continuous scrolling. Raise row caps on taller rectangular displays to use the empty space above Back and Stop. On the narrow portrait display, give the four destinations more height and breathing room without sacrificing label width. On the short landscape bar, tighten the list to bring Fan into view beside the existing action rail. Keep the well-fitted round layout and the already dense 144-pixel layout unchanged. The unpictured short rectangular variant gets a smaller header to preserve menu space. Exact fit, focus reveal, rail consistency across destinations and the largest unpictured displays remain unverified. Related columns on wide displays would require structural changes beyond the allowed fields.

### Historical comparison or proposal — astra-screen-design.html #control-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#control-0-4). Historic evidence; reconcile actual current revision before acting.

Bring Calibration above the fold: Temperature · 166 × 60 → 166 × 116 px The Control menu is a destination picker. On the square display the Calibration heading is visibly cut off, and on the landscape panel the entire destination is hidden. Tighten list spacing and modestly reduce minimum row heights so all four destinations can fit together more often, while retaining equal growth and continuous scrolling. Raise row caps on taller rectangular displays to use the empty space above Back and Stop. On the narrow portrait display, give the four destinations more height and breathing room without sacrificing label width. On the short landscape bar, tighten the list to bring Fan into view beside the existing action rail. Keep the well-fitted round layout and the already dense 144-pixel layout unchanged. The unpictured short rectangular variant gets a smaller header to preserve menu space. Exact fit, focus reveal, rail consistency across destinations and the largest unpictured displays remain unverified. Related columns on wide displays would require structural changes beyond the allowed fields.

### Historical comparison or proposal — astra-screen-design.html #control-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#control-0-6). Historic evidence; reconcile actual current revision before acting.

Bring Calibration above the fold: Layout changes · gap The Control menu is a destination picker. On the square display the Calibration heading is visibly cut off, and on the landscape panel the entire destination is hidden. Tighten list spacing and modestly reduce minimum row heights so all four destinations can fit together more often, while retaining equal growth and continuous scrolling. Raise row caps on taller rectangular displays to use the empty space above Back and Stop. On the narrow portrait display, give the four destinations more height and breathing room without sacrificing label width. On the short landscape bar, tighten the list to bring Fan into view beside the existing action rail. Keep the well-fitted round layout and the already dense 144-pixel layout unchanged. The unpictured short rectangular variant gets a smaller header to preserve menu space. Exact fit, focus reveal, rail consistency across destinations and the largest unpictured displays remain unverified. Related columns on wide displays would require structural changes beyond the allowed fields.

### Existing Markdown review (recorded at earlier revision) — control.md
Source: [control.md](../../../docs/research/screen-reviews/prusa/control.md). Historic evidence; reconcile actual current revision before acting.

# Control Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b37aed0ea7a37724c81e4ebb59642cd494ab3044fef47e5c1f8ddee3b3702240`). Move axis, Temperature and Calibration and tests fit. The scroll indicator exposes additional content below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `2b0fc2728e0232e3ab1307baf34833f52a37970076d6d9e8a35a8afb5a90b99d` for prusa. All four control destinations fit. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `99934ac50fd606e0a862e0120572c6774e99a40ffc7c48b35e1ea9227f77ac79` for prusa. All four control destinations and the footer fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B12
Actual synthetic static review at 1920×1080: Desktop Prusa Control uses four very tall full-width navigation strips with three group headings, while all button labels sit at the far left. Large-screen use of space is inefficient; no clipping. Investigate a compact grid using existing grid/layout and grouping components at desktop size only; preserve original route and Back. See docs/research/shift-notes.html#ref-R12-B12.

### 2026-12-25 · R25 R25-S5 actual operator navigation
Synthetic read-only browser preview printer, wide; staged YAML SHA-256 a58e138587f6f097305d2b5688150a260943b7cfcc2e1ac89b2197839f8673a4. R25-S5-F2: Control groups Temperature under Temperature and fan.; R25-S5-F5: Back restores Temperature focus.. See docs/research/shift-notes.html#ref-R25-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S6 actual operator navigation
Synthetic read-only browser preview printer, small-panel; staged YAML SHA-256 a58e138587f6f097305d2b5688150a260943b7cfcc2e1ac89b2197839f8673a4. R25-S6-F2: Control shows Fan under Temperature and fan.. See docs/research/shift-notes.html#ref-R25-S6, exact trace and actual capture. No production change or physical qualification.

- 2026-12-25 R25-S6-R1: corrected read-only test title (actual Cooling fan). Actual Prusa home → Control → fan → Back → Home, unknown cooling, output permission denied, five presets confirmed disabled; 15 allowed telemetry requests, no unexpected wire. 10.512s browser elapsed. Original failed assertion retained; no source layout or machine change. [Review proof](file:///home/arthur/dev/smoothieware/smoothie-control/docs/research/shift-notes.html#ref-R25-S6-R1).
