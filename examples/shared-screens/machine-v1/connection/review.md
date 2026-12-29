# Connection review — screen design history

**Source:** [review.yaml](review.yaml) · ID `machine-v1-connection-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows whether the controller is connected and links to connection and alarm details.

- Root kind: `container`.
- Component/node kinds in current source: `text` (70), `container` (52), `button` (41), `navigate` (21), `back` (10), `machine_request` (10), `refresh_status` (10), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Connection review`, `Connection overview`, `Controller disconnected`, `No response yet`, `Alarms`, `Refresh`, `Configuration`, `Job state unavailable`, `Work system unavailable`, `Not connected.`, `Back`, `Stop`, `Overview`, `Setup`, `Connection`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "round", "min_height": 241, "max_width": 319, "max_height": 319, "priority": 42}`; `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 42}`; `{"shape": "round", "min_height": 480, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Universal: Machine dashboard > [Prepare] Connection > [Overview] Connection review
- CNC: CNC operating modes > [Settings] Settings and information > [Connection] Connection > [Overview] Connection review

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/alarms.yaml`, `shared/machine-v1/common/stop.yaml`, `connection.yaml`.

Direct incoming source references (2, not a reachability claim): [connection-alt.md](../common/connection-alt.md), [connection.md](../common/connection.md).

Shared body for 9 explicit aliases: [cnc/connection-review.yaml](../../../interface-sets/cnc/connection-review.md), [laser/connection-review.yaml](../../../interface-sets/laser/connection-review.md), [lathe/connection-review.yaml](../../../interface-sets/lathe/connection-review.md), [marlin/connection-review.yaml](../../../interface-sets/marlin/connection-review.md), [plotter/connection-review.yaml](../../../interface-sets/plotter/connection-review.md), [printer/connection-review.yaml](../../../interface-sets/printer/connection-review.md), [prusa/connection-review.yaml](../../../interface-sets/prusa/connection-review.md), [smoothie-glcd/connection-review.yaml](../../../interface-sets/smoothie-glcd/connection-review.md), [universal/connection-review.yaml](../../../interface-sets/universal/connection-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2655/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+55/−196).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+56/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1131/−357).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n11 'Link review' [grow=1 basis=0] ['shared/machine-v1/connection/review.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/connection/review.yaml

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

Catalogue case 49. The four views show Connected · Idle alongside No response yet. That is a useful diagnostic distinction but currently reads as contradictory. At 800×480 the small left-aligned age is detached from the centered headline, while Alarms and Refresh dominate the middle. The circle fits all facts; at 256×144 they barely fit, and at 640×172 there is a useful persistent exit rail. Preserve this deliberately opened controller diagnostic, not a second recovery flow. Proposal 1: network_status · revise | n6 | Use small network_status with label Controller, bindings.link reading machine.connection_state ?? 'unknown', and no address unless an actual endpoint is available. Place mode and response qualification adjacent outside the component. On 144p and bar retain a compact split text equivalent when the expanded widget costs a complete action or essential fact. | Network_status is appropriate for the transport, but its default expansion includes medium padding, a bordered surface and a fixed status row that could displace content on short roots. Connected must not make a mode with no current report look verified. Proposal 2: key_value · revise | connection-last-response | Use independently bound key_value facts on measured roots and compact wrapping text for longer configuration or job states. Check timestamp presence, compatible time origin and nonnegative elapsed time before formatting; use No response yet or Age unknown as appropriate. Retain the 1500 ms boundary and use supported on-screen time updates only, independently of polling. Preserve all work-offset index and query-support distinctions. | The current age expression can label a future timestamp now and there is no demonstrated repaint subscription. Key_value's nonshrinking head and 80-character value limit do not ensure all configuration states fit. Proposal 3: stack · accept | n9 | Place transport and age together above an equal-growth Alarms/Refresh action row. Keep configuration, job and frame close below, removing any empty n14 row on a connected Pi. Preserve conditional Setup and the original shell. | Reduces the visual disconnect between mode and response age without losing the direct alarm route. Checks/uncertainties: Exercise connected without status, fresh and old reports, missing/unknown link and machine states and valid diagnostic transport transitions. System recovery must block normal interaction on connection loss. | Check 0/1499/1500 ms, future timestamps, long durations and actual age redraw without issuing refresh requests. | Check configuration capability missing/false/true, loading/error/ready, job states and integral G54–G59.3 mapping. | Verify manual refresh_status delivery labels, Alarms push, conditional Setup push to local connection.yaml, title fit and shell return across nine callers. Remove the blank connected Pi n14 layout reservation. | The timestamp clock domain, freshness policy, trigger for periodic repaint and exact Setup visibility by root are not shown.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection-review.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Connected · Idle, No response yet, and unavailable work system appear together; easy to confuse connected with data freshness. recommendation: Separate transport status from most recent valid response and keep unknown values explicit.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection-review.yaml: 3.49-inch bar, landscape cnc/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection-review.yaml: 3.49-inch bar, landscape laser/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection-review.yaml: 3.49-inch bar, landscape lathe/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection-review.yaml: 3.49-inch bar, landscape marlin/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection-review.yaml: 3.49-inch bar, landscape plotter/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection-review.yaml: 3.49-inch bar, landscape printer/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection-review.yaml: 3.49-inch bar, landscape prusa/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection-review.yaml: 3.49-inch bar, landscape smoothie-glcd/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection-review.yaml: 3.49-inch bar, landscape universal/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection-review.yaml: 2.41-inch cnc/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection-review.yaml: 2.41-inch laser/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection-review.yaml: 2.41-inch lathe/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection-review.yaml: 2.41-inch marlin/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection-review.yaml: 2.41-inch plotter/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection-review.yaml: 2.41-inch printer/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection-review.yaml: 2.41-inch prusa/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection-review.yaml: 2.41-inch smoothie-glcd/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection-review.yaml: 2.41-inch universal/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection-review.yaml: 1.85-inch round cnc/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection-review.yaml: 1.85-inch round laser/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection-review.yaml: 1.85-inch round lathe/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection-review.yaml: 1.85-inch round marlin/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection-review.yaml: 1.85-inch round plotter/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection-review.yaml: 1.85-inch round printer/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection-review.yaml: 1.85-inch round prusa/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection-review.yaml: 1.85-inch round smoothie-glcd/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection-review.yaml: 1.85-inch round universal/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection-review.yaml: 3.49-inch bar, portrait cnc/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection-review.yaml: 3.49-inch bar, portrait laser/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection-review.yaml: 3.49-inch bar, portrait lathe/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection-review.yaml: 3.49-inch bar, portrait marlin/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection-review.yaml: 3.49-inch bar, portrait plotter/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection-review.yaml: 3.49-inch bar, portrait printer/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection-review.yaml: 3.49-inch bar, portrait prusa/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection-review.yaml: 3.49-inch bar, portrait smoothie-glcd/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection-review.yaml: 3.49-inch bar, portrait universal/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #connection-review-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#connection-review-0-2). Historic evidence; reconcile actual current revision before acting.

Make connection status the focal point: Refresh · 51 × 60 → 166 × 70 px Center the live connection state and its supporting message around the action group. Give Connection extra width where its label competes with the physical key hint, especially on the large interface where the final letter currently wraps. On the narrow portrait display, use three full-width actions to prevent truncation and make better use of vertical space. Increase useful action height on the shortest landscape displays while retaining inline icons and the existing exit rail. Keep the compact round layouts’ separate secondary actions. The large interface’s unpictured fallback remains uncertain because its fixed sidebar can leave very little working width. Verify the requested Universal Large threshold above 800 × 600 against the current 600 × 400 generator minimum, including compact assignments. Check disconnected and active-alarm fixtures, refresh behavior, and companion destinations for rail consistency. Missing title symbols on portrait and round variants require changes outside the permitted fields. Unpictured roots and larger resolutions remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #connection-review-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#connection-review-0-3). Historic evidence; reconcile actual current revision before acting.

Make connection status the focal point: Connection · 81 × 30 → 103 × 44 px Center the live connection state and its supporting message around the action group. Give Connection extra width where its label competes with the physical key hint, especially on the large interface where the final letter currently wraps. On the narrow portrait display, use three full-width actions to prevent truncation and make better use of vertical space. Increase useful action height on the shortest landscape displays while retaining inline icons and the existing exit rail. Keep the compact round layouts’ separate secondary actions. The large interface’s unpictured fallback remains uncertain because its fixed sidebar can leave very little working width. Verify the requested Universal Large threshold above 800 × 600 against the current 600 × 400 generator minimum, including compact assignments. Check disconnected and active-alarm fixtures, refresh behavior, and companion destinations for rail consistency. Missing title symbols on portrait and round variants require changes outside the permitted fields. Unpictured roots and larger resolutions remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #connection-review-0-9
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#connection-review-0-9). Historic evidence; reconcile actual current revision before acting.

Make connection status the focal point: Refresh · 170 × 44 → 170 × 68 px Center the live connection state and its supporting message around the action group. Give Connection extra width where its label competes with the physical key hint, especially on the large interface where the final letter currently wraps. On the narrow portrait display, use three full-width actions to prevent truncation and make better use of vertical space. Increase useful action height on the shortest landscape displays while retaining inline icons and the existing exit rail. Keep the compact round layouts’ separate secondary actions. The large interface’s unpictured fallback remains uncertain because its fixed sidebar can leave very little working width. Verify the requested Universal Large threshold above 800 × 600 against the current 600 × 400 generator minimum, including compact assignments. Check disconnected and active-alarm fixtures, refresh behavior, and companion destinations for rail consistency. Missing title symbols on portrait and round variants require changes outside the permitted fields. Unpictured roots and larger resolutions remain visually unverified.

### Historical comparison or proposal — screen-layout-trials.html #saved23
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved23). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection-review.yaml: Connection review: The state and controls occupied one corner. Center the group and emphasize the live state. The repeated connection text remains.

### Historical comparison or proposal — screen-layout-trials.html #saved23
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved23). Historic evidence; reconcile actual current revision before acting.

Connection review: The state and controls occupied one corner. Center the group and emphasize the live state. The repeated connection text remains.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-95c5241ed3903a3ce81e3b96
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-95c5241ed3903a3ce81e3b96). Historic evidence; reconcile actual current revision before acting.

cnc/connection-review.yaml: shared/machine-v1/connection/review.yaml · synthetic-connected-idle-v1 Observed: Connected · Idle, No response yet, and unavailable work system appear together; easy to confuse connected with data freshness. Recommendation: Separate transport status from most recent valid response and keep unknown values explicit.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-95c5241ed3903a3ce81e3b96
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-95c5241ed3903a3ce81e3b96). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection-review.yaml: cnc/connection-review.yaml: shared/machine-v1/connection/review.yaml · synthetic-connected-idle-v1 Observed: Connected · Idle, No response yet, and unavailable work system appear together; easy to confuse connected with data freshness. Recommendation: Separate transport status from most recent valid response and keep unknown values explicit.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/cnc/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/connection-review.yaml: # CNC Connection Review Reviewed the default-theme browser start frame at 256×144, 360×360 round and 1280×720 from the synthetic controller fixture. The compact contact sheet scales the 384×216 harness JPEG to target dimensions. Round and landscape were checked in scaled previews. See the [capture matrix](browser-capture-matrix.md) for the scene hash and reproduction. The overflow marker obscures part of the clipped Open relevant controls link. Round truncates the header but repeats it in the body. The review link is legible on round and landscape. Alternate theme, scrolled, focused and native states remain open where applicable. See the [shared cause ledger](../shared-causes.md) for the overflow marker. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/laser/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/connection-review.yaml: # Laser connection review ## Browser initial 256×144 The warning and first inspection step fit. The scroll indicator signals more content. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `46907e042654d7a678e2de143f78d6eb800567a03740b27601e2c521c87396da`. ## Browser initial 360×360 round Both review cards and the related controls link fit. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `a3e5b0fffc430e96dfb83e0a8ed2ccd81d3f4dc19bc10232e80cef120e76d9ee`. Historical 720p browser replay JPEG SHA-256 `d21f647d462bb9b5504d60e4691754ec88b3806c3eb5c3e753663c709b1ef90c` for laser. The initial viewport is byte-identical to the frame documented in the [marlin connection-review review](../marlin/connection-review.md). Interaction is tracked separately. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/lathe/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/connection-review.yaml: # Lathe connection review ## Browser initial 256×144 The warning and first inspection step fit. The scroll indicator signals more content. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `8683d5bf5433ea287f7cb410147d43c3285fa5352c739b01041439189d535c7b`. ## Browser initial 360×360 round Both review cards and the related controls link fit. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `1c0cf681a26f89b3d3034bf4c6d829529756d6d3024a014566a156a1942aa9ea`. Historical desktop Lathe browser replay JPEG SHA-256 `2226e55773d8552a301eaef8d55d6a6a52c564d3c35b73f0259c877f4ab37b60`. The historical title repeats. Both connection guidance cards fit. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/marlin/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/connection-review.yaml: # Marlin connection review ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/connection-review.md). SHA-256 `a3e5b0fffc430e96dfb83e0a8ed2ccd81d3f4dc19bc10232e80cef120e76d9ee`. Alternate states and interactions need separate evidence. ## Historical compact browser review Headless 256×144 Material Dark preview with a synthetic connected controller. The machine-readiness advisory and host connection instructions fit. The footer stays visible. Disconnected and connection-error states remain open. No machine action was used. Capture SHA-256 `9cc0303a0a7e03918a4c11420715ed34ee03213d2578ecabdf4224c948b6dcac`. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/connection-review.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `d21f647d462bb9b5504d60e4691754ec88b3806c3eb5c3e753663c709b1ef90c`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/plotter/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/connection-review.yaml: # Plotter connection review ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/connection-review.md). SHA-256 `8683d5bf5433ea287f7cb410147d43c3285fa5352c739b01041439189d535c7b`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/connection-review.md). SHA-256 `a3e5b0fffc430e96dfb83e0a8ed2ccd81d3f4dc19bc10232e80cef120e76d9ee`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/connection-review.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `d21f647d462bb9b5504d60e4691754ec88b3806c3eb5c3e753663c709b1ef90c`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/printer/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/connection-review.yaml: # Printer connection review ## Browser initial 256×144 Intro and first inspection card fit. Later content requires scrolling. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c5dc7e1466fa1dde96282fca25100d0d15d9888fd431a14b97f7cba654696cae`. ## Browser initial 1280×720 desktop Both inspection sections and the related-controls link fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `c9824d65ac651fdf434815213ff158d119d25d54867416804f058ef3617adcdb`. ## Browser initial 360×360 round The complete title, both inspection sections and the related-controls link fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `1b1ab1080d0492dd79dc280941ff9b67a9c3c7f2f33cc9141897106e90e6392f`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/prusa/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/connection-review.yaml: # Prusa connection review ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/connection-review.md). SHA-256 `a3e5b0fffc430e96dfb83e0a8ed2ccd81d3f4dc19bc10232e80cef120e76d9ee`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/connection-review.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `d21f647d462bb9b5504d60e4691754ec88b3806c3eb5c3e753663c709b1ef90c`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `405b9d0d6d8d1845a1146fe198660cf53bb7d24c2d5b53c2a30d0c825a04677a` for prusa. The historical body repeats the title. The readiness caution and the connection, refresh and alarm guidance fit. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/smoothie-glcd/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/connection-review.yaml: # Smoothie Glcd connection review ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/connection-review.md). SHA-256 `a3e5b0fffc430e96dfb83e0a8ed2ccd81d3f4dc19bc10232e80cef120e76d9ee`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The title appears twice, with complete readiness and next-step guidance. See the [shared guide heading repair](../shared/guide-heading-duplication.md). No control was activated. JPEG SHA-256 `d21f647d462bb9b5504d60e4691754ec88b3806c3eb5c3e753663c709b1ef90c`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `43db60d1d0afb9b607ded95ef4c6adb1abda9dcfa3af839125f33018c0e2ab57` for smoothie-glcd. The historical body repeats the title. The readiness caution and the connection, refresh and alarm guidance fit. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../../docs/research/screen-reviews/universal/connection-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/connection-review.yaml: # Universal connection review ## Browser initial 256×144 Intro and first inspection card fit. Later content requires scrolling. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `3d0a499e7eb99ec5f4068d4b71ffa843aebb07a63dad7d80940cd3d709de5d0d`. ## Browser initial 1280×720 desktop Both inspection sections and the related-controls link fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `c9824d65ac651fdf434815213ff158d119d25d54867416804f058ef3617adcdb`. ## Browser initial 360×360 round The complete title, both inspection sections and the related-controls link fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `25f4050ab0c028647d1602ad9834a407d067b43983dfbbcacb871c9c94d8b254`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S8 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213. R13-S8-F5: Overview shows recent response, config read and explicitly unavailable job/work-system state.. See docs/research/shift-notes.html#ref-R13-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S9 actual operator navigation
Read-only synthetic plotter, small-panel; staged YAML SHA-256 720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213. R14-S9-F4: Overview displays recent response, configuration read, and missing job/work system explicitly.. See docs/research/shift-notes.html#ref-R14-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S4 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213. R15-S4-F4: Connection overview displays recent response and absent job/work system.; R15-S4-F5: Refresh visible before click.; R15-S4-F6: Not sent visible after click.; R15-S4-F7: Same negative-control endpoint.. See docs/research/shift-notes.html#ref-R15-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S17 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213. R15-S17-F4: Overview displays recent response and missing job/work system.; R15-S17-F5: Refresh before click.; R15-S17-F6: Refresh after verified readback, same displayed state.. See docs/research/shift-notes.html#ref-R15-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R27 astra-48-2: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. Three facts now appear on clearly separated larger rows; all three fit above Back/Home. Good round candidate. Subtle strip separators distinguish the same facts without changing their wording; all three stay visible. The original larger fact labels are easier to read. Reject this size reduction; shaded stripes resemble disabled controls. No production change or workflow approval. Baseline `720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213`; draft `94a02367662fcacc8e8b0b88a5cf412b67618f4bd249f14d725247da8629c8e1`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-48-2).

### 2026-12-25 · R24 R24-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213. R24-S4-F4: Connection overview reports Connected · Idle, configuration read, job state unavailable, G54.; R24-S4-F5: Same overview verified; tiny last-response text, substantial empty space.. See docs/research/shift-notes.html#ref-R24-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S7 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213. R24-S7-F4: Overview Connected · Run, Configuration read, Job · Running, G54.; R24-S7-F5: Same values verified; last response caption tiny.. See docs/research/shift-notes.html#ref-R24-S7, exact trace and actual capture. No production change or physical qualification.
