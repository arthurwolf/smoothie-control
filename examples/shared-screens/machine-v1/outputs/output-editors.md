# Mapped output controls — screen design history

**Source:** [output-editors.yaml](output-editors.yaml) · ID `machine-v1-outputs-output-editors` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b52bef769ce66221b38ceb63a86f10dab001b6e025fe1b9873f7b5f94ca8dae5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of precise output controls (hotend, bed, fan, spindle).

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (28), `text` (14), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Mapped output controls`, `Hotend setpoint`, `Build plate setpoint`, `Cooling setpoint`, `Spindle RPM`, `Spindle normalized`, `No output setpoints available`, `Back`, `Stop`, `Output controls`, `Output setpoints`, `Outputs`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Prusa: Home > [More controls] More controls > [Installed peripherals] Installed peripherals > [Precision output controls] Mapped output controls
- Universal: Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Precision output controls] Mapped output controls

Outgoing authored navigation targets (sample): `output-setpoint.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (6, not a reachability claim): [peripherals.md](../../../interface-sets/cnc/peripherals.md), [peripherals.md](../../../interface-sets/laser/peripherals.md), [peripherals.md](../../../interface-sets/lathe/peripherals.md), [peripherals.md](../../../interface-sets/plotter/peripherals.md), [peripherals.md](../../../interface-sets/universal/peripherals.md), [peripherals.md](../common/peripherals.md).

Shared body for 9 explicit aliases: [cnc/output-editors.yaml](../../../interface-sets/cnc/output-editors.md), [laser/output-editors.yaml](../../../interface-sets/laser/output-editors.md), [lathe/output-editors.yaml](../../../interface-sets/lathe/output-editors.md), [marlin/output-editors.yaml](../../../interface-sets/marlin/output-editors.md), [plotter/output-editors.yaml](../../../interface-sets/plotter/output-editors.md), [printer/output-editors.yaml](../../../interface-sets/printer/output-editors.md), [prusa/output-editors.yaml](../../../interface-sets/prusa/output-editors.md), [smoothie-glcd/output-editors.yaml](../../../interface-sets/smoothie-glcd/output-editors.md), [universal/output-editors.yaml](../../../interface-sets/universal/output-editors.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2296/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+64/−190).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+64/−16).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+332/−361).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+14/−10).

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

