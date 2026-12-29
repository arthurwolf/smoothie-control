# Tool setter — screen design history

**Source:** [setter.yaml](setter.yaml) · ID `probe-setter` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fd361f7221aefac89ef35c98af8331c9565d5bff96a83f6ac639d176530715b2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Tool setter”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (53), `container` (8), `button` (7), `canvas` (6), `circle` (6), `navigate` (6), `set_state` (6), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Tool setter`, `Tool length`, `setter`, `Tool diameter`, `cutter`, `Length compensation`, `Breakage check`, `Tool wear`, `Measure tool rack`, `rack`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/tool_length.yaml`, `shared/machine-v1/probing/tool_diameter.yaml`, `shared/machine-v1/probing/length_compensation.yaml`, `shared/machine-v1/probing/breakage_check.yaml`, `shared/machine-v1/probing/tool_wear.yaml`, `shared/machine-v1/probing/measure_tool_rack_geometry.yaml`.

Direct incoming source references (1, not a reachability claim): [groups.md](groups.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 610. Tool setter is followed by Back immediately below the heading on 800×480, 256×144 and 640×172, with the same high exit and empty middle on the 360 circle. No routine choice or drawing is visible. Six authored routes establish distinct session.probe_routine values before navigation; they are not commands, a tab selection or a configurable shortcut collection. The excerpts establish drawings for Tool length and Measure tool rack, not all six entries. Proposal 1: panel · revise | root_1_0_0 | Trace final eligibility and selected root first. On 800×480 use a plain column panel with three measured row shells, equal growth, basis 0 and usable minima, and two equal-width child tiles per complete row. Reflow visible peers after filtering. Use the continuous single-column viewport on micro/round and on the bar unless both captions and pictures fit beside fixed Back. | A wrapping panel with growing children does not guarantee a two-by-three grid or equal row heights. Its default overflow is clip. A single large panel cannot safely be assumed to solve the absent body. Proposal 2: scroll_area · accept | root_1_5_0 | Use a single labeled continuous menu viewport between title and fixed Back. On 256×144 and 360 round use one column, safe chord widths, overflow affordance and complete focus reveal. Preserve selected routine focus and per-route scroll. | Keeps every choice reachable without paging or shrinking targets. Proposal 3: stack · revise | picture_measure_tool_rack | Use a centered visual stack on tall tiles or a horizontal caption/diagram row on short layouts. Give each coherent tile one labeled primitive button covering its measured bounds, preserving its original ID and ordered actions; keep the decorative 52:44 canvases noninteractive. Verify the overlay does not mask the pictures, focus outline or key hints. | A stack does not make sibling canvas and button a common hit area. Grouping alone leaves an apparently tappable diagram inert or creates duplicate focus stops. Proposal 4: empty_state · accept | root_0 | When the final eligible routine collection is empty, show 'No tool-setter routines' with a verified availability reason. Keep Back. Do not automatically pass through a lone entry until its session-setting side effect and history behavior have been validated. | Explains absence without silently initializing the wrong routine. Proposal 5: menu_link · additional | root_1_2_0 | For compact rows without verified artwork, compare normal menu_link with text Length compensation, keeping its activate sequence of session.probe_routine=length_compensation then push length_compensation.yaml. Retain a wrapping primitive button whenever the 48 px link's single-line ellipsis would lose the distinguishing words. | A navigation marker can clarify a setup destination without inventing a tool illustration. Checks/uncertainties: Check zero, one, filtered subsets and six choices for every caller. Examine whether the lone safe route can preserve its session assignment and skip history without automatic actuation. | Verify session keys tool_length, tool_diameter, length_compensation, breakage_check, tool_wear and measure_tool_rack each precede the correct push, especially measure_tool_rack_geometry.yaml. | Check actual tile hits at the image and caption, common page-wide button sizing, translations, themes, mirrored order, swipe cancellation and physically focused offscreen rack selection. Back must restore origin and scroll; no machine request. | The missing list cause, effective route filters and remaining four illustrations are not shown. Populated grid fit and hit behavior need independent evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
