# Work coordinates — screen design history

**Source:** [coordinate-system.yaml](coordinate-system.yaml) · ID `lathe-coordinate-system` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ad6cf5cd6031ca78444cce8cbb047d6417c2ee64dfb9154a62f1367edcc0c5b1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select one work coordinate system (G54 to G59, passed in as a parameter) and review zeroing its origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (98), `text` (68), `container` (64), `navigate` (49), `machine_request` (42), `set_work_offset` (42), `back` (7), `icon` (7), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Work coordinates`, `Active system: Unavailable`, `Select G54`, `Select G55`, `Select G56`, `Select G57`, `Select G58`, `Select G59`, `Set G54 origin…`, `Set G55 origin…`, `Set G56 origin…`, `Set G57 origin…`, `Set G58 origin…`, `Set G59 origin…`, `X position`, `Y position`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G54] Work coordinates
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G55 origin…] Zero work origin > [Positions] Work coordinates
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Inspect work systems] Inspect work systems > [G54] Work coordinates

Outgoing authored navigation targets (sample): `zero-work-origin.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-work-origin.md](zero-work-origin.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1932/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3484/−1878).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+159/−215).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+233/−192).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+63/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+589/−495).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 150. The G54 example has a clear target title but tiny Wait for status and active-system copy at 800×480. Three No reading tiles duplicate a frame-level absence below two oversized actions. On 360 the tiles nearly reach the footer, while 256×144 and 640×172 have little room for additional feedback. The six parameter-specific requests are not a six-option picker: exactly one selection and one corresponding origin link belong on each route. The title's final unconditional G59 fallback is misleading on malformed entry. The active controller frame may also legitimately be G59.1–G59.3. Proposal 1: heading · revise | n4 / n3 title and n7 | Use a centered heading with the existing symbol and bindings.text selecting only explicit G54–G59 values on roomy roots. Keep n7 as a separate centered foreground observation immediately underneath. Retain the compact and rotated primitive titles. On invalid or missing target use Work coordinates and an invalid-target reason; suppress all target-specific actions and position groups. | heading.subtitle expands to a muted caption, not a foreground-readable active-frame value. Setting heading.tone changes the heading text and icon, not the subtitle. The title's fallback must be fixed independently in every root. Proposal 2: alert · accept | n5 | Separate current readiness from request delivery. Use a nonclosable warning/error alert for a confirmed blocker or failed/uncertain outcome on roomy variants; use short wrapping text on micro panels. Keep pending, accepted and already-active status distinct. Do not let an old accepted result suppress a new alarm, active job or unsupported capability. | Makes the next safe action clear even after a previous request; consumes some of the spare landscape band. Proposal 3: stack · accept | n25–n32 position rows | Move the centered observation group directly below the frame comparison. Reflow only configured applicable axes into equal columns, pairing each value with its unit. Show one inactive-frame explanation instead of three No reading cards when actual differs; retain per-axis missing and stale states when active. Grow landscape readings and keep compact actions and exits reachable. | Distinguishes inactive-frame inspection from sensor failure while using the unused wide-panel height. Proposal 4: tag · additional | n8 inactive-frame status | Use one short outlined relationship tag on roomy roots only when a valid active code differs from parameters.system. For an unknown frame use n7 alone, with a stale distinction if reported. On compact roots use one combined wrapping comparison instead of a second badge. | The operator can distinguish inspecting G55 while G54 is active from an absent frame observation. Checks/uncertainties: Cross all six target arguments with active indices 1–9, null, stale, fractional and invalid values. Verify n9–n14 map exactly to 1–6, n16–n21 forward the same system to zero-work-origin.yaml, and no hidden alternative receives focus. | Check X/Z-only, mapped Y, signed extremes and missing units. Compare G55 via Positions with direct and Inspect entry, retaining full frame identity when returning. | Exercise Idle versus Alarm and every excluded job state, capability missing/false, pending, not_sent, uncertain, host denial and acknowledgment without changed telemetry. Verify no automatic retry, new context requires review, and Back, Home and Stop remain distinct. | Only G54 is pictured. Whether session delivery identifies the initiating system, controller and operation is not demonstrated; use generic feedback absent that evidence.

### Historical comparison or proposal — component-adoption-gallery.html #lathe-inactive
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#lathe-inactive). Historic evidence; reconcile actual current revision before acting.

Check the lathe frame before setting zero: Earlier version. The screen source has changed since this capture. The outlined warning separates the inactive frame from the selection controls. Both axis fields still say No reading. The current frame remains G56 and Select G54 stays disabled.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/coordinate-system.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../docs/research/screen-reviews/lathe/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

# Lathe coordinate system ## Browser initial 256×144 The default G54 heading and zero-review link fit. The reported system card continues below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `78db7be0273b23715abd9b8d971aa9c7e9b5e884e6248353bc50d7d29da13801`. Historical round Lathe browser replay JPEG SHA-256 `7e31fb118104d72057026af4b6613a4e0fe5ebeeb347410f704ee2e33f922a55`. The coordinate label, subdued selection, warning and review link fit above Back and Stop. Historical desktop Lathe browser replay JPEG SHA-256 `1b32b33699e46703b1319412d4542840463c1923b1d53ff6092fb5fd23d16ef2`. Coordinate selection, warning, review action and position readouts fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 ad6cf5cd6031ca78444cce8cbb047d6417c2ee64dfb9154a62f1367edcc0c5b1. R19-S2-F5: Actual G54 detail, G55 active and no position; route assertion blocked.. See docs/research/shift-notes.html#ref-R19-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S8 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 ad6cf5cd6031ca78444cce8cbb047d6417c2ee64dfb9154a62f1367edcc0c5b1. R19-S8-F5: Actual lathe G55 detail, X10/Z30.; R19-S8-F6: Confirmed G55 active and select disabled.. See docs/research/shift-notes.html#ref-R19-S8, exact trace and actual capture. No production change or physical qualification.
