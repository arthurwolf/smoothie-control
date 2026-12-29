# Network observations — screen design history

**Source:** [live-network.yaml](live-network.yaml) · ID `universal-small-live-network` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2cc587a8cc4c0c52ea014ec080f27789c8849ae3b11b5631b582ad65f0f71e65` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The controller's network connection, address and signal.

- Root kind: `container`.
- Component/node kinds in current source: `text` (61), `container` (49), `button` (21), `navigate` (14), `back` (7), `icon` (6), `network_status` (2).
- Current visible labels from authored roots (sample, not a render): `Network observations`, `Controller connection`, `Host network`, `Host IP`, `concat(text(machine.network.ip ?? "No reading"), "")`, `Host Wi-Fi`, `concat(text(machine.network.ssid ?? "No reading"), "")`, `Host signal (dBm)`, `Wi-Fi is set on the host`, `Back`, `Stop`, `Network status unavailable`, `Network`, `Connection`.
- Addressable binding references (sample): `concat(text(machine.network.ip ?? "No reading"), "")`, `concat(text(machine.network.ssid ?? "No reading"), "")`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Health] Machine health > [Network observations] Network observations
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Network] Network observations

Outgoing authored navigation targets (sample): `connection.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [diagnostics.md](diagnostics.md), [health-center.md](health-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1080/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1814/−496).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+23/−403).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+81/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+243/−136).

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

Catalogue case 416. Controller connection is a push destination, whereas the readings explicitly describe the host network. The 800×480 connection button is much more prominent than the actual IP, Wi-Fi and signal facts. On 360 the existing Host network lamp and Unknown text fit, followed by three stacked rows and the host note. At 256×144 and 640×172 the compact status text and inline facts are economical; the latter has a stable side rail. All samples are unknown, not evidence of host disconnection. The historical network_status proposal is already partly adopted. wifi_status would substitute a derived quality percentage and may read raw fallback data; neither it nor a connection banner should misrepresent host state. Proposal 1: network_status · accept | n7 | Keep the existing explicit host-connected mapping and label. Extend size small to the 640 bar, with no address detail; at 256 retain a compact text fallback naming Host network when the full row does not measure safely. Never default this component to machine.connection_state. | Makes host versus controller link identity consistent and preserves an honest unknown state. Proposal 2: key_value · accept | n9–n16 | Use one independently bound pair per Host IP, Host Wi-Fi and Host signal. Use inline pairs on wide layouts and stacked on round; retain wrapping primitives for values not fitting the component. Preserve exact host text, validated dbm unit and stale-age branch, with No reading locally. | Aligns facts for scanning without needing a stateful table or hiding exact dBm. Proposal 3: panel · revise | Host network / Controller connection | On 800 use a plain panel with small gap, measured cross-axis stretch and overflow:scroll only where required. Keep the explicit link mapping and the three independently validated facts together before a proportionate Controller connection action. Condense the host note to a short ownership label if necessary, retaining its meaning. On 360/256 do not add another status band or duplicate the address. Preserve the bar rail and existing push. | A filling panel defaults to clipping and uses a nested content container; growth alone will not enlarge the relevant values. The historical host-setting explanation should not outweigh the observations. Checks/uncertainties: Test host connected true, false and absent independently of controller transport. Explicitly return 'unknown' rather than null so network_status cannot fall through to machine.connection_state. | Check IPv4, long IPv6, exact SSID, blank values, known negative and zero dBm, incorrect unit, stale timestamps and clocks earlier than observed_at. Remove duplicate unit wording from the caption when the value already carries dBm. | Measure the small lamp plus labels on 640 and round. For unbroken addresses keep character-wrapped text if key_value's 80-character value or available width is insufficient. | From both Health and Diagnostics verify touch, mouse wheel, keyboard and physical reading of excess content, connection.yaml push, Back restoration and system recovery. No new connection action, credentials editor or implicit refresh belongs here. | Only the missing-data state is pictured. Host network provenance, stale clock compatibility, long-address bounds and the availability of verified signal-quality data are not established.

### Historical comparison or proposal — component-adoption-gallery.html #view6
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#view6). Historic evidence; reconcile actual current revision before acting.

Host network · small workspace: The lamp is paired with text so link state is readable without color.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/live-network.yaml 1 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/live-network.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/live-network.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/live-network.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #live-network-1-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#live-network-1-6). Historic evidence; reconcile actual current revision before acting.

Network readings at a glance: Now fully in view — —, Signal, Unknown Make connection status the visual anchor and reclaim space from the guidance button so Address, Network and Signal are easier to inspect together. Use inline label–value rows on short landscape displays and the wide standard panel, retaining stacked readings on narrow and round displays to protect long addresses. Compact the 144p cards and reduce spacing on the standard square and round layouts. Preserve Back, Stop, scrolling and the large interface’s independent navigation rail. The unavailable fixture cannot establish populated address fit, signal formatting, observation refresh or rail movement between destinations. Verify those with populated and companion frames, including unpictured compact roots and the largest displays. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../docs/research/screen-reviews/universal-small/live-network.md). Historic evidence; reconcile actual current revision before acting.

# Network observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `167c5ff6d1c2f883a3f1cda636e74621d338c95ee18b5b631d9759a55c6a958e`). The configuration guidance fits, with Address starting below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `e735aba357e0556c8bff5c20e8ebbe98a6cb5d7274201a5a130edd6b9cc1d8c6`). The old heading ellipsizes, but Network, guidance and the first Address placeholder fit. The Network placeholder also fits; Connected and Signal continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `92955a18834e66c21ba171f36ab344ae8d7e31c43975bf70be11ecfd8d888c67` for universal-small. The missing address, network, connected and signal readings fit, along with Host connection guidance. The body takes the full width. No control was activated. The [isolated browser text-width replay](../shared-causes.md#compact-review-job-reported-state) checks this route at 256×144 and 1280×720. Its visible initial labels remain legible with the shared rounding correction. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R27 astra-415-2: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. Regression: enlarged IPv6 takes two lines and SSID three; Stale no longer visible. Keep original. Regression: IP and SSID visible but enlargement pushes Stale and host Wi-Fi note below viewport; keep original. Bigger values now use wide space without clipping; stronger scan hierarchy, but original alignment is also reasonable. No production change or workflow approval. Baseline `2cc587a8cc4c0c52ea014ec080f27789c8849ae3b11b5631b582ad65f0f71e65`; draft `677ba1b314025ebb26faf3a3b75c4fd99c36201b6c09bd769cc55bc88372b1fe`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-415-2).
