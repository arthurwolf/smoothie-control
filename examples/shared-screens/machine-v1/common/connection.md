# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `machine-v1-common-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b3ac47fea753d78acc7f1debd194beed18c288413bf3959628a293b2e7f3f9d9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the controller connection state and firmware identification, with links to set up or detect the controller. This is where to go when the panel says disconnected.

- Root kind: `container`.
- Component/node kinds in current source: `button` (80), `container` (60), `text` (60), `navigate` (50), `machine_request` (20), `back` (10), `query` (10), `refresh_status` (10), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Connection`, `Controller disconnected`, `Controller firmware not verified`, `No controller selected`, `Controller setup`, `Refresh`, `Refresh status`, `Detect`, `Machine configuration`, `Overview`, `Connection overview`, `Alarms`, `Configuration`, `Check controller firmware`, `XY map or rotary available`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "round", "min_height": 241, "max_width": 319, "max_height": 319, "priority": 42}`; `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 42}`; `{"shape": "round", "min_height": 480, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Connection] Connection
- CNC: CNC operating modes > [Job] Job > [Job recovery] Job recovery > [Connection] Connection
- CNC: CNC operating modes > [Settings] Settings and information > [Health] Machine health > [Connection] Connection

Outgoing authored navigation targets (sample): `shared/device-v1/responsive/controller-profile.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/connection/review.yaml`, `shared/machine-v1/diagnostics/alarms.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [settings.md](../../../interface-sets/cnc/settings.md), [settings.md](../../../interface-sets/laser/settings.md), [settings.md](../../../interface-sets/printer/settings.md).

Shared body for 3 explicit aliases: [cnc/connection.yaml](../../../interface-sets/cnc/connection.md), [laser/connection.yaml](../../../interface-sets/laser/connection.md), [printer/connection.yaml](../../../interface-sets/printer/connection.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3789/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+54/−18).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+15/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+956/−445).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/connection.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 72 32 ['shared/machine-v1/common/babystep.yaml', 'shared/machine-v1/common/connection.yaml', 'shared/machine-v1/commo...

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 50. The 800×480 and round views already provide four recognizable direct actions. At 800 and on the bar Alarms is start-aligned unlike its peers. Both short layouts currently fit the non-Pi fixture, so a more elaborate transport widget must earn its space. The observed Connected · Idle does not verify controller firmware. Pi profile and identity information and the non-Pi firmware query are distinct conditional workflows. Proposal 1: network_status · revise | n6 | Trial a small Controller network_status for measured roomy layouts with bindings.link: machine.connection_state ?? 'unknown' and no invented address. Place the independently qualified machine mode alongside it. On 256×144 and 640×172 preserve compact text if it keeps all four destinations visible. Remove redundant disconnected advice from ordinary entry flow; retain genuine diagnostic transport states and leave recovery to the runtime. | Network_status has a fixed label/status arrangement and medium root padding even at small size. It can crowd a compact screen that currently fits, and the existing mode may lack a fresh observation. Proposal 2: key_value · accept | controller-firmware-identity | On Pi, distinguish Configured and Verified firmware facts with stacked pairs where values fit the contract; preserve generation, transport, endpoint and version. Keep wrapping text for long endpoints beyond the component limit. Do not present a configured generation as verified. Retain all target_pi visibility restrictions. | Reduces mistaken identity while maintaining the complete long address. Proposal 3: alert · accept | controller-firmware-identity | For rejected verification use a nonclosable error alert naming firmware verification failure. Keep Controller setup available separately under its original guard. Do not infer a failed identity check from lack of support. | Makes a consequential rejection conspicuous without alarming every unreported state. Proposal 4: stack · accept | n12 | Use equal growing columns and equal row heights for Refresh/Detect and Overview/Alarms. Center each icon-caption group, including Alarms, with small root-specific gaps and persistent normal/disabled boundaries. Keep firmware query and controller setup distinct from these navigation peers. | Fixes alignment while retaining four direct actions rather than adding a menu. Proposal 5: scroll_area · accept | n14 | Place conditional identity, setup, configuration and query content in one continuous vertical body when it exceeds available space; keep title and existing exit rail fixed. Retain full action labels via wrapping rather than internal button scrolling. | Keeps additional Pi and non-Pi content reachable at 144p and on the bar. Checks/uncertainties: Check CNC, laser and printer routes, Pi true/false/absent and all identity states including verified with missing fields, rejected, unavailable and verifying. Keep configured endpoint, transport and generation distinct from verified firmware version. | Use key_value only for values within its 80-character limit and adequate width; retain wrapping text for long endpoints. Do not duplicate the rejection message in both a fact and alert. | Preserve Controller setup as a Pi-only push. The non-Pi query must require connected and query.firmware_identity capability, and issue only query/firmware_identity upon deliberate activation. Keep n15's capability wording accurate for XY or rotary support actually reported. | Verify Refresh remains refresh_status with its delivery states. Detect, Overview and Alarms are pushes, not queries. Preserve Back, Home and shared Stop behavior. | Check conditional content scrolling, last-item focus reveal and return on all four sizes, with long translations and both themes. Check system recovery blocks underlying interaction without adding a local reconnect path. | No Pi identity/profile fixture, supported firmware-query state, permission result or verified refresh cadence is supplied. Historical avatar and Wi-Fi indicators do not establish controller identity or transport quality.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection.yaml: 3.49-inch bar, landscape cnc/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection.yaml: 3.49-inch bar, landscape laser/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection.yaml: 3.49-inch bar, landscape printer/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection.yaml: 2.41-inch cnc/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection.yaml: 2.41-inch laser/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection.yaml: 2.41-inch printer/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection.yaml: 1.85-inch round cnc/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection.yaml: 1.85-inch round laser/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection.yaml: 1.85-inch round printer/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection.yaml: 3.49-inch bar, portrait cnc/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection.yaml: 3.49-inch bar, portrait laser/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection.yaml: 3.49-inch bar, portrait printer/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-17
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-17). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection.yaml: Connection: Connection exposes a firmware capability check where supported, with feedback for configured rotary and coordinated movement. Session transcript line 27142. Connection includes a firmware check on hosts where the configured controller supports it. The screen reports whether the check has enabled configured rotary or coordinated movement. Before route examples/interface-sets/cnc/connection.yaml · source SHA-256 a38a13dd07cbd2ae33270d92b1533e17ffb82d3cbcd84c395ee7e6eb851930b0 After route examples/interface-sets/cnc/connection.yaml · source SHA-256 1afc00bbd308cbcbe2baeaa358f6b054e0c791de60a0fe77a9a5f08e2c618c49 Selected rendered-source diff

