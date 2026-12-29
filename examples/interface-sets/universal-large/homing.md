# Reference axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `universal-large-homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2f1533039cb8b310065c966daa6548eb7a3afacc471ac446a6975d9945c9b482` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Home each axis and see which axes are currently referenced.

- Root kind: `container`.
- Component/node kinds in current source: `container` (26), `text` (24), `button` (18), `machine_request` (14), `home` (12), `navigate` (6), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `query` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Reference axes`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Referencing not permitted`, `X reference not reported`, `Reference X`, `Y reference not reported`, `Reference Y`, `Z reference not reported`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Reference] Reference axes
- Universal workspace > [Tasks] Milling preparation > [Reference] Reference axes
- Universal workspace > [Motion] Manual movement > [Jog X] Jog axis > [Reference X] Reference axes

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (6, not a reachability claim): [coordinate-center.md](coordinate-center.md), [leveling.md](leveling.md), [milling-preflight.md](milling-preflight.md), [motion.md](motion.md), [prepare.md](prepare.md), [stock.md](stock.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1079/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+72/−20).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3745/−533).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+65/−2732).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+518/−681).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+118/−33).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+150/−61).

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

Catalogue case 313. At 800×480 each reported axis state aligns with its disabled Reference action, but No status yet contradicts an apparently sufficient Idle rail unless the timestamp requirement is understood. Refresh is extremely subdued above the exits. At 360 only X and Y pairs fit; at 640×172 no axis pair is initially visible, and 256×144 is almost entirely Refresh and shell controls. The present home actions send one mapped axis directly and the independent Refresh submits a homing query. Reference status is not inferred from request delivery. Proposal 1: alert · revise | homing_clearance / n5 | Use a nonclosable warning for the actual timestamp/capability/job/machine-state blocker, with separate pending, accepted, not-sent and uncertain feedback. Include an axis only from verified captured request context. Keep homed lookup results independent and retain explicit unknown status. | A positive timestamp is not a freshness guarantee, and session.homing_delivery alone does not expose an axis or a host denial. Proposal 2: stack · accept | n24 / n25 through n39 / n40 | Pair each configured axis observation and control in a stretch-aligned row with equal usable cells and consistent gap. Share spare height only among visible rows. Keep absent axes out after checking configuration, preserve supported legacy mapping, and give disabled controls and Refresh a visible border. | Maintains strong spatial correspondence and removes misleading space from hidden rotary axes. Proposal 3: tag · revise | n24 / n27 / n30 / n33 / n36 / n39 | Trial short literal-axis plus bound status tags only where complete text, contrast and the axis association fit. Use separate wrapping body text elsewhere. Map known_homed, known_unhomed and all other values to distinct words and never infer homing from a dark lamp. | A small tag uses micro text in a 20 px nonshrinking row and may be harder to read than the current two-line observations. Proposal 4: slide_to_confirm · revise | n25 / n28 / n31 / n34 / n37 / n40 | Retain the established guarded per-axis controls pending a validated confirmation design. If additional confirmation is required, use an explicit axis-specific review with captured mapped ID and session/epoch, a safe Cancel and a separately guarded confirmation reachable on every input. Never combine axes or send at arm time. | Six inline sliders add substantial interaction and timer state. Disabled sliders retain arming, the template has no navigation/invalidation event, and two-button adjustment is not guaranteed. Proposal 5: scroll_area · revise | Reference axes | Use a labeled vertical scroll_area for nonshrinking visible pairs. Retain the independent query.homing capability gate and add a pending check only for a verified status_refresh_delivery association. On retained short layouts put Refresh beside the compact title or in an existing action region. | An additional pending gate must cover the correct query delivery, not homing motion. Checks/uncertainties: Exercise remapped X/Y/Z/A/B/C, pure X/Z, absent mappings, legacy fallback and invalid space-containing IDs; inspect exactly one intended axis in each home intent. | Check Idle, missing timestamp, every active-job exclusion, acknowledgment without reference, denied/uncertain and interrupted requests. Refresh must issue only query/homing. | Test both directions of physical traversal, scroll and touch separation, offscreen axes, Back from Jog X and larger-family eligibility. | Actual parent filtering, freshness guarantees, confirmation ownership and query feedback association are not shown. The idle fixture does not establish safe homing.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/homing.yaml 8 27.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/homing.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/homing.yaml 8 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/homing.yaml 12 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/homing.yaml 12 35.0 x 5.4

### Historical comparison or proposal — astra-screen-design.html #homing-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#homing-3-0). Historic evidence; reconcile actual current revision before acting.

Keep each axis and its Home action together: Now fully in view — Settings, Settings · Fixed workspace rail Homing starts with identifying an axis whose reference is unknown, then choosing its matching Home action while retaining Back and Stop. Tighten the shared round layout so the fourth axis can clear the footer, and enlarge the Universal Small buttons within their existing rows. On the narrow portrait bar, use the spare height for full-width status and action pairs, with stronger separation between axes and stacked footer icons to make Refresh readable. Center readings in their half of wide rows to shorten the visual distance to the matching action, and give the primary axes consistent emphasis on ordinary landscape panels. Preserve the short landscape rail and compact 144-pixel layout. The unpictured short and miniature round roots remain unchanged because their available clearance is uncertain. Verify round clipping, six-axis scrolling, enabled and disabled states, lathe-specific configurations and focus reveal after rendering. Review the missing portrait title symbol, the Universal Small folder-like symbol, observation refresh and combined-axis capabilities separately. Request companion destination frames for rail movement and check Universal Large eligibility against the requested above-800 × 600 threshold rather than the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved50
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved50). Historic evidence; reconcile actual current revision before acting.

Reference axes: Percentage heights extended each Home target beyond its row. Bound each action to the row minimum and make the paired state more legible.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../docs/research/screen-reviews/universal-large/homing.md). Historic evidence; reconcile actual current revision before acting.

# Reference / home Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0981750b4f7fd898305caf23f116c14e7fda1fc23741c6eecbae241ed413bf64`). The header ends at “Reference /…”. The travel-clearance warning and Home X fit. Home Y is partly visible and the next axis is below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/homing.md#browser-initial-256144-compact). SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Browser initial 1280×720 desktop All of the travel warning and the three separate axis requests fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `4582442dea691001bb70c1f3919640c713c8d0cd1545f358404c4916fdc1d66c`. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### V08 — Reference request indicator (2026-12-26)

Arthur requested a visible in-icon spinner while a home/reference request is pending, across all applicable families and sizes. See [V08 scoped candidate and coverage](../../../docs/research/v08-reference-spinner.md). Shared typed presentation preserves the existing request, guard, warning, caption and delivery meanings; no inference of physical progress. Candidate staged, not applied or visually verified.
