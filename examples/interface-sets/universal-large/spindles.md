# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `universal-large-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d67d3a2d8f721906f792ecd6b9ff22891b5c31bf5de8609eb827ea6b81738cfa` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (27), `text` (15), `navigate` (14), `button` (9), `menu_link` (8), `divider` (4), `back` (3), `empty_state` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `$item.label`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `spindle.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+899/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+102/−52).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+70/−10).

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

Catalogue case 357. No spindles available is centered and legible in the 800×480 task pane, the 360 circle and the 640×172 bar. At 256×144 the generic State/File block conceals the task. No populated selector is shown. This screen is a device chooser, not a spindle command; safe navigation depends on the selected inventory record still resolving to the same ID at spindle.yaml. Proposal 1: empty_state · accept | device_list_status | Keep centered medium text at the pictured larger sizes; use small on short fallbacks. Derive emptiness from the final validated visible rows and distinguish ready with no devices, profile mismatch, loading and configuration error. Keep the task title and exits; do not silently substitute a default spindle. | Retains the good empty appearance while avoiding a misleading no-device message when data is malformed or filtered. Proposal 2: panel · revise | spindle_open | Retain spindle_open as a repeated button with its original max 16, label binding and profile guard. Place the repeat directly inside a labeled vertical scroll_area, using a nonshrinking column stack only if grouping is needed. Validate displayable ID/label and that the original slot corresponds to the selected ID; carry that identity through a verified navigation/context contract or block mismatches at the destination. Only bypass a verified sole navigation link at entry when no meaningful state is lost and Back returns to the original caller. Never bypass on a live list update. | A panel is not a reliable list-content wrapper by default: its root has zero basis, grows and clips. Automatic bypass and identity propagation also need caller and destination support; $index alone does not establish stable identity. Proposal 3: scroll_area · accept | Spindles | Keep the populated repeat in one labeled scroll window with stable focus by device identity, and show the empty state instead when appropriate. Keep Back/Home/Stop outside; put the task before optional workspace facts in fallback roots. | Supports all 16 entries without shrinking labels, pagination or negative centered overflow. Proposal 4: label · additional | spindle_open duplicate or missing labels | Where the device contract exposes stable identifiers, add a directly bound short secondary ID on the same row group or use it as the visible button fallback. Keep the button's full accessible identity and preserve the original array index when filtering. | Distinguishes spindles with identical friendly names without adding separate focus stops. Checks/uncertainties: Obtain labeled populated fixtures for zero, one, two, sixteen, malformed and profile-mismatched records. Distinguish a loading/error list from a confirmed empty ready inventory. | Swipe and wheel through the entire list, then traverse by keyboard, encoder, joystick and two buttons to the last entry. Verify one push with the original device index and no set_output request. Return, resize, remove and reorder devices; retain focus only on the same identity. | Check 800×600, 1024×600 and larger family selection before investing in the compact fallbacks; retain fixed Back/Home/Stop and the current workspace rail. | The spindle array's ID-to-slot invariant and populated hit boxes are not supplied. A static listbox or data_table would not preserve dynamic inventory, action arguments and identity; their historical tool/file proposals do not establish suitability.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/spindles.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/spindles.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/spindles.yaml 6 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/spindles.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-33
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-33). Historic evidence; reconcile actual current revision before acting.

Spindles: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/spindles.yaml vector-defense · 800 px 15.96 15.98 +0.019

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/spindles.yaml · vector-defense · 800 × 480 17.69 15.19 +14.2%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/spindles.yaml · vector-defense · 800 14.18 12.73 +10.3% 45

### Historical comparison or proposal — astra-screen-design.html #spindles-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#spindles-10-1). Historic evidence; reconcile actual current revision before acting.

Give spindle selection the stronger touch target: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate decision is which configured spindle to open. Enlarge the shallow device rows on round, narrow, miniature and Universal Small displays while keeping Back and Stop accessible. On the horizontal bar, give the spindle row the same height as one rail action, retaining room for two devices. Keep the existing standard and wide lists top-aligned for predictable scrolling. Center the short machine state in both Universal Large layouts. The unpictured short variants retain space for multiple rows. Verify round-edge clearance, physical key hints, long device names, populated and empty device lists, and rail continuity with companion frames. Review single-device navigation for a safe direct link with one-step Back to the meaningful parent. Check Universal Large eligibility against the requested above-800 × 600 threshold separately from the current 600 × 400 generator minimum. Unpictured sizes and conditional states remain unverified.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Spindles: Job progress stays visible in the workspace while this page is open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
