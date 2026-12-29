# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `universal-small-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7bcd4519d875181859d3cabcc82b778d1197f253fd10c33ad1b89c6e4634a02b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the controller connection state and firmware identification, with links to set up or detect the controller. This is where to go when the panel says disconnected.

- Root kind: `container`.
- Component/node kinds in current source: `button` (63), `container` (54), `text` (45), `navigate` (36), `machine_request` (18), `back` (9), `query` (9), `refresh_status` (9), `icon` (4).
- Current visible labels from authored roots (sample, not a render): `Connection`, `Controller disconnected`, `No controller selected`, `Refresh`, `Refresh status`, `Detect`, `Machine configuration`, `Overview`, `Connection overview`, `Alarms`, `Configuration`, `Check controller firmware`, `XY map or rotary available`, `Back`, `Stop`, `Disconnected`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 8 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "round", "min_height": 241, "max_width": 319, "max_height": 319, "priority": 42}`; `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 42}`; `{"shape": "round", "min_height": 480, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Connection] Connection
- Machine dashboard > [Job] Job > [Job recovery] Job recovery > [Connection] Connection
- Machine dashboard > [Settings] Settings and information > [Health] Machine health > [Connection] Connection

Outgoing authored navigation targets (sample): `discovery.yaml`, `connection-review.yaml`, `alarms.yaml`, `stop.yaml`.

Direct incoming source references (8, not a reachability claim): [alarms.md](alarms.md), [connection-review.md](connection-review.md), [console.md](console.md), [diagnostics.md](diagnostics.md), [health-center.md](health-center.md), [job-recovery.md](job-recovery.md), [live-network.md](live-network.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2887/−247).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+38/−466).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+46/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+854/−387).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; grep -n "STOP_PAGE\|common/stop" -r examples/shared-screens/author.py firmware/tests/tooling/test_shared_screen_authoring.py; git diff -U2 examples/interface-sets/universal-small/network.yaml examples/interface-sets/universal-small/connection.yaml | grep -n "discovery" | head -6; git show HEAD:examples/interface-sets/universal-small/connection.yaml | grep -n "target:" | sort | uniq -c | sort -rn | head; ls examples/interface-sets/*/discovery.yaml; tail -8 docs/research/shift-notes-status.md | cut -c1-900

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 382. The four direct controls already form an effective two-by-two grid on all four previews. At 800×480 Connected · Idle sits well below the heading and the Alarms caption is left-biased beside centered peers. The 360 circle keeps all four actions and the configuration status; 256×144 is dense but complete. On the bar the right exits remain independent. The configuration support-not-reported text is not firmware identity, and a connected link is not proof of a fresh Idle observation. Proposal 1: network_status · revise | n6 and n7 | Use small network_status with literal label Controller and bindings.link set to the reported transport state or unknown where measured space permits. Put timestamp-qualified machine mode separately. Preserve a compact split text treatment on micro if necessary. Remove the connected Pi blank row; do not infer missing controller selection from missing transport evidence. | network_status reads link or machine.connection_state and has no bindable text prop. It also uses medium padding regardless of small lamp size; replacing the compact line on every root could hide a first action. Proposal 2: stack · accept | n9–n12 | Retain the two-by-two direct-action arrangement, using small-gap equal-growth row stacks, centered icon-caption groups and measured common button fit. Put the guarded n14 firmware query after the grid. Preserve compact roots with alternate Refresh IDs. | Aligns Alarms with its peers and improves large and bar target use without hiding routes. Proposal 3: key_value · accept | n13 | Place a directly bound Configuration pair adjacent to Detect, with concise distinct unknown, unsupported, reading, failed and read values. Use stacked mode only when it buys legibility. | Connects profile status to the action that can investigate it, without implying successful firmware identification. Proposal 4: alert · revise | n13 | Use a single nonclosable small warning near the existing Detect button when query support is true and the profile reports error. Keep the existing discovery.yaml push as the only Detect action, and retain neutral unknown/unsupported configuration facts. Label a retry only where the destination actually offers it. | Detect already has a direct button in the grid. Adding the alert action would duplicate the navigation and is not proven to retry configuration. Checks/uncertainties: Check Pi/non-Pi connected states, stale or missing mode and transport transitions under shared recovery. Verify no local reconnect imitation, inferred machine identity or password storage. | Simulate refresh_status from n9 or the compact n8 by resolved root, with pending, denial, no reply and new data. Detect, Overview and Alarms must push discovery.yaml, connection-review.yaml and alarms.yaml respectively. | Check n14 only with non-Pi connected firmware_query capability and exact query_kind firmware_identity. Verify n15 is independently gated by actual XY-map or rotary capabilities and does not imply firmware success. | Measure the conditional query row and longest translated labels, button focus and return, safe chord, bar and 144p overflow. | Firmware result bindings and populated host-specific states are not supplied. Historical avatar/group, password, keyboard and Wi-Fi proposals lack a selection, credential editing or signal-strength task on this page.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/connection.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/connection.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #connection-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#connection-2-0). Historic evidence; reconcile actual current revision before acting.

Give connection status a clear center and narrow screens a vertical action deck: Layout changes · basis, gap, min height, text align Center the live connection state and its supporting message over the three actions, keeping the host-network note visually secondary. On the 172 × 640 portrait bar, replace three cramped tiles with full-width inline actions so Refresh has room for its physical key hint. Give round displays more breathing room between the status and controls without centering the scrolling viewport. Keep the short landscape rail and micro landscape action geometry intact. The large interface retains its separate machine overview. Only the connected idle state is pictured. Verify disconnected, firmware, controller setup and unavailable states, unpictured round and short roots, larger resolutions, focus reveal and rail movement with companion frames. Check whether Refresh obtains a fresh observation. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Missing title symbols on narrow and round roots need a separate source change.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../docs/research/screen-reviews/universal-small/connection.md). Historic evidence; reconcile actual current revision before acting.

# Universal Small connection ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/connection.md). SHA-256 `aae7c1e6b2863eef6900ebddcd712b8a7e880294687b9d037f36ec4605d0e37e`. Alternate states and interactions need separate evidence. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The connected transport state, two-line connection guidance and Refresh status are legible. The down marker indicates more connection details. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `aae7c1e6b2863eef6900ebddcd712b8a7e880294687b9d037f36ec4605d0e37e`. ## Browser initial 1280×720 desktop The synthetic controller reports connected. Both status and configuration controls, the host connection instructions, and the fixed footer are readable. The small-interface typography and single-column layout stay compact at this preset. Refresh, configuration read, Back and Stop were not activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `7f9053c4f4123ae4afad4b53c0f410e11dc1a58134804c829865e25012e8fc37`. ### Historical Universal Small round operation review 360×360 browser viewport, synthetic fixture. Connected, Refresh status, Read machine configuration and both host advisories fit. Exact JPEG SHA-256 `a7d0ee4909f239ce87902377dd449f6563c74f370211c55d0125635af6bd1c9c` for universal-small. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
