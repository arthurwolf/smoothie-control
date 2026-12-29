# Inspect work systems — screen design history

**Source:** [coordinate-systems.yaml](coordinate-systems.yaml) · ID `universal-small-coordinate-systems` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a12822d3439208445b399ebb573527af423e68c50e3fc1a8b277815b04c30259` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pick which of the work coordinate systems G54 to G59 to look at or use.

- Root kind: `container`.
- Component/node kinds in current source: `button` (77), `navigate` (70), `container` (33), `back` (7), `text` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Inspect work systems`, `G54`, `G55`, `G56`, `G57`, `G58`, `G59`, `G59.1`, `G59.2`, `G59.3`, `Back`, `Stop`, `Inspect`, `Inspect systems`, `Work systems`.
- Addressable binding references (sample): `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 1 ? "G54 · active" : "G54"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 2 ? "G55 · active" : "G55"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 3 ? "G56 · active" : "G56"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 4 ? "G57 · active" : "G57"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 5 ? "G58 · active" : "G58"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 6 ? "G59 · active" : "G59"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 7 ? "G59.1 · active" : "G59.1"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 8 ? "G59.2 · active" : "G59.2"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 9 ? "G59.3 · active" : "G59.3"`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Inspect work systems] Inspect work systems
- Machine dashboard > [Files] Files > [Review] Review job > [Work system] Inspect work systems

Outgoing authored navigation targets (sample): `coordinate-system.yaml`, `coordinate-g59-1.yaml`, `coordinate-g59-2.yaml`, `coordinate-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (6, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [job-review.md](job-review.md), [media.md](media.md), [probe.md](probe.md), [tool-detail.md](tool-detail.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+873/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1969/−171).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+59/−534).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+772/−211).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1648/−1574).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+109/−27).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1136/−1043).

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

Catalogue case 389. The 800×480 screen already has an excellent 3×3 grid of equal inspection actions. The 360 circle shows seven complete rows and part of another, 256×144 shows G54–G58, and 640×172 uses full-width strips despite substantial width between its rails. Those partial rows are valid continuous-scroll affordances if every item can be revealed. None of the supplied captures identifies an active frame, so the longer active suffix needs a populated comparison. Proposal 1: stack · accept | n6–n14 | Retain landscape's equal 3×3 grid, and trial three equal row stacks of three on 640×172 between the unchanged rails. Fit labels against G59.3 · active and long translations; use inline or text-only peers if the repeated grid icon costs legibility. Keep original order and typed routes. | Makes all nine accessible at a glance on the bar rather than four complete rows; preserves the familiar landscape grouping. Proposal 2: scroll_area · accept | Inspect work systems | Use a single vertical viewport inside the round safe column and compact rectangle with a visible overflow cue, larger usable rows where needed and no page controls. Keep selected/focused identity and scroll separate from active machine frame. | Preserves readability and access to G59.2/G59.3 without shrinking to fit. Proposal 3: label · accept | n4 and n6–n14 | Add compact active-frame text in the title region when it fits, especially for an active item outside the visible list. Validate known integral indices 1–9 and map 7–9 to G59.1–G59.3. Show Active: unknown or Stale otherwise. Keep original active suffixes in visible buttons. | The operator can distinguish inspection focus from controller state even when the active row is offscreen. Checks/uncertainties: Confirm the active-frame summary and button suffixes use the same known, integral, in-range 1–9 observation. Check every active value including 7–9, stale/non-null, invalid fractions and visible updates without moving focus. | Preserve n6–n11 pushes to coordinate-system.yaml with exact G54–G59 arguments and n12–n14 dedicated coordinate-g59-1/2/3.yaml pushes. These are inspection routes only, never set_work_offset requests. | Measure the 640×172 three-row grid against the actual rail and longest translated G59.3 · active text. Keep identical cell minima, horizontal and vertical gaps. Inspect the pinned 11/14 and 13/18 font/icon variants and common page fitting. | On round and micro compare a readable scroll list against a cramped grid. Check full last-row reveal, wheel, touch drag, keyboard, rotary, joystick and two-button selection/return, restored focus and scroll through resizing and live changes. | Check all three documented callers, including job-review context, and ensure Back and Stop remain independent. | There is no populated active-row render or hardware measurement. The historical coordinate-system table proposal would need a live cells writer and an additional action mapping; data_table's static row IDs and selected-state presentation could conflate inspection with activation. A segmented_control cannot hold nine items and pagination violates the continuous-list rule.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/coordinate-systems.yaml 9 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/coordinate-systems.yaml 11 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/coordinate-systems.yaml 11 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../docs/research/screen-reviews/universal-small/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

# Universal Small coordinate systems ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/coordinate-systems.md). SHA-256 `b814f34efc474c4c686d4a4a7df91d42bfefae39b7f7dca82bb25d15f8b78cf7`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `db98ea9e895fe8ea5f1201933ae84a2e360cf9c32543be5a145c75f5036795ba`). The denser screen shows the Work origins explanation and destinations through G58. The title and the lower scroll edge still require a current replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cf1ff748a6d849ce457494054fd3e1c8cbc256274b2d2b0bf46133487f7fd18c` for universal-small. Work origins and all six coordinate system links fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
