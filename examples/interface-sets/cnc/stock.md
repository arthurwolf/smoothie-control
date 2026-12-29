# Stock and workholding — screen design history

**Source:** [stock.yaml](stock.yaml) · ID `cnc-stock` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8a830998974ed4f125ef377818f5009b5c07338f8715afdb5be45e70e4d95231` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of stock and workholding setup for a milling job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (43), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Stock and workholding`, `Homing`, `Tools`, `Work origin`, `Probe`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Stock setup`, `Stock`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- No route found: no on-screen link in the current interface leads here.

Outgoing authored navigation targets (sample): `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+669/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1908/−257).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+82/−231).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−39).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+61/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+32/−18).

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

Catalogue case 100. The notes explicitly report no on-screen route to Stock and workholding. This is a five-destination launcher, not stock geometry entry or a workholding record. At 800×480 a balanced 2×2 preparation grid is followed by a full-width, left-aligned Choose file; the latter looks disproportionately important. The round column already fits five full choices. The 256×144 grid fits tightly, while 640×172 has three upper and two lower actions. Only Probe is conditionally visible. Proposal 1: stack · accept | n6–n10; compact n5–n9 | Before exposing this destination, determine whether it is needed alongside CNC preparation; do not add a duplicate menu by default. For retained roots use stretch-aligned row stacks with equal-growth peers, visible insets and centered icon-caption groups on tall actions. On 800 keep two setup rows and a more compact centered Choose file. On the bar and micro let remaining peers share space when Probe is hidden. Keep the round column. | Improves balance and profile adaptation without inventing a stock editor or changing the file-selection task. Checks/uncertainties: Establish whether saved shortcuts, direct entry, package links or another profile reach this destination before considering exposing, redirecting or removing it. Compare with actual CNC preparation rather than adding a duplicate Home route. | Check both probe states. At 800 and micro let Work origin use available width when its peer is absent; on the bar preserve meaningful order without a blank cell. Keep the round list inset from the chords. | Verify Homing→shared common homing, Tools→motion/tools, Work origin→motion/work-offset, Probe→common/probe and Choose file→file-browser with file_mode=pick. None should home, change tools, zero, probe or start directly. | Compare common caption sizes, pressed and focused states, translations, mirrored layout, touch edge hits and physical traversal. Verify Back with and without a caller, Home and Stop confirmation navigation. | The direct renders do not establish an operator journey or whether the screen duplicates current milling preparation. The historical textarea proposal here and on tool detail lacks a stored note field, persistence or editing task; adding it would invent functionality. No stock dimensions or workholding telemetry are supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/stock.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/stock.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/stock.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s16
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s16). Historic evidence; reconcile actual current revision before acting.

Stock and workholding: A box identifies the stock itself. The tools symbol remains on the tool destination, so the two no longer look interchangeable.

### Existing Markdown review (recorded at earlier revision) — stock.md
Source: [stock.md](../../../docs/research/screen-reviews/cnc/stock.md). Historic evidence; reconcile actual current revision before acting.

# Stock and workholding Historical initial browser replay of `stock.yaml` through the synthetic CNC profile. The [capture matrix](browser-capture-matrix-2.md) identifies the original default-theme scenes at 256×144, 360×360 round and 1280×720. The main links fit at both rectangular sizes. Round truncates the title and the old scroll marker interferes with Inspect probe. Verify access to Choose program and return at round size. Other themes, native rendering and physical input remain open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
