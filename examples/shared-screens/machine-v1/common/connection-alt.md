# Connection — screen design history

**Source:** [connection-alt.yaml](connection-alt.yaml) · ID `machine-v1-common-connection-alt` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Root kind: `container`.
- Component/node kinds in current source: `button` (70), `container` (60), `text` (50), `navigate` (40), `machine_request` (20), `back` (10), `query` (10), `refresh_status` (10), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Connection`, `Controller disconnected`, `No controller selected`, `Refresh`, `Refresh status`, `Detect`, `Machine configuration`, `Overview`, `Connection overview`, `Alarms`, `Configuration`, `Check controller firmware`, `XY map or rotary available`, `Back`, `Stop`, `Disconnected`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "round", "min_height": 241, "max_width": 319, "max_height": 319, "priority": 42}`; `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 42}`; `{"shape": "round", "min_height": 480, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Universal: Machine dashboard > [Prepare] Connection
- Lathe: Lathe operating modes > [Settings] Settings and information > [Connection] Connection
- Lathe: Lathe operating modes > [Job] Job > [Job recovery] Job recovery > [Connection] Connection

Outgoing authored navigation targets (sample): `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/connection/review.yaml`, `shared/machine-v1/diagnostics/alarms.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (7, not a reachability claim): [settings.md](../../../interface-sets/lathe/settings.md), [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/plotter/settings.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md), [home.md](../../../interface-sets/universal/home.md), [settings.md](../../../interface-sets/universal/settings.md).

Shared body for 6 explicit aliases: [lathe/connection.yaml](../../../interface-sets/lathe/connection.md), [marlin/connection.yaml](../../../interface-sets/marlin/connection.md), [plotter/connection.yaml](../../../interface-sets/plotter/connection.md), [prusa/connection.yaml](../../../interface-sets/prusa/connection.md), [smoothie-glcd/connection.yaml](../../../interface-sets/smoothie-glcd/connection.md), [universal/connection.yaml](../../../interface-sets/universal/connection.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3210/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+46/−18).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+15/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+958/−437).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "warning", "path": "examples/shared-screens/machine-v1/common/connection-alt.yaml", "message": "no description in descriptions.yaml"}
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/connection-alt.yaml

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

