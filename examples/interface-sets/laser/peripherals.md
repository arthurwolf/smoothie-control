# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `laser-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `17878d6aca46fb305ead4579e42e0fefc73b1bbac96e1a349b56ad888f1e0d82` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `button` (63), `navigate` (56), `container` (51), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `Precision output controls`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`, `Probe`, `Laser controls`, `Back`, `Stop`, `Peripherals`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/output-editors.yaml`, `shared/machine-v1/outputs/without-extruder/heater-presets.yaml`, `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/spindle.yaml`, `spindles.yaml`, `shared/machine-v1/common/probe.yaml`, `laser-setup.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1902/−429).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+96/−248).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+352/−52).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+80/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+26/−20).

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

Catalogue case 133. At 800×480 the first four destinations fit two rows, followed by unnecessarily wide Probe and Laser controls strips. The circle shows six complete rows under a two-line Installed peripherals title, with tight footer clearance. The 256×144 first caption visibly reads Precision output contr…, a real internal label truncation. The 640×172 three-plus-two-plus-one arrangement already fits the long precision label. This is an index of controls, not live device status; device count does not indicate output state. Proposal 1: panel · revise | n6 through n13 | On 800 trial three explicit stretch rows with equal-width eligible peers and a minimum width derived from the longest caption. Collapse hidden device cells. On micro give the precision link a full width or verify Output editors against the destination and keep its complete accessible name. Keep the working bar allocation unless a measured alternative wins, and preserve both spindle branch predicates. | A wrapping panel does not enforce two equal tracks automatically; its default clip and basis-zero filling behavior can cause an oversized inner grid to lose content. The short bar's first row is intentionally unequal to fit the long title. Proposal 2: scroll_area · accept | Precision output controls through Laser controls | Use a single vertical fill viewport for overflowing device content with fixed shell controls. Keep the inner panel non-scrolling; do not shrink rows to suppress overflow. | Maintains usable targets on the round and micro variants as device layouts vary. Proposal 3: badge · revise | spindles_link | Prefer binding the existing plural button text to a short count such as Spindles (2) when the filtered device mapping is verified and the caption fits. If a badge is trialed on wide roots, use bindings.value with a short string and ensure the count is associated with the same accessible navigation action. Do not imply availability from an inconsistent profile. | badge is a noninteractive sibling, not a slot within the existing button, so it could fragment the row hit area. The plural link uses raw array length irrespective of the spindle profile. Proposal 4: heading · accept | Installed peripherals | Use a centered compact Peripherals heading on round with the plug symbol if measured to fit; retain full title on landscape and rotated bar title. | Frees vertical clearance for the final device and footer instead of squeezing rows. Checks/uncertainties: Exercise zero, one and multiple spindles with both profile values; check singular shared spindle versus local spindles.yaml, and the downstream identity behavior for missing slots. | Verify Precision output controls→output-editors.yaml, Heated bed with heater=bed, Cooling fan, optional Probe and Laser controls→laser-setup.yaml. Check whether multiple fans require a different supported caller route before altering it. | Compare micro caption fit, circle title chord, wide final-row grouping and fixed bar rail in both themes. Traverse to the last item with all supported inputs; return and resize preserving focus and scroll. | No output actuation or automatic selection on this screen. | The plural branch, missing-mapping behavior and alternate device configurations are not pictured. No literal menu replacement can duplicate the current live filtering without additional logic.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/peripherals.yaml 4 33.8 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/peripherals.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/peripherals.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/laser/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Peripherals Source is `examples/interface-sets/laser/peripherals.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `df8c78634fff2b085060e14bc9bfbee59313edb49a15bea3e47efed43c8fdde5`). The historical title truncates. The precision, Hotend and Heated bed links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Laser browser replay JPEG SHA-256 `49140e2fb0847196978e62d78b2213887a6b6d618dc536fafac8b8b06460d775`. Four destinations are readable; Spindle starts at the scroll edge. Historical desktop Laser browser replay JPEG SHA-256 `c93bac4baf782a33382b9ab4602ae382285d3ed1f1e643693f0a061d3e194f7c`. The output control destination and six peripheral links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · astra-132-4 R12 matched visual evidence
Round title fits on one line and all six destinations remain; three rectangular captures are exactly unchanged. The tiny precision label truncation is still present. No locale or navigation proof. See docs/research/astra-visual-pilot-2026-12-24.html#astra-132-4-r12; exact before/draft YAML and pair ledger retained. No source change.
