# Axis observations — screen design history

**Source:** [observe-axis.yaml](observe-axis.yaml) · ID `universal-small-observe-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `91c6b1678280fd1047384de5ebfd88f3ac4c173da85e09816308770ec8e6c85f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only details of one axis (given as a parameter).

- Root kind: `container`.
- Component/node kinds in current source: `container` (107), `text` (86), `button` (57), `navigate` (38), `back` (13), `icon` (9), `banner` (6), `machine_request` (6), `refresh_status` (6).
- Current visible labels from authored roots (sample, not a render): `Axis observations`, `Axis unavailable.`, `Machine status`, `Back`, `Stop`, `Axis readings`, `Position is stale`, `Refresh`, `Displayed position`, `Machine position`, `Work position`, `Reference`, `Endstops`, `Fine movement`, `Coarse movement`, `Work system`.
- Addressable binding references (sample): `concat(parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X", " observations")`, `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `concat(parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X", " readings")`.
- Current variant roots: 12 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 0}`; `{"max_width": 319, "priority": 10, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machi`; `{"max_height": 159, "priority": 20, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((mach`; `{"when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machine.configured_axes ?? null) == nul`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"max_width": 319, "priority": 40, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machi`; `{"max_width": 319, "priority": 32, "shape": "round", "min_height": 160, "max_height": 319}`; `{"min_width": 320, "priority": 40, "shape": "round", "min_height": 320}`; `{"min_width": 320, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machine.configured_ax`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? n`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Axis observations] Axis observations
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions > [X] Axis observations

Outgoing authored navigation targets (sample): `status.yaml`, `stop.yaml`, `move-axis.yaml`, `work-offset.yaml`.

Direct incoming source references (1, not a reachability claim): [axis-info.md](axis-info.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2098/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4609/−1185).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+51/−253).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−6).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+69/−52).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+32/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+833/−144).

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

Catalogue case 426. The most serious issue is identity: the supplied title, configured lookup, stale checks and endstop expressions explicitly handle A/Y/Z and otherwise choose X, despite declared B and C routes. A valid B/C invocation could show the wrong axis while navigation forwards the original parameter. The pictures also show Position is stale beside three apparent 10 mm readings. On 800×480 all facts and links fit; 360 cuts Reference at a scroll boundary; 256×144 shows only Shown and Machine at first glance; 640×172 fits all three frames but not the lower details. The existing warning banner and the 1000 ms query timer are more consequential than adopting a new card or chart. Proposal 1: heading · accept | n4 and alternate n3 axis titles | Bind the heading to an explicit x/y/z/a/b/c allowlist and logical uppercase label. Use the same validated logical identity for every configured lookup, banner, homed and endstop key; fall back to the parameter only when the entire configured map is absent. Route invalid parameters to the unavailable body, never X. | Prevents B or C observations being labeled or resolved as X while movement links still carry B/C. Proposal 2: key_value · revise | Displayed position / Machine position / Work position / Reference / Endstops | Use correctly resolved independent bindings for displayed, machine and work positions, applying each source's own known/value/unit and stale-age tests. Use compact pairs only if full values fit, retaining wrapping text otherwise. Keep reference tri-state and display individually named min and max when both are available rather than selecting one. Preserve direct and mapped endstop lookup precedence. Retain the nonclosable banner with a required accessible label and OR of the same three stale predicates evaluated against one snapshot. Investigate contradictory rendering before changing the warning condition. | key_value accepts a fixed label and at most 80 characters of bound value. The current endstop expression can drop a differing min/max condition. The banner contradiction may arise from a different selector or render snapshot, not just a layout defect. Proposal 3: panel · accept | n6 / n8 / position pairs | On 256 reduce passive padding and place the existing machine-state word beside Refresh where it fits, followed by three compact inline frame rows or three measured peers. On round retain stacked frame order with less internal padding. Keep strong warning text, adequate Refresh target and fixed exits; retain three peers on 800/640. | Attempts to make all three frames available before scrolling, rather than hiding Work to preserve decorative space. Proposal 4: scroll_area · accept | Position readings through Work system | Use one vertical fill viewport for overflowing facts and links, with a visible trailing affordance. Keep the resolved axis title, urgent stale indication and exits available. Preserve focus and scroll on return from move-axis.yaml and work-offset.yaml. | Allows full reading of Reference and Endstops even with a physical controller, without pagination. Proposal 5: empty_state · accept | unavailable-reason / Machine status | Use a small centered empty state with the existing waiting versus axis-unavailable reason and Machine status action wired to the existing push. Retain the axis heading and suppress stale data from a previous target. | Makes absent-axis recovery explicit without confusing it with one missing frame. Proposal 6: banner · additional | position_stale | Keep size small and warning tone. Add an admitted information symbol if available; use its single action_text Help and events.action only after resolving a relevant, safe explanation destination. Preserve the existing stale predicate and use an accessible warning name; do not add an unrelated help action. | Provides the requested stale-position affordance while keeping the actual affected observations legible and retaining refresh access. Checks/uncertainties: Use six distinguishable mapped axes and unmapped/invalid cases. Compare all titles, raw values, frame validity, endstops, homing and fine/coarse arguments, particularly B and C. No lookup may fall back to X for a missing configured slot. | Check stale in one or several frames, zero, future and absent observed_at, current versus cached readings and changing snapshots. Compare actual 256, 360, 640 and 800 layouts with and without the warning. | Verify repeat query with query_kind status only under query.status, cleanup and no duplicate timers; keep manual refresh_status separate from delivery acknowledgment. Check passive reading by encoder and offscreen focus by all supported inputs, return and no movement on navigation. | The samples do not explain the stale/known contradiction or the shown Reference Unknown versus the excerpt's Not reported. Timer lifecycle, actual help route and B/C root selection require inspection.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/observe-axis.yaml 3 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/observe-axis.yaml 5 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/observe-axis.yaml 5 13.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/observe-axis.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #observe-axis-2-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#observe-axis-2-4). Historic evidence; reconcile actual current revision before acting.

Give each narrow-axis reading a full line: Layout changes · gap, padding, text align, text role The immediate decision is whether the displayed, machine and work positions agree before choosing a movement or returning with Back. On the narrow portrait display, use the empty vertical space to give each position, reference and endstop reading its own full-width tile. This removes the pictured label truncation and reserves more room for signed values and units. On square displays, reclaim horizontal space inside position tiles and strengthen Universal Small's numeric hierarchy. Tighten the standard landscape bar's spacing to reveal more of the endstop row. Center short machine states and unavailable messages without centering scrolling containers. Preserve the existing round layouts, movement order, exit controls and safety behavior. Unpictured sizes, unavailable and stale states, other axes, long signed readings and populated endstops remain unverified. Check observation refresh capability, missing title symbols on narrow variants, the dash legend, fallback navigation and rail movement using companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../docs/research/screen-reviews/universal-small/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

# A observations Historical round browser first frame at 360×360 with the synthetic profile (JPEG `1e4c373fb4b6cee641a00d8b38384559aa1df7c1f39a618ffec03ef626353970`). The complete title fits and the initial frame shows Displayed, Machine and Work readings. Homed and Endstops continue below the fold. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/observe-axis.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `3b0ca52ecb13534f56ae46d51132649efc41936d2a125c77441800b3173aeccf`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e40aca85006b5da499b8ed6e24e8e5fe7dc7f5e9370752ad3b8b7c66b6f50188` for universal-small. A observations, refresh and both movement links fit in the full-width layout. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R28 astra-425-2: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Pixel-identical: three main facts already fit, reference result still partly below viewport. Pixel-identical: main facts fit, reference/endstop values below initial viewport. Reference/Endstop Not reported gains size, but signed values already fit and lose strong hierarchy. Mixed, prefer original or isolate only secondary role. No production change or workflow approval. Baseline `91c6b1678280fd1047384de5ebfd88f3ac4c173da85e09816308770ec8e6c85f`; draft `b91d71840aed71e8bed9d8dd3e436fa90e4efa3bced8b979a46a2484047c77a4`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-425-2).
