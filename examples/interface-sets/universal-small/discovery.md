# Detected hardware — screen design history

**Source:** [discovery.yaml](discovery.yaml) · ID `universal-small-discovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `07076602a8c4779143f8d5dcde8caa7be14b394eaaea78cf6ecc0b029040f3c7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Reads the controller's configuration and shows which machine types and peripherals were detected. The rest of the interface adapts to this.

- Root kind: `container`.
- Component/node kinds in current source: `text` (105), `container` (35), `button` (21), `back` (7), `machine_request` (7), `navigate` (7), `query` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Detected hardware`, `Reading machine profile`, `Read machine configuration`, `Printer detected`, `CNC detected`, `Laser detected`, `Plotter detected`, `Lathe detected`, `Extruder detected`, `Heated bed detected`, `Spindle detected`, `Probe detected`, `Fan detected`, `Not detected`, `Configuration source`, `text(machine.interface_profile.source ?? "No reading")`.
- Addressable binding references (sample): `text(machine.interface_profile.source ?? "No reading")`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Print preparation > [Detect machine] Detected hardware
- Machine dashboard > [Tasks] Milling preparation > [Detect machine] Detected hardware
- Machine dashboard > [Tasks] Laser preparation > [Detect machine] Detected hardware

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (16, not a reachability claim): [connection.md](connection.md), [diagnostics.md](diagnostics.md), [drawing-preflight.md](drawing-preflight.md), [fan.md](fan.md), [heater-presets.md](heater-presets.md), [laser-preflight.md](laser-preflight.md), [machine-settings.md](machine-settings.md), [milling-preflight.md](milling-preflight.md), [observation-center.md](observation-center.md), [override-adjust.md](override-adjust.md), [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md), [settings.md](settings.md), [turning-preflight.md](turning-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1857/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+30/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3397/−426).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+164/−903).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+482/−231).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+4/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1416/−2920).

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

Catalogue case 391. At 800×480 Configuration support not reported coexists with ten detected flags and Source synthetic. That is a supplied profile, not evidence of a completed live query. The large disabled Read machine configuration button dominates small detection text. The 360 circle reaches Fan, but the source is below the fold; micro reaches Plotter and the bar reaches Lathe. The current concatenated negative summary treats missing flags as false, which can misrepresent partial profiles. Proposal 1: section · accept | n8–n18 | Use noncollapsible, small-gap Machine types and Peripherals sections on ready profiles. Place Printer/CNC/Laser/Plotter/Lathe in the first and Extruder/Heated bed/Spindle/Probe/Fan in the second. Replace the long n18 concatenation with per-feature outcomes. | Makes omissions and mixed machines easier to check than an unbroken list with a trailing negative paragraph. Proposal 2: key_value · accept | n20–n21 and n8–n18 | Put Source near the read status with a directly bound value and explicit unavailable fallback. Use short inline feature/value pairs for ready data: true Detected, explicit false Not detected, absent Not reported. Do not infer a controller read merely from ready status or show synthetic values as live. | Clarifies why a profile can be displayed while read support is unknown. Proposal 3: stack · accept | Detected hardware | Use two equal-growing section columns on 800×480 and trial them within the wide bar; retain a single column on the circle and micro. Keep the read button visibly bordered and refit its caption without shrinking its hit area. | Moves more of the actual detection result into view without introducing tabs. Proposal 4: scroll_area · accept | n8–n21 | Place overflow in one vertical fill viewport below the query/status region, with visible fade or scrollbar, keeping exits outside and no pages. Let passive content receive physical scrolling. | Makes source and late features reachable without relying on a touch-only swipe. Proposal 5: alert · accept | n6 and n7 | For interface_profile.status error show a small nonclosable Read failed warning adjacent to the existing query button. Keep unknown support, confirmed unsupported, loading and ready separate. Preserve n7's capability and not-loading guard and query_kind machine_config. | Offers a clear retry path without fabricating a completed query or progress amount. Checks/uncertainties: Preserve the two independent facts: availability of query.machine_config and interface_profile.status. Compare unknown/false support against ready synthetic profile, loading, failed, unknown, ready controller-backed and partially reported results. Label source truthfully; never infer successful controller interrogation from ready alone. | For ready profiles verify each printer, CNC, laser, plotter, lathe, extruder, heated_bed, spindle, probe and fan Boolean as true, false and absent. Count exactly one readable outcome per feature and allow simultaneous machine roles. | Check n7 enabled only for explicit query.machine_config support and not loading. Simulate exactly one query with query_kind machine_config, no unintended activation on scroll and no replay on recovery. Check failure wording does not promise unavailable retry. | Measure the two-column 800×480 and bar trials with section rules, 4-pixel small gaps, actual key_value label widths, translated Not detected and Not reported, and light/dark contrast. Keep one top-aligned viewport, not two independent scrolling columns. | Check physical scrolling of passive results through Fan and Source with keyboard, wheel, rotary, joystick and two buttons; return to all preparation callers with correct context and resized scroll. | No real controller-backed result, partial inventory, completion event, physical scroll evidence or query timeout contract is supplied. The static avatar/avatar_group proposals for discovery do not represent a detected feature matrix. A skeleton cannot convey configuration support, and definition_list cannot directly bind each independent result without a state-list writer.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/discovery.yaml 1 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/discovery.yaml 3 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/discovery.yaml 3 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #discovery-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#discovery-1-0). Historic evidence; reconcile actual current revision before acting.

Turn peripheral cards into a scan list: Now fully in view — Lathe, true, Extruder, true Keep discovery status, the read action and synthetic configuration source prominent. Pair each peripheral name with its value horizontally, using a consistent label column so repeated true values no longer dominate a tower of cards. Retain stacked source details for potentially long values and stacked peripheral details on the narrowest portrait and miniature round roots. Reduce excessive card padding there and on short displays. Center discovery status above the action and tighten the landscape bar's oversized gaps. Preserve scrolling, disabled actions, Back and Stop. Verify actual value widths, focus reveal, round edges and unpictured roots after rendering. The narrow portrait read label already truncates, and the miniature round title is generic and lacks a symbol. These need separate review. Check observation refresh and populated device coverage, request companion frames for rail movement, and review Universal Large eligibility above 800 × 600 independently of the current generator minimum.

### Historical comparison or proposal — astra-screen-design.html #discovery-1-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#discovery-1-6). Historic evidence; reconcile actual current revision before acting.

Turn peripheral cards into a scan list: Now fully in view — true Keep discovery status, the read action and synthetic configuration source prominent. Pair each peripheral name with its value horizontally, using a consistent label column so repeated true values no longer dominate a tower of cards. Retain stacked source details for potentially long values and stacked peripheral details on the narrowest portrait and miniature round roots. Reduce excessive card padding there and on short displays. Center discovery status above the action and tighten the landscape bar's oversized gaps. Preserve scrolling, disabled actions, Back and Stop. Verify actual value widths, focus reveal, round edges and unpictured roots after rendering. The narrow portrait read label already truncates, and the miniature round title is generic and lacks a symbol. These need separate review. Check observation refresh and populated device coverage, request companion frames for rail movement, and review Universal Large eligibility above 800 × 600 independently of the current generator minimum.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../docs/research/screen-reviews/universal-small/discovery.md). Historic evidence; reconcile actual current revision before acting.

# Machine and peripherals Historical compact browser first frame at 256×144 (JPEG `5204c1a6622173e344f260e63c352f93fe53ebbd12d7bc43cae7547d9b7c87a0`). The machine capability explanation, Read machine configuration and ready status are legible. The action was not invoked. Historical round browser first frame at 360×360 (JPEG `ab9cd335269049ef837dd0183f952db70f5cc43355f493bfd0d1c32e0a1be71c`). The heading ellipsizes to “Machine and…”. The compact query and two populated simulated status cards fit above the footer. The Printer row begins at the lower clip. Back and Stop remain separately visible. Interaction was not invoked in this capture. ## Browser initial 1280×720 desktop The command-authority qualification is fully visible. The simulated configuration and feature cards continue below the scroll edge. The fixed footer remains visible. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `9f725eed23c9b394389eff1a854024ffc89730944a5db3bb52a58ae1e5104634`. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
