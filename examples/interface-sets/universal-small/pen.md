# Pen and media — screen design history

**Source:** [pen.yaml](pen.yaml) · ID `universal-small-pen` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e2590848a5f1d3bd268b684d5f80b825b96781195e3be6e806d8b8e9bafcb4e3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pen setup for a plotter, with tool choice, movement and origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (30), `container` (24), `navigate` (24), `text` (24), `back` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Pen and media`, `Pen assignments not reported.`, `Drawing coordinates unavailable`, `Pen lift not configured`, `Motion`, `Drawing origin`, `Tool numbers`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Drawing preparation > [Pen] Pen and media
- Machine dashboard > [Files] Files > [Review] Review job > [Pen / origin] Pen and media
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Pen / media] Pen and media

Outgoing authored navigation targets (sample): `motion.yaml`, `work-offset.yaml`, `tools.yaml`, `stop.yaml`.

Direct incoming source references (4, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [job-review.md](job-review.md), [media.md](media.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1155/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2519/−316).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+290/−2352).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−32).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+10/−9).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+522/−143).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 433. All four samples show Pen assignments not reported, Work system unavailable and Pen lift not configured, followed by Motion, Drawing origin and Tool numbers. At 800×480 these are three large, left-aligned navigation rows; at 360 all three fit. At 256×144 only two are complete above a visible continuation cue, and at 640×172 all three fit in the wide body. The job here is to inspect drawing context and choose a correction route. A pen assignment is not equivalent to the reported tool number. No reliable lift position, pen-actuation capability or physical registration evidence is supplied. Proposal 1: heading · revise | n7 | Use a compact centered heading with bindings.text for Work G54–G59.3 only when the original known integral 1–9 test passes. Use distinct short stale/unavailable wording otherwise, replacing rather than duplicating n7. Hide the associated work-coordinate pairs whenever the frame fails. Retain Pen and media as the page title. | The existing frame expression validates integral offsets but does not distinguish stale from unknown. A stale frame must not imply the displayed X/Y belong to a current system. Proposal 2: key_value · accept | n7 | Below a valid frame, render the configured X and Y as adjacent foreground pairs, with exact reported sign, digits and unit; distinguish stale and No reading. Preserve existing configured-axis mapping and legacy fallback only when mapping is absent. Do not synthesize a missing axis. | Avoids wrapping a composite sentence and makes a partial reading intelligible. Proposal 3: label · revise | n6/n13 | Preserve the separate short authored limitation and missing-observation labels with ordinary foreground contrast. Do not add conditional warning or populated replacements until a verified pen-specific source exists. Use a wrapping primitive if a compact label fails measured fit. Never infer a raised pen, an inactive lift or a selected pen from tool identity. | n6 and n13 are literal text, not evidence of live assignment or lift absence. No binding for configured lift, assignments or warning severity is supplied. Proposal 4: scroll_area · accept | Motion / Drawing origin / Tool numbers | Use one continuous labeled body viewport on short roots, replacing any equivalent existing scroll wrapper rather than nesting. Retain title, exits and all pushes. On 640×172 try the facts and menu side by side; on micro keep the first action and reveal the complete focused Tool numbers row. | Retains navigation access without further shrinking targets. Checks/uncertainties: Exercise mapped work_axes X/Y with different values and units, zero, large negative numbers, missing axis, one stale observation, and offsets 1, 6, 7, 9 plus null, fractional and out-of-range. Confirm the old frame is not retained after a system change. | Check 800 and 640 paired reading/menu trials without extra headings or loss of action size, round chords and micro focus reveal to Tool numbers. Preserve continuous scrolling rather than classifying its boundary fragment as proven clipping. | Confirm Motion→motion.yaml, Drawing origin→work-offset.yaml and Tool numbers→tools.yaml. Verify all three caller contexts, swipe/keyboard/encoder/two-button/joystick traversal and one Back restoring focus, scroll and valid reviewed file. No machine intent belongs to these links. | Only unavailable simulated data is shown. Mapping of tools to pens, lift configuration and the exact scroll owner are not established; no dedicated lift or switch control is warranted.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/pen.yaml 3 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/pen.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/pen.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/pen.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/pen.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #pen-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#pen-2-0). Historic evidence; reconcile actual current revision before acting.

Three destinations, one pen-lift status: Layout changes · gap, max height, padding, text align Center the icon and label together on the spacious destination buttons, with the pen-lift availability message centered beneath them. Increase equal button height limits where the round and portrait layouts strand substantial empty space, while retaining inline labels on narrow displays. Give the small square layout more separation below its title and between destinations. On the large dashboard, place the progress value beside its label and center the machine state without disturbing the job filename or navigation. Preserve the compact landscape rails, shortest display and unpictured short-height variants where additional spacing could force scrolling. The narrow portrait title lacks a symbol and needs a source-level addition. Verify configured pen-lift controls, rail continuity across destinations, unpictured roots and the requested Universal Large eligibility threshold above 800 × 600 separately. Only the unavailable state is pictured.

### Existing Markdown review (recorded at earlier revision) — pen.md
Source: [pen.md](../../../docs/research/screen-reviews/universal-small/pen.md). Historic evidence; reconcile actual current revision before acting.

# Pen Source is `examples/interface-sets/universal-small/pen.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `3c8a13ff1d15dc4f523427c50b7edc60b5b7597f9ff6ae98e0e638cca3cda7e7`). All links, the disabled Pen control and its installation-specific explanation fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `06903888f55aa3a257ab4b872628c072f4fecf2340e98d18e7934af5ed1131ba` for universal-small. The preparation note, three manual links, unavailable pen motion row and mapping explanation fit. The body takes the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `a7d32e0f70ef7099facc9d658e6276a8905b83772964f2e4653f114995516cfd` for universal-small. The loading guidance and three manual links fit. The unavailable pen motion row begins at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
