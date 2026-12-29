# Milling preparation — screen design history

**Source:** [milling-preflight.yaml](milling-preflight.yaml) · ID `cnc-milling-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a milling or routing job, covering homing, origin, tool and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (40), `container` (36), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Milling preparation`, `Machine type not detected`, `Detect machine`, `Reference`, `Select work system`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Mill prep`, `Milling prep`, `Work system`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC operating modes > [Setup] Milling preparation
- CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Milling preparation
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Milling preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [home.md](home.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1038/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1344/−600).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+59/−169).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−18).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+31/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+345/−45).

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

Catalogue case 80. Milling preparation is already a concise launcher, not a preparation checklist. The 800×480 root gives three full-width actions with a stacked Reference icon but inline work-system and file icons. On 360 all three centered stacked choices fit. The 256×144 list is complete, and the 640×172 bar has clear unused space within the left-aligned Work system and Choose file buttons. The source only shows Reference, Select work system, Choose file and conditional detection—not a tool-selection action despite the description. Proposal 1: alert · revise | prepare-machine-unknown and prepare-detect | Use a nonclosable size:small warning alert for a verified profile error with action_text: Detect machine and events.action pushing discovery.yaml. Retain a concise ordinary loading or unknown-state message and the existing explicit detection button where the alert would reduce touch usability. Preserve the exact not-ready condition and the three original links. Keep the error message separate from controller transport recovery. | The alert template puts its action below the message even at size small, contrary to the small-panel note. It adds 8 px padding and a 36 px minimum and changes the existing button's emphasis and generated focus ID. Loading is not necessarily a warning. Proposal 2: stack · accept | n6/n7/n8 preparation links | On the bar align Reference and Work system in a centered equal-width row, with Choose file centered beneath. Use consistent icon-and-caption geometry and page-fit sizes across all three; on 800×480 compare this pairing against the existing three rows. Keep the round and micro lists if pairing would truncate labels. Preserve the folder symbol and file_mode:pick. | Improves scanning and target balance while keeping the three tasks independent and file selection distinct from starting. Checks/uncertainties: Compare the bar pair above a centered Choose file with the current layout, preserving the right rail. Measure full Select work system on 800 and reconsider the original strips if pairing reduces text clarity; keep circle and 144p single columns. | Test missing, loading, error and ready profiles, transitions while focused on Detect machine, and continuous overflow with a long translation. Verify focus transfers safely if detection disappears. | Confirm Reference pushes shared homing, Select work system pushes shared work-offset, Choose file pushes shared file-browser with file_mode:pick, and detection only navigates. None issues homing, selection or start. | Check Setup, Preparation library and Tune-derived entry stacks; touch, encoder, two-button, joystick and keyboard return to the original choice. Preserve Home and Stop. | The non-ready branch and downstream configuration behavior are unseen. The screen description alone does not establish a missing tool-selection requirement.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/milling-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/milling-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/milling-preflight.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — milling-preflight.md
Source: [milling-preflight.md](../../../docs/research/screen-reviews/cnc/milling-preflight.md). Historic evidence; reconcile actual current revision before acting.

# CNC Milling Preflight Reviewed the initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). Round truncates the header to “Milling…” and repeats the full heading in the body. The marker overlaps the Reference caption. Compact shows the Workholding card and signals more content. Landscape shows the three inspection cards and their links. See the [shared findings](../shared-causes.md). Alternate themes, focused, scrolled, disabled and native states remain open where applicable.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S1 actual operator navigation
Read-only synthetic cnc, panel-landscape; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R13-S1-F2: The three milling-preparation actions and bottom navigation fit.; R13-S1-F4: Back highlights Select work system again.. See docs/research/shift-notes.html#ref-R13-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R19-S1-F2: Preparation menu with Reference, work system and file.. See docs/research/shift-notes.html#ref-R19-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R19-S7-F2: Milling preparation.; R19-S7-F12: Preparation.. See docs/research/shift-notes.html#ref-R19-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S11 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R19-S11-F2: Preparation.; R19-S11-F5: Preparation.. See docs/research/shift-notes.html#ref-R19-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S12 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R21-S12-F5: Milling preparation: Reference, select work system, file.; R21-S12-F6: Verified ready profile and prep labels.. See docs/research/shift-notes.html#ref-R21-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R22-S1-F2: Milling preparation.; R22-S1-F5: Back to preparation.. See docs/research/shift-notes.html#ref-R22-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S7 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R22-S7-F2: Milling preparation.. See docs/research/shift-notes.html#ref-R22-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S18 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 3e381d5b48218e356217bfaf0375cbcf92f034260c0d9d742c48c94a0949e6d9. R22-S18-F2: Milling preparation.; R22-S18-F5: Back to preparation.. See docs/research/shift-notes.html#ref-R22-S18, exact trace and actual capture. No production change or physical qualification.
