# Print preparation — screen design history

**Source:** [print-preflight.yaml](print-preflight.yaml) · ID `machine-v1-common-print-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `00b0ee055bac358de5c952c786e43e874a081032b02cda15a0b0924f525b0094` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a 3D print, covering filament, temperatures and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (40), `container` (36), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Print preparation`, `Machine type not detected`, `Detect machine`, `Filament`, `Temperatures`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Print prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Marlin: Info screen > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Print preparation
- Prusa: Home > [More controls] More controls > [All preparation] Prepare machine > [Preparation] Print preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `shared/machine-v1/common/filament.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

Shared body for 3 explicit aliases: [marlin/print-preflight.yaml](../../../interface-sets/marlin/print-preflight.md), [prusa/print-preflight.yaml](../../../interface-sets/prusa/print-preflight.md), [smoothie-glcd/print-preflight.yaml](../../../interface-sets/smoothie-glcd/print-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1711/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−15).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+31/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+345/−49).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 202. All three links fit in every simulated ready view. On 800×480 Temperatures alone uses a much larger stacked thermometer and a taller row; the other two are inline. At 360 the temperature caption has a different weight. The 256×144 list is readable but compact; the 640×172 two-plus-one layout has tiny left-aligned symbols and captions in tall cells. The page offers independent Filament, Temperatures and file choice routes, not proof of print readiness. Proposal 1: stack · accept | n6–n8 / Choose file | Use stretch stacks with equal growing action cells and measured gaps. Center icon and text together on 800×480 and round; fit all three to one common text role, revisiting the isolated Temperatures override. On 640×172 retain the two-plus-one structure but enlarge and center captions; use inline symbols on 256×144. Filter whole rows when hidden. For ready profiles with only Choose file, audit a direct safe push to controller-files.yaml with file_mode: pick, omitting redundant history only if the page has no other state or prerequisite. | Reduces visual bias and retains a recognizable file-selection action; bypass saves a tap only in the genuinely single-link case. Proposal 2: alert · revise | prepare-machine-unknown / prepare-detect | Use a titleless small tonal alert with closable:false and an explicit status-specific text binding, visible under the current non-ready predicate. Wire action_text:Detect machine and events.action to the package-relative discovery.yaml push. Where the embedded action cannot meet measured minimums, retain the original separate discovery button. Let the body scroll continuously when detection adds height. | Small alert still reserves padding, a message and an action below it; the action has no explicit minimum hit height in the expansion. Non-ready configuration does not imply disconnection. Checks/uncertainties: Confirm the three push actions across Marlin, Prusa and GLCD: shared filament, temperature-alt and controller-files with file_mode:pick. Selection must not start a job. | Test extruder+bed, extruder only, bed only, neither, loading, unknown and error. Only bypass a ready, truly single safe file-picker link after checking lifecycle, guards, direct entry, alias resolution and one-Back restoration. | Compare 800 and bar equal-growth rows, translated Temperatures, hidden peers and round edge clearance. Keep shell targets stable during filtering. | Verify touch drag versus activation, keyboard/encoder focus order, detection return, resize and restored selection from Prepare and All tasks. | The non-ready branch, actual bypass infrastructure and selected file flow are unseen. Historical badge, chip, checkbox, segmented-control, progress_steps and wizard proposals have no supported readiness flags or ordered progression here. Retain useful navigation rather than inventing completion indicators.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/print-preflight.yaml: 2.41-inch marlin/print-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/print-preflight.yaml: 2.41-inch prusa/print-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/print-preflight.yaml: 2.41-inch smoothie-glcd/print-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/print-preflight.yaml: 1.85-inch round marlin/print-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/print-preflight.yaml: 1.85-inch round prusa/print-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/print-preflight.yaml: 1.85-inch round smoothie-glcd/print-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/print-preflight.yaml: 3.49-inch bar, portrait marlin/print-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/print-preflight.yaml: 3.49-inch bar, portrait prusa/print-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/print-preflight.yaml: 3.49-inch bar, portrait smoothie-glcd/print-preflight.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — print-preflight.md
Source: [print-preflight.md](../../../../docs/research/screen-reviews/marlin/print-preflight.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/print-preflight.yaml: # Print preparation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0b0c90ca64bc95229aeb9feabc86423c8dba3039acb8367917fddd916ad858e9`). The first checklist card fits, the second continues at the scroll boundary, and the header hides its distinguishing word. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e8a9bc5c427aa2c3aefcc12bef017e97b2bf74c5e8b51bbcbc7d83af56d0c5ec` for marlin. The historical header and first card repeat Print preparation. Three preparation steps and four destinations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e5e0cd7b189e9bb756bbbfd13ff3a0dc82346eaaea4db9a0e878f02501d61758` for marlin. The historical title repeats. The introductory note and Build surface check fit. The next card begins at the scroll edge. No control was activated.

### Existing Markdown review (recorded at earlier revision) — print-preflight.md
Source: [print-preflight.md](../../../../docs/research/screen-reviews/prusa/print-preflight.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/print-preflight.yaml: # Print preparation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `323d51e5e607ebabd188f36274ff1a4dafceafc6457e4003e15d12e1a311ada8`). The first checklist card fits, the second continues at the scroll boundary, and the header hides its distinguishing word. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e8a9bc5c427aa2c3aefcc12bef017e97b2bf74c5e8b51bbcbc7d83af56d0c5ec` for prusa. The historical header and first card repeat Print preparation. Three preparation steps and four destinations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `000f7560d1e0dddc9c4ea111c4ad4bc67089fc8ec5448527ca7e112c02f2902c` for prusa. The historical title repeats. The introductory note and Build surface check fit. The next card begins at the scroll edge. No control was activated.

### Existing Markdown review (recorded at earlier revision) — print-preflight.md
Source: [print-preflight.md](../../../../docs/research/screen-reviews/smoothie-glcd/print-preflight.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/print-preflight.yaml: # Print preparation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `792a6622edb29dad3212e96034e72c4bf54464b1bde9e8e7167acddb898fd534`). The first checklist card fits, the second continues at the scroll boundary, and the header hides its distinguishing word. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e8a9bc5c427aa2c3aefcc12bef017e97b2bf74c5e8b51bbcbc7d83af56d0c5ec` for smoothie-glcd. The historical header and first card repeat Print preparation. Three preparation steps and four destinations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `70e33cab3dbdd81e7aa2eeef513f8206e7bdf3b38152703c90d1694fab593fb5` for smoothie-glcd. The historical title repeats. The introductory note and Build surface check fit. The next card begins at the scroll edge. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
