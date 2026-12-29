# Tool selection — screen design history

**Source:** [tools.yaml](tools.yaml) · ID `universal-large-tools` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c0e28c9311f1b73841de3ae5d3fb9071c0389553bf073578e9910dcaf58cee8e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose the active tool (T0 to T3) and see which one is reported.

- Root kind: `container`.
- Component/node kinds in current source: `container` (18), `button` (14), `navigate` (14), `text` (14), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `machine_request` (2), `set_tool` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Tool selection`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Current tool unavailable`, `Tool selection unavailable`, `Tool`, `Select tool $index`, `T0 details`, `Tool 0 details`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `$item.label`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Turning preparation > [Tool selection] Tool selection
- Universal workspace > [Job] Job > [Review before start] Review job > [Tool selection] Tool selection
- Universal workspace > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Tool selection] Tool selection

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `tool-detail.yaml`, `stop.yaml`.

Direct incoming source references (7, not a reachability claim): [job-review.md](job-review.md), [machine-settings.md](machine-settings.md), [pen.md](pen.md), [prepare.md](prepare.md), [stock.md](stock.md), [turning-preflight.md](turning-preflight.md), [turning.md](turning.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1727/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+60/−20).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+48/−16).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4278/−880).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+65/−4110).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+52/−292).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+58/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+309/−238).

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

Catalogue case 364. The simulated 800×480 state leaves a large empty task pane under Current tool unavailable and Tool selection unavailable on this controller. The circle and bar show both messages, while the micro fallback shows shell facts only. The source is materially broader than the T0–T3 description: select_tool repeats up to 16 devices and issues set_tool directly, whereas the four Details pushes depend on list length rather than verified tool number. This creates an identity risk in sparse or reordered inventories. Proposal 1: empty_state · accept | select_tool | When the final mapped list is empty, center a small Tool selection state in the available task pane. Bind a concise explanation distinguishing unavailable capability, incomplete configuration and verified no mapped tools. Preserve n23 separately if there is a real reported tool. | Uses the blank workspace to explain the task rather than implying an unexplained missing list. Proposal 2: alert · accept | n24 | Show a non-closable movement warning for applicable requests and a precise readiness reason otherwise. Keep n5 delivery independently visible, and distinguish an active or paused job from simply waiting for Idle. | Makes the risk and actual restriction recognizable before a direct request. Proposal 3: card · revise | select_tool | Retain the original bounded repeat and dynamic label. Validate unique tool numbers against the device contract before enabling a named Request action. Put the bound name, reported-state text and existing actions in card.children through a measured row stack, avoiding a dynamic card title. Match Details only to actual identifiers 0–3 and their literal tool parameters, never ordinal position. Preserve all existing Idle, timestamp, job, capability, pending and reported-tool guards. Require deliberate target review with context revalidation before any changed dispatch workflow; leave unresolved mappings non-actuating. | A repeated card can group controls, but the supplied $number substitution, $item.value and length-based detail visibility are not proven equivalent. Introducing target review also requires a guarded dispatch owner, not merely moving the buttons. Proposal 4: scroll_area · accept | n23 | Keep the reported tool and current request result above a single labeled scrolling tool region. Prioritize that region over workspace facts on micro roots, with fixed exits and meaningful focus restoration. | Provides access to the last mapped device without pages or repeated navigation. Proposal 5: tag · additional | Reported tool within select_tool rows | Show a neutral outlined Current tag only for a connected, known nonnegative machine.tool.value equal to the validated row number. Keep n23 as the independent report and do not use locally selected state as the marker. | Separates the controller's tool from the item under focus and from an unconfirmed request. Checks/uncertainties: Use empty, reported-only, sparse T0/T3, shuffled, duplicated, malformed, one, five and sixteen device cases. Check all Details pushes remain valid and no navigation changes tools. | Capture simulated set_tool payloads and verify the intended actual number, including T0, and no request from focus, scroll, blocked controls or canceled review. Check accepted without changed observation, uncertain, denied, pending and changed session/epoch. | Exercise all three callers, last-row reveal with touch and physical controls, return, resize and Universal Large eligibility. | No populated list or runtime repeat numbering contract is supplied. The historical listbox's static 16-item options and internal selected marker cannot replace the live inventory or provide distinct Details and guarded requests.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/tools.yaml 10 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/tools.yaml 10 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/tools.yaml 14 0.0 x 8.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/tools.yaml 10 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/tools.yaml · roobot-dark · 600 14.85 14.34 +3.4% 39

### Historical comparison or proposal — astra-screen-design.html #tools-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#tools-2-0). Historic evidence; reconcile actual current revision before acting.

Make the current tool the headline: Now fully in view — Settings, Settings · Fixed workspace rail Give the current tool stronger visual emphasis and center the unavailable explanation beneath it. Balance selection and detail controls so a disabled tool does not sit above an oversized details button. Use the extra vertical room on narrow portrait and small square displays for easier selection, while keeping the shortest landscape controls compact and preserving the right action rail. Keep details left-aligned for scanning configured tools. Preserve scrolling, Back and Stop. The compact round and intermediate landscape roots have no pictured presets, so their geometry remains unverified. The narrow portrait title lacks a symbol, which requires a structural edit. Request populated tool, active alarm and companion navigation frames to check device coverage, focus reveal and rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress formatting and observation refresh require separate binding or capability review.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../docs/research/screen-reviews/universal-large/tools.md). Historic evidence; reconcile actual current revision before acting.

# Tool selection Historical round browser first frame at 360×360 with the synthetic profile (JPEG `213f003d5ae082736b6ff3a22e5eaa538f567381dada36f01a092894d9fdfd9e`). The complete heading and Tools 0–2 detail links fit. Tool 3 begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `7022d91e605ce524599ed0cd214a1fee0252ed1816a01d0975dea8f2679e658d` for universal-large. All four detail links, the missing current tool reading, warning and four selection rows fit. The next explanation is below the scroll edge. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `4e68b14664a58370026582a4a1a1024c73711bf1f3034f9e7b4a15fc2858d3ca` for universal-large. All four tool detail destinations fit above the scroll cue. Back and Stop remain visible. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
