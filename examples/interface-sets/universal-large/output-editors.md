# Mapped output controls — screen design history

**Source:** [output-editors.yaml](output-editors.yaml) · ID `universal-large-output-editors` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1558d665e81280065d575688ce0b4c73846a98e291187919b762784f0f024324` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of precise output controls (hotend, bed, fan, spindle).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Mapped output controls`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Hotend setpoint`, `Build plate setpoint`, `Cooling setpoint`, `Spindle RPM`, `Spindle normalized`, `No output setpoints available`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Precision output controls] Mapped output controls

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `output-setpoint.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1351/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+60/−20).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2199/−376).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+142/−2049).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+24/−6).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+240/−205).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+76/−13).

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

Catalogue case 338. The 800×480 Mapped output controls view has four clear rows for hotend, build plate, cooling and normalized spindle with useful separation. On the 360 circle the three-line title consumes space and the spindle destination falls below the edge. At 640×172 only Hotend setpoint is complete; 256×144 shows a two-line title and generic status. RPM and normalized spindle are mutually exclusive destinations with distinct output arguments and matching-ID predicates. This page does not itself enter or send a setpoint. Proposal 1: heading · accept | n4 | Use the existing output symbol with a centered h3 Outputs heading on constrained roots; retain Mapped output controls where it fits. Align the entry wording Precision output controls with the destination's mapped-output purpose. | Reclaims space for the spindle choice instead of a three-line title. Proposal 2: panel · accept | n22–n26 | Use a plain visible-child layout: preserve the wide readable rows, trial two equal columns on short landscape, and keep full-width rows on round where the longest unit label needs them. Keep RPM and normalized alternatives in the same logical slot; preserve every output argument and spindle identity predicate. Evaluate safe single-link bypass only after confirming editor entry, device identity and Back behavior. | Reduces scrolling without conflating normalized spindle control with RPM or sending any value. Proposal 3: empty_state · accept | n30 | Use a small centered No output setpoints available empty_state with the current complete negated visibility expression. Distinguish profile waiting/error when established by the profile contract; do not treat a missing sensor reading as absent mapping. | Explains a blank menu without implying an unsupported edit action. Proposal 4: scroll_area · revise | Mapped output controls | First measure the compact Outputs heading with the existing round link sizes and gaps. If overflow remains, use one labeled vertical scroll_area with nonshrinking rows, external exits and an unobscured final spindle action. Retain the successful wide geometry and put actual destinations before general facts on any retained micro root. | The useful wide rows should not be put inside an unnecessary non-growing scroller. Changing the heading alone may also solve the pictured round overflow. Checks/uncertainties: Test extruder only, heated bed only, fan only, no outputs and combined profiles. Check spindle RPM versus normalized, missing spindle ID, unmatched explicit device and other units; never show both spindle alternatives. | Inspect output-setpoint.yaml arguments hotend, bed, fan, spindle and spindle-normalized exactly. Do not substitute a generic output setting or issue set_output from this menu. | Verify the complete n30 empty predicate against actual filtered choices, profile transitions and remaining single safe link. Do not bypass a screen that carries meaningful unavailable context or loses device identity. | Check the gap below the heading and every button, translated labels, round chord, touch, wheel, encoder, joystick, keyboard and button focus/return, resize and the Universal Large size boundary. | Only the populated normalized-spindle case is shown. The default mapping and device parameter source need tracing, especially when several heaters are installed. A knob, slider or numeric_keypad would move editing into a navigation screen without preserving the existing exact-entry workflow.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/output-editors.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/output-editors.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/output-editors.yaml 10 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/output-editors.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-43
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-43). Historic evidence; reconcile actual current revision before acting.

Mapped output controls: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #output-editors-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#output-editors-2-1). Historic evidence; reconcile actual current revision before acting.

Give the output list the whole dial: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate decision is which configured output to edit. On the narrow portrait display, four controls occupy less than half the available height. Raising their growth limit uses the stranded space while keeping Back and Stop anchored. Round displays gain modestly taller rows within the existing inset. Taller rectangular panels gain room for equal output rows without changing the normal landscape layout. The shortest display retains inline labels and gains separation from the footer. Both horizontal bars need a shorter title or a different title treatment because the rotated heading appears clipped. That requires review beyond these edits. On Universal Large, place the progress reading beside its label and center the state within its own group, preserving the job filename and independent scrolling. Center empty messages horizontally without centering overflowing lists. The unpictured intermediate and fallback roots remain unverified, as do empty and five-output fixtures, physical key hints, rail continuity between destinations and actual device coverage. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings or navigation changes.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Mapped output controls: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../docs/research/screen-reviews/universal-large/output-editors.md). Historic evidence; reconcile actual current revision before acting.

# Mapped output controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `bbff95a9ffdb4661340f8d2c7e1a0d9edb87ce94893ddd04447761cc223f38e3`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `b16a18d4218bc55018c5c1e14ca158c9879f6f63c830b25b757b955228ce6f3f` for universal-large. The output overview and all five mapped setpoint links fit. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `380420d7bbe33cef6f89abfb41bce5d0e5be12b561884b5cb9f5357786293e73` for universal-large. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `3e44f96b2c56330e632c0a31f673d50e15005e155840be6ac8586f449c7090ca`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `60fdaf7b0c39b2b77537a1f72906d63271803a6b8163042c7ab39d2c319f2316`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
