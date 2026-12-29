# Network observations — screen design history

**Source:** [live-network.yaml](live-network.yaml) · ID `machine-v1-information-live-network` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `14c3111d0421c61fdd0eab910f7629602bac3f59edd46bc4eff98f10eb463b51` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The controller's network connection, address and signal.

- Root kind: `container`.
- Component/node kinds in current source: `text` (63), `container` (56), `button` (24), `navigate` (16), `back` (8), `icon` (7), `key_value` (3), `network_status` (3), `wifi_status` (1).
- Current visible labels from authored roots (sample, not a render): `Network observations`, `Controller connection`, `Host network`, `Host IP`, `concat(text(machine.network.ip ?? "No reading"), "")`, `Host Wi-Fi`, `concat(text(machine.network.ssid ?? "No reading"), "")`, `Host signal (dBm)`, `Wi-Fi is set on the host`, `Back`, `Stop`, `Network status unavailable`, `Host signal`, `Network`, `Connection`.
- Addressable binding references (sample): `concat(text(machine.network.ip ?? "No reading"), "")`, `concat(text(machine.network.ssid ?? "No reading"), "")`, `""`, `machine.network.rssi.value`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Network] Network observations
- CNC: CNC operating modes > [Settings] Settings and information > [Health] Machine health > [Network observations] Network observations

