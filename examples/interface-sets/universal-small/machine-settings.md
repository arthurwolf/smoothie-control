# Tools and coordinates — screen design history

**Source:** [machine-settings.yaml](machine-settings.yaml) · ID `universal-small-machine-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `38d46e386b9e5bdcf1b0e140f6f4f2be5ae7d52b7c61d56c416ae9b0bc84dc66` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for machine setup (configuration readback, tools, work coordinates).

- Root kind: `container`.
- Component/node kinds in current source: `button` (35), `container` (32), `navigate` (28), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Tools and coordinates`, `Detected hardware`, `Open machine configuration readback`, `Tool selection`, `Work system`, `Back`, `Stop`, `Tools`, `Setup`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates

Outgoing authored navigation targets (sample): `discovery.yaml`, `tools.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+633/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1360/−211).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+37/−329).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+25/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+41/−37).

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

Catalogue case 418. This is a small launcher for discovery, tool selection and the work system. At 800×480 the three equal strips are legible but Detected hardware uses a visibly smaller group than its peers. At 360 the corresponding icon is stacked while the lower two appear inline, and the title Tools obscures the coordinate scope. At 256×144 all three fit with left alignment and a full task title. At 640×172 the rotated Tools rail and mixed alignment leave useful space inside the first row. There are no editable fields here. The historical accordion, fieldset and section proposals add a disclosure, a legend or extra headings without reducing the three decisions; the panel proposal is the only convincing structural trial. Proposal 1: heading · revise | Tools and coordinates / Tools | Trial a centered h3 or h2 heading with the admitted settings symbol and concise Tools & coordinates only on the round root if measured top and bottom chords retain all three full buttons. Preserve the existing compact title primitive if it wins. Keep the full existing 800/256 title and rotated Tools on the bar, with an accessible full task name; do not introduce another heading. | heading offers a maximum of two lines but no short_text, rotated text or independently sized icon property. The existing 256 title already fits, and enlarging the round header could displace its first or last action. Proposal 2: panel · accept | n7–n9 | Use a plain, small-gap, stretched panel. Preserve three equal rows on 256 and round. On 800 and 640 try a full-width hardware discovery row above equal Tool selection and Work system cells, preserving row-major navigation. Center every symbol/caption as one group and fit all three by the same page role; revisit pinned 11/22 bar sizes. | Gives the longest caption room and removes inconsistent mixed alignment; compare against the existing three-row 800 layout before choosing. Checks/uncertainties: Compare the existing 800 list against a hardware row followed by Tool selection and Work system. For the grid use a plain panel with two stretched row groups and equal grow/basis on peers. Reject any change that reduces readable targets or gives hardware false priority. | Recheck explicit 11/22 bar extensions, common page-fit grouping, icon placement, translated Detected hardware, light/dark contrast and key gutters. Verify 360 chord geometry and 256 title height at variant boundaries. | Use touch, pointer, keyboard, encoder, joystick and two-button navigation through all three paths. Confirm pushes only to discovery.yaml, tools.yaml and work-offset.yaml; no homing or coordinate mutation. Back restores the Settings entry and each selected launcher button. | No caller aliases beyond Settings or filtered hardware states are demonstrated. Actual asset availability, font measurements and physical target sizes remain unverified; the present three-link menu has no basis for automatic bypass.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/machine-settings.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/machine-settings.yaml 2 53.6 x 3.8

### Historical comparison or proposal — panel-design-study.html #s27
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s27). Historic evidence; reconcile actual current revision before acting.

Machine setup: “Configuration” names a destination without suggesting that tapping the link immediately reads the controller. The search symbol still distinguishes it from tool selection.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/universal-small/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

# Machine settings Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b887a2dd07a16caf5387c045931d5481c6905994a2cc26ffbd22e04e801f8c62`). The heading truncates. All three links, the disabled write action and the explanation of where configuration edits belong fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The maintenance-procedure advisory is readable in full beside the disabled write action. All three reference links fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `32911326ae8796450430657a820237b47799423fc5234991c362dc8b2d25db7a`. ## Historical compact controls batch 7 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/machine-settings.md#historical-compact-controls-batch-7). No control was activated. JPEG SHA-256 `decace113c6dbfb912ad4d6725e93f36866492d234eeaaa10a33c514f8aa769d`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R14 astra-417-1: isolated comparison
Trial more specific round title on 360 only; all other variants untouched. 3/3 matching static pairs. Tools & coordinates wraps to two lines, shrinks the three tiles and changes their icon size. Keep the original short Tools heading pending a better one-line option. Intentional unchanged micro geometry; full title and all three actions still visible. Intentional unchanged larger geometry; full heading and all three actions visible. No production change or workflow approval. Baseline `38d46e386b9e5bdcf1b0e140f6f4f2be5ae7d52b7c61d56c416ae9b0bc84dc66`; draft `2f209e3ffeab237f7b871755d764105d86466a168c80c71d3a321ef03a56e73b`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r14-astra-417-1).
