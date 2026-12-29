# Enclosure status — screen design history

**Source:** [laser-material.yaml](laser-material.yaml) · ID `universal-small-laser-material` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8c51336a6fa1688cdcaf493ab9ab920d71b6a39db23fdba71c1f79e829211746` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Placeholder for laser material setup, which this interface does not provide.

- Root kind: `container`.
- Component/node kinds in current source: `container` (42), `text` (28), `button` (14), `back` (7), `navigate` (7), `status_led` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Enclosure status`, `Door observation`, `Door open`, `text(machine.door ?? "No reading")`, `Test fire unavailable`, `Back`, `Stop`, `Enclosure`.
- Addressable binding references (sample): `(machine.door ?? "") == "open"`, `text(machine.door ?? "No reading")`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Laser preparation > [Enclosure status] Enclosure status
- Machine dashboard > [Files] Files > [Review] Review job > [Enclosure / material] Enclosure status
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Enclosure status] Enclosure status

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1083/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2786/−290).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+334/−2666).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+55/−34).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+19/−43).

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

Catalogue case 410. Despite its filename and historical placeholder description this is a read-only enclosure diagnostic. Every supplied view shows Door observation, No reading and Test fire unavailable. The centered rounded surface is strong on 800×480 but confined to the top; 360 has a compact Enclosure title and large unused center; 256×144 has little distinction between result and secondary state; 640×172 has a separate fixed rail. The lamp is absent in the illustrated unknown state, which is appropriate. The excerpt's binding key true warrants a decoding check; presence of an unlit lamp must never be the basis for a safety decision. Proposal 1: status_led · accept | n8_door_light | Author the documented binding with the literal quoted key 'on' driven by machine.door == open. Keep the existing known open/closed visibility guard, warning tone, meaningful accessible label and adjacent reported state. Never use absence as a dark closed lamp. | Restores a trustworthy redundant visual signal without using color as the sole evidence. Proposal 2: label · revise | n8 / n11 | Keep the existing centered primitive value with stronger measured foreground type, including on micro. Normalize null or empty to No reading, handle explicit unknown and stale only according to the observation contract, and preserve recognizable unexpected reports. Use a quieter separate status line for Test fire unavailable. | label expands to a row with a growing text child, not a centered text node. It does not expose text_align, and an unexpected reported string should not silently become closed or confirmed missing. Proposal 3: alert · revise | Door observation | If an open condition needs emphasis, use a small nonclosable warning alert with only Door open or Reported door open, replacing duplicate open text within the existing group. Retain a redundant known-state lamp and keep closed and unavailable states passive. No action or dismissal. | An enclosure-check instruction is a procedure, not an observation. No alarm, interlock, authorization or clearance consequence is established by machine.door. Proposal 4: stack · accept | Door observation / Test fire unavailable | Center the short observation group vertically in the available content region on the large rectangle, circle and bar. Place the lamp and value in a centered small-gap row with the caption immediately above. Keep safe insets and retain the existing fixed exits. | Uses the currently blank center for the primary reading without enlarging passive text into a fake button. Proposal 5: heading · revise | Enclosure status | Keep the current title geometry and short Enclosure on round; use a verified packaged enclosure symbol consistently if available. Change the local job-review entry to Enclosure status after tracing that push, retaining its laser condition and target. Keep the bar text primitive. | The enclosure-specific asset inventory and measured heading fit are not shown. The existing rotated title cannot be reproduced by heading. Checks/uncertainties: Inspect the decoded quoted 'on' binding and accessible name; compare open, closed, null, empty, unknown and unsupported values, including open-to-unknown transitions. | Check light/dark contrast, long translations, actual lamp and value centering, 360 chords and fixed exits on 256 and 640. Only navigation should take focus. | Verify all three caller paths and one Back to the original context. Stop remains a separate navigation action; no reset, acknowledgment, test fire or output request. | The scalar door freshness contract, actual decoding of the apparent boolean key and availability of a suitable icon are unverified. No live open/closed state is pictured.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/laser-material.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/laser-material.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/laser-material.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/laser-material.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #laser-material-2-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-material-2-6). Historic evidence; reconcile actual current revision before acting.

A centered enclosure status beacon: Layout changes · gap, text align, text role The immediate decision is whether a door reading exists and test fire is available. Center the observation, value and availability message as one visual group beneath the title, keeping Back and Stop anchored and scrolling unchanged. Strengthen the value on compact layouts where it currently matches the caption, and give the shortest rectangular display more usable exit buttons. Preserve the existing landscape action rails and large-panel job column. The narrow portrait and small round variants retain conservative typography for long readings. Unpictured short, small-round and large fallback roots need rendering checks, as do populated observations, refresh behavior and companion navigation frames. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #laser-material-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-material-2-0). Historic evidence; reconcile actual current revision before acting.

A centered enclosure status beacon: Layout changes · gap, text align, text role The immediate decision is whether a door reading exists and test fire is available. Center the observation, value and availability message as one visual group beneath the title, keeping Back and Stop anchored and scrolling unchanged. Strengthen the value on compact layouts where it currently matches the caption, and give the shortest rectangular display more usable exit buttons. Preserve the existing landscape action rails and large-panel job column. The narrow portrait and small round variants retain conservative typography for long readings. Unpictured short, small-round and large fallback roots need rendering checks, as do populated observations, refresh behavior and companion navigation frames. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — laser-material.md
Source: [laser-material.md](../../../docs/research/screen-reviews/universal-small/laser-material.md). Historic evidence; reconcile actual current revision before acting.

# Laser material Source is `examples/interface-sets/universal-small/laser-material.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `bb3fa21d99c8a1b247f93c5db41e9b968a8d8a287f2aaf63cc6b29e132666c83`). The historical title truncates. The missing door reading, material warning, disabled test fire and authority explanation fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `07276b79280438fbe42ebd5b5eac55085a444d0885356fbbc88e6ba7dd744349` for universal-small. The missing door reading, interlock advisory, unavailable test row and manual-firing restriction fit across the full-width body. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `af34e23fa002989bdaf06a019d012f48accf4b966706d3a1f19a33e071e9f3d6` for universal-small. The missing door reading, complete interlock warning and unavailable test row fit. Further content is below the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R17 astra-409-4: isolated comparison
Center the observation and limitation vertically on default, round and bar roots; preserve outer title and exit rail. 3/3 matching static pairs. Centered body is balanced within the circle; No reading and Test fire unavailable remain legible. Centered body moves the reading lower while retaining the independent note and rail. Both still fit. The body is centered, but its status card is very broad relative to its text; candidate layout needs width refinement on desktop-sized small profiles. No production change or workflow approval. Baseline `8c51336a6fa1688cdcaf493ab9ab920d71b6a39db23fdba71c1f79e829211746`; draft `d00534a79d064cfde70de8d78a42d31157c6388ffd46393c1bd79f2eb4829325`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-409-4).
