# Laser preparation — screen design history

**Source:** [laser-preflight.yaml](laser-preflight.yaml) · ID `laser-laser-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `802daaab3219e8b9efb25b533907fb03a5d595187c0f242bc14a9ed398d3a7f9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a laser job, covering material, focus, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (40), `container` (36), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Laser preparation`, `Machine type not detected`, `Detect machine`, `Enclosure status`, `Focus`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Laser prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Laser workflow > [Prepare] Laser preparation
- Laser workflow > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Laser preparation
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Laser preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `laser-material.yaml`, `laser-focus.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [home.md](home.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1038/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1345/−601).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+51/−161).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+344/−49).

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

Catalogue case 127. The ready-profile simulation shows three clear navigation choices: Enclosure status, Focus and Choose file. At 800×480 the three centered rows are balanced. On 360 round the Focus label has a different weight and alignment from its peers; 256×144 is compact but shows three complete rows. The 640×172 two-plus-one grid has much smaller text and icons than its available tile sizes justify. Detect machine is conditional and unseen. The page is a menu, not a preparation checklist. Proposal 1: alert · revise | prepare-machine-unknown / prepare-detect | On roomy roots trial a titleless, nonclosable warning with bindings.text for the supported profile states and action_text Detect machine, events.action pushing discovery.yaml. Retain a separately sized, accessible button where the expanded action is too small or translated text exceeds the limit. Keep the same non-ready visibility on both reason and action, without hiding ordinary routes. | The alert template places its action below the message in the body column even in size small. Detect machine fits its 16-character limit but the resulting button has no documented full-row hit height. An alert cannot be assumed to be a compact inline correction. Proposal 2: panel · accept | Enclosure status / Focus / Choose file | Use a plain stretched layout with equally growing eligible children and measured minimum sizes. Preserve the effective three-row arrangement on 800 and round and the two-plus-one bar composition. Reserve the detection block before sharing remaining height; keep exits and rail position fixed. On short roots use compact padding, not reduced hit sizes. | Keeps the successful navigation hierarchy while allowing the missing-machine variant to adapt without overlap. Proposal 3: stack · accept | n6–n8 / Focus | Use consistent centered icon/caption grouping on tall choices and inline treatment where height is constrained. Refit the three buttons together, reviewing the pinned Focus font/icon sizes in each resolved root. Increase bar caption and icon sizes within common measured limits and retain the gap before the navigation band. | Makes Focus as recognizable as its peers without giving any link false completion or selection emphasis. Proposal 4: scroll_area · accept | Laser preparation | For the discovery-expanded or genuinely overflowing variants, use one vertical fill viewport with a trailing cue around the task body, keeping exits outside. Center a short group only when it fits; allow full focus reveal for every link. | Preserves legibility when the conditional block adds height without creating another page of preparation choices. Checks/uncertainties: Simulate ready, loading, error and unknown configuration, including changes while detection has focus. Verify discovery is a single deliberate navigation, not an automatic controller request or replacement for system recovery. | Check each of the three entry histories and all original pushes: laser-material.yaml, laser-focus.yaml and file-browser.yaml with file_mode=pick. Return to the originating selection, not a fabricated setup sequence. | At all four sizes inspect common page button fitting, pinned Focus declarations, actual insets, bar rails, long Enclosure status translations and round top/bottom chords. | Use touch, wheel, encoder, joystick, keyboard and two-button traversal; verify focused links reveal without activating on swipe and resize retains scroll. | The discovery-expanded view, physical minimums and full variant hierarchy are unseen. A wizard, stepper or completion checkbox would falsely suggest verified progress; no setup-completion or material-approval data is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/laser-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/laser-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/laser-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s12
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s12). Historic evidence; reconcile actual current revision before acting.

Laser preparation: The checklist marks a preparation menu. Material, focus and artwork retain their three large touch targets.

### Existing Markdown review (recorded at earlier revision) — laser-preflight.md
Source: [laser-preflight.md](../../../docs/research/screen-reviews/laser/laser-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Laser preflight Source is `examples/interface-sets/laser/laser-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `ca13f42d7f1bf19de8a5965e396bbe6bccde154316e7f5e55c7cb869567987be`). The historical title truncates. Preparation and Material fit. Enclosure begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `9f5a4ecbe2f4965f17b7258474fe6e4e57016c400b2cb37c75ff2163919620ad` for laser. The initial viewport is byte-identical to the frame documented in the [universal-small laser-preflight review](../universal-small/laser-preflight.md). Interaction is tracked separately. Historical desktop Laser browser replay JPEG SHA-256 `cdd9b2180c36e5b498f49ea7049f44bf84edc29986d9a79424b91abcdf127feb`. Historical heading repeats. All three preparation cards and four destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S5 actual operator navigation
Read-only synthetic laser, esp-round; staged YAML SHA-256 802daaab3219e8b9efb25b533907fb03a5d595187c0f242bc14a9ed398d3a7f9. R13-S5-F2: Preparation has Enclosure status, Focus and Choose file; the title wraps cleanly.; R13-S5-F4: Back restores Enclosure status selection.; R13-S5-F6: Back restores Focus selection.. See docs/research/shift-notes.html#ref-R13-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R17 astra-126-3: isolated comparison
Remove the isolated large Focus icon/font pins and center peer contents on bar; preserve all route and guard behavior. 3/3 matching static pairs. Intentional unchanged round layout; existing Focus icon and caption still inconsistent, not solved by this slice. Consistent stacked centered icons, but labels remain very small. Enclosure, Focus and Choose file still fit in their original rows. Need a measured larger common font trial. Removing isolated Focus pins yields consistent inline icon/caption composition with the other two choices. All three labels fit. No production change or workflow approval. Baseline `802daaab3219e8b9efb25b533907fb03a5d595187c0f242bc14a9ed398d3a7f9`; draft `fead62dc6fd248bab11d830baed6db4d66d9daf68a13989baa977f9e007bbc1a`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-126-3).

### 2026-12-25 · R21 R21-S9 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 802daaab3219e8b9efb25b533907fb03a5d595187c0f242bc14a9ed398d3a7f9. R21-S9-F2: Laser preparation.; R21-S9-F5: Back to preparation.. See docs/research/shift-notes.html#ref-R21-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S10 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 802daaab3219e8b9efb25b533907fb03a5d595187c0f242bc14a9ed398d3a7f9. R21-S10-F2: Preparation.; R21-S10-F5: Preparation.. See docs/research/shift-notes.html#ref-R21-S10, exact trace and actual capture. No production change or physical qualification.