Catalogue case 145. The 800×480 diagnostic has a good four-action grid, but Alarms is left aligned unlike its peers. The 360 layout fits its four stacked-icon choices and configuration line; 256×144 already fits a compact status, four actions and footer with little spare height. At 640×172 the rail works but small captions underuse the wide cells. Connected · Idle and Configuration support not reported are separate facts. This deliberately opened transport diagnostic can report link state; it must not become a second system recovery flow. Wi-Fi strength, avatar presence, passwords and a controller chooser have no supporting data here. Proposal 1: network_status · revise | n6 / n7 | On roomy roots use size small, label Controller and bindings.link with an explicit unknown fallback; omit address. Retain compact wrapping text for 144p and use it on the circle/bar if the expanded row does not fit. Remove the unsupported selection inference and connected Pi blank n7. Keep recovery host-owned. | network_status supplies a padded surface and fixed link vocabulary, not the machine state. Replacing the compact line everywhere risks displacing useful actions. A null override falls back to machine.connection_state. Proposal 2: key_value · revise | n6 / n13 | Use foreground Machine and Configuration value bindings on roomy roots, preserving query.machine_config null/false and profile loading/error/ready distinctions. On short roots keep a compact combined link/state line and one configuration line. Show a machine-state value only when linked and actually reported; use Waiting for status otherwise when connected. Say Configuration read failed unless a retry route is verified. | Two key_value rows plus network_status would add substantial height at 144p, and configuration failure must not imply Refresh retries it. Proposal 3: alert · accept | n13 / Refresh | Show a short nonclosable local warning for actual read failure or refresh delivery uncertainty. Retain a stable Refresh action with pending suppression and distinct delivery text. Do not label refresh_status as configuration retry; offer a route to Detect only if its verified discovery workflow retries the failed read. Keep firmware_identity query separate. | Makes failed requests actionable without claiming a status refresh reads configuration. Proposal 4: stack · accept | n9–n12 | Use two stretch-aligned rows with equal button grow and basis zero. Center Alarms icon and label like Overview on landscape; retain round stacked captions, improve short-bar common label fit and preserve compact text-only Refresh where appropriate. Keep the existing fixed rail or bottom shell. | Makes four frequently used choices consistent while retaining the visually differentiated query action. Proposal 5: scroll_area · accept | Connection diagnostic body | Allow one continuous labeled vertical viewport for overflow below the primary status, including the conditional non-Pi firmware query and verified capability hint. Keep shell exits fixed, preserve firmware capability and transport gates and avoid nested scroll. | Prevents supported firmware actions disappearing on 144p when additional query states appear. Checks/uncertainties: Exercise all six aliases and the direct shared route, including target_pi true/false, unknown link, changing link, connected without state, and shared recovery takeover. | Check firmware query visibility requires non-Pi, connected and query.firmware_identity true; n15 must additionally require the reported XY or rotary feature. Verify no unguarded query from navigation. | Compare longest delivery/translation strings, fixed exits, focus across conditional rows and return from Detect, Overview and Alarms using touch, arrows, wheel, encoder and buttons. | No controller address, independent selection signal, discovery retry behavior or populated firmware-result view is supplied.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Four explicit actions fit square geometry and configuration support not reported is readable above nav. recommendation: Preserve compact 2×2 hierarchy; verify inferred capability labeling in live fixtures.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection.yaml: 3.49-inch bar, landscape lathe/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection.yaml: 3.49-inch bar, landscape marlin/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection.yaml: 3.49-inch bar, landscape plotter/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection.yaml: 3.49-inch bar, landscape prusa/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection.yaml: 3.49-inch bar, landscape smoothie-glcd/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection.yaml: 3.49-inch bar, landscape universal/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection.yaml: 2.41-inch lathe/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection.yaml: 2.41-inch marlin/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection.yaml: 2.41-inch plotter/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection.yaml: 2.41-inch prusa/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection.yaml: 2.41-inch smoothie-glcd/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection.yaml: 2.41-inch universal/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection.yaml: 1.85-inch round lathe/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection.yaml: 1.85-inch round marlin/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection.yaml: 1.85-inch round plotter/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection.yaml: 1.85-inch round prusa/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection.yaml: 1.85-inch round smoothie-glcd/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection.yaml: 1.85-inch round universal/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection.yaml: 3.49-inch bar, portrait lathe/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection.yaml: 3.49-inch bar, portrait marlin/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection.yaml: 3.49-inch bar, portrait plotter/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection.yaml: 3.49-inch bar, portrait prusa/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection.yaml: 3.49-inch bar, portrait smoothie-glcd/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection.yaml: 3.49-inch bar, portrait universal/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-13
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-13). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection.yaml: Connection: The connection screen groups Refresh, configuration and review below a single controller-status reading. Session transcript line 48447. Connection places Refresh, configuration and review actions together beneath the controller status. Before route examples/interface-sets/prusa/connection.yaml · source SHA-256 151c1859d5128855e00dc33cc534f3d87efb6cdf3937bd507b3468a305a1d01f After route examples/interface-sets/prusa/connection.yaml · source SHA-256 8ca996b37980269cbf01d9db538a67dff3bd815810c6b71c8a1dea4c5d12aaaf Selected rendered-source diff

### Historical comparison or proposal — astra-screen-design.html #connection-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#connection-0-2). Historic evidence; reconcile actual current revision before acting.

Give connection status a clear center and narrow screens a vertical action deck: Review · 51 × 60 → 166 × 67 px Center the live connection state and its supporting message over the three actions, keeping the host-network note visually secondary. On the 172 × 640 portrait bar, replace three cramped tiles with full-width inline actions so Refresh has room for its physical key hint. Give round displays more breathing room between the status and controls without centering the scrolling viewport. Keep the short landscape rail and micro landscape action geometry intact. The large interface retains its separate machine overview. Only the connected idle state is pictured. Verify disconnected, firmware, controller setup and unavailable states, unpictured round and short roots, larger resolutions, focus reveal and rail movement with companion frames. Check whether Refresh obtains a fresh observation. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Missing title symbols on narrow and round roots need a separate source change.

### Historical comparison or proposal — astra-screen-design.html #connection-0-5
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#connection-0-5). Historic evidence; reconcile actual current revision before acting.

