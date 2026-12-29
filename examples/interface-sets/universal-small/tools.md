# Tool selection — screen design history

**Source:** [tools.yaml](tools.yaml) · ID `universal-small-tools` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `13f667bfa0223d27bfd67cac77f53bf1d5ccbdd51c8fb32382f91fa9e388700c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose the active tool (T0 to T3) and see which one is reported.

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `container` (43), `navigate` (35), `text` (29), `back` (7), `machine_request` (7), `set_tool` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Tool selection`, `Current tool unavailable`, `Tool selection unavailable`, `Tool`, `Select tool $index`, `T0 details`, `Tool 0 details`, `T1 details`, `Tool 1 details`, `T2 details`, `Tool 2 details`, `T3 details`, `Tool 3 details`, `Back`, `Stop`, `Tools`.
- Addressable binding references (sample): `$item.label`, `session.tool_selection_delivery == "uncertain" ? "Not confirmed" : "Check the reported tool."`.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation > [Tool selection] Tool selection
- Machine dashboard > [Tasks] Drawing preparation > [Pen] Pen and media > [Tool numbers] Tool selection
- Machine dashboard > [Tasks] Turning preparation > [Turning setup] Turning setup > [Tool selection] Tool selection

Outgoing authored navigation targets (sample): `tool-detail.yaml`, `stop.yaml`.

Direct incoming source references (7, not a reachability claim): [job-review.md](job-review.md), [machine-settings.md](machine-settings.md), [pen.md](pen.md), [prepare.md](prepare.md), [stock.md](stock.md), [turning-preflight.md](turning-preflight.md), [turning.md](turning.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1110/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−15).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3665/−580).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+103/−897).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+184/−1050).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1050/−920).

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

Catalogue case 454. The four examples show Current tool unavailable and Tool selection unavailable on this controller, not a populated tool list. The 800 and 360 bodies are largely empty; 256×144 and the 640 rail layout need a short reason and usable rows. The more serious source issue is that commands repeat up to 16 devices while T0–T3 details depend solely on list length. Neither a fixed listbox nor data_table can safely replace live, independently gated requests and separate details. The historical tool table and listbox ideas need actual inventory identity, not positional assumptions. Proposal 1: empty_state · accept | select_tool | When the final inventory is empty, center an explicit tool-list state below the reported reading. Distinguish configuration loading/error, no configured tools and unsupported selection only when the corresponding evidence exists. Do not suppress available read-only details because changes are unsupported. | Makes empty views intentional rather than suggesting a broken list; preserves separate telemetry and authority facts. Proposal 2: scroll_area · accept | select_tool | Use one labeled vertical fill area with a small gap for all visible tool rows, keeping the report, urgent delivery and exits outside where practical. Preserve stable tool-key focus and offset across rerenders and returns. | Full-sized targets remain reachable without pagination or a limited chooser. Proposal 3: alert · revise | n8 | Use a nonclosable consequence warning immediately above eligible requests where space allows, otherwise strong wrapping text. Show status waiting, alarm, active job, Idle requirement or capability unavailable from their actual predicates. Keep pending, accepted, not_sent and uncertain independently visible, with verification guidance for uncertain/accepted outcomes; do not infer host denial. | The existing n8 collapses missing capability into unsupported and can report Wait for Idle for other blockers. An alert for every normal ready state would consume disproportionate height on micro. Proposal 4: stack · revise | n12 | Resolve the repeat substitution and compare its typed integer with $item.value and the rendered name before changing dispatch. Pair each verified 0–3 member with its exact tool-detail.yaml string argument in a separate row target; use a compact vertical pair if width fails. Keep the 16-item request coverage and original guards, never create details for unsupported values or derive a tool from row position. Treat any identity mismatch as a blocker. | Length-based details are unsafe for sparse or reordered inventories, but the meaning of $number is not documented here. Replacing that token by an unverified expression could change an actuating command. Proposal 5: key_value · accept | n7 | Use an inline foreground Reported tool pair with known nonnegative connected readings, explicit Stale/No reading alternatives and independent session delivery text. Retain an accessible short variant for the compact bar. | Separates actual selection from the request or focus highlight. Checks/uncertainties: Use empty/loading/error configurations, one and four entries, reordered T3/T0, nonsequential tool numbers and 16 entries with capability independently true, false or absent. | Check one correct set_tool integer per explicit request, no action for a matching reported tool or pending request, all excluded job states, and no request from Details, scroll or focus. | Check last-row reveal and return by touch, wheel, arrows, two-button, encoder and joystick on every geometry. Remove the focused tool during navigation and require renewed review after controller changes. | No populated state, repeat numeric substitution contract, target-correlated delivery or stable repeated focus key is demonstrated. Absence of a rendered tool does not establish an unsupported machine.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/tools.yaml 10 11.8 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/tools.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/tools.yaml 6 26.4 x 3.8

### Historical comparison or proposal — astra-screen-design.html #tools-1-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#tools-1-5). Historic evidence; reconcile actual current revision before acting.

Make the current tool the headline: T0 · 226 × 28 → 226 × 40 px Give the current tool stronger visual emphasis and center the unavailable explanation beneath it. Balance selection and detail controls so a disabled tool does not sit above an oversized details button. Use the extra vertical room on narrow portrait and small square displays for easier selection, while keeping the shortest landscape controls compact and preserving the right action rail. Keep details left-aligned for scanning configured tools. Preserve scrolling, Back and Stop. The compact round and intermediate landscape roots have no pictured presets, so their geometry remains unverified. The narrow portrait title lacks a symbol, which requires a structural edit. Request populated tool, active alarm and companion navigation frames to check device coverage, focus reveal and rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress formatting and observation refresh require separate binding or capability review.

### Historical comparison or proposal — astra-screen-design.html #tools-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#tools-1-0). Historic evidence; reconcile actual current revision before acting.

Make the current tool the headline: T0 · 354 × 28 → 354 × 44 px Give the current tool stronger visual emphasis and center the unavailable explanation beneath it. Balance selection and detail controls so a disabled tool does not sit above an oversized details button. Use the extra vertical room on narrow portrait and small square displays for easier selection, while keeping the shortest landscape controls compact and preserving the right action rail. Keep details left-aligned for scanning configured tools. Preserve scrolling, Back and Stop. The compact round and intermediate landscape roots have no pictured presets, so their geometry remains unverified. The narrow portrait title lacks a symbol, which requires a structural edit. Request populated tool, active alarm and companion navigation frames to check device coverage, focus reveal and rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress formatting and observation refresh require separate binding or capability review.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../docs/research/screen-reviews/universal-small/tools.md). Historic evidence; reconcile actual current revision before acting.

# Tool selection Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e934d12c32e3e0bb297c6ae3017f1e39901cd8d171434a9b550250fe4eb50955`). Tool 0–3 detail links, the unknown current tool and the complete machine-activity warning fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `ffc7a1199869c8cefc0fbdb92d727c6221304d19c1c31946191abe1917315153` for universal-small. All four detail links, the missing current tool reading, warning and four selection rows fit. The disabled geometry row and explanation also fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `8d17d80e2bf64b67c366825adc0b3a7c89dc7001fe349e5e5c000d75ad48b0f5` for universal-small. All four tool routes fit above the fixed footer. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
