# Motion and coordinates — screen design history

**Source:** [coordinate-center.yaml](coordinate-center.yaml) · ID `lathe-coordinate-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6ece97bf62013f6559cec23ff527f71ffafe0a7517e1d2d789e0da510fb5caea` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu grouping everything about positioning, such as jogging, homing, axis readings, work coordinates and Z offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (43), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Motion and coordinates`, `Jog X`, `Reference`, `Axis positions`, `Select work system`, `Home Z offset`, `Back`, `Stop`, `Work system`, `Motion`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

Outgoing authored navigation targets (sample): `jog-axis.yaml`, `homing.yaml`, `axis-info.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/z-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1900/−206).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+73/−222).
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

Catalogue case 146. This is a launcher for five different tasks, not a persistent axis selection. The 800×480 grid already has clear surfaces and centered symbols, but Home Z offset occupies an entire third row. At 360 the five inline links are complete and easy to scan. At 256×144 Work syst… loses its distinguishing word despite spare width in the adjacent Axis positions cell. The 640×172 three-plus-two arrangement fits but leaves icon-caption groups toward the leading edge. The simulated Jog X caption does not establish a pure lathe profile: n6 changes to X · Radial only under the specific profile condition. No Z jog destination is shown in the supplied task list. Proposal 1: stack · accept | Axis positions / Work system | In the 144p root give the two second-row children equal grow and zero basis with measured minima; use Work system and remeasure both captions. On 800×480 try three links above two equal links, placing Select work system and Home Z offset together. Reflow only visible children. Center the icon-caption units on the bar. | Restores the distinguishing word and removes the implication that Z offset is the preferred task; a three-column first row needs translation checks. Checks/uncertainties: At 256×144 measure Work system and Axis positions with key gutters, the actual icon assets and common page fitting. If either fails, use a full-width row or a verified short accessible caption, not an internal scrollbar. | Compare 800×480 three-plus-two against the existing grid with n6 visible and hidden. Keep row-major focus and avoid an empty cell or promoting a lone offset link. Check the 360 chords and rotated 640 title. | Trace each variant by typed action rather than assuming n8 always denotes Axis positions. Verify jog-axis.yaml axis=x, homing.yaml, axis-info.yaml, work-offset.yaml and z-offset.yaml pushes, and the existing Stop and history Back behavior. | Use touch edges, scroll cancellation, arrows, encoder, joystick and two-button traversal. Confirm that opening Reference or Home Z offset does not itself issue a command. | The excerpts do not establish whether omitting a Z jog shortcut is intentional. Compare the actual Manual movement and Turning setup routes before changing this task inventory. No translated or X-absent renders are supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/coordinate-center.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../docs/research/screen-reviews/lathe/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

# Lathe coordinate center ## Browser initial 256×144 The first four navigation links fit before the footer. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `6e653421556344c91d131ae181d975aea3ce3300eeab8319020abd874a661d14`. ## Browser initial 360×360 round Three navigation links fit. The next link starts at the scroll boundary. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `fcd3ff7c426a4564cb7d46834666bda10be48466ab83e75de2858438356a8e73`. Historical desktop Lathe browser replay JPEG SHA-256 `1c010742bb4a4569d19b258e78f579277a80f1622c99ab666b6069784ba66759`. All five coordinate and motion destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R22 R22-S16 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 6ece97bf62013f6559cec23ff527f71ffafe0a7517e1d2d789e0da510fb5caea. R22-S16-F4: Motion and coordinates.; R22-S16-F9: Motion and coordinates.. See docs/research/shift-notes.html#ref-R22-S16, exact trace and actual capture. No production change or physical qualification.