Outgoing authored navigation targets (sample): `connection.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [health.md](../diagnostics/health.md), [overview.md](../diagnostics/overview.md).

Shared body for 9 explicit aliases: [cnc/live-network.yaml](../../../interface-sets/cnc/live-network.md), [laser/live-network.yaml](../../../interface-sets/laser/live-network.md), [lathe/live-network.yaml](../../../interface-sets/lathe/live-network.md), [marlin/live-network.yaml](../../../interface-sets/marlin/live-network.md), [plotter/live-network.yaml](../../../interface-sets/plotter/live-network.md), [printer/live-network.yaml](../../../interface-sets/printer/live-network.md), [prusa/live-network.yaml](../../../interface-sets/prusa/live-network.md), [smoothie-glcd/live-network.yaml](../../../interface-sets/smoothie-glcd/live-network.md), [universal/live-network.yaml](../../../interface-sets/universal/live-network.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2398/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+35/−131).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+125/−57).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+282/−164).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 77. Host network observations and the controller connection route must remain distinct. At 800×480 a large Controller connection button precedes Host network Unknown and all three facts. At 360 the signal begins at the lower scroll boundary; 640×172 similarly exposes only IP and Wi-Fi completely. At 256×144 the compact text arrangement fits all three facts plus the host note. network_status is useful here specifically because its link is explicitly mapped from machine.network.connected, not its default controller connection state. Proposal 1: key_value · accept | Host IP; Host Wi-Fi; Host signal (dBm) | Use inline short-label pairs on 640×172 and stacked pairs on narrow chords where long values require them. Keep IP mono, SSID proportional and the existing validity/unit/age expression for the RSSI fallback. Retain host_signal only under its current guard, and provide full-text reading access for IP/SSID beyond the pair's fit. | Reduces height on the bar and preserves exact addresses rather than compressing them into status icons. Proposal 2: stack · accept | n6 and n7 | Use a compact column stack with small gap around the existing direct connection link and host status. On the wide bar try a row with the clearly labeled link and host tri-state side by side; retain minimum hit size and the original connection.yaml push. On 800×480 reduce excess link height in favor of readable observations. | Brings host status and the third observation into view without an extra navigation step. Proposal 3: scroll_area · revise | Host IP through Wi-Fi is set on the host | Keep only a concise host-managed state if needed to explain actual unavailability; otherwise remove the note. Retain or use one named vertical fill viewport for genuinely overflowing observations, with complete final-row clearance and fade:false when the runtime cue suffices. Keep fixed exits and require a demonstrated encoder/button reading path. | The trailing note is general explanatory copy rather than an observation unless it explains a genuine unavailable setting. A scrolling wrapper alone cannot guarantee physical reading access, and fade can cover the last signal line. Proposal 4: wifi_status · additional | host_signal and Host signal fallback | Retain the existing small guarded signal widget where it fits. Its empty ssid binding deliberately keeps the Host signal label while the raw SSID is shown separately. Use validated integer dBm only if the rounded detail is lossless; retain exact text otherwise. Keep a mutually exclusive fallback for disconnected, missing, stale or wrong-unit readings. | Preserves both source identity and the actual reported strength rather than showing No signal for missing data or implying that a derived quality percentage is measured. Checks/uncertainties: Test host true, false and null independently of controller link; wired host, absent or empty SSID, long IPv6 and SSID, zero/negative/fractional RSSI, invalid unit, stale age with absent/future timestamps. | Inspect the existing key_value limit of 80 characters and use character-wrapped mono IP text where needed. Do not bind long addresses into network_status's 40-character address prop. | Check the 640×172 horizontal trial, 360 lower chord, 144p legibility and all nine themes/callers. Verify connection.yaml push and return, physical scrolling, no network-setting request and no local reconnect handling. | No connected host fixture, actual SSID/address bounds or evidence of wireless freshness is shown. The signal percentage is component-derived, not controller telemetry.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-network.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Host IP and Wi-Fi explicitly unknown; header controller connection clear; large unused portrait area. recommendation: Keep network unknown states; group host vs controller context near the top and avoid oversized empty space.

### Historical comparison or proposal — component-adoption-gallery.html #view5
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#view5). Historic evidence; reconcile actual current revision before acting.

Host network: The link indicator reports the host network independently of the connection to the controller. Missing data stays unknown.

### Historical comparison or proposal — component-adoption-gallery.html #host-signal
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#host-signal). Historic evidence; reconcile actual current revision before acting.

Check wireless reception: Earlier version. The screen source has changed since this capture. Signal bars and an estimated percentage sit beside the reported signal in dBm. The link label distinguishes the host network from controller transport. Core test 248 checks host observations across eleven interfaces, including missing and stale readings. The test only injects simulated snapshots.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-network.yaml: 3.49-inch bar, landscape cnc/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-network.yaml: 3.49-inch bar, landscape laser/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-network.yaml: 3.49-inch bar, landscape lathe/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-network.yaml: 3.49-inch bar, landscape marlin/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-network.yaml: 3.49-inch bar, landscape plotter/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-network.yaml: 3.49-inch bar, landscape printer/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-network.yaml: 3.49-inch bar, landscape prusa/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-network.yaml: 3.49-inch bar, landscape smoothie-glcd/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-network.yaml: 3.49-inch bar, landscape universal/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-network.yaml: 2.41-inch cnc/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-network.yaml: 2.41-inch laser/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-network.yaml: 2.41-inch lathe/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-network.yaml: 2.41-inch marlin/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-network.yaml: 2.41-inch plotter/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-network.yaml: 2.41-inch printer/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-network.yaml: 2.41-inch prusa/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-network.yaml: 2.41-inch smoothie-glcd/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-network.yaml: 2.41-inch universal/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-network.yaml: 1.85-inch round cnc/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-network.yaml: 1.85-inch round laser/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-network.yaml: 1.85-inch round lathe/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-network.yaml: 1.85-inch round marlin/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-network.yaml: 1.85-inch round plotter/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-network.yaml: 1.85-inch round printer/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-network.yaml: 1.85-inch round prusa/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-network.yaml: 1.85-inch round smoothie-glcd/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-network.yaml: 1.85-inch round universal/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-network.yaml: 3.49-inch bar, portrait cnc/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-network.yaml: 3.49-inch bar, portrait laser/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-network.yaml: 3.49-inch bar, portrait lathe/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-network.yaml: 3.49-inch bar, portrait marlin/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-network.yaml: 3.49-inch bar, portrait plotter/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-network.yaml: 3.49-inch bar, portrait printer/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-network.yaml: 3.49-inch bar, portrait prusa/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-network.yaml: 3.49-inch bar, portrait smoothie-glcd/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-network.yaml: 3.49-inch bar, portrait universal/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #live-network-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-network-0-4). Historic evidence; reconcile actual current revision before acting.

Network readings at a glance: Now fully in view — Network, —, Signal, Unknown Make connection status the visual anchor and reclaim space from the guidance button so Address, Network and Signal are easier to inspect together. Use inline label–value rows on short landscape displays and the wide standard panel, retaining stacked readings on narrow and round displays to protect long addresses. Compact the 144p cards and reduce spacing on the standard square and round layouts. Preserve Back, Stop, scrolling and the large interface’s independent navigation rail. The unavailable fixture cannot establish populated address fit, signal formatting, observation refresh or rail movement between destinations. Verify those with populated and companion frames, including unpictured compact roots and the largest displays. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #live-network-0-7
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-network-0-7). Historic evidence; reconcile actual current revision before acting.

Network readings at a glance: Now fully in view — Network, — Make connection status the visual anchor and reclaim space from the guidance button so Address, Network and Signal are easier to inspect together. Use inline label–value rows on short landscape displays and the wide standard panel, retaining stacked readings on narrow and round displays to protect long addresses. Compact the 144p cards and reduce spacing on the standard square and round layouts. Preserve Back, Stop, scrolling and the large interface’s independent navigation rail. The unavailable fixture cannot establish populated address fit, signal formatting, observation refresh or rail movement between destinations. Verify those with populated and companion frames, including unpictured compact roots and the largest displays. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #live-network-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-network-0-2). Historic evidence; reconcile actual current revision before acting.

Network readings at a glance: Now fully in view — Signal, Unknown Make connection status the visual anchor and reclaim space from the guidance button so Address, Network and Signal are easier to inspect together. Use inline label–value rows on short landscape displays and the wide standard panel, retaining stacked readings on narrow and round displays to protect long addresses. Compact the 144p cards and reduce spacing on the standard square and round layouts. Preserve Back, Stop, scrolling and the large interface’s independent navigation rail. The unavailable fixture cannot establish populated address fit, signal formatting, observation refresh or rail movement between destinations. Verify those with populated and companion frames, including unpictured compact roots and the largest displays. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-283e02c6ea15256eed72172b
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-283e02c6ea15256eed72172b). Historic evidence; reconcile actual current revision before acting.

laser/live-network.yaml: shared/machine-v1/information/live-network.yaml · synthetic-connected-idle-v1 Observed: Host IP and Wi-Fi explicitly unknown; header controller connection clear; large unused portrait area. Recommendation: Keep network unknown states; group host vs controller context near the top and avoid oversized empty space.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-283e02c6ea15256eed72172b
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-283e02c6ea15256eed72172b). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-network.yaml: laser/live-network.yaml: shared/machine-v1/information/live-network.yaml · synthetic-connected-idle-v1 Observed: Host IP and Wi-Fi explicitly unknown; header controller connection clear; large unused portrait area. Recommendation: Keep network unknown states; group host vs controller context near the top and avoid oversized empty space.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/cnc/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-network.yaml: # CNC — Live network The browser qualification capture for `examples/interface-sets/cnc/live-network.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `3dbc8431626849feb8db0d43f2665f267509f1d81e1be06724e3d20a30a976ae`. The heading renders as “Network…” and the first card repeats “Network”. The scroll indicator occupies the center of the partially visible Network metric card. Address has a legible missing-value marker. Verify known and long address states before changing its fit. This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending. ## Additional browser sizes Compact shows the full title and the Address label before the footer. Wide shows all four metric cards with missing values, including “— dBm”. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`. - 144p original scene JPEG SHA-256 `7bb32f3629b845cdac370bbcbea4d154c374b5f49852f5b20de7fec6340b6eb9` - 720p original scene JPEG SHA-256 `48864089d1bfd4a2f0ca9c4c588a0fd645eaea834499b81ef31d73191cf466f4` The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The historical heading ellipsizes and repeats on the first card. The missing address is legible; the network card begins at the scroll marker. JPEG SHA-256 `e1def91ec11cdb105e88d4851d8007378d42d5d7ffdf76070ef49881c55dfca1`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/laser/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-network.yaml: # Live network The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 256×144 compact | `6cb736d269f25fbc69c56b1ee73952a2bd5387e80a5e98f30cd1ff4676eb35d6` | [Reviewed frame](../plotter/live-network.md) | Historical 720p browser replay JPEG SHA-256 `127453115ff43317a7c1d4e4b59b8c1a746a2d66e4d99fbf29abadb7e1bab3ae` for laser. The initial viewport is byte-identical to the frame documented in the [marlin live-network review](../marlin/live-network.md). Interaction is tracked separately. Historical round Laser browser replay JPEG SHA-256 `f9380fb8ebc7f5358a8e31e54c20de7285c4be26642e7e84e49bfb65f9a965c1`. The historical heading ellipsizes. The missing address is readable and the next card begins at the scroll edge. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/lathe/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-network.yaml: # Live network Source is `examples/interface-sets/lathe/live-network.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2c0832c5fd1037503658cd4fdf2a6d6129ee8d39488d43c5f2ea68b19a2c6f8e`). The historical title truncates. The Network explanation and missing Address fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `fe1bf11af9624fed138b4772e0d7fb081df8980e6b287e138b4394cd101c9dc0`. The host-configuration explanation fits. Address begins at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `b85a4824049ff2d1a49a1c3e0f5674f74d0efae50a0cb60fb1fa2694169a8785`. The network readings and guidance link fit. Missing signal retains a unit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/marlin/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-network.yaml: # Network observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `e8719352a97aab868a8cfafbcba5cf9239425f6b3153ebe3fdb863c8c79609e1`). The configuration guidance fits, with Address starting below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `36c0b77582edb65a55c25d36c1a82028798cf7e46a48722c4d53bf6017528a7c`). The old heading ellipsizes, but Network, guidance and the first Address placeholder fit. Other readings continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-network.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `127453115ff43317a7c1d4e4b59b8c1a746a2d66e4d99fbf29abadb7e1bab3ae`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/plotter/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-network.yaml: # Network observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `6cb736d269f25fbc69c56b1ee73952a2bd5387e80a5e98f30cd1ff4676eb35d6`). The configuration guidance fits, with Address starting below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `b65a684f7b129ab8a5d30f1ae2f8037c622607ced35f36640dda5a7bfb2138ff`). The old heading ellipsizes, but Network, guidance and the first Address placeholder fit. Other readings continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-network.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `127453115ff43317a7c1d4e4b59b8c1a746a2d66e4d99fbf29abadb7e1bab3ae`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/printer/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-network.yaml: # Live network Source is `examples/interface-sets/printer/live-network.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a954cf9c1a9e09c5823f234c9ceffaae4def0bb339da1997c1280234681099f7`). The two-line title, Network explanation and missing Address fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `6c75f6ecf6072861b6140aac4240c8f68cc6cf832a244f13ada2d3ebf116b84f`. The host configuration explanation fits. Address starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `ffde51b49ab41435bbcc9594e81d38fedef719c57fd48ec6e9dbbc4b3b3c5d80`. The network readings and guidance link fit. Missing signal retains its unit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/prusa/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-network.yaml: # Network observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `a8274d2ed6157a2a1e5832122db6c3ad425343ba0dc35a84fb17ec608886c6d3`). The configuration guidance fits, with Address starting below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `79495d7b891742a8f0ee75f7babfa9f209097a8a7040ee820de8824f574bdb01`). The old heading ellipsizes, but Network, guidance and the first Address placeholder fit. Other readings continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-network.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `127453115ff43317a7c1d4e4b59b8c1a746a2d66e4d99fbf29abadb7e1bab3ae`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/smoothie-glcd/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-network.yaml: # Network observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `a8274d2ed6157a2a1e5832122db6c3ad425343ba0dc35a84fb17ec608886c6d3`). The configuration guidance fits, with Address starting below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `0621a214e5b9f228dcc9890b7447d072769f444627004b64f8efd81b529f6e29`). The old heading ellipsizes, but Network, guidance and the first Address placeholder fit. Other readings continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. Address, network, connection and signal fields show unreported values. Host connection guidance and the footer fit. No control was activated. JPEG SHA-256 `127453115ff43317a7c1d4e4b59b8c1a746a2d66e4d99fbf29abadb7e1bab3ae`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../../docs/research/screen-reviews/universal/live-network.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-network.yaml: # Live network Source is `examples/interface-sets/universal/live-network.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `02b76c2e2a818c0194e62ade47f1ecc22dfd58f40c77a95e1c287202633b08d1`). The two-line title, network explanation and missing Address value fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `218980266b96906ba22ecff6c2f7bc418c6d10a40c92c9889b96d95df23341ea`. Host configuration guidance fits. Address starts at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `ffde51b49ab41435bbcc9594e81d38fedef719c57fd48ec6e9dbbc4b3b3c5d80`. Network observation cards and connection guidance fit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S4 actual operator navigation
Read-only synthetic lathe, esp-square; staged YAML SHA-256 14c3111d0421c61fdd0eab910f7629602bac3f59edd46bc4eff98f10eb463b51. R14-S4-F6: Network observations show unknown host network, no IP, Wi-Fi or signal reading; more data is below the fold.. See docs/research/shift-notes.html#ref-R14-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R27 astra-76-1: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. Full IPv6 and SSID are now legible in the visible area; stale signal is still below scroll. Good partial fit. IP and complete SSID now visible rather than clipped. Signal remains below scroll. Good partial fit. Identical pixels; all three facts including stale status already fit. Preserve wide original. No production change or workflow approval. Baseline `14c3111d0421c61fdd0eab910f7629602bac3f59edd46bc4eff98f10eb463b51`; draft `4fc76c3ea36aec1d68ca3089fed5dfe2f247a596b590182e48197b0e58541b00`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-76-1).