Give connection status a clear center and narrow screens a vertical action deck: Review · 76 × 40 → 76 × 60 px Center the live connection state and its supporting message over the three actions, keeping the host-network note visually secondary. On the 172 × 640 portrait bar, replace three cramped tiles with full-width inline actions so Refresh has room for its physical key hint. Give round displays more breathing room between the status and controls without centering the scrolling viewport. Keep the short landscape rail and micro landscape action geometry intact. The large interface retains its separate machine overview. Only the connected idle state is pictured. Verify disconnected, firmware, controller setup and unavailable states, unpictured round and short roots, larger resolutions, focus reveal and rail movement with companion frames. Check whether Refresh obtains a fresh observation. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Missing title symbols on narrow and round roots need a separate source change.

### Historical comparison or proposal — screen-layout-trials.html #saved31
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved31). Historic evidence; reconcile actual current revision before acting.

Connection: Bring status and recovery actions together. Give the combined controller and machine state priority over the duplicate line.

### Historical comparison or proposal — screen-layout-trials.html #saved31
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved31). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection.yaml: Connection: Bring status and recovery actions together. Give the combined controller and machine state priority over the duplicate line.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-a7f85cba8384e066d8156a44
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-a7f85cba8384e066d8156a44). Historic evidence; reconcile actual current revision before acting.

