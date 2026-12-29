# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `laser-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9b5a2dc133e5b1f6d275c753f6e1052cf002a7a549b075c17e91c694799ad7d5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Set G59.2 Z origin…] Zero G59.2
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md), [laser-focus.md](laser-focus.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+594/−428).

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

Catalogue case 142. At 800×480 the G59.2 context row and paired disabled zero controls fit, with an oversized Positions destination below. On 360 round the full XY, Z and Positions targets fit but the consequence is low contrast. At 256×144 and 640×172 the stacked Active system/No reading tile leaves Z partly visible at the viewport edge, and Positions requires scrolling. The critical distinction is between a general G59.2 edit and a scoped Focus operation requiring a confirmed active index 8. Proposal 1: key_value · revise | Active system / n9 | Use a compact measured inline Active system pair with foreground value and the unchanged known integral 1–9 conversion. Preserve explicit Stale/No reading and the fixed G59.2 heading. Use two appropriately styled primitive texts where label contrast or full value width cannot be achieved. | key_value's caption is always muted by default and tone affects only its value. An inline pair is not automatically suitable on the narrowest chord. Proposal 2: alert · accept | locked_work_offset / locked-work-offset | Bind a nonclosable local warning to the most relevant unmet prerequisite: status, capability, authority if reported, Idle, job state, pending request, missing mapped axis, or active-system mismatch. Explain the known-index-8 requirement only for scope=z. Preserve all existing visible and enabled conditions. | Gives a concrete next decision rather than leaving the operator to infer a lock from gray text. Proposal 3: stack · accept | origin_context / zero_choices | Reuse the stretch row arrangement at 640 where full frame-and-axis labels fit; allocate equal grow and basis zero to eligible commands. On 800 reduce the visual weight of Positions, retaining its separate coordinate-g59-2.yaml push. Maintain vertical round placement and no unsupported combined action. | Brings inspection into view more often without weakening individual confirmation scope. Proposal 4: label · accept | n6 | Render the consequence in body foreground, with a concise G59.2-specific sentence. Add a separate persistent request-result label using only correlated delivery data; do not report offsets changed on acknowledgement alone. | Improves round readability and keeps delivery distinct from the active-system observation. Proposal 5: scroll_area · revise | Zero G59.2 X and Y through Positions | Reserve title, compact active frame and fixed exits first. Put nonshrinking choices and Positions in one labeled vertical fill viewport; allow variable explanatory text into that same viewport if needed. Use an unobscured continuation cue with fade false where necessary. Keep the frame and exact subset in every command caption. | Keeping every context and warning line fixed above a 144px action viewport may leave less than one readable control. The default fade can cover that control. Proposal 6: empty_state · additional | Missing eligible zero_choices | Use a small noninteractive fallback in place of the choices only when the full XY/Z/lathe-XZ visibility union fails. Differentiate a missing scoped Z from a general absence of supported axis combinations. Retain Positions. | A missing mapping cannot be mistaken for an authorization failure or an empty confirmation. Checks/uncertainties: Exercise Focus→G59.2 Z versus general selection/detail entry, active 7/8/9, fractional and stale reports. Never broaden scope on return from coordinate-g59-2.yaml. | Verify index 8, exact mapped zero_axes, nonempty IDs, Idle/timestamp, running, starting, pause_requested, resume_requested, cancelling, suspended and paused exclusions, pending and authority denial. | Check both themes, translation and chord fit, adjacent hits, physical focus and reading navigation through Positions, swipe, wheel, Back, resize and disconnect recovery without resending. | No scoped-Z or enabled render is supplied. The shared session result cannot by itself identify the axis subset, operation or verified zero outcome.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-141-4: isolated comparison
Trial concise consequence; preserve exact target and all commands, and do not add an unverified outcome. 3/3 matching static pairs. The shorter sentence removes a wrapped line; current No reading and disabled zero actions remain. However imperative wording may be mistaken for an instruction, so prefer a concise descriptive consequence. One line gained, but the second action is still partly below the fold. Imperative wording is not ideal; no action was exercised. No layout benefit at this size. The sentence reads like a command rather than consequence; prefer original until a descriptive shorter trial. No production change or workflow approval. Baseline `9b5a2dc133e5b1f6d275c753f6e1052cf002a7a549b075c17e91c694799ad7d5`; draft `e74c9824f62535b7c5bb3d47c95dd198dd4e7770e1076ee95847773a08051a06`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-141-4).
