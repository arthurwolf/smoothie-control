# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `lathe-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0242ef80baa21795a5c2585de2d10dbff8cf8105f206e5530ab1f8741efcd89e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `button` (63), `navigate` (56), `container` (51), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `Precision output controls`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`, `Probe`, `Turning setup`, `Back`, `Stop`, `Peripherals`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/output-editors.yaml`, `shared/machine-v1/outputs/without-extruder/heater-presets.yaml`, `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/spindle.yaml`, `spindles.yaml`, `shared/machine-v1/common/probe.yaml`, `turning.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1905/−432).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+96/−248).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+352/−52).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+80/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+26/−20).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 164. The 800×480 menu has two paired rows followed by full-width Probe and Turning setup, although all six links could form three balanced rows. At 360 the title wraps but the six inline choices fit the chords. At 256×144 Precision output contr… is genuinely truncated, not merely below the scroll edge. The 640×172 bar fits the three-plus-two-plus-one arrangement with a stable right rail. The simulated Heated bed and Cooling fan do not prove those devices belong on every lathe. This is navigation, not an output editor; switches, color pickers and spindle knobs would be inappropriate here. Proposal 1: stack · revise | n6, n8–n12, spindles_link, n15 | Use stretch row stacks with equal visible-child growth and zero basis on 800; pair Probe and Turning setup, collapsing missing siblings. Use a complete short Output controls caption with full accessible name or a full-width editor row at 256; preserve the successful circular list and bar rail. Keep the existing singular/plural predicates until the profile/count discrepancy and chooser behavior are resolved. Do not add a new authorization rule based on the screenshot. | The layout change is justified, but extending the singular spindle profile predicate to the existing plural link is a functional change. The plural route currently depends only on count; suppression could hide the only way to diagnose a contradictory profile. Proposal 2: badge · revise | spindles_link | Prefer a bound plural button caption such as Spindles (2), using the actual list length only in the already-visible plural branch. If a separate small outlined badge materially improves measured wide layouts, keep it outside the button hit box, provide a verified accessible count and preserve one activation target. Omit it on narrow layouts. | badge.value is bindable but the component is passive and has no count-aware accessibility binding demonstrated. A separate badge can steal width and create a dead part of a large navigation target. Proposal 3: scroll_area · accept | Precision output controls | Use one vertical fill viewport for the reflowing menu between the title and existing exits when content exceeds available height. Give the round version chord-safe insets, no nested button scrollbar, and reveal focused entries fully. | Retains readable sizes when the micro editor needs a full line rather than sacrificing all six labels. Checks/uncertainties: Exercise zero, one, two and maximum spindles crossed with true/false/absent profile flags. Verify the common singular route versus spindles.yaml and no stale index after returning. | Check all optional heated-bed, fan and probe combinations, long device captions, 256 editor fit and the last circle hit. Preserve heater=bed and all push destinations. | Traverse with touch, encoder, arrows, joystick and two buttons; confirm no set_output or movement requests, stable rail, caller focus and scroll restoration. | The supplied evidence does not define which profile or inventory signal wins when they disagree, nor default fan/spindle target resolution.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/peripherals.yaml 4 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/peripherals.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/peripherals.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/lathe/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Peripherals Source is `examples/interface-sets/lathe/peripherals.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `bceb7c603c9d102b5345c354c179e9a79fc45c96dfe740ed56f5befc24f84185`). The historical title truncates. The precision, Hotend and Heated bed links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `7a77a37927df17f338129fa455830f7598851084cfb59e214f09adef7e5bab57`. Four peripheral destinations fit. Spindle starts at the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `4c9af5658f66e64ba6d616318d93aee6525947da59d7a6d61a9e5d47562d8596`. All seven peripheral destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
