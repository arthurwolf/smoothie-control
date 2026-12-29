# Stock and workholding — screen design history

**Source:** [stock.yaml](stock.yaml) · ID `universal-small-stock` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `926198cdc43e7b323a6a94a9d1a0a943cebefceeb0d2d599baa93eab5dfce819` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of stock and workholding setup for a milling job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (36), `back` (7), `text` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Stock and workholding`, `Homing`, `Tools`, `Work origin`, `Probe`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Stock setup`, `Stock`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- No route found: no on-screen link in the current interface leads here.

Outgoing authored navigation targets (sample): `homing.yaml`, `tools.yaml`, `work-offset.yaml`, `probe.yaml`, `jobs.yaml`, `stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1158/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3238/−324).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+333/−2513).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+21/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+46/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+27/−13).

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

Catalogue case 449. The supplied route inventory explicitly finds no on-screen link to Stock and workholding. Treat these as direct-entry simulations, not evidence of a usable milling journey. The 800×480 version has five complete, large, left-aligned links. The 360 Stock setup version fits five rows and both lower-chord exits. The 256×144 layout has two pairs plus Choose file; 640×172 has three then two, with small captions in broad tiles. This is only a navigation hub: its source contains no stock dimensions, material notes, fixture measurements or workholding control. The historical textarea proposal has no data binding, storage contract or operator editing task to support it. Proposal 1: panel · revise | Homing | First audit the local milling and preparation routes, aliases, saved links and any host-created entry. Do not add a new stock detour merely to expose these links. If this destination must remain, compare a plain measured two-column 800 trial with the existing list; preserve full-width compact variants where needed, removing hidden Probe's basis and balancing four/five visible entries. Keep all original verbs and push semantics. | No entry path or unique stock-specific decision has been established. Reworking a disconnected menu or adding it to Milling preparation could lengthen an existing usable path. A panel alone will not resolve the optional Probe row. Proposal 2: stack · accept | Work origin | Use stretch-aligned row stacks with small gaps, equal child grow and zero basis for paired peers. Center symbol and caption together in tall tiles; remeasure the 640 bar's common button fit rather than pinning tiny labels. Keep the exit rail outside. | Improves target balance without the extra chrome of cards. Proposal 3: heading · revise | Stock and workholding | Retain the current task title and rotated Stock rail. Where a verified entry exists, match its asset and terminology to the destination and provide an accessible full name. Use a heading only if comparison demonstrates improved translated title fit or structure without consuming the first action. | The title is already centered with the stock symbol and has appropriate shorter variants. heading does not support rotated text or a short_text prop, and switching to it alone provides no demonstrated gain. Checks/uncertainties: Verify whether direct entry, a saved destination or any conditional route legitimately reaches this screen. Check no-history Back behavior separately from an ordinary push; do not invent a caller. | Test Probe true and false with the original homing.yaml, tools.yaml, work-offset.yaml, probe.yaml and jobs.yaml file_mode pick targets. All must remain navigation only, without automatic homing, origin changes, selection or start. | Compare the four sizes and variant boundaries, including 12/14 and 16/23 pinned overrides, full button labels, centered tall groups, mirrored text and fixed exit access. Exercise touch, keyboard, encoder, joystick and two-button focus, return and resize. | No established operator entry or unique stock workflow is shown. The appropriate disposition of this orphaned menu, actual compact hit areas and any future stock data contract require separate evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/stock.yaml 7 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/stock.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/stock.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/stock.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #saved19
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved19). Historic evidence; reconcile actual current revision before acting.

Stock setup: Larger labels make each of the five rows easier to identify without splitting the menu.

### Existing Markdown review (recorded at earlier revision) — stock.md
Source: [stock.md](../../../docs/research/screen-reviews/universal-small/stock.md). Historic evidence; reconcile actual current revision before acting.

# Stock Source is `examples/interface-sets/universal-small/stock.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `65fa678f754822c5bd01f84cdea38b55027788f155c7b775868ce1ae0f2d0dbd`). The historical title truncates. All five workholding links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `a7605a1bcc7ff36f0faf8f741817cb861813253410736a6c4aea00c1cc9e5bfe` for universal-small. All five workholding destinations and both footer actions fit. The body uses the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d1d5a164c4bd3e46627a3c2171d017112958ccaf01588f79dcfd6e93cc0d4525` for universal-small. All five stock and workholding destinations fit above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
