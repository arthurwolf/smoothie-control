# Zero work origin — screen design history

**Source:** [zero-work-origin.yaml](zero-work-origin.yaml) · ID `lathe-zero-work-origin` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `11cbc486636bdb03b35725d4a92f9520244cfbc282bd270f773407ad147ef821` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes of a chosen work coordinate system (parameter) at the current position.

- Root kind: `container`.
- Component/node kinds in current source: `button` (126), `machine_request` (108), `set_work_offset` (108), `container` (30), `text` (26), `navigate` (12), `back` (6), `icon` (6), `key_value` (2).
- Current visible labels from authored roots (sample, not a render): `Zero work origin`, `Sets the chosen G54 axes to zero here.`, `Active system`, `Zero G54 X and Y`, `Zero G55 X and Y`, `Zero G56 X and Y`, `Zero G57 X and Y`, `Zero G58 X and Y`, `Zero G59 X and Y`, `Zero G54 Z`, `Zero G55 Z`, `Zero G56 Z`, `Zero G57 Z`, `Zero G58 Z`, `Zero G59 Z`, `Zero G54 X and Z`.
- Addressable binding references (sample): `session.work_coordinate_delivery == "uncertain" ? "Not confirmed" : "Check coordinate readings."`.
- Current variant roots: 5 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G55 origin…] Zero work origin
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G54] Work coordinates > [Set G54 origin…] Zero work origin

Outgoing authored navigation targets (sample): `coordinate-system.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-system.md](coordinate-system.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2316/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4026/−2280).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+159/−177).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+20/−12).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+52/−50).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+876/−663).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 178. The G54 example at 800×480 places Active system and No reading at opposite ends of a nearly full-width strip. The consequence is much smaller than its importance warrants; the three gray zero actions and Positions compete vertically. The 360 layout fits all four. At 256×144 only XY is initially visible and at 640×172 the tall actual-frame tile similarly displaces the lathe-relevant XZ option. Eighteen authored action alternatives do not mean eighteen rendered choices. The fallback target text incorrectly labels any unrecognized system G59. This parameterized route differs from the dedicated G54 confirmation by retaining Positions. Proposal 1: key_value · accept | n9/n10 Active system | Keep a foreground, compact inline Active system pair with the existing checked 1–9 mapping and explicit No reading or Stale. Put it beside the fixed target consequence in a bounded group at 800 and 640; use a single inline row on micro if measured fit allows. Preserve target code in the header and each command, even when active differs. | Reduces the distance between label and value on 800 and recovers short-panel space without confusing the system being edited with the active one. Proposal 2: alert · accept | n5 | Use nonclosable local alert feedback for current blocking reasons independent of prior delivery: absent status, alarm, excluded job, unsupported offset capability, stale or non-Idle machine, missing mappings, and Z-only requiring the named active system. Keep host authorization distinct from controller capability and avoid declaring an unsupported operation solely because a report is absent. | Explains every disabled branch, including the otherwise silent system mismatch, without masking a later alarm. Proposal 3: label · revise | n7, zero_delivery_guidance | Keep the consequence as wrapping primitive body text with normal foreground. Consolidate n5 delivery and zero_delivery_guidance into one nonduplicated status area separate from readiness. Use exact supported pending, not_sent, acknowledged and uncertain outcomes. Name the requested system and axes only with verified operation/session/epoch correlation; otherwise use generic work-coordinate feedback. Keep Positions as an explicit inspection push, never an automatic frame change. | label has a growing text child without an authored wrap property. Shared session delivery can refer to an earlier selection or zero in a different frame, and a Positions visit cannot confirm an inactive system's coordinates. Proposal 4: stack · accept | n11–n28, n29 Positions | Group the applicable XY/Z/XZ commands in stretched equal-growth rows on 800/640, using only visible peers to calculate size. Keep full system and axis captions, visible disabled boundaries and a distinct smaller Positions link. Retain single-column placement on circle and micro where necessary. Preserve each fixed index 1–6, mapped array and profile/scope condition; n29 still pushes coordinate-system.yaml with the same system. | Avoids 18 hidden definitions consuming layout space and exposes the lathe-relevant XZ and verification actions sooner without modifying request scope. Proposal 5: scroll_area · accept | Zero work origin command body | Use a single vertical viewport for genuine overflow with a clear cue, safe circle margins, fixed exits and complete focused-row reveal, retaining the target context above it where practical. Do not compress the micro targets into one line each merely to fit. | Preserves deliberate input and access to Positions under longer feedback messages. Proposal 6: empty_state · accept | n4, n11–n28 | Explicitly validate target G54–G59 and scope all/z before resolving the heading, consequence and actions. Replace the final catch-all G59 wording for malformed parameters with a named Zero work origin unavailable body; suppress invalid target navigation. For valid targets with no eligible set show No eligible axes in the command region only and retain Positions. | Prevents a wrong-system label and distinguishes a malformed route from temporarily blocked controls or a missing axis. Checks/uncertainties: Cross every G54–G59 target with all/z and active indices 1–9, including stale, invalid and fractional values. Explicitly validate both parameters; malformed scope must not fall into all-scope behavior. | For all 12 routes validate the corresponding fixed indices 1–6 for each authorized XY/Z/XZ action, lowercase fallback only for an absent map, and mapped identifiers producing exactly the intended axis arrays. Z-only requires the matching known active frame. | Check zero/one/several eligible choices, pure lathe and hybrid Y, absent status, Alarm, all excluded jobs, unsupported versus unknown capability, host denial and pending suppression. No automatic replay after context change. | Measure header/consequence/action fit and disabled borders at four sizes. Exercise swipe, wheel, encoder, arrows, joystick and buttons through XZ and Positions, returning to the same system/scope and focus. Compare the separate G54 route without silently merging histories. | Only G54/all is rendered. The candidate wide-row fit, true job/session correlation and behavior for malformed parameters are not demonstrated.

### Historical comparison or proposal — component-adoption-gallery.html #lathe-origin
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#lathe-origin). Historic evidence; reconcile actual current revision before acting.

Check the lathe origin before opening Positions: The active frame fits on one line. Positions now fits below all three axis choices on the round panel. The three zero actions remain disabled. At 320 pixels the operator still needs to scroll.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/zero-work-origin.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/zero-work-origin.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/zero-work-origin.yaml 5 33.1 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/zero-work-origin.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/zero-work-origin.yaml 2 52.9 x 5.4

### Historical comparison or proposal — screen-layout-trials.html #trial5
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#trial5). Historic evidence; reconcile actual current revision before acting.

Zero work origin: My assessment Reasonable keep, inaccurate explanation. The centered G54 and larger labels are visible changes. Neither brings the active value into the shorter view. Kilo All four versions show the same visible layout with no improvement to the axis-zeroing task or readability, so the tie warrants keeping the original.

### Existing Markdown review (recorded at earlier revision) — zero-work-origin.md
Source: [zero-work-origin.md](../../../docs/research/screen-reviews/lathe/zero-work-origin.md). Historic evidence; reconcile actual current revision before acting.

# Zero work origin Source is `examples/interface-sets/lathe/zero-work-origin.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `c409eba4fbeddcb8450c619ab5149aef29f168833dc71e2ea20267bb161f5e84`). The scope explanation and disabled G59 Z and X/Z actions fit. The reported active system value requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `533702a406f5ced6a4aee5bbe45fcb79e84213cd0a8512daf71b8e875e9d6c56`. The G59 warning and two subdued actions fit. The reported system card starts at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `9a3934d2d8a1150961ee67c1301c7ef439de4748619bfb4badce140faed86087`. The named-axis warning, subdued actions and reported system fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
