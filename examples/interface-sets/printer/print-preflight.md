# Print preparation — screen design history

**Source:** [print-preflight.yaml](print-preflight.yaml) · ID `printer-print-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5ac3ee9c842e92444f44cc9e3936b4b59da42765aff7d69295128ed591f1c628` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a 3D print, covering filament, temperatures and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (40), `container` (36), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Print preparation`, `Machine type not detected`, `Detect machine`, `Filament`, `Temperatures`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Print prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Printer dashboard > [Prepare] Print preparation
- Printer dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Print preparation
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Print preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `shared/machine-v1/common/filament.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1044/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1370/−599).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+66/−176).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−15).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+31/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+346/−49).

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

Catalogue case 247. The 800×480 preparation menu offers three generous rows, but Temperatures stacks its icon while Filament and Choose file are inline. On the 360 circle all three fit, with inconsistent type emphasis. The 256×144 list is compact and clear. The 640×172 bar uses two upper tiles and one wide lower tile with small left-anchored contents. These are independent links, not mandatory preparation stages; a wizard, checkbox, stepper or progress indicator would invent completion state. Proposal 1: stack · accept | n6/n7/n8 and compact equivalents | Use a stretched stack with equal growth for visible peer choices and centered icon-caption groups. At 800×480 fit the three as consistent inline rows or similarly sized stacked tiles using the page-wide rule. At 640×172 center and enlarge the two upper groups and lower Choose file; retain aligned micro rows and round chord insets. Re-evaluate pinned Temperatures sizes alongside all peers. | Uses existing space for the distinguishing labels without adding icons or reducing touch areas. Proposal 2: alert · revise | prepare-machine-unknown/prepare-detect | Use distinct loading, error and unavailable messages based on the actual profile status. On fitting roots use a nonclosable titleless alert with action_text:Detect machine and events.action pushing discovery.yaml; retain the separate centered button where the expanded action is too small. Preserve the existing non-ready predicate and independent Filament, Temperatures and Choose file gates. Evaluate a ready-only singleton bypass at each verified caller, not when discovery or meaningful state remains. | An alert action is rendered below its message in the body column, even at small size; it is not guaranteed a comfortable target or a side-by-side layout. A non-ready profile need not be a failure. Proposal 3: scroll_area · accept | prepare-detect and preparation links | Use one continuous body viewport only when the conditional content overflows, outside fixed Back/Home/Stop. Center short groups but start overflowing groups at the top. | Retains readable tasks on micro panels even when detection is needed. Checks/uncertainties: Check extruder-only, bed-only, both, neither, profile loading/error and partially populated profiles. No empty upper row or stranded peer when a link disappears. | Use page-wide fitting including the 29/42 and 13/18 Temperatures overrides, full translated names, theme contrast, key gutters, circle chords and actual touch bounds. Compare centered bar groups against current inline micro rows. | Verify each original push, shared filament and temperature routes, file_mode:pick and discovery. No automatic detection, loading, heating or starting. Check whether the filament destination actually provides guarded load/unload before suggesting additions here. | Traverse overflowing conditional rows with swipe, wheel, keyboard, joystick, encoder and buttons. Back must return to the dashboard, preparation library or preparation caller with history and focus intact. | Only the populated idle menu is shown. Discovery behavior, singleton history, adaptive input handling and downstream filament controls are not demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/print-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/print-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/print-preflight.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — print-preflight.md
Source: [print-preflight.md](../../../docs/research/screen-reviews/printer/print-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Print preflight Source is `examples/interface-sets/printer/print-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `ed2d96f997b999807f29d7e8fb212ea61e64b9433d64295714ea409fd872aa25`). Preparation and Build surface fit. Material path begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `44aa4c45456ee806136b0b0df29ee56b3fc9cad38b03b993ae721ea0717ab7e1`. Historical title repeats. The build-surface inspection fits. Historical desktop Printer browser replay JPEG SHA-256 `c57d8aac004b7deacfc4f0ce489bfa403388934c9faf7146e6019ea2d18a17a7`. Historical heading repeats. Three guidance steps and four links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R24 astra-246-1: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Temperatures now shares the bold inline peer treatment; no caption or chord loss observed. Centered stacks are more consistent but still use tiny text/icons inside large targets; reject as a final fit improvement. Temperatures now uses the same scale and inline placement as Filament and Choose file, and all three labels fit. No production change or workflow approval. Baseline `5ac3ee9c842e92444f44cc9e3936b4b59da42765aff7d69295128ed591f1c628`; draft `321f585031396b242b545aa2830d49976ee3c853592abff8bb3e2dfca36e6d42`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-246-1).

### 2026-12-25 · R25 R25-S1 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 5ac3ee9c842e92444f44cc9e3936b4b59da42765aff7d69295128ed591f1c628. R25-S1-F2: Preparation offers Filament, Temperatures, Choose file.; R25-S1-F9: Back to preparation with Temperatures focus.. See docs/research/shift-notes.html#ref-R25-S1, exact trace and actual capture. No production change or physical qualification.
