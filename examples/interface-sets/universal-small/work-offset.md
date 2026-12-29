# Select work system — screen design history

**Source:** [work-offset.yaml](work-offset.yaml) · ID `universal-small-work-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f7fdefe349d163a94facde4a2002e37c83755645cc68c0eee4d400e58b0f212e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See the active work coordinate system, switch between G54 to G59 and start setting an origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (210), `navigate` (140), `machine_request` (63), `set_work_offset` (63), `container` (48), `text` (21), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Select work system`, `Active system: Unavailable`, `Set G54 origin…`, `Set G55 origin…`, `Set G56 origin…`, `Set G57 origin…`, `Set G58 origin…`, `Set G59 origin…`, `Set G59.1 origin…`, `Set G59.2 origin…`, `Set G59.3 origin…`, `G54`, `G54, current`, `G55`, `G55, current`, `G56`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system
- Machine dashboard > [Tasks] Turning preparation > [Select work system] Select work system
- Machine dashboard > [Move] Manual movement > [Work system] Select work system

Outgoing authored navigation targets (sample): `zero-confirm.yaml`, `zero-work-origin.yaml`, `zero-g59-1.yaml`, `zero-g59-2.yaml`, `zero-g59-3.yaml`, `coordinate-system.yaml`, `coordinate-g59-1.yaml`, `coordinate-g59-2.yaml`, `coordinate-g59-3.yaml`, `coordinate-systems.yaml`, `stop.yaml`.

Direct incoming source references (15, not a reachability claim): [coordinate-center.md](coordinate-center.md), [laser-setup.md](laser-setup.md), [machine-settings.md](machine-settings.md), [media-load.md](media-load.md), [media.md](media.md), [milling-preflight.md](milling-preflight.md), [motion.md](motion.md), [observe-axis.md](observe-axis.md), [pen.md](pen.md), [prepare.md](prepare.md), [probe.md](probe.md), [stock.md](stock.md), [turning-preflight.md](turning-preflight.md), [turning.md](turning.md), [z-offset.md](z-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1041/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+63/−21).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4433/−658).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+30/−160).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1926/−374).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+16/−13).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+67/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4864/−6296).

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

Catalogue case 458. The nine choices include G59.1–G59.3 despite the shorter screen description. The 800×480 and 360 examples show Wait for status, an unavailable active system and disabled cells; Inspect is visible. At 256×144 the three rows are very shallow and Inspect lies below a scroll cue. At 640×172 the 5+4 grouping fits. Each cell can change from immediate selection to detail navigation when its report matches, which is more consequential than its highlight. The historical coordinate-system table, segmented picker and selectable group patterns cannot express these per-cell conditional actions and guards safely. Proposal 1: key_value · accept | Active system: Unavailable | Place an inline foreground Active system pair immediately under the title, centered within a measured region. Preserve the known integer 1–9 validation and exact G54–G59.3 formatting; distinguish stale from No reading. Use Active on narrow roots. | Makes controller-reported frame the visual anchor rather than the selection highlight. Proposal 2: tag · revise | n20 | Identify each alternative by action, index and root. On roomy cells use a compact Active tag outside the button only when the full details target still fits. Prefer a clearly named G… details button with a distinct themed border and an accessible Inspect active G… name elsewhere; use the active pair plus a verified detail symbol on micro. Preserve stable cell positions and independent visibility and enable expressions for both alternatives. | A small tag is 20 px high and noninteractive. It would consume most of a micro cell, and reducing the details hit to accommodate it makes the change of behavior harder to discover. The active alternative is not always n20 across roots. Proposal 3: label · accept | n5 | Show current readiness separately from session.work_coordinate_delivery. Preserve timestamp, Idle, all excluded job states, capability, pending and matching-frame exclusions. State acceptance as request acceptance, not frame activation. When the report is known keep the matching Set G… origin link distinct from selection and inspection. | New alarms and job restrictions remain visible even after a prior acceptance. Proposal 4: scroll_area · accept | inspect-work-systems | Use one bounded vertical body for the nine-cell grid, matching origin link and Inspect when overflow occurs. Preserve the 3×3 or 5+4 layouts and fixed exits; keep the active report visible where practical. Give disabled surfaces a discernible edge without changing readiness. | Keeps Inspect and conditional origin accessible without shrinking frame targets further. Checks/uncertainties: Check all nine active indices, null, stale, fractional, zero and invalid reports. Validate G54–59 detail pushes with system arguments and dedicated coordinate-g59-1/2/3 routes; only inactive buttons send set_work_offset indices 1–9. | Check origin links separately: G54 zero-confirm, G55–59 zero-work-origin with exact system, G59.1–3 dedicated zero pages. Their visibility must follow the validated report, not acceptance. | Exercise positive and missing timestamp, alarm, Idle, every excluded job state, capability withdrawal, pending/denied/uncertain delivery and external frame changes during focus or press. Verify no stale release triggers a newly substituted command. | Reach Inspect and the conditional origin by touch and physical traversal at 256 and 360; check return, resize, scroll restoration and recovery blocking. | No active-frame or enabled fixture is shown. Session delivery correlation, actual focused-node replacement behavior and the hidden Inspect row's reachability require runtime evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/work-offset.yaml 13 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/work-offset.yaml 13 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/work-offset.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #work-offset-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#work-offset-1-0). Historic evidence; reconcile actual current revision before acting.

Give the active coordinate system a clear visual anchor: Layout changes · text align, text role Center the live coordinate-system readout over the preset grid and tighten the square layout’s vertical rhythm to reveal more of the inspection action. On the narrow portrait strip, let all three preset rows absorb the large unused space above Back and Stop while retaining compact secondary actions. Reduce the Universal Small title size to address the visibly truncated round heading. On Universal Large, place state and progress beside their labels to recover navigation space while retaining the full-width job name. Preserve the compact landscape action rail, the shortest layout and the already balanced dedicated round layout. The unpictured short-height and small-round variants remain unchanged because their fit is unverified. Check the revised heading against round edges, unavailable values and physical key hints in companion renders. The narrow portrait title lacks a symbol, which requires a structural change. Verify navigation rail consistency across destinations and review Universal Large eligibility on compact displays against the requested threshold above 800 × 600, separately from the generator’s 600 × 400 minimum.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../docs/research/screen-reviews/universal-small/work-offset.md). Historic evidence; reconcile actual current revision before acting.

# Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8392e2f7d8e3e7aaa87daae3a8d1bca234b69cc9901dcf5bb288c0653439a106`). The truncated heading is followed by a readable coordinate-system link, unknown offset and complete selection guidance. G54 through G56 fit and G57 starts at the lower clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `68d1bb3e8a9b4e8405662a518daa11947cee26e55f404e949f33408eb7c96a58` for universal-small. The missing active index, separate zeroing guidance, six coordinate options and Zero work axes link fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `81b562fd3edf840b2128542d17266c85a902952ed6699e59f20173fc2fd36803` for universal-small. Selector, unavailable index and separate zeroing explanation fit. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