### Historical comparison or proposal — astra-screen-design.html #connection-1-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#connection-1-2). Historic evidence; reconcile actual current revision before acting.

Give connection status a clear center and narrow screens a vertical action deck: Review · 51 × 60 → 166 × 67 px Center the live connection state and its supporting message over the three actions, keeping the host-network note visually secondary. On the 172 × 640 portrait bar, replace three cramped tiles with full-width inline actions so Refresh has room for its physical key hint. Give round displays more breathing room between the status and controls without centering the scrolling viewport. Keep the short landscape rail and micro landscape action geometry intact. The large interface retains its separate machine overview. Only the connected idle state is pictured. Verify disconnected, firmware, controller setup and unavailable states, unpictured round and short roots, larger resolutions, focus reveal and rail movement with companion frames. Check whether Refresh obtains a fresh observation. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Missing title symbols on narrow and round roots need a separate source change.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-02dcf4a6c2e67fac96a03b61
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-02dcf4a6c2e67fac96a03b61). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection.yaml: Connection screen leaves capability evidence vague: connection.yaml → shared/machine-v1/common/connection.yaml · synthetic-connected-idle-v1 Observed: Connected · Idle and configuration support not reported are distinct, but the identity and transport evidence are absent from this view. Four large readable buttons and clear footer fit; spare vertical space is considerable. Recommendation: Show actual transport/controller identity and last successful status update if reported; retain explicit unknowns rather than implying readiness. Component candidate: statuscard. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-02dcf4a6c2e67fac96a03b61
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-02dcf4a6c2e67fac96a03b61). Historic evidence; reconcile actual current revision before acting.

