# Preparation library — screen design history

**Source:** [preflight-center.yaml](preflight-center.yaml) · ID `universal-preflight-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `41701dfd955970dc48801ac2a8613b7902a641cdd76ad27598c113798bc8d3c9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of the preparation screens for each machine type.

- Root kind: `container`.
- Component/node kinds in current source: `button` (80), `navigate` (70), `container` (40), `text` (20), `back` (10), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Preparation library`, `Waiting for the machine profile.`, `Available tools`, `Print preparation`, `Milling preparation`, `Laser preparation`, `Drawing preparation`, `Turning preparation`, `Back`, `Stop`, `Prepare`, `Prep library`, `Print setup`, `Milling setup`, `Laser setup`, `Drawing setup`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 42}`; `{"shape": "round", "min_height": 480, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Preparation library
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Preparation library

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+681/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2912/−153).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+87/−271).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+95/−84).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+72/−31).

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

Catalogue case 496. The 800×480 and 360 views already have five balanced labeled preparation links, but identical clipboard symbols add little distinction. At 256×144 the five shallow rows fit visually; at 640×172 they occupy five tiny full-width strips. A small number of distinct task links is best kept direct. Historical navigation stepper, wizard and progress components would falsely imply an ordered sequence across machine types. The ready-empty fallback is meaningful and should not be mistaken for the singleton preflight case. Proposal 1: panel · revise | n8–n12 / Print preparation through Turning preparation | Retain the 800 list and round geometry as baselines. At 640 trial explicitly measured rows of two growing peers with compact setup labels and a balanced final item. At 144p retain the ordered list with usable minima and continuous overflow if necessary. Use verified task-specific symbols and a consistent page fit. Bypass only a stable single safe operation at an audited caller while preserving destination state and one Back. | Blindly preserving five complete 144p rows may force poor touch targets. A wrapping panel has no fixed column-count property. Single-operation shortcuts may already exist in callers, and a live profile change must not redirect. Proposal 2: empty_state · accept | No operations reported / Available tools | In the ready-with-zero branch show a centered small empty_state with title No operations reported and an Available tools action preserving the extensions route. Retain this explanatory view rather than auto-following the fallback. Audit returns from extensions to Prepare machine and this library for cycles. | Identifies the absence of preparation choices and prevents a misleading automatic navigation loop. Proposal 3: alert · accept | n6 | For a profile read error show a small nonclosable error alert with concise text, retaining the preparation title and exits and no unverified retry command. | Separates detection failure from genuinely unsupported operations. Proposal 4: label · revise | Preparation library | Use measured centered foreground text for waiting or a centered intrinsic-width label; reserve Reading machine profile for confirmed loading. Retain separate error and ready-with-zero branches. Resolve node identities per actual root, particularly the variant where n6 is Available tools. | The label template does not force centered text, and unknown profile state is not proof that a read is actively progressing. Proposal 5: scroll_area · accept | Prep library | When the ordered actions exceed the body use a single continuous viewport with focus reveal and a visible affordance; keep the navigation shell fixed. | Retains target size and readable names across translations without paging. Checks/uncertainties: Exercise all five exclusive operations, multiple ready flags, no flags, loading, error, unknown and controller profile replacement. Verify original print/milling/laser/drawing/turning preflight pushes and no automatic machine request. | Trace the Settings and More controls entry histories; check extensions → Prepare machine → library for navigation cycles and never automatically follow the explanatory fallback. | Inspect long captions, theme contrast, controller key hints and adjacent hits, especially micro. Test swipe, mouse wheel and all supported physical focus paths to Turning preparation, activation, Back and preserved scroll on resize. | The five-role example does not demonstrate the actual zero or singleton layouts, available task-specific assets or whether each caller already bypasses a one-choice library.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/preflight-center.yaml 5 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/preflight-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/preflight-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/preflight-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #preflight-center-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preflight-center-0-2). Historic evidence; reconcile actual current revision before acting.

Five preparations in one glance: Turning preparation · 166 × 60 → 166 × 110 px Make the preparation type the immediate decision, with Back and Stop always available. Tighter row spacing and modestly lower minimum heights bring Turning into view on the 360-pixel square and both 800 × 480 layouts. Taller panels gain evenly expanding choices instead of unused space above the footer. The narrow portrait uses smaller, consistently stacked labels to recover Drawing preparation and exploit its spare height. Center the Large state reading while retaining job and progress context. Preserve the clean small square, pictured round display, 144p layout and landscape action rail. Unpictured short rectangles receive smaller row minima, and larger round layouts gain taller choices. Other unpictured round variants retain their conservative geometry pending edge checks. Verify conditional profile and tool states, narrow-label fit, focus reveal, round edges and companion rail frames after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress wording and bindings remain unchanged.

### Historical comparison or proposal — astra-screen-design.html #preflight-center-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preflight-center-0-0). Historic evidence; reconcile actual current revision before acting.

Five preparations in one glance: Now fully in view — Turning preparation Make the preparation type the immediate decision, with Back and Stop always available. Tighter row spacing and modestly lower minimum heights bring Turning into view on the 360-pixel square and both 800 × 480 layouts. Taller panels gain evenly expanding choices instead of unused space above the footer. The narrow portrait uses smaller, consistently stacked labels to recover Drawing preparation and exploit its spare height. Center the Large state reading while retaining job and progress context. Preserve the clean small square, pictured round display, 144p layout and landscape action rail. Unpictured short rectangles receive smaller row minima, and larger round layouts gain taller choices. Other unpictured round variants retain their conservative geometry pending edge checks. Verify conditional profile and tool states, narrow-label fit, focus reveal, round edges and companion rail frames after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress wording and bindings remain unchanged.

### Historical comparison or proposal — astra-screen-design.html #preflight-center-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preflight-center-0-1). Historic evidence; reconcile actual current revision before acting.

Five preparations in one glance: Now fully in view — Turning preparation Make the preparation type the immediate decision, with Back and Stop always available. Tighter row spacing and modestly lower minimum heights bring Turning into view on the 360-pixel square and both 800 × 480 layouts. Taller panels gain evenly expanding choices instead of unused space above the footer. The narrow portrait uses smaller, consistently stacked labels to recover Drawing preparation and exploit its spare height. Center the Large state reading while retaining job and progress context. Preserve the clean small square, pictured round display, 144p layout and landscape action rail. Unpictured short rectangles receive smaller row minima, and larger round layouts gain taller choices. Other unpictured round variants retain their conservative geometry pending edge checks. Verify conditional profile and tool states, narrow-label fit, focus reveal, round edges and companion rail frames after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress wording and bindings remain unchanged.

### Existing Markdown review (recorded at earlier revision) — preflight-center.md
Source: [preflight-center.md](../../../docs/research/screen-reviews/universal/preflight-center.md). Historic evidence; reconcile actual current revision before acting.

# Preflight center Source is `examples/interface-sets/universal/preflight-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f9a5162d1790b697930607e03511b743c4c5966e7846aeca9946e57f00ffc530`). Print, Milling and Laser preparation fit. Other processes need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `8d8d34a03dc3c509c17ef18a80b92f0f84900e9b38639a4d7126f1847f7e20a1`. All five preparation links fit. Historical desktop Universal browser replay JPEG SHA-256 `38e4efd7e34c442fc4b328a390b076d131907a0cf49d4b708f725a1b1636edaa`. Five preparation links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
