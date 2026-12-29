# Turning preparation — screen design history

**Source:** [turning-preflight.yaml](turning-preflight.yaml) · ID `lathe-turning-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a lathe job, covering setup, tool, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (42), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Turning preparation`, `Machine type not detected`, `Detect machine`, `Turning setup`, `Tool selection`, `Select work system`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Work system`, `Lathe prep`, `Turning prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Turning preparation
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Turning preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `turning.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [home.md](home.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1038/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1578/−566).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+59/−189).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−32).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+14/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+437/−96).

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

Catalogue case 171. The 800×480 Turning preparation grid is already successful: all four similarly sized choices have distinct centered icons and complete captions. The circular 360 layout fits four readable full-width rows under a two-line title. At 256×144 and 640×172 the top row stacks centered symbols while Work system and Choose file are leading-aligned inline units, making otherwise equivalent destinations look different. This is a task menu, not an ordered checklist. A wizard, stepper or progress_steps would invent completion states and make file choice appear to authorize starting. Proposal 1: stack · accept | n6–n9 Turning setup through Choose file | Retain the 800 two equal stretched row stacks and round full-width column. On 640 center and stack all four icon/caption units, removing the 11 px/22 px pins where common measured page fitting can enlarge them. At 256 compare all-stacked against all-inline centered with Work system as the short caption; choose the complete common fit without changing hits. Preserve gaps, title clearance and shell widths. | Removes the uneven second row and uses spare bar height for legible task names without adding wizard overhead. Proposal 2: alert · revise | prepare-machine-unknown, prepare-detect | Keep the existing non-ready condition and separate short loading, error and unidentified states based on machine.interface_profile.status. Use a nonclosable warning alert with action_text Detect machine and events.action pushing discovery.yaml only where the expanded action and text fit. Retain the standalone button and wrapping reason otherwise. Do not change the four task predicates or add local connection recovery. | alert's optional action is placed below the text, not beside it even at size small. The minimum 36 px alert height does not ensure a touch-sized Detect action. A non-ready profile can also mean configuration is loading, not necessarily a warning or failed connection. Proposal 3: scroll_area · accept | Turning preparation body | Provide one vertical viewport for genuine overflow only, below the retained heading and outside Back/Home/Stop. Use chord-safe padding and reveal the full focused preparation button; do not shrink four ready-state choices to accommodate a hidden notice. | Maintains the successful ready layout while allowing accessible recovery on constrained panels. Checks/uncertainties: Retain all four complete ready-state targets at 800×480 and on the 360 chords. Compare the two consistent compact treatments at 256×144, including icon gutters for Work system. At 640×172 remeasure common button fit without the selective 11/22 pins and keep the rail stationary. | Exercise loading, profile error and ready transitions while focused, including the moment Detect disappears. Check the first usable action, long translated captions, dark theme and mirrored layout. | From all three callers verify turning.yaml, shared tools.yaml, work-offset.yaml and controller-files.yaml with file_mode=pick. File choice is not start. Check swipe-versus-activation, keyboard, rotary, joystick and two-button focus, offscreen reveal only on genuine overflow, Back and resize restoration. | Only the four-choice simulated branch is shown. Profile-recovery layout, native button font sizes and actual caller history after detection have not been demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/turning-preflight.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/turning-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/turning-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s30
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s30). Historic evidence; reconcile actual current revision before acting.

Turning preparation: The preparation checklist replaces the generic tools symbol. It separates the parent menu from the cylinder used for turning setup and the tools used for selection.

### Existing Markdown review (recorded at earlier revision) — turning-preflight.md
Source: [turning-preflight.md](../../../docs/research/screen-reviews/lathe/turning-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Turning preflight Source is `examples/interface-sets/lathe/turning-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `451c24c7c6b837c58c490d176902134f35a4fc2eddc9b3913e0271a40b4129ed`). The historical title truncates. Preparation and Chuck fit. Tool begins at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `e3688ceaf37636aee801833f3acdd90b4b9cfc8ab764a160a2e30fe2ee7df79e`. Historical title repeats. Workholding guidance and chuck inspection fit. Historical desktop Lathe browser replay JPEG SHA-256 `34305bad8bbd6cd681e8585e9964fca5e0744b208ff6101762a1f6422d6b10a5`. Historical title repeats. All three preparation cards and four destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S3 actual operator navigation
Read-only synthetic lathe, long-bar-landscape; staged YAML SHA-256 5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d. R13-S3-F2: Turning preparation fits four controls with large side navigation.; R13-S3-F6: Back restores Turning setup on preparation.. See docs/research/shift-notes.html#ref-R13-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R17 astra-170-1: isolated comparison
Remove bar font/icon pins and center all four icon-caption groups with stacked icons; test common fit without changing row order. 3/3 matching static pairs. Intentional unchanged circle; all four choices remain visible. All four bar groups align consistently, but auto-fit shrinks icons compared with original pinned size. Reject removing pins as a final improvement without enlarging measured common icon size. Intentional unchanged 2×2; original spacing preserved. No production change or workflow approval. Baseline `5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d`; draft `c51f888d7a1a965780bf8c776473846807421e7c39c88a3bcdfe0b78c4e128cf`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-170-1).

### 2026-12-25 · R19 R19-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d. R19-S2-F2: Turning preparation four large targets.. See docs/research/shift-notes.html#ref-R19-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S8 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d. R19-S8-F2: Turning preparation.; R19-S8-F9: Turning preparation.. See docs/research/shift-notes.html#ref-R19-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d. R19-S14-F2: Turning preparation.; R19-S14-F7: Preparation.. See docs/research/shift-notes.html#ref-R19-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S4 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d. R21-S4-F2: Turning preparation.. See docs/research/shift-notes.html#ref-R21-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S11 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d. R21-S11-F2: Turning preparation.; R21-S11-F8: Preparation.. See docs/research/shift-notes.html#ref-R21-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 5b954361f08a605ab350bc54b82ac23edbe419bddf2493fe0268203f7d24802d. R21-S14-F4: Turning preparation.; R21-S14-F7: Back to turning preparation.. See docs/research/shift-notes.html#ref-R21-S14, exact trace and actual capture. No production change or physical qualification.
