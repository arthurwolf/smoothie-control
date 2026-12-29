# Motion and coordinates — screen design history

**Source:** [coordinate-center.yaml](coordinate-center.yaml) · ID `universal-coordinate-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6e9f781d39c49b09a3009ff50a92ac49c212c8b6664bb8042b5327a2417c0c04` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu grouping everything about positioning, such as jogging, homing, axis readings, work coordinates and Z offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (43), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Motion and coordinates`, `Jog X`, `Reference`, `Axis positions`, `Select work system`, `Home Z offset`, `Back`, `Stop`, `Work system`, `Motion`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/homing.yaml`, `axis-info.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `z-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1900/−206).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+81/−230).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+37/−37).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+95/−22).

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

Catalogue case 468. At 256×144 the Work system button visibly ends as Work syst… beside a much wider Axis positions cell. That is an internal label-fit defect rather than a scroll boundary. The 800×480 2+2+1 grid and 360 list look balanced; 640×172 has spare room within the 3+2 grid for larger centered labels. The task is to choose a destination, not select a motion mode or jog immediately. A menu_link's fixed icon/marker overhead would worsen the narrow cell; tabs or a stateful navigation rail are not equivalent to these independent pushes. Proposal 1: panel · revise | n6–n10 | Use a plain filling column with explicit stretch row stacks or measured wrap widths for the 2+2+1 and 3+2 layouts. At 256 give Axis positions and Work system equal useful width, with small gaps and no redundant inner padding. When configured X is absent, reflow the remaining four destinations into two peer rows on rectangles; retain the round single-column order. Keep the exact X presence check and pure-lathe radial caption, and use a single vertical scroll owner only for genuine overflow. | Panel wrap and equal growth alone do not specify how many items form each row. The panel also defaults to clipping, and the accessible title/axis binding is not uniform across variants. Proposal 2: stack · accept | Axis positions / Work system | At 256×144 use a horizontal stack with small gap and equal grow:1, basis:0 peers; retain the short Work system caption and remeasure both icons and labels together. At 640×172 center icon-caption units and refit the common page role without moving the rail. Let overflow use a single continuous body viewport if translations require it. | Recovers the missing work-system word and uses existing bar height instead of abbreviating every action. Checks/uncertainties: Compare configured X, null axis map, remapped X, missing X, pure lathe and hybrid machine profiles at all four sizes and relevant boundaries. Ensure no Y or new jog command is introduced. | Measure the longest translated work-system name, common peer typography, icon bounds and input badge gutters. Verify the compact node n8 is resolved by its work-offset action rather than the desktop n8 Axis positions identity. | Verify push targets for shared jog-axis with axis:x, shared homing, local axis-info, shared work-offset and local z-offset. Stop opens the shared confirmation. Exercise touch, wheel, keyboard, joystick, encoder and two-button focus and Back without machine requests. | The four-link filtered shape and physical target sizes are not shown; the cause of unequal micro cell widths needs the actual resolved parent layout.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #coordinate-center-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-center-0-0). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Now fully in view — Home Z offset Motion and coordinates is a destination picker. Keep Jog, Reference axes, Axis positions and the work coordinate selector easy to distinguish, with Home Z offset visible where configured and Back and Stop fixed. Tighten the five-action square lists so the last destination clears the footer. Release the portrait height caps that leave nearly half the narrow display empty. On 144p and short rectangular variants, give Work coordinate system more horizontal space than its shorter neighbour. Center the icon and label together on large grid tiles, including the full-width offset action. Keep the clean round layouts, four-action square and landscape action rails unchanged. In Universal Large, compact the action gaps and place Progress beside its reading while retaining independent scrolling. The narrow portrait label may still truncate, and the unequal micro-panel columns need confirmation with the actual font. Unpictured roots, conditional states, focus reveal, rail continuity between destinations and the largest resolutions remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No navigation, readings or bindings change.

### Historical comparison or proposal — astra-screen-design.html #coordinate-center-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-center-0-1). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Layout changes · text align Motion and coordinates is a destination picker. Keep Jog, Reference axes, Axis positions and the work coordinate selector easy to distinguish, with Home Z offset visible where configured and Back and Stop fixed. Tighten the five-action square lists so the last destination clears the footer. Release the portrait height caps that leave nearly half the narrow display empty. On 144p and short rectangular variants, give Work coordinate system more horizontal space than its shorter neighbour. Center the icon and label together on large grid tiles, including the full-width offset action. Keep the clean round layouts, four-action square and landscape action rails unchanged. In Universal Large, compact the action gaps and place Progress beside its reading while retaining independent scrolling. The narrow portrait label may still truncate, and the unequal micro-panel columns need confirmation with the actual font. Unpictured roots, conditional states, focus reveal, rail continuity between destinations and the largest resolutions remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No navigation, readings or bindings change.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../docs/research/screen-reviews/universal/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

# Universal coordinate center ## Browser initial 256×144 All five destination labels fit above the fixed footer. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `5cc588a1e0f5e937cae27136eb1c6305370843658cce40f54acaca80e1b5e57e`. ## Browser initial 1280×720 desktop All five navigation items fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `e07eba1fee08c7d8ac7a2525290063b1ca355898a8548290e9083ccc8b9f03a9`. ## Browser initial 360×360 round The two-line title is complete. Three links fit initially and the remaining links are scrollable. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `b38af0ac13c2ef18198861eb6a7cbbc01a4a98754571bd98622dafafb21c42f8`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
