# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `universal-small-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bdc1c90dab6f655473bcaeebb5c11de35cb55b39097517894f2b756d9da85da7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (56), `container` (54), `button` (24), `navigate` (12), `back` (6), `icon` (6), `machine_request` (6), `set_work_offset` (6), `alert` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [G59.1] G59.1
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.1] G59.1
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md), [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2884/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+46/−64).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+406/−250).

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

Catalogue case 385. The 800×480 G59.1 preview shows Active system: No reading, a large disabled Select G59.1, an enabled Set G59.1 origin… link and three small dash tiles. The circle splits XY above Z; micro and bar fit the same three placeholders. A declared nonactive/unknown tag is not visible in these captures, so its parent visibility needs investigation. The main defect is ambiguity: there is no reported evidence that these are G59.1 positions, nor a visible reason for unavailable selection. Proposal 1: alert · revise | locked_work_offset / locked-work-offset | Resolve a concise selection-specific reason using the actual n8 guard, giving already-active index 7 informational text, missing timestamp, Alarm, active job, non-Idle, unknown support and unsupported capability distinct treatment. Use a nonclosable warning alert where space allows, compact wrapped text otherwise. Surface host refusal only from verified delivery evidence. Leave the independent origin push available under its own rules. | A missing capability is not an authority refusal, and the current lock checks only positive timestamp plus capability. An alert for every state would crowd micro. An already active frame is not a failure. Proposal 2: key_value · accept | n14–n21 | Use short mapped axes under a shared G59.1 work heading, with directly bound mono values. Display coordinates only for known integral work_offset 7 and a known non-null work_axes sample with valid unit. For a different or unknown frame show one explicit frame-level reason rather than three dashes; distinguish stale and missing per-axis samples when active. | Prevents mistaking another frame's coordinates or absent values for zero. Proposal 3: stack · accept | n6, n8 and n10 | Place active-frame evidence and observations above the two actions. At 800×480 and 640×172 try side-by-side command and navigation regions with equal usable minima; retain stacked actions on round and micro, centered type, clear separation and fixed exits. | Uses wide space for meaningful comparison and preserves full origin wording. Proposal 4: label · accept | n8 | Show compact persistent pending, accepted, not-sent and uncertain session.work_coordinate_delivery text adjacent to Select. Attribute it to G59.1 only when request context verifies index 7; keep active frame solely telemetry-driven. | Prevents an accepted request being mistaken for observed selection. Proposal 5: tag · additional | n7 inactive-frame indication | Keep an outlined neutral tag only when a validated observed frame differs from 7. Use n6 for unknown or stale frame without duplicating that message. Omit numeric axis tiles until the frame matches; apply actual mapped-axis visibility. | Explains missing coordinates without implying a failed position sensor on every axis. Checks/uncertainties: Compare active indices 6, 7 and 8, stale/fractional/missing frames, XZ-only lathe, signed extremes, known zero and missing units. Check that readings come from work_axes, never machine_axes or another work system. | Simulate each of the seven job exclusions, timestamp and capability changes, authorization rejection, delayed acknowledgment and pending duplicate suppression. Only Select may send set_work_offset index 7; origin only pushes zero-g59-1.yaml. | Check all callers including Positions return, native and Wasm input by touch, keyboard, rotary, joystick and buttons, full button bounds on 360 and 144p, resize and session/epoch recovery. | Parent tag visibility, fresh frame/axis coherence and request-target correlation are unseen. A table lacks a supplied live cells writer and would add little for these three direct observations.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/coordinate-g59-1.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/coordinate-g59-1.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/coordinate-g59-1.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/coordinate-g59-1.yaml 2 53.6 x 3.8

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
