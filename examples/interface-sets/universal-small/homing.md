# Reference axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `universal-small-homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `91b1da0c24d6c2756070797f0daec1908ffc83cbc5a5f843f674b0d2c453951b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Home each axis and see which axes are currently referenced.

- Root kind: `container`.
- Component/node kinds in current source: `container` (73), `button` (63), `text` (63), `machine_request` (49), `home` (42), `back` (7), `navigate` (7), `query` (7), `icon` (5), `stack` (1).
- Current visible labels from authored roots (sample, not a render): `Reference axes`, `Referencing not permitted`, `X reference not reported`, `Reference X`, `Y reference not reported`, `Reference Y`, `Z reference not reported`, `Reference Z`, `Reference not reported`, `Reference A`, `Reference B`, `Reference C`, `Back`, `Refresh`, `Refresh reference status`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Reference] Reference axes
- Machine dashboard > [Move] Manual movement > [Reference] Reference axes
- Machine dashboard > [Move] Manual movement > [X] Jog axis > [Reference X] Reference axes

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (7, not a reachability claim): [coordinate-center.md](coordinate-center.md), [jog-axis.md](jog-axis.md), [leveling.md](leveling.md), [milling-preflight.md](milling-preflight.md), [motion.md](motion.md), [prepare.md](prepare.md), [stock.md](stock.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+624/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+54/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3111/−268).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+38/−546).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1562/−589).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+128/−82).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+45/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1177/−299).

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

Catalogue case 402. Reference axes shows four visible pairs in the simulated 800×480 view, but the status rows occupy far more vertical space than the actual thin Reference buttons. On the 360 circle and 256×144 micro, X/Y/Z reference not is cut off before the distinguishing final word, making unknown and unreferenced hard to distinguish. The bar fits only XYZ before the continuation cue. Refresh is a homing observation query, not a motion action, and the folder-like title symbol is inconsistent with the reference buttons. Proposal 1: tag · accept | n7 / n10 / n13 / n16 / n19 / n22 | Keep the configured axis letter visible and use small read-only tags with Referenced, Unreferenced or Not reported, driven by the original mapped machine.homed keys. Use neutral treatment for missing reports and distinguish state with words. Provide wrapped text fallback when a translation cannot fit. | Prevents incomplete 'reference not' text from confusing absence of evidence with a known unhomed axis. Proposal 2: stack · accept | Reference X / Reference Y / Reference Z / Reference A | Pair each status and action in a stretched row with a consistent gap and measured minimum widths. Share remaining height among visible rows on 800; use available central chord height on 360. Keep action bounds within each row. | Converts wasted spacing into usable touch targets with a clearer status-action match. Proposal 3: slide_to_confirm · revise | Reference X / Reference Y / Reference Z / Reference A / Reference B / Reference C | Treat confirmation as a separately reviewed workflow change. Capture only the exact named mapped axis and controller context on initial selection, show a clear consequence and explicit Cancel/Confirm path usable with all supported inputs. Trial the medium slide only with verified adjustment and independent invalidation. Revalidate the original Idle, timestamp, job, home capability, nonempty mapping and pending checks plus unchanged session/epoch at final dispatch. Preserve the original single-axis home intent. Cancel, interruption, changed mapping and departure must invalidate authorization to confirm. | A deliberate per-axis motion review is sensible, but slide_to_confirm is not a transparent replacement for direct home requests. It needs adjustable physical input, retains arming through disabled states and emits no cancel on timeout. The supplied code does not establish captured session/epoch readiness or a review lifecycle. Proposal 4: alert · accept | n4 / homing_clearance | Use a nonclosable small warning for refused or uncertain referencing and persistent blocking reasons where space permits. Keep homing delivery separate from homed observations and the Refresh query outcome. | Makes non-delivery and unavailable motion clear without implying acknowledgment completed referencing. Proposal 5: label · revise | homing_clearance / Refresh | Use short mutually exclusive missing-status, job-active, non-Idle and unsupported/unreported-capability reasons. Keep n28's query.homing capability and query_kind homing; qualify its checking/no-reply/not-sent feedback against the actual query channel before adding pending inhibition or claiming success. Keep the command and query feedback separate. | Capability availability is not proof of permission denial. The existing homing query's feedback uses status_refresh_delivery, but the actual delivery routing is not established. Proposal 6: scroll_area · accept | Reference C | Place the complete visible axis sequence in one vertical viewport with a continuation cue; keep Refresh and navigation outside it where feasible. | Reveals all configured axes on short panels without pagination or clipped focus. Proposal 7: heading · accept | Reference axes | Use a compact heading with the same reference-axis symbol used by the entry action, preserving the short and rotated title variants where required. | Distinguishes machine referencing from folder navigation and the dashboard Home control. Proposal 8: empty_state · additional | Filtered Reference axis group | When every configured-axis row is absent, show a compact centered reference-specific unavailable state, distinguishing incomplete configuration from confirmed absence. Keep Refresh when supported and preserve fixed exits. | Avoids an unexplained empty command area without inventing an axis or combined home operation. Checks/uncertainties: Simulate all homed, unhomed and unknown states for zero through six configured axes including lathe and renamed targets. Check safe single-ID mapping, no whitespace expansion to unintended axes, and one correct home intent per confirmed activation. | Compare actual button and row hit rectangles, full tag text at micro/round widths, touch scrolling without actuation and physical traversal through offscreen C. Check query denial, pending, accepted without homing evidence, uncertain and reconnect without replay. | Verify Back, Home and Stop remain navigation, each caller restores focus and scroll, and title/reference assets render in both hosts. | No enabled homing capture, service confirmation or physical adjustment support is demonstrated. Historical dropdown_button and multiselect proposals cannot replace independently guarded single-axis actions or authorize combined homing.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/homing.yaml 6 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/homing.yaml 8 15.8 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/homing.yaml 8 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/homing.yaml 8 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/homing.yaml 8 35.5 x 3.8

