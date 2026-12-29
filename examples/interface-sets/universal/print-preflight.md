# Print preparation — screen design history

**Source:** [print-preflight.yaml](print-preflight.yaml) · ID `universal-print-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e47bd1be66a16dedf25430a82be3710dbf3b252a110c61663cc62dc58aadb76e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a 3D print, covering filament, temperatures and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (40), `container` (36), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Print preparation`, `Machine type not detected`, `Detect machine`, `Filament`, `Temperatures`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Print prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Print preparation
- Machine dashboard > [Tasks] Choose operation > [Printing] Print preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Print preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `filament.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1536/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2605/−678).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+309/−2065).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−15).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+31/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+355/−50).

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

Catalogue case 498. The 800×480 example makes Temperatures the only stacked icon-caption button; the circle and 144p examples give that caption lighter typography than its two peers. At 640×172 all three names are tiny in a 2+1 arrangement with a wide file strip. The direct Filament, Temperatures and Choose file routes are appropriate. A checklist or wizard would misrepresent access as preparation completion, and no temperature value should be fabricated merely to add a thermal component to this menu. Proposal 1: panel · revise | Filament / Temperatures / Choose file | Keep the existing three vertical peers on the circle, micro and roomy roots, normalizing the actual button roles and pinning only when measured necessary. Trial three explicit equal-width, centered bar choices with sufficient label and icon clearance, reflowing visible choices after filtering. Preserve the existing extruder and heated-bed conditions and the printer session/epoch visit write. Only bypass an audited stable file-only entry if the same valid visit semantics and history are preserved; otherwise center the meaningful fallback. | Equal growth cannot fix an internal button type-role difference, and removing a file-only route without examining the session.last_preparation write risks losing or falsely recording visit context. Proposal 2: alert · revise | prepare-machine-unknown / prepare-detect | Use one small nonclosable warning with status-appropriate text and events.action pushing discovery.yaml when bounds allow. Retain the ordinary Detect machine button if the action is too long or too small. Keep it under the exact non-ready condition, without changing file or thermal guards or issuing an automatic query. | The 16-character alert action and caption-sized small expansion do not guarantee adequate independent touch targets. Profile waiting and failed reads are different states. Proposal 3: scroll_area · accept | Print preparation | Provide one vertical body viewport when the alert or translated actions exceed the available height; avoid an additional scrolling panel, keep shell actions fixed and reveal focused choices fully. | Keeps the file picker reachable without shrinking every row to fit detection information. Checks/uncertainties: Check extruder-only, bed-only, both, neither, multi-role and profile error/loading transitions via Home Tasks, operation chooser and preparation library. Bed-only must not expose Filament. | Trace the local filament, shared temperature-alt and controller-files with file_mode:pick pushes by their actual variant IDs. Confirm no heating, E movement or job start on menu activation. | Compare common weights, icon fitting, 360 lower chords and fixed shell hits in both themes. Test touch and physical focus through any overflow, including detection and first/last action, return and resize. | Verify one Back to meaningful caller, unchanged last_preparation timing and no replay after connection recovery. | Only the three-choice fixture is shown. The source of the unusual Temperatures weight, exact lifecycle trigger and file-only bypass safety remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/print-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/print-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/print-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #print-preflight-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#print-preflight-0-2). Historic evidence; reconcile actual current revision before acting.

Make print readiness readable at a glance: Layout changes · icon stack, text align Compact the large layout’s State and Progress into horizontal label/value pairs, retaining the full width for the job filename and exposing more navigation without shrinking preparation actions. Center the round display’s three icon-and-label groups. On the narrow portrait display, use smaller button lettering and stacked icons to recover space for the visibly truncated Filament preparation label. Increase separation around the compact rectangular menu and footer. Preserve the clean standard panels, micro landscape rail and short inline rows. The narrow label and round edges still need rendered verification. Unpictured compact variants remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, including its compact fallback. Verify rail continuity against companion destinations and confirm live job refresh separately.

### Historical comparison or proposal — astra-screen-design.html #print-preflight-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#print-preflight-0-3). Historic evidence; reconcile actual current revision before acting.

Make print readiness readable at a glance: Layout changes · icon stack, text role Compact the large layout’s State and Progress into horizontal label/value pairs, retaining the full width for the job filename and exposing more navigation without shrinking preparation actions. Center the round display’s three icon-and-label groups. On the narrow portrait display, use smaller button lettering and stacked icons to recover space for the visibly truncated Filament preparation label. Increase separation around the compact rectangular menu and footer. Preserve the clean standard panels, micro landscape rail and short inline rows. The narrow label and round edges still need rendered verification. Unpictured compact variants remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, including its compact fallback. Verify rail continuity against companion destinations and confirm live job refresh separately.

### Existing Markdown review (recorded at earlier revision) — print-preflight.md
Source: [print-preflight.md](../../../docs/research/screen-reviews/universal/print-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Print preflight Source is `examples/interface-sets/universal/print-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `0322561ee64e15bbb3cf4e30aacbd072308d48631bcaa8e492adef97af03ae22`). Preparation and Build surface fit. Material path begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `bc86a9c9bd091aadae121708ccea1ea3f86880308ed4b4a06fdef0eefe84f032`. Historical title repeats. Build surface guidance fits. Historical desktop Universal browser replay JPEG SHA-256 `c57d8aac004b7deacfc4f0ce489bfa403388934c9faf7146e6019ea2d18a17a7`. Three preparation cards and four links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