Connection screen leaves capability evidence vague: connection.yaml → shared/machine-v1/common/connection.yaml · synthetic-connected-idle-v1 Observed: Connected · Idle and configuration support not reported are distinct, but the identity and transport evidence are absent from this view. Four large readable buttons and clear footer fit; spare vertical space is considerable. Recommendation: Show actual transport/controller identity and last successful status update if reported; retain explicit unknowns rather than implying readiness. Component candidate: statuscard. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/cnc/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection.yaml: # CNC — Connection The browser qualification capture for `examples/interface-sets/cnc/connection.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `239b4dce1e07cfdb83cc8af3492b8a6dd11848e7a91c6758b912e3f83fcbf0b8`. The title, connection state and explanatory text fit. The exposed pause between the Refresh status button and the Back/Stop footer is narrow. The scroll pill is centered underneath Refresh status and does not cover its text in this frame. This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending. ## Additional browser sizes Compact renders the full header and Refresh status. The scroll pill overlaps Read machine configuration. Wide shows both actions and host connection guidance. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`. - 144p original scene JPEG SHA-256 `822379be946502245d80b703187d62c097c8f91ebe9e69eedc3f5f2b9beb060e` - 720p original scene JPEG SHA-256 `0b7dfe0aab7a567454fb4291291e01e7f1222c9c4d938dbfd4b1120b87f85346` ## Native rectangular and long-bar initial states Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings. | Viewport | Observation | PNG SHA-256 | | --- | --- | --- | | 600×450 | Disconnected transport, disabled Refresh status, and configuration link are visible. The dark disabled treatment remains distinguishable from the link. | `ea42644669cdca04e2477112d571280f672fbd94ef2b215bb38a8a4897755e3b` | | 800×480 | Disconnected transport, disabled Refresh status, and configuration link are visible. The dark disabled treatment remains distinguishable from the link. | `3ff536192c6fd66f71736149b9dcd7c38056f55e1e88dae6f4a8164eb98b1caf` | | 640×172 | Only the transport card is above the scroll indicator. | `34c8e35c9b5d13904040620709532f3f60679ab755250177ac4ae166bc7fcf54` | | 172×640 | The title fits. The configuration link wraps on two lines and the disconnected controls fit. | `840119da5448df5970f669cefcb4248d83269ee23ed9d5bc22df0a6eb172ce13` | The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The connected state, host guidance and Refresh status fit. The scroll cue sits in the narrow gap above the footer. JPEG SHA-256 `ad1d12961835b2e325942fdc594b318997cc1ffc86bb5b7ee85141e2d6b18f1b`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/laser/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection.yaml: # Laser connection ## Browser initial 256×144 The connected readout and Refresh status are visible. There is more content below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `ef5203e0c6e58a213fa621d0c767c6cdaaa4ed77d139f60a55180069fe8b9925`. ## Browser initial 360×360 round Connected status, guidance and Refresh status fit above the indicator. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `91011678f01d67f2207206996dfa2873147f3286075b8a2023324534bb269252`. Historical 720p browser replay JPEG SHA-256 `3ba1baf1ab42b8ba0038433058ad4ac1fe3a5eb91280ffbd25128f71204d7581` for laser. The initial viewport is byte-identical to the frame documented in the [marlin connection review](../marlin/connection.md). Interaction is tracked separately. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/printer/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection.yaml: # Printer connection ## Browser initial 256×144 Transport state and Refresh status fit. A narrow fraction of the next text row is visible at the scroll edge. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `0eee3542250f2d984e97bd7e05316f9d6bde76babde10cbc825662043e6c064d`. ## Browser initial 1280×720 desktop The connected state, Refresh status, configuration link and final guidance fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `b5444e186e166d3a97c089628d21d6f9b798a1a04c9a032b6ce9ddee3574379e`. ## Browser initial 360×360 round The connected readout, host guidance and Refresh status fit. Further content needs scrolling. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `a0fa2997bb7889741a7788ff5d5f7a8270fc2a081ec029a1815d6d71dca8c255`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R27 astra-49-2: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. Configuration read becomes larger and shaded; the targeted firmware verification and configured endpoint are not displayed by this fixture. Supplemental only. Shading highlights Configuration read but not firmware/endpoint; target absent. Supplemental only. Configuration read becomes smaller; no configured or verified firmware information is present. Reject as qualifying identity evidence. No production change or workflow approval. Baseline `b3ac47fea753d78acc7f1debd194beed18c288413bf3959628a293b2e7f3f9d9`; draft `ae677f5cda3c28f8c071682804a3bcf193d426760bb502e1d1d822964c93edf0`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-49-2).

### 2026-12-25 · R24 R24-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 b3ac47fea753d78acc7f1debd194beed18c288413bf3959628a293b2e7f3f9d9. R24-S4-F3: Connected · Idle and Configuration read; oversized blank area.; R24-S4-F6: Back to connection; Overview focus restored.. See docs/research/shift-notes.html#ref-R24-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S7 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 b3ac47fea753d78acc7f1debd194beed18c288413bf3959628a293b2e7f3f9d9. R24-S7-F3: Connection Connected · Run; very small text and extensive blank area.; R24-S7-F6: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S7, exact trace and actual capture. No production change or physical qualification.
