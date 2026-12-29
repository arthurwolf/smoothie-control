# Network observations — screen design history

**Source:** [live-network.yaml](live-network.yaml) · ID `universal-large-live-network` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d90cce788fe48bb645ec508fed4ddee4c39abb50266aa2fcf5020ca8eb13d48f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The controller's network connection, address and signal.

- Root kind: `container`.
- Component/node kinds in current source: `container` (20), `text` (16), `navigate` (8), `button` (6), `menu_link` (4), `key_value` (3), `back` (2), `divider` (2), `icon` (2), `network_status` (2), `progress` (1), `time_remaining` (1), `wifi_status` (1).
- Current visible labels from authored roots (sample, not a render): `Network observations`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Controller connection`, `Host network`, `Host IP`, `Host Wi-Fi`, `Host signal (dBm)`, `Host signal`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `concat(text(machine.network.ip ?? "No reading"), "")`, `concat(text(machine.network.ssid ?? "No reading"), "")`, `""`, `machine.network.rssi.value`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Health] Machine health > [Network observations] Network observations
- Universal workspace > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Network] Network observations

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `connection.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [diagnostics.md](diagnostics.md), [health-center.md](health-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1687/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2331/−719).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+26/−2548).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+55/−28).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+105/−41).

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

Catalogue case 326. The 800×480 Network observations screen initially emphasizes a large Controller connection route ahead of an Unknown Host network indicator and three No reading pairs. On 360 the host status and IP fit but Wi-Fi reaches the scroll edge; at 640×172 only the controller link is readable. The 256×144 view starts in workspace metadata. The source reports the host network, despite the historical controller-network description. Host connectivity must not be inferred from the controller session or used to replace system recovery. Proposal 1: key_value · accept | n26, n29, n32 | Use inline pairs on the wide root and stacked pairs for narrow values where measured fit permits. Move Host network and Host IP before n22, then Wi-Fi and the mutually exclusive signal variants. Preserve raw signed dBm and stale age, treat empty strings as No reading, and retain a wrapping full-text fallback for long addresses/SSIDs exceeding component fit. | Gives operators diagnostic evidence before navigation and avoids reducing Unknown to a lamp. Long identifiers may require another line. Proposal 2: scroll_area · revise | n23–n33 | Keep a single labeled vertical reading viewport only where needed, with host status and IP first, then the existing controller-connection push and remaining facts. Remove n33 if merely explanatory; retain a terse host-owned setting status only where needed to explain unavailable editing. Use the compact Network title on constrained roots and preserve fixed exits. | A short host-setup explanation is not automatically appropriate operational content, and an always-on scroller could compromise the fitting wide layout. Proposal 3: wifi_status · additional | host_signal and n32 | Retain the small widget only under the existing affirmative connected, nonempty SSID, known dbm and nonnull RSSI predicate. Preserve the separate Host Wi-Fi pair and intentional empty ssid binding to avoid repeating the name. Use n32's raw value and stale-age fallback where the widget cannot preserve precision or fit; label the pair Host signal so dBm appears once. | The widget computes a derived quality and rounds its raw dBm; the text fallback prevents missing or high-precision reports being misrepresented as measured zero or no signal. Checks/uncertainties: Exercise true/false/null host connectivity independently of controller connection, wired connections, empty or long SSIDs, IPv4/IPv6 and unbroken addresses. | Check RSSI zero, negative, fractional, invalid unit, stale with future or missing timestamps and the mutually exclusive widget/fallback. Keep network_status.link explicitly mapped to unknown rather than falling back to machine.connection_state. | Test both caller histories, touch and physical reading to the signal, Back restoration, resize and system recovery without any connection request from viewing data. | Only unknown host data is pictured. No host credential-entry or connection-edit action is evidenced; historical password_input and banner-based reconnect proposals therefore do not apply.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/live-network.yaml 3 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/live-network.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/live-network.yaml 7 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/live-network.yaml 6 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../docs/research/screen-reviews/universal-large/live-network.md). Historic evidence; reconcile actual current revision before acting.

# Network observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `36860a9413bd0547520965b034b2f2d7a2c9b7b9ab383b7a559993e6e5a3f4e9`). The configuration guidance fits, with Address starting below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `885e525469a354f1df71d6fd9398b6cee4610c19e1d086addafffed10fe17740`). The old heading ellipsizes, but Network, guidance and the first Address placeholder fit. Other readings continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `5c40f76ead79e246dcfbd9937d191d719da90b7a74c4688cab43629f2544fd11` for universal-large. The missing address, network, connected and signal readings fit, along with Host connection guidance. The status sidebar is visible. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R27 astra-325-1: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. IPv6 now fits one line but SSID only partly enters viewport; stale below scroll. Good partial IP relief, title remains awkwardly broken. Identical entry; all target facts below scroll viewport, so no meaningful evidence for bar. Identical pixels and all three facts already fit. Preserve wide. No production change or workflow approval. Baseline `d90cce788fe48bb645ec508fed4ddee4c39abb50266aa2fcf5020ca8eb13d48f`; draft `ecda64b1260f8b6b1ebb8ef47717e9f6bf7e27cc890dbe66bc7aff0ccde46724`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-325-1).