Catalogue case 86. The four rendered links are legible on all sizes. At 800×480 they occupy consistent left-aligned strips; 360 shows four useful rows with a modest lower gap; 256×144 and 640×172 fit without scrolling. The visible normalized spindle option must never be confused with RPM. Hotend setpoint appearing in the CNC example is worth tracing because the corresponding default editor render is unavailable. This is a route-eligibility issue, not proof that the entry should be removed everywhere. The existing design is a useful spacing regression control. Proposal 1: stack · revise | n6–n10 | Compare the original strips with a measured two-column 800×480 trial, explicitly sizing each child for two columns including gaps and using equal growth where applicable. Preserve the first-control header gap, compact lists and complete device names. Resolve each host's output-setpoint.yaml parameter branches before changing availability; localize any family-only restriction. Preserve spindle ID/unit equality and mutually exclusive arguments. Only bypass a verified single safe navigation destination when no task state or explanation would be lost. | The present 800×480 layout already fits and has a consistent scanning edge. A wrapping zero-basis stack without measured child widths need not form two columns, and a sole remaining route cannot be bypassed just by counting raw profile flags. Proposal 2: empty_state · accept | n14 | Use a small centered neutral empty_state with “No output setpoints available” or measured compact equivalent. Compute visibility from the same final eligible links, including host-specific support only after contract verification. Keep title and exits; distinguish loading/error if profile status actually supports those branches. | Provides an intentional empty menu without hiding a valid selection or misrepresenting an unmapped output as off. Checks/uncertainties: Exercise all nine host aliases with zero to four final links, absent/non-ready profiles and transitions to ready. Verify the empty state mirrors actual visible destinations, not hypothetical machine support. | Trace hotend, bed, fan, spindle and spindle-normalized to the resolved editors. Test RPM/normalized mismatches, missing output IDs and conflicting device/profile mappings. Never assume an unsupported branch works from a visible link. | Compare the current and trial layout with long localized Build plate setpoint and Spindle normalized, key hints, focus borders, touch spacing and round chords. | Verify touch, encoder, joystick, two-button and keyboard traversal, Back through More controls and Installed peripherals, valid draft restoration, and zero machine requests from menu activation. | No RPM-only, sparse, empty or error render is available. The differing CNC profile fixtures and full editor root conditions prevent concluding whether hotend navigation is genuinely erroneous.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/output-editors.yaml: 3.49-inch bar, landscape cnc/output-editors.yaml 2 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/output-editors.yaml: 3.49-inch bar, landscape laser/output-editors.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/output-editors.yaml: 3.49-inch bar, landscape lathe/output-editors.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/output-editors.yaml: 3.49-inch bar, landscape marlin/output-editors.yaml 3 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/output-editors.yaml: 3.49-inch bar, landscape printer/output-editors.yaml 3 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/output-editors.yaml: 3.49-inch bar, landscape prusa/output-editors.yaml 3 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/output-editors.yaml: 3.49-inch bar, landscape smoothie-glcd/output-editors.yaml 2 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/output-editors.yaml: 3.49-inch bar, landscape universal/output-editors.yaml 4 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/output-editors.yaml: 2.41-inch cnc/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/output-editors.yaml: 2.41-inch laser/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/output-editors.yaml: 2.41-inch lathe/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/output-editors.yaml: 2.41-inch marlin/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/output-editors.yaml: 2.41-inch plotter/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/output-editors.yaml: 2.41-inch printer/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/output-editors.yaml: 2.41-inch prusa/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/output-editors.yaml: 2.41-inch smoothie-glcd/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/output-editors.yaml: 2.41-inch universal/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/output-editors.yaml: 1.85-inch round cnc/output-editors.yaml 4 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/output-editors.yaml: 1.85-inch round laser/output-editors.yaml 3 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/output-editors.yaml: 1.85-inch round lathe/output-editors.yaml 3 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/output-editors.yaml: 1.85-inch round marlin/output-editors.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/output-editors.yaml: 1.85-inch round plotter/output-editors.yaml 2 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/output-editors.yaml: 1.85-inch round printer/output-editors.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/output-editors.yaml: 1.85-inch round prusa/output-editors.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/output-editors.yaml: 1.85-inch round smoothie-glcd/output-editors.yaml 4 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/output-editors.yaml: 1.85-inch round universal/output-editors.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/output-editors.yaml: 3.49-inch bar, portrait cnc/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/output-editors.yaml: 3.49-inch bar, portrait laser/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/output-editors.yaml: 3.49-inch bar, portrait lathe/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/output-editors.yaml: 3.49-inch bar, portrait marlin/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/output-editors.yaml: 3.49-inch bar, portrait plotter/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/output-editors.yaml: 3.49-inch bar, portrait printer/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/output-editors.yaml: 3.49-inch bar, portrait prusa/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/output-editors.yaml: 3.49-inch bar, portrait smoothie-glcd/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/output-editors.yaml: 3.49-inch bar, portrait universal/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s29
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s29). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/output-editors.yaml: Mapped outputs: Removing the repeated Outputs card makes room for the choices. Each output gets its own symbol so the heater, bed, cooling and spindle are distinguishable before reading every label.

### Historical comparison or proposal — astra-screen-design.html #output-editors-0-5
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#output-editors-0-5). Historic evidence; reconcile actual current revision before acting.

Give the output list the whole dial: Spindle normalized · 237 × 40 → 237 × 52 px The immediate decision is which configured output to edit. On the narrow portrait display, four controls occupy less than half the available height. Raising their growth limit uses the stranded space while keeping Back and Stop anchored. Round displays gain modestly taller rows within the existing inset. Taller rectangular panels gain room for equal output rows without changing the normal landscape layout. The shortest display retains inline labels and gains separation from the footer. Both horizontal bars need a shorter title or a different title treatment because the rotated heading appears clipped. That requires review beyond these edits. On Universal Large, place the progress reading beside its label and center the state within its own group, preserving the job filename and independent scrolling. Center empty messages horizontally without centering overflowing lists. The unpictured intermediate and fallback roots remain unverified, as do empty and five-output fixtures, physical key hints, rail continuity between destinations and actual device coverage. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings or navigation changes.

### Historical comparison or proposal — astra-screen-design.html #output-editors-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#output-editors-0-3). Historic evidence; reconcile actual current revision before acting.