plotter/connection.yaml: shared/machine-v1/common/connection-alt.yaml · synthetic-connected-idle-v1 Observed: Four explicit actions fit square geometry and configuration support not reported is readable above nav. Recommendation: Preserve compact 2×2 hierarchy; verify inferred capability labeling in live fixtures.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-a7f85cba8384e066d8156a44
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-a7f85cba8384e066d8156a44). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection.yaml: plotter/connection.yaml: shared/machine-v1/common/connection-alt.yaml · synthetic-connected-idle-v1 Observed: Four explicit actions fit square geometry and configuration support not reported is readable above nav. Recommendation: Preserve compact 2×2 hierarchy; verify inferred capability labeling in live fixtures.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/lathe/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection.yaml: # Lathe connection ## Browser initial 256×144 The connected readout and Refresh status are visible. There is more content below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `aae7c1e6b2863eef6900ebddcd712b8a7e880294687b9d037f36ec4605d0e37e`. ## Browser initial 360×360 round Connected status, guidance and Refresh status fit above the indicator. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `e08d6cf34c108a6e2eee1eafe0b1da67b81bcd343dedd544773b951c16965878`. Historical desktop Lathe browser replay JPEG SHA-256 `2716f25f731d09620ffa0e2527370c1ef3bd02a8829d1cc45519c83ed59ea001`. The connected state, refresh and configuration links fit. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/marlin/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection.yaml: # marlin connection ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The connected transport state, two-line connection guidance and Refresh status are legible. The down marker indicates more connection details. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `879e77035facc17fb0270dd686c8186f07398703098012632994aa2fc46e5784`. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/connection.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `3ba1baf1ab42b8ba0038433058ad4ac1fe3a5eb91280ffbd25128f71204d7581`. ## Historical round fixture overview 360×360 engine viewport, scaled preview, synthetic fixture. The simulated connected state, host-connection advisory and Refresh status label fit. The lower cue remains visible. No control was activated. JPEG SHA-256 `252e765e31c75167f8e003b859ac7c0f57b9965caa3a03964c26cf1e9c96f2e5`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/plotter/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection.yaml: # plotter connection ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The connected transport state, two-line connection guidance and Refresh status are legible. The down marker indicates more connection details. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `8000acfb7252787d9eed349ba330f34a49f062d95579df5eac76a3f171b95308`. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/connection.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `3ba1baf1ab42b8ba0038433058ad4ac1fe3a5eb91280ffbd25128f71204d7581`. ### Historical Plotter round initial view 360×360 browser viewport, scaled overview. Connected, the host-control advisory and Refresh status fit. Exact JPEG SHA-256 `c20447e562c97fa7cadace35cefac6a4b9778d89d27292f731d82102d245c0c7` for plotter. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/prusa/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection.yaml: # prusa connection ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The connected transport state, two-line connection guidance and Refresh status are legible. The down marker indicates more connection details. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `2f4c779eef946e64250dbc80bf585b05df928f6268093ab72d3e856f4a1bc703`. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/connection.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `3ba1baf1ab42b8ba0038433058ad4ac1fe3a5eb91280ffbd25128f71204d7581`. ### Historical Prusa round initial view 360×360 browser viewport. Connected, the host controls advisory and Refresh status fit. Exact JPEG SHA-256 `064ce5fb3a7cf9ee0350bd1e1a30c27bef8885661b1d0ac87774f81677ade4a1` for prusa. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/smoothie-glcd/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection.yaml: # smoothie-glcd connection ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The connected transport state, two-line connection guidance and Refresh status are legible. The down marker indicates more connection details. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `8000acfb7252787d9eed349ba330f34a49f062d95579df5eac76a3f171b95308`. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The simulated connected state and full host setup guidance are visible, with distinct Refresh status and Read machine configuration rows. No control was activated. JPEG SHA-256 `3ba1baf1ab42b8ba0038433058ad4ac1fe3a5eb91280ffbd25128f71204d7581`. ### Historical Smoothieware GLCD round initial view 360×360 browser viewport. Connected, the host controls advisory and Refresh status fit. Exact JPEG SHA-256 `57863da0ff3618e60e9bb4e2039303e68499313cc631278ad01a5170fd7cdae1` for smoothie-glcd. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../../docs/research/screen-reviews/universal/connection.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection.yaml: # Universal connection ## Browser initial 256×144 Transport state and Refresh status fit. A narrow fraction of the next text row is visible at the scroll edge. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `aaebaab3576b2ce06a273aed27d88b22718cbf9c6c60cf7524c18e24dc9f1006`. ## Browser initial 1280×720 desktop The connected state, Refresh status, configuration link and final guidance fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `b5444e186e166d3a97c089628d21d6f9b798a1a04c9a032b6ce9ddee3574379e`. ## Browser initial 360×360 round The connected readout, host guidance and Refresh status fit. Further content needs scrolling. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `fffa13846486e8acac12c8ad4cd67a3c75b90277e8ca0f1e6ab65f78d94a63fc`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S8 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R13-S8-F4: Connection shows Connected · Idle and Configuration read alongside four controls.; R13-S8-F6: Back highlights Overview.. See docs/research/shift-notes.html#ref-R13-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S9 actual operator navigation
Read-only synthetic plotter, small-panel; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R14-S9-F3: Connection reads Connected · Idle and Configuration read; read-only inspection only.; R14-S9-F5: Back highlights Overview.. See docs/research/shift-notes.html#ref-R14-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S4 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R15-S4-F3: Connection is Connected · Idle, with configuration read.. See docs/research/shift-notes.html#ref-R15-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S8 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R15-S8-F3: Connection displays status and four large actions.; R15-S8-F4: Refresh before click.; R15-S8-F5: Not sent after click.; R15-S8-F6: Same negative-control endpoint.. See docs/research/shift-notes.html#ref-R15-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S13 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R15-S13-F4: Connection reports Connected · Idle and Configuration read.; R15-S13-F5: Refresh visible before click.; R15-S13-F6: Not sent after click even though background query traffic occurred.; R15-S13-F7: Same negative-control endpoint.. See docs/research/shift-notes.html#ref-R15-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S17 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R15-S17-F3: Connection Connected · Idle.; R15-S17-F7: Back highlights Overview.. See docs/research/shift-notes.html#ref-R15-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S21 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R15-S21-F3: Connection shows Connected · Idle.; R15-S21-F4: Before Refresh.; R15-S21-F5: Refresh readback verified; label restored.. See docs/research/shift-notes.html#ref-R15-S21, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S26 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620. R15-S26-F4: Connection Connected · Idle with configuration read.; R15-S26-F5: Before Refresh.; R15-S26-F6: Verified readbacks; Refresh label restored.. See docs/research/shift-notes.html#ref-R15-S26, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R27 astra-144-2: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. Connected/Idle and configuration fact larger and shaded; visual hierarchy improved in the available round space, although the stripes might be mistaken for controls. Same facts remain visible in compact strips; mostly cosmetic. Original strong Connected/Idle heading and large Configuration are clearer; reject the reduced hierarchy. No production change or workflow approval. Baseline `6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620`; draft `47bf9b048fd0a2433ec9daa970f2762f6c090982b6abf3955fe74619c86d422a`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-144-2).
