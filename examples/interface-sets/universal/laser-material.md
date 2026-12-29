# Enclosure status — screen design history

**Source:** [laser-material.yaml](laser-material.yaml) · ID `universal-laser-material` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8b5017839252775bbea7f5e1c257b0daff755eba049ff53092c2a5184090c7aa` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Placeholder for laser material setup, which this interface does not provide.

- Root kind: `container`.
- Component/node kinds in current source: `container` (48), `text` (32), `button` (16), `back` (8), `navigate` (8), `status_led` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Enclosure status`, `Door observation`, `Door open`, `text(machine.door ?? "No reading")`, `Test fire unavailable`, `Back`, `Stop`, `Enclosure`.
- Addressable binding references (sample): `(machine.door ?? "") == "open"`, `text(machine.door ?? "No reading")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Laser preparation > [Enclosure status] Enclosure status
- Machine dashboard > [Files] Files > [Review] Review job > [Enclosure / material] Enclosure status
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Enclosure status] Enclosure status

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1083/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2810/−314).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+229/−2385).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+56/−32).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+29/−53).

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

Catalogue case 481. The rendered task is Enclosure status, not material editing. All four views show Door observation, No reading and Test fire unavailable, with substantial unused body on 800×480 and 360. The 640×172 layout retains a rotated heading and right rail; 256×144 already fits the short text. The source LED binding is recorded as true rather than on, so the open indication is not established. A read-only signal and explicit unsupported operation are legitimate content. A hold_button, toggle, status gauge or firing action would be unsupported and unsafe. Proposal 1: status_led · accept | n8_door_light | Bind the supported on boolean to machine.door == open; retain visibility only for explicit open and closed reports and the warning tone. Provide an accessible Door open indicator label with text beside it. Do not use blinking or a green safety assertion. | Restores a redundant visual cue without falsely showing a dark lamp for an unknown observation. Proposal 2: label · revise | n8 / n11 | Preserve the centered primitive observation text, choose measured metric type on roomy roots and an appropriate smaller role at 144p. Map only explicit open and closed values to Open and Closed; use No reading for empty or unrecognized reports, or a verified stale state. Keep Test fire unavailable as secondary passive text. Align the corresponding job-review navigation caption at its actual authoring site without changing the target. | The label expansion is a row with a growing text child and no text_align field. Its metric role could lose the already good centered Unknown/No reading appearance on compact variants. The job-review caption is owned by a different route. Proposal 3: stack · accept | n7 / n8_door_light / n8 | Group the lamp and state in a centered horizontal stack with a small gap, below the Door observation caption. Center the combined group when the lamp is absent as well. | Avoids a detached indicator or a shifting text location during state changes. Proposal 4: panel · accept | Door observation / Test fire unavailable | Center a measured short group in a plain growing body panel between the title and the existing fixed exits, especially on the circle and 800×480. Keep the close grouping and sufficient edge inset on 144p and the bar. | Uses otherwise empty space to improve glanceability without adding gauges or artificial controls. Checks/uncertainties: Verify the decoded status_led bindings map contains the literal on key, true only for machine.door == open, warning tone and a meaningful a11y label; show it only with explicit open/closed reports, and always show text. Test unknown transitions and rapid updates in both themes. | Check centered group bounds with and without the lamp, 360 chords, top/bottom clearance, compact translations and stable right rail. Check Back/Home/Stop through touch, joystick, encoder, keyboard and two buttons. | Trace Laser preparation, Review job and Laser setup arrivals. Confirm no query, output, confirmation, protective-interlock assertion or automatic firing has been introduced. System recovery must block underlying interaction. | No open or closed render, raw decoded LED node, sensor freshness contract or physical protective architecture is supplied. The route description is historical and does not describe the visible observation task.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/laser-material.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/laser-material.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/laser-material.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #laser-material-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-material-0-5). Historic evidence; reconcile actual current revision before acting.

A centered enclosure status beacon: Stop · 124 × 18 → 124 × 26 px The immediate decision is whether a door reading exists and test fire is available. Center the observation, value and availability message as one visual group beneath the title, keeping Back and Stop anchored and scrolling unchanged. Strengthen the value on compact layouts where it currently matches the caption, and give the shortest rectangular display more usable exit buttons. Preserve the existing landscape action rails and large-panel job column. The narrow portrait and small round variants retain conservative typography for long readings. Unpictured short, small-round and large fallback roots need rendering checks, as do populated observations, refresh behavior and companion navigation frames. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #laser-material-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-material-0-3). Historic evidence; reconcile actual current revision before acting.

A centered enclosure status beacon: Layout changes · gap, text align, text role The immediate decision is whether a door reading exists and test fire is available. Center the observation, value and availability message as one visual group beneath the title, keeping Back and Stop anchored and scrolling unchanged. Strengthen the value on compact layouts where it currently matches the caption, and give the shortest rectangular display more usable exit buttons. Preserve the existing landscape action rails and large-panel job column. The narrow portrait and small round variants retain conservative typography for long readings. Unpictured short, small-round and large fallback roots need rendering checks, as do populated observations, refresh behavior and companion navigation frames. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — laser-material.md
Source: [laser-material.md](../../../docs/research/screen-reviews/universal/laser-material.md). Historic evidence; reconcile actual current revision before acting.

# Laser material Source is `examples/interface-sets/universal/laser-material.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `bff57ebe87ec0001aad62291199e5547a1bb0801d072104032fa8e434b432b8c`). The unknown Door observation and the material, cooling and interlock warning fit. The warning explains that an unknown door observation cannot establish that the door is closed. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `4de30983e6b15d55f4f87f210bc5eb1aa19b21eba7b94552bd8ca4a701b925ad`. Missing door observation, the enclosure warning and the subdued test action fit. Historical desktop Universal browser replay JPEG SHA-256 `db54a53704431f3aa3e3ef2f29a7e8b591b6aa08cf4d48a8d35521a73c7d592c`. Door observation, warning and disabled test action fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R17 astra-480-4: isolated comparison
Center the observation and limitation vertically in the existing body; preserve outer title, exits and scroll. 3/3 matching static pairs. Centered observation and limitation have more balanced surrounding space; footer and heading remain unchanged. Intentional unchanged bar; no new functionality. Uses otherwise empty space symmetrically, preserving visible state and all exits. Candidate for passive body. No production change or workflow approval. Baseline `8b5017839252775bbea7f5e1c257b0daff755eba049ff53092c2a5184090c7aa`; draft `07089ebc1631826ea7bfc680bcf2da2cd3138cfa1420387735a8411c2c8a257f`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-480-4).