Give the output list the whole dial: Spindle normalized · 166 × 60 → 166 × 139 px The immediate decision is which configured output to edit. On the narrow portrait display, four controls occupy less than half the available height. Raising their growth limit uses the stranded space while keeping Back and Stop anchored. Round displays gain modestly taller rows within the existing inset. Taller rectangular panels gain room for equal output rows without changing the normal landscape layout. The shortest display retains inline labels and gains separation from the footer. Both horizontal bars need a shorter title or a different title treatment because the rotated heading appears clipped. That requires review beyond these edits. On Universal Large, place the progress reading beside its label and center the state within its own group, preserving the job filename and independent scrolling. Center empty messages horizontally without centering overflowing lists. The unpictured intermediate and fallback roots remain unverified, as do empty and five-output fixtures, physical key hints, rail continuity between destinations and actual device coverage. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings or navigation changes.

### Historical comparison or proposal — astra-screen-design.html #output-editors-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#output-editors-0-4). Historic evidence; reconcile actual current revision before acting.

Give the output list the whole dial: Layout changes · gap, text align The immediate decision is which configured output to edit. On the narrow portrait display, four controls occupy less than half the available height. Raising their growth limit uses the stranded space while keeping Back and Stop anchored. Round displays gain modestly taller rows within the existing inset. Taller rectangular panels gain room for equal output rows without changing the normal landscape layout. The shortest display retains inline labels and gains separation from the footer. Both horizontal bars need a shorter title or a different title treatment because the rotated heading appears clipped. That requires review beyond these edits. On Universal Large, place the progress reading beside its label and center the state within its own group, preserving the job filename and independent scrolling. Center empty messages horizontally without centering overflowing lists. The unpictured intermediate and fallback roots remain unverified, as do empty and five-output fixtures, physical key hints, rail continuity between destinations and actual device coverage. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings or navigation changes.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/cnc/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/output-editors.yaml: # CNC Output Editors Reviewed the historical initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). The round header truncates to “Mapped…”. The old marker sits over the edge of Build plate setpoint. Compact shows Hotend setpoint first. Landscape shows five routes spanning heaters, cooling and spindle. See the [shared findings](../shared-causes.md). Alternate themes, focus, scrolled, disabled and native states remain open where applicable. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `7957fade5ee14a63471f9202c3b4e58925545901bb0a5ab2eea63f40ea26b879`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `7d45010ebae20111b61a7a243da38d7f062b44bdb031f2872f574fe186524303`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/laser/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/output-editors.yaml: # Output editors Source is `examples/interface-sets/laser/output-editors.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `c31cccec5bd901584c4b3f7ac29d08146c3cad89048c0e15565a34e9ebbbe1be`). The historical title truncates. The Outputs card and Hotend link fit. The next link reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `333e496e133cf4d45a4dc6bc125d511daa8a187222ea710af43508672fa9edc3` for laser. The initial viewport is byte-identical to the frame documented in the [prusa output-editors review](../prusa/output-editors.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc` for laser. The initial viewport is byte-identical to the frame documented in the [marlin output-editors review](../marlin/output-editors.md). Interaction is tracked separately. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `c402c7346303bc7ff99e6c2c1c558bdb159cfab111a767c0e6121fcbab250d5c`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `e019db1f64fb47b38b185c844bef71f18d1b982ae213784b135f4a2973813288`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/lathe/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/output-editors.yaml: # Output editors The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `bbff95a9ffdb4661340f8d2c7e1a0d9edb87ce94893ddd04447761cc223f38e3` | [Reviewed frame](../universal-large/output-editors.md) | Historical 144p browser replay JPEG SHA-256 `40f4ebfe33859b7ae6d2e6ea2bc9eaeab11e2b2398837d9fb8ac8f9cf61f4092` for lathe. The initial viewport is byte-identical to the frame documented in the [smoothie-glcd output-editors review](../smoothie-glcd/output-editors.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `aea78a1b17f4f7893930ab4790f9b8d81d8e3e52fc5abcc2d9aca3be36ac1c6f`. All five output destinations fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `5ca30de9094a8bc41f625abf39784b3de0659e203da951f1980b77dafa02fecb`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `341364db65cd8e38a39b85cc10ed6c13c78127e768a05ded708d76785dd1986f`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/marlin/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/output-editors.yaml: # Mapped output controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ff3fc8a136425356560fcf0f75c4daf5b4d4a7328bbc5537b687910c10fd8ff8`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/output-editors.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c21ebbbb4b0aec5dbd47e5f581f7ad93b4e75c87a107abd4fd36d32fbc6b6ac8` for marlin. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `e9ed3572101766f0d98672fda45593b74afae8ca6845322c437b29c8cbb14b40`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `4010fb79b906d0d16863c3806e3eecfd7a524df2e9a03a0b9ac962b440230fbd`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/plotter/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/output-editors.yaml: # Mapped output controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `099580d6afb0ccd1ad0b16668fc8f8b8999f1a5b1978e33a6cd3293a1a4178f5`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/output-editors.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `72173d190eb7507ec64a9a51c0a9405d2dd0c295419d7ecf0d46a7c1a6bcd496` for plotter. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `85c017d5d81fcd59a06b58127b9fbe469327255df42a2970a621134109e81a1e`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `c3c200b832c2e165522c10c61edab478bc39bea0d7b8c9594cdcaf671c2919f8`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/printer/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/output-editors.yaml: # Output editors Source is `examples/interface-sets/printer/output-editors.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `ce5b709d6dde78adbd363abf0273d83bede6b983fdf530a7f8a243d4877e9727`). The historical title is truncated. The Outputs explanation and Hotend setpoint link fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `1bd4bdc6367881cabb90b9b7fae3fb8e118589e3d0d9c5639a3f9a1bb349a656`. The output mapping explanation fits. Hotend setpoint meets the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `f0f06e0e4c2484088ee0021ff60fd2e0885241837d06c9372e535c53afe268ab`. The mapping introduction and five output links fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `9e512007f205a331148e978260c1e2a94c334618ef2f02104d67fd4240ab94a0`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `8c51dbcf405580394bfa66a817dda0ab5ce9f36fc65a7c8ae79f32d564a9c501`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/prusa/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/output-editors.yaml: # Mapped output controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `57ba879e9d874406a9fed18543a07cd26c8fa255ddeaa40c32e168d38c22de1f`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/output-editors.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `333e496e133cf4d45a4dc6bc125d511daa8a187222ea710af43508672fa9edc3` for prusa. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `5a61aaabcc324e2ef00b890bd78793cf02b87a6bea8d34beb209d93f12064fa1`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `654da7518dbad81172ced501454b2706d400ef9a38856a8e17e089be57b31900`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/smoothie-glcd/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/output-editors.yaml: # Mapped output controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `57ba879e9d874406a9fed18543a07cd26c8fa255ddeaa40c32e168d38c22de1f`). The JPEG exactly matches the [Prusa review](../prusa/output-editors.md). The units explanation and first destination fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. The output-mapping guidance and five destinations fit. The historically long spindle names link to the [shared caption repair](../host/spindle-editor-captions.md). No control was activated. JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `40f4ebfe33859b7ae6d2e6ea2bc9eaeab11e2b2398837d9fb8ac8f9cf61f4092` for smoothie-glcd. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `3f630946f72c54d882519da1a32499da316130ac95e48593f08f4b0e14053ba1`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `fca7ecc821f61516c7a6b82b405a78f75233c51d74cb002f0357cbe94f2a54f6`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../../docs/research/screen-reviews/universal/output-editors.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/output-editors.yaml: # Output editors Source is `examples/interface-sets/universal/output-editors.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `951f7a82b3a7f1c9ad67b5364fe516b273a6c772421eca7a35f55e815385d879`). The historical title is truncated. The Outputs explanation and Hotend setpoint link fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `1bd4bdc6367881cabb90b9b7fae3fb8e118589e3d0d9c5639a3f9a1bb349a656`. The mapping explanation fits. Hotend setpoint is visible above the footer. Historical desktop Universal browser replay JPEG SHA-256 `f0f06e0e4c2484088ee0021ff60fd2e0885241837d06c9372e535c53afe268ab`. Output card and all five editor links fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `4d6ae277ad6f3d75dbd1a47e4cafb6772ed0d68ecbf9b24986ef4ad830d7e7cd`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `5d93b039ee4edd79a03d9e74a017433c931637950e821390e9642909467bbd7f`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
