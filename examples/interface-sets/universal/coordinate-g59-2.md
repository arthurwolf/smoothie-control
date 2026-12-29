# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `universal-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8f885031435c6350eb4761768f5ab5c914503237513ea2a42fc7f684d9b21333` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [G59.2] G59.2
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.2] G59.2
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2

Outgoing authored navigation targets (sample): `zero-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-2.md](zero-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+51/−68).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+479/−297).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 470. At 800×480 the G59.2 title is clear but the oversized disabled Select action and brighter origin link precede three empty work readings. The circle uses X/Y above Z and the 256×144 and bar roots fit the dashed cells, not necessarily actual values. The observed No reading lacks the expected n7 unknown-state cue. Separate inspection from switching; a known active index of 8 permits displaying G59.2 work axes and prevents selecting it again. Neither a grouped selector nor a historical coordinate table provides the current live mapping and command distinction. Proposal 1: alert · revise | locked_work_offset / n8 | Use one primary readiness reason derived from the existing timestamp, Idle, job and capability guards, including Already active where appropriate, plus separately identifiable delivery pending, accepted, not_sent or uncertain. Use short wrapping text under constrained geometry and a nonclosable restriction alert where appropriate. Do not add a known-frame requirement to n8 or present a missing capability as host denial. | A second alert beside the capability warning can duplicate blockers and take away the compact inspection region. A prior coordinate delivery need not be a G59.2 selection. Proposal 2: empty_state · revise | n14–n21 | Use a null-safe known integer 1–9 check for the passive frame-status branch. Show one frame-specific inactive or unavailable explanation, not a duplicate n7 and three dashes. Insert a small title-only empty_state where measured to fit, or retain a compact text fallback. Under valid index 8 retain individual stale/no-reading distinctions, even with a missing axis sample. | An empty_state must be bounded to the readings rather than filling the whole confirmation area; its wide default padding can exceed the 144p reading band. The missing n7 rendering needs investigation. Proposal 3: panel · accept | Select G59.2 / Set G59.2 origin… | At 800×480 use a plain row panel with a readable inspection column and a separate column of vertically gapped actions. At 640×172 try the same split with measured minima; retain the single column on round and micro roots. Let visible children share room and keep the exit rail fixed. | Trades excess action width for usable position and explanation space; fall back to the original column if translated targets do not fit. Proposal 4: key_value · accept | n15 / n18 / n21 | Render mapped work axes as mono inline pairs in the inspection column and stacked pairs on narrow cells. Bind whole signed value-and-unit strings only for known integral work_offset 8 and valid nonnull work_axes readings; show Stale or No reading locally otherwise. | Keeps precision and avoids rounding or truncating the coordinate sign like a fixed-format metric could. Checks/uncertainties: Compare all standard and extended reports, especially 7/8/9, fractions, missing, stale and out-of-range; test changing frames with readings on screen. | Verify n8 only sends index 8 under its original machine, timestamp, job, capability, pending and matching exclusions. Check no zero request or automatic reactivation. n10 exclusively pushes zero-g59-2.yaml. | Exercise both columns with long translations, signed decimals, missing units, two/three axes, both themes and physical hints. Check swipe/physical focus reveal and return from all three entry paths with unchanged scroll. | No enabled, active or populated example is supplied. The visible state cannot establish host authority, parent filtering, request correlation or two-column fitness.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/coordinate-g59-2.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-2-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-2-0-5). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Now fully in view — Z work, Unknown Center the active system beneath the destination title so operators can compare G54 with G59.2 before selecting or reviewing a zero request. Center the review action alongside Select on roomy displays. Give the narrow portrait display three full-width work readings with larger values, and fit all three readings across the 144-pixel display to bring Z into view. Keep the existing action rails, confirmation flow, disabled states, scrolling and exits. Center the large dashboard state and put progress beside its percentage label. The narrow portrait trades vertical space for signed-value width. Populated coordinates, unavailable states, conditional explanations, unpictured roots and rail transitions still need companion renders. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum.

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-2-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-2-0-4). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Layout changes · basis, direction, gap, grow, justify, min height, padding, text align, text role, wrap Center the active system beneath the destination title so operators can compare G54 with G59.2 before selecting or reviewing a zero request. Center the review action alongside Select on roomy displays. Give the narrow portrait display three full-width work readings with larger values, and fit all three readings across the 144-pixel display to bring Z into view. Keep the existing action rails, confirmation flow, disabled states, scrolling and exits. Center the large dashboard state and put progress beside its percentage label. The narrow portrait trades vertical space for signed-value width. Populated coordinates, unavailable states, conditional explanations, unpictured roots and rail transitions still need companion renders. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
