# Live inputs — screen design history

**Source:** [live-inputs.yaml](live-inputs.yaml) · ID `universal-small-live-inputs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3a2ccedc485a5e2190dd3f2b3270e9645da5fde654edc9215c0bbc333e49f2d6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Live readings of probe, door, coolant and light inputs.

- Root kind: `container`.
- Component/node kinds in current source: `container` (75), `text` (63), `button` (21), `back` (7), `machine_request` (7), `navigate` (7), `refresh_status` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Live inputs`, `Refresh`, `Refresh observations`, `Probe`, `concat(text(machine.probe ?? "No reading"), "")`, `Door`, `concat(text(machine.door ?? "No reading"), "")`, `Coolant`, `concat(text(machine.coolant ?? "No reading"), "")`, `Light`, `concat(text(machine.light ?? "No reading"), "")`, `Back`, `Stop`, `concat(text(machine.probe ?? "—"), "")`, `concat(text(machine.door ?? "—"), "")`, `concat(text(machine.coolant ?? "—"), "")`.
- Addressable binding references (sample): `concat(text(machine.probe ?? "No reading"), "")`, `concat(text(machine.door ?? "No reading"), "")`, `concat(text(machine.coolant ?? "No reading"), "")`, `concat(text(machine.light ?? "No reading"), "")`, `concat(text(machine.probe ?? "—"), "")`, `concat(text(machine.door ?? "—"), "")`, `concat(text(machine.coolant ?? "—"), "")`, `concat(text(machine.light ?? "—"), "")`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Inputs] Live inputs

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [diagnostics.md](diagnostics.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1104/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2852/−762).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+22/−508).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+59/−39).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+108/−58).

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

Catalogue case 414. Preserve the restored appearance rather than standardizing this view into a generic diagnostics list. The 800×480 sample has a large centered Refresh action, three rounded reading tiles above a full-width Light tile, muted centered captions and bolder values. The 360 sample uses a compact two-by-two arrangement with visibly start-aligned text; 256×144 uses compact inline names and dashes; 640×172 has four aligned readings across the body and a separate rail. These are existing size differences, not permission to flatten or restyle the cards. The four observations are passive and may be missing independently; the historical status_led proposal is weak here because a binary dark lamp could obscure missing or multi-valued reports. Proposal 1: label · revise | n10, n13, n16, n19 and compact value equivalents | Retain the current card or equivalent rounded surface and its existing child text nodes, styles, gap, padding, alignment, visibility, geometry and Refresh button. Limit any trial to the compact missing-value binding: use No reading only where the full input name and value fit without changing restored geometry, otherwise use a measured short missing-state phrase. Preserve the exact reported scalar including false and zero; normalize absent values independently without translating an explicit unknown report into Off. Leave existing noncompact presentations unchanged. | Replacing the value primitives with label is not visually equivalent. label expands into a row with a growing text child, uses a restricted role set and has no text_align or max_lines prop. That could lose the restored central alignment, medium_section typography, compact fit and original overflow behavior. Checks/uncertainties: Compare each geometry to its own restored baseline, not to a different variant. Require identical pixels outside intentional missing-text changes, including captions, radii, Refresh and footer. Check long actual values, translated names and one or more mapped channels missing. | Exercise all observed inputs with distinct valid values, false, zero, null, explicit unknown and stale only if supported. Confirm the probe visibility owner and any conditional siblings before changing compact layout. | Check one refresh_status per deliberate activation, pending, uncertain and not_sent labels, pending repeat behavior and fresh observations independently. Verify keyboard, encoder, two-button, joystick and touch navigation; no reading becomes actionable. Preserve Back and Stop and valid context on recovery. | The shared-screen card example is not proof of this family-local root's exact expansion. The compact dash replacement, eligibility of individual channels and automatic observation support require measured evidence; the samples contain no populated values.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/live-inputs.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/live-inputs.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/live-inputs.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/live-inputs.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #saved11
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved11). Historic evidence; reconcile actual current revision before acting.

Live inputs: The missing values looked like tiny marks near the edge. Center each reading under its own caption and increase the weight of the value.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../docs/research/screen-reviews/universal-small/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

# Live inputs Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `4957dc2ae985cf49f923cdf90a46b2bde462fddf2634be5624426dc45171e060`). The observation-only guidance and Probe and Door labels are readable. Their values begin below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `188df72104ab2317b0624b5a60a3fb21b3b7a12009925785242763ff06bad1e1`). Live inputs, guidance and the Probe and Door placeholders fit. Coolant, Light and Refresh observations also fit. Back and Stop remain visible. This fixture leaves values unset. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2d29531aa98ef8da6091bc3a32445d0a90d4f5bff861b01e64a987c76662359c` for universal-small. Four missing input readings and Refresh observations fit. The body takes the full width. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R26 astra-413-1: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Pixel-identical round; missing probe/light and open door/off coolant already legible. Pixel-identical bar; all independently bound status labels already fit. Wide changes bold label role to lighter body, all status strings still fit. Original contrast is at least as good; no clipping benefit. No production change or workflow approval. Baseline `3a2ccedc485a5e2190dd3f2b3270e9645da5fde654edc9215c0bbc333e49f2d6`; draft `4c0cb5157120a3d87744ff5c8365e2c3c54cdf0d223d65ca7fec0c6c6fc04502`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-413-1).
