# Work coordinates — screen design history

**Source:** [coordinate-system.yaml](coordinate-system.yaml) · ID `universal-small-coordinate-system` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b65a6a277f5499780ef998910e46b6844eaea867cc084a6d673a27fd4637d95` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select one work coordinate system (G54 to G59, passed in as a parameter) and review zeroing its origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (98), `text` (68), `container` (64), `navigate` (49), `machine_request` (42), `set_work_offset` (42), `back` (7), `icon` (7), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Work coordinates`, `Active system: Unavailable`, `Select G54`, `Select G55`, `Select G56`, `Select G57`, `Select G58`, `Select G59`, `Set G54 origin…`, `Set G55 origin…`, `Set G56 origin…`, `Set G57 origin…`, `Set G58 origin…`, `Set G59 origin…`, `X position`, `Y position`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [G54] Work coordinates
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G54] Work coordinates
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G55 origin…] Zero work origin > [Positions] Work coordinates

Outgoing authored navigation targets (sample): `zero-work-origin.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1932/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3491/−1878).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+152/−208).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+233/−192).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+83/−41).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+601/−507).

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

Catalogue case 388. This parameterized Work coordinates page shows G54 in every supplied preview. At 800×480 and on the circle, Wait for status and Active system: No reading sit above a disabled Select G54 and the enabled Set G54 origin… link. The three No reading cards are clearer than dashes but repeat a frame-level issue. Micro and bar fit the initial state closely. The current title defaults any unrecognized parameter to G59 even though the command and origin alternatives are separately guarded. Proposal 1: empty_state · accept | n3/n4 | Validate parameters.system against exactly G54 through G59 before deriving any title or observations. On invalid input retain Work coordinates and center Work system unavailable; render neither selection nor origin action. Never silently label an invalid target G59. | Prevents a misleading target identity while preserving a safe exit. Proposal 2: tag · accept | n8 | Use a small neutral outlined tag only for a known active system different from the valid inspected system. Display Active system: No reading or Stale once when unknown; keep actual active identity visible even if selection is blocked. | Distinguishes nonactive from unknown without redundant lines on micro. Proposal 3: alert · accept | n5 | Split request delivery from current readiness. Use a persistent small local warning for unconfirmed/denied operations or actual alarm and permission blockers; retain a compact independent delivery line. Do not attribute another target's session delivery to this parameter. | Prevents an accepted prior request from hiding a new alarm or ongoing refusal. Proposal 4: label · revise | n25–n32 | Preserve explicitly centered text for the numeric value and short axis name, using a larger role only after measuring exact content. Use shared Work context for the validated target. Show only mapped axes when the active frame matches; otherwise use the single frame mismatch/unknown branch. Guard known, non-null, verified-unit work_axes samples and distinguish local stale from unavailable. | label has no centered text alignment prop, and substituting metric labels indiscriminately can clip signed values or units. A known valid frame equality must be established before treating each missing sample as an axis-specific problem. Proposal 5: stack · accept | n9–n21 | Measure only the visible Select and Set origin pair. Put frame evidence and readings first, then distinct equal-growth actions on wide roots; maintain vertical order on round and micro with stable exits. Preserve all six explicit request indices and pass the validated parameter through origin navigation. | Uses spare landscape room while preventing a hidden parameter variant from changing geometry. Checks/uncertainties: Test all G54–G59 arguments and invalid/lowercase/extended values; preserve any declared default only if resolved by the parameter contract. Compare the alternate n3/n4 titles including rotated bar and 144p single-line versions. | Verify active report indices 1–9, invalid fractions, changing frame, two-axis lathe and signed extremes. No machine-frame or off-target readings should leak into the viewed frame. | Trace the six literal set_work_offset indices 1–6 and the six corresponding zero-work-origin.yaml pushes with the unchanged system argument. Preserve Idle, timestamp, job, capability, already-active and pending gates. | Simulate denial, uncertain and accepted results from different coordinate operations, renewed context after session/epoch change and no replay. Test physical and touch focus, resize, G55 Positions return and visible separate exits. | Parameter admission and session-wide delivery correlation are not documented. The static tag's parent visibility is not evident in the pictures. Neither a selectable table nor a wizard provides a safe substitute for this mixed review/command surface.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/coordinate-system.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/coordinate-system.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/coordinate-system.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/coordinate-system.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #coordinate-system-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-system-2-0). Historic evidence; reconcile actual current revision before acting.

Three-axis sightline: Stop · 174 × 28 → 174 × 36 px Make the active work position easier to compare before reviewing a zero request. Give all three axes one equal-width row on the 144p and large layouts, reclaim clipped readings on the landscape bar, and use the tall narrow panel for three full-width readings with larger values. Center the axis labels and readings together, including the round layouts where the last axis currently sits against the left edge. Reduce oversized action growth on Universal Small while retaining useful touch targets. Preserve disabled selection, review confirmation, scrolling, Back and Stop. The unpictured short rectangular and compact round variants use the same alignment treatment but need rendering checks. Verify long signed decimals, inactive systems, unavailable readings and the largest displays. The large panel also shows conflicting job states and a separated progress percentage, which require binding and wording review. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to assess navigation rail movement.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../docs/research/screen-reviews/universal-small/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

# Coordinate system Historical compact browser first frame at 256×144 (JPEG `9207a37f1b9adb70462954d5d01abf650aad1d819192082671f03753475b840b`). The G54 label, zeroing consequence and review action are readable. Select G54 is disabled in the fixture. No coordinate action was invoked. ### Historical Universal Small round operation review 360×360 browser viewport, synthetic fixture. The G54 alias shows its subdued selection, separate zero-review link and X and Y readings. More readings follow below the cue. Exact JPEG SHA-256 `7d9edd692f993993ede395b7d4a67534c0a0eb6cfe50dd93db01e5c3c69c5d4a` for universal-small. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d260130473a097a06f52952740968ea7e85e1c8a582c42f8c30f15a09ce7d923` for universal-small. The selection and zeroing guidance, review link, unset active system and X/Y/Z work observations fit. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
