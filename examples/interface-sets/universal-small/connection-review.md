# Connection review — screen design history

**Source:** [connection-review.yaml](connection-review.yaml) · ID `universal-small-connection-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9ac5469589d10d8c087f1167d8ca3a156cecaa656b9e6350895d3a5f035d1e03` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows whether the controller is connected and links to connection and alarm details.

- Root kind: `container`.
- Component/node kinds in current source: `text` (63), `container` (47), `button` (37), `navigate` (19), `back` (9), `machine_request` (9), `refresh_status` (9), `icon` (4).
- Current visible labels from authored roots (sample, not a render): `Connection review`, `Connection overview`, `Controller disconnected`, `No response yet`, `Alarms`, `Refresh`, `Configuration`, `Job state unavailable`, `Work system unavailable`, `Not connected.`, `Back`, `Stop`, `Overview`, `Setup`, `Connection`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 8 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "round", "min_height": 241, "max_width": 319, "max_height": 319, "priority": 42}`; `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 42}`; `{"shape": "round", "min_height": 480, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Connection] Connection > [Overview] Connection review

Outgoing authored navigation targets (sample): `alarms.yaml`, `stop.yaml`, `connection.yaml`.

Direct incoming source references (1, not a reachability claim): [connection.md](connection.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+642/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2256/−243).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+38/−426).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+53/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1012/−316).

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

Catalogue case 381. Connection overview renders Connected · Idle beside No response yet, a potentially misleading combination. At 800×480 the status group is isolated by large blank bands and tiny configuration, job and frame facts; 360 uses the nonspecific title Overview. The 256×144 and 640×172 layouts fit the current text and actions tightly. This is deliberately opened transport diagnostics, so link status is appropriate here without adding a second system recovery flow. Proposal 1: network_status · revise | n6 | Use label Controller and bindings.link from machine.connection_state with an explicit unknown fallback, no address unless verified. Present measured machine mode separately, requiring valid status evidence; replace n14's connected Pi blank row with no row. Keep a compact bound primitive line where the indicator cannot fit. | network_status has a bindable link, not a text property. Its small size still includes a lamp, label, status row and medium padding, which can crowd micro layouts. Proposal 2: key_value · revise | connection-last-response, n11–n13 | Use concise value-only bindings for Response, Configuration, Job and Work system, retaining all original distinctions and integral 1–9 mapping. Handle missing or future timestamps explicitly before calculating age, zero-pad subordinate time fields, and avoid promising continuously ticking age without verified updates. Use two measured columns on wide roots, short inline pairs or wrapped text on compact roots. | Reusing complete sentences inside key_value duplicates terms; its value is limited to 80 characters and inline uses space_between. A live age also needs a compatible clock and redraw source. Proposal 3: stack · accept | n9 and n10 | Center the connected-state evidence as a compact group above equal-growth Alarms and Refresh targets; align supporting facts below. Use Connection overview or Connection on the circle. Preserve conditional Setup and the fixed exit rail. | Reduces scanning distance and gives the round destination a specific name. Proposal 4: alert · accept | n10 and n11 | On confirmed not_sent, uncertain or configuration error, expose a short nonclosable local reason; keep Refresh identifiable as the existing manual status request. Do not label status refresh a configuration retry unless a matching request exists. | Distinguishes a failed operation from an unsupported configuration feature. Checks/uncertainties: Test connected without a timestamp, fresh Idle/Run/Hold/Alarm, missing link, connecting, closing, error, lost and recovered connection. Ensure authoritative recovery blocks underlying interaction. | Compare configuration query support unknown/false/true with loading, error and ready, job transitions and malformed offsets. Do not imply refresh_status performs a machine_config read. | Verify Alarms pushes alarms.yaml, conditional Setup retains its existing route and Back stack, and one deliberate Refresh sends only refresh_status. Check pending inhibition and no reply/not sent without inferred freshness. | Check physical focus, keyboard and touch return, safe chord and maximum translated labels at the four sizes. | No time-base guarantee, timestamp redraw cadence, actual Pi branch or configuration-retry service is supplied. Wi-Fi strength, avatars and credential input from historical connection proposals do not represent the controller link being reviewed.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/connection-review.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/connection-review.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../docs/research/screen-reviews/universal-small/connection-review.md). Historic evidence; reconcile actual current revision before acting.

# Connection review ## Historical compact browser review Headless 256×144 Material Dark preview with a synthetic connected controller. The machine-readiness advisory and host connection instructions fit. The footer stays visible. Disconnected and connection-error states remain open. No machine action was used. Capture SHA-256 `96c461b33e5775332f208cbcf1090412ade901b61bcf7e6b59c6650e2d3d6023`. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview. The title repeats above the readiness advisory. The inspection row and Open relevant controls fit above the fixed footer. See the [shared guide heading repair](../shared/guide-heading-duplication.md). No control was activated. JPEG SHA-256 `987acd688403c554eb5a3918833500c9011e535084c7ad964658118b71dd1cf4`. ### Historical Universal Small round operation review 360×360 browser viewport, synthetic fixture. The historical title repeats. The readiness caveat, inspection step and navigation fit. Exact JPEG SHA-256 `79f6d8894cb2e4cd3ac6f3f771ce0aeee30b49c7c43f893e9d830a662918ce0b` for universal-small. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