### Historical comparison or proposal — astra-screen-design.html #homing-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#homing-2-0). Historic evidence; reconcile actual current revision before acting.

Keep each axis and its Home action together: Home Z · 129 × 28 → 135 × 40 px Homing starts with identifying an axis whose reference is unknown, then choosing its matching Home action while retaining Back and Stop. Tighten the shared round layout so the fourth axis can clear the footer, and enlarge the Universal Small buttons within their existing rows. On the narrow portrait bar, use the spare height for full-width status and action pairs, with stronger separation between axes and stacked footer icons to make Refresh readable. Center readings in their half of wide rows to shorten the visual distance to the matching action, and give the primary axes consistent emphasis on ordinary landscape panels. Preserve the short landscape rail and compact 144-pixel layout. The unpictured short and miniature round roots remain unchanged because their available clearance is uncertain. Verify round clipping, six-axis scrolling, enabled and disabled states, lathe-specific configurations and focus reveal after rendering. Review the missing portrait title symbol, the Universal Small folder-like symbol, observation refresh and combined-axis capabilities separately. Request companion destination frames for rail movement and check Universal Large eligibility against the requested above-800 × 600 threshold rather than the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../docs/research/screen-reviews/universal-small/homing.md). Historic evidence; reconcile actual current revision before acting.

# Reference / home Historical round browser first frame at 360×360 with the synthetic profile (JPEG `1ef19532aba8ea0dee01e8612136ffed111f9de68eea63fc9a587a77bb1a32d7`). The full header, travel-clearance warning and the separate Home X, Home Y and Home Z actions fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/homing.md#browser-initial-256144-compact). SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Browser initial 1280×720 desktop The full travel warning and three separately spaced axis labels fit. The key hint clears the Home X label. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `1f52911a7a90380158145c7b48d3509c81e6128332c4472e6ac3253a8b310298`. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### V08 — Reference request indicator (2026-12-26)

Arthur requested a visible in-icon spinner while a home/reference request is pending, across all applicable families and sizes. See [V08 scoped candidate and coverage](../../../docs/research/v08-reference-spinner.md). Shared typed presentation preserves the existing request, guard, warning, caption and delivery meanings; no inference of physical progress. Candidate staged, not applied or visually verified.
