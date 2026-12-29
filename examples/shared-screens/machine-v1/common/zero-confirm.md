# Set G54 origin — screen design history

**Source:** [zero-confirm.yaml](zero-confirm.yaml) · ID `machine-v1-common-zero-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0cfe4f4c5d0bfc331795ae63134feeb791d4bb84555da4c2bf8057f6352e74ea` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing G54 axes at the current position.

- Root kind: `container`.
- Component/node kinds in current source: `button` (40), `container` (33), `text` (32), `machine_request` (24), `set_work_offset` (24), `back` (8), `navigate` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Set G54 origin`, `Active system: Unavailable`, `Sets the chosen G54 axes to zero here.`, `Zero G54 X and Y`, `Zero G54 Z`, `Zero G54 X and Z`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G54 origin…] Set G54 origin
- Laser: Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Set G54 Z origin…] Set G54 origin

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [laser-focus.md](../../../interface-sets/laser/laser-focus.md), [laser-focus.md](../../../interface-sets/universal/laser-focus.md).

Shared body for 8 explicit aliases: [cnc/zero-confirm.yaml](../../../interface-sets/cnc/zero-confirm.md), [laser/zero-confirm.yaml](../../../interface-sets/laser/zero-confirm.md), [marlin/zero-confirm.yaml](../../../interface-sets/marlin/zero-confirm.md), [plotter/zero-confirm.yaml](../../../interface-sets/plotter/zero-confirm.md), [printer/zero-confirm.yaml](../../../interface-sets/printer/zero-confirm.md), [prusa/zero-confirm.yaml](../../../interface-sets/prusa/zero-confirm.md), [smoothie-glcd/zero-confirm.yaml](../../../interface-sets/smoothie-glcd/zero-confirm.md), [universal/zero-confirm.yaml](../../../interface-sets/universal/zero-confirm.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2738/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+51/−33).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−9).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+467/−200).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/shared-screens/machine-v1/common/zero-confirm.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 110. Set G54 origin is already an explicit confirmation. At 800×480 the two disabled commands occupy full-width rows; the 360 circle wraps the consequence and still shows both. At 256×144 the status, frame and consequence leave little clearance before Zero G54 Z and the footer. At 640×172 two long strips have small text despite available width. Wait for status and Active system: Unavailable are separate facts, and the route must never imply G54 is active merely because it is the target. Proposal 1: key_value · accept | n7 | Use inline Active system with a foreground value and the existing known integral 1–9 conversion; show No reading for unavailable and Stale for explicit stale validity. Keep G54 in the heading and every action. Use stacked only if the measured chord requires it. | Makes the observed frame recognizable without suggesting it is the target picker. Proposal 2: alert · accept | n5 | Separate nonclosable small blocker alerts from persistent delivery text. Explain alarm, job, unsupported offset, missing status, non-Idle and scope=z requiring active G54. Preserve pending and distinguish accepted, not sent and unconfirmed; do not let previous feedback mask a new blocker. Use compact wrapping text on the micro root if the alert cannot fit. | Explains why confirmation is disabled without claiming acceptance changed the coordinates. Proposal 3: empty_state · accept | n9–n11 | Replace only the action region when none of the final visibility predicates passes, with a small centered reason such as Z axis unavailable for Z-only entry or No eligible axes otherwise. Retain the title, status and exits. | Distinguishes absent mapping from temporary disablement. Proposal 4: stack · accept | n9–n11 | Use a stretched row with medium gap and equal grow/basis-zero visible children on roomy rectangles and the bar when labels fit; keep a column on micro and round. Give disabled buttons a discernible themed boundary; center a single remaining choice. Preserve each typed index-1 request and mapped zero_axes. | Improves comparison and bar type size without reducing the distinction between XY and Z. Proposal 5: scroll_area · revise | n5–n11 | Keep title, exits and a compact target/active-frame summary outside the single vertical fill viewport where possible. Put the variable warnings and natural-height choices inside, with a labeled region, fade false and unobstructed continuation cue. If the summary cannot stay fixed, preserve the target and axis subset in every fully revealed command. | Scrolling all context with the commands can leave a focused zero action detached from the frame and consequence. The default fade can obscure a short command. Checks/uncertainties: Across eight shared hosts exercise scope=all and scope=z separately. A Z-only entry must hide XY/XZ and require known active index 1; do not introduce that active-index prerequisite to general all-scope commands. | Check mapped XY, Z and sole-lathe XZ versus hybrid profiles, absent or partial configured_axes maps, empty identifiers and axis records removed during review. Distinguish no eligible subset from a visible blocked action. | Verify Idle, positive timestamp, every active/paused job exclusion, capability, host permission and pending lock. In a machine-disabled fixture each permitted activation must send set_work_offset index 1 with exactly the mapped zero_axes, never an invented XYZ command. | Check button content, boundaries and initial focus on all four sizes, touch scrolling without activation, arrow/rotary/joystick/two-button access, Back and Stop navigation, alarm and reconnect without replay. | Only all-scope blocked CNC is shown. The common delivery key may refer to a different work-coordinate operation. Axis presence alone is not evidence of fresh position telemetry. A multiselect, wizard or generic confirmation sheet would obscure the existing explicit subset choices.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/zero-confirm.yaml: 3.49-inch bar, landscape cnc/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/zero-confirm.yaml: 3.49-inch bar, landscape laser/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/zero-confirm.yaml: 3.49-inch bar, landscape marlin/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/zero-confirm.yaml: 3.49-inch bar, landscape plotter/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/zero-confirm.yaml: 3.49-inch bar, landscape printer/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/zero-confirm.yaml: 3.49-inch bar, landscape prusa/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/zero-confirm.yaml: 3.49-inch bar, landscape smoothie-glcd/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/zero-confirm.yaml: 3.49-inch bar, landscape universal/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/zero-confirm.yaml: 2.41-inch cnc/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/zero-confirm.yaml: 2.41-inch laser/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/zero-confirm.yaml: 2.41-inch marlin/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/zero-confirm.yaml: 2.41-inch plotter/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/zero-confirm.yaml: 2.41-inch printer/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/zero-confirm.yaml: 2.41-inch prusa/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/zero-confirm.yaml: 2.41-inch smoothie-glcd/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/zero-confirm.yaml: 2.41-inch universal/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/zero-confirm.yaml: 1.85-inch round cnc/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/zero-confirm.yaml: 1.85-inch round laser/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/zero-confirm.yaml: 1.85-inch round marlin/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/zero-confirm.yaml: 1.85-inch round plotter/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/zero-confirm.yaml: 1.85-inch round printer/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/zero-confirm.yaml: 1.85-inch round prusa/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/zero-confirm.yaml: 1.85-inch round smoothie-glcd/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/zero-confirm.yaml: 1.85-inch round universal/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/zero-confirm.yaml: 3.49-inch bar, portrait cnc/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/zero-confirm.yaml: 3.49-inch bar, portrait laser/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/zero-confirm.yaml: 3.49-inch bar, portrait marlin/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/zero-confirm.yaml: 3.49-inch bar, portrait plotter/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/zero-confirm.yaml: 3.49-inch bar, portrait printer/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/zero-confirm.yaml: 3.49-inch bar, portrait prusa/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/zero-confirm.yaml: 3.49-inch bar, portrait smoothie-glcd/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/zero-confirm.yaml: 3.49-inch bar, portrait universal/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s22
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s22). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/zero-confirm.yaml: Set the origin: A focus bracket marks the zeroing confirmation. It matches the axis actions, while their disabled appearance and consequence text remain intact.

### Historical comparison or proposal — astra-screen-design.html #zero-confirm-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#zero-confirm-0-1). Historic evidence; reconcile actual current revision before acting.

Make the axis choice the visual center: Layout changes · icon stack, text align Center the job restriction and consequence above the three equal choices so they read as one confirmation sequence. Keep paired-axis icons inline on normal panels to align all three labels, and strengthen the unusually small action labels and footer on Universal Small. Keep compact controls and the landscape action rail intact. On Universal Large, center the machine state within its own card and the confirmation copy over its action column. The pictured active-job restriction conflicts with the Idle sidebar and populated progress, so verify observation refresh and disabled-state behavior separately. Check combined-axis support, especially for lathe, and request companion navigation frames for rail movement. The narrow portrait title lacks a symbol. Unpictured compact roots, enabled actions and other display sizes remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #zero-confirm-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#zero-confirm-0-0). Historic evidence; reconcile actual current revision before acting.

Make the axis choice the visual center: Layout changes · text align Center the job restriction and consequence above the three equal choices so they read as one confirmation sequence. Keep paired-axis icons inline on normal panels to align all three labels, and strengthen the unusually small action labels and footer on Universal Small. Keep compact controls and the landscape action rail intact. On Universal Large, center the machine state within its own card and the confirmation copy over its action column. The pictured active-job restriction conflicts with the Idle sidebar and populated progress, so verify observation refresh and disabled-state behavior separately. Check combined-axis support, especially for lathe, and request companion navigation frames for rail movement. The narrow portrait title lacks a symbol. Unpictured compact roots, enabled actions and other display sizes remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved39
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved39). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/zero-confirm.yaml: Set origin: The job state explains why the targets are disabled. Make it readable above the consequence.

### Historical comparison or proposal — screen-layout-trials.html #saved39
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved39). Historic evidence; reconcile actual current revision before acting.

Set origin: The job state explains why the targets are disabled. Make it readable above the consequence.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/cnc/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/zero-confirm.yaml: # CNC Set current work origin Historical initial browser replay of `zero-confirm.yaml` with the synthetic CNC profile and default theme. The [capture matrix](browser-capture-matrix-2.md) records the original scenes at 256×144, 360×360 round and 1280×720. The current-location warning is readable at all sizes. The round title truncates and the third action starts beyond the visible aperture. Verify focus reveal and explicit confirmation in a fixture. No coordinate or machine action was activated. Other themes, native rendering and physical input remain open. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/laser/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/zero-confirm.yaml: # laser zero-confirm ## Exact browser initial frame match at 256×144 compact This image matches an [inspected initial capture](../marlin/zero-confirm.md) by JPEG SHA-256 `ecfe61b17d4dcea3d4f8298fa1f5ea68161e7f86f4572cb978e290ab9f2455db`. Review of interaction and alternate states remains separate. ## Exact browser initial frame match at 360×360 round This image matches an [inspected initial capture](../smoothie-glcd/zero-confirm.md) by JPEG SHA-256 `140a657c5c81f5958ffe5bf81b4fde3124c330f8ed305a8edd87d3f8c9f72d0c`. Review of interaction and alternate states remains separate. ## Exact browser initial frame match at 1280×720 desktop This image matches an [inspected initial capture](../marlin/zero-confirm.md) by JPEG SHA-256 `2f14be7b1b54866d1600c9726c9f686339292e1b59a26d24e5f033f5ccb8d752`. Review of interaction and alternate states remains separate. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/marlin/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/zero-confirm.yaml: # marlin zero confirm ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. Both warning sentences and all three choices fit. No machine action was exercised. JPEG SHA-256 `ecfe61b17d4dcea3d4f8298fa1f5ea68161e7f86f4572cb978e290ab9f2455db`. ## Round browser consequence copy 360×360 round viewport. Both warning sentences fit. The title is truncated in this capture. The third axis choice is below the initial scroll edge. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `a024ae731100dd6996797e03981570b8a18a6372f07327b49bf5424ba29cfd51`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning and all three zero choices are visible simultaneously. No machine action was exercised. JPEG SHA-256 `2f14be7b1b54866d1600c9726c9f686339292e1b59a26d24e5f033f5ccb8d752`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/plotter/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/zero-confirm.yaml: # plotter zero confirm ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. Both warning sentences and all three choices fit. No machine action was exercised. JPEG SHA-256 `ecfe61b17d4dcea3d4f8298fa1f5ea68161e7f86f4572cb978e290ab9f2455db`. ## Round browser consequence copy 360×360 round viewport. Both warning sentences fit. The title is truncated in this capture. The third axis choice is below the initial scroll edge. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `7ba309ec7cf08f3bfe72aa8a0c40e60099a07d0d492cdcb0e2ce5cab35026667`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning and all three zero choices are visible simultaneously. No machine action was exercised. JPEG SHA-256 `2f14be7b1b54866d1600c9726c9f686339292e1b59a26d24e5f033f5ccb8d752`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/printer/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/zero-confirm.yaml: # Zero confirm Source is `examples/interface-sets/printer/zero-confirm.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `09d48a8c7baf7963b5107803bd7e146d063e95e8b06032b83b5ddae833a32dff`). The coordinate-change warning and two G54 targets fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `ab6fc43ead1403797a67686de299230939a4e5a9562b200bbab61fc7b91d996a`. The coordinate-change warning and all three actions fit. Historical desktop Printer browser replay JPEG SHA-256 `ae6ce11d8a1fc3f8933debe287b1a047e6692565d06996bfeb04470ba042c69c`. The coordinate-change warning and all three actions fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/prusa/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/zero-confirm.yaml: # prusa zero confirm ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. Both warning sentences and all three choices fit. No machine action was exercised. JPEG SHA-256 `ecfe61b17d4dcea3d4f8298fa1f5ea68161e7f86f4572cb978e290ab9f2455db`. ## Round browser consequence copy 360×360 round viewport. Both warning sentences fit. The title is truncated in this capture. The third axis choice is below the initial scroll edge. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `7ba309ec7cf08f3bfe72aa8a0c40e60099a07d0d492cdcb0e2ce5cab35026667`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning and all three zero choices are visible simultaneously. No machine action was exercised. JPEG SHA-256 `2f14be7b1b54866d1600c9726c9f686339292e1b59a26d24e5f033f5ccb8d752`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/smoothie-glcd/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/zero-confirm.yaml: # smoothie-glcd zero confirm ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. Both warning sentences and all three choices fit. No machine action was exercised. JPEG SHA-256 `ecfe61b17d4dcea3d4f8298fa1f5ea68161e7f86f4572cb978e290ab9f2455db`. ## Round browser consequence copy 360×360 round viewport. Both warning sentences fit. The title is truncated in this capture. The third axis choice is below the initial scroll edge. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `140a657c5c81f5958ffe5bf81b4fde3124c330f8ed305a8edd87d3f8c9f72d0c`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning and all three zero choices are visible simultaneously. No machine action was exercised. JPEG SHA-256 `2f14be7b1b54866d1600c9726c9f686339292e1b59a26d24e5f033f5ccb8d752`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../../docs/research/screen-reviews/universal/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/zero-confirm.yaml: # Zero confirm Source is `examples/interface-sets/universal/zero-confirm.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `848d55e4a26e38d558532217a5d27f770b1baf9cca5ee94ed3d862fe0f9d2b4e`). The warning and two G54 targets fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `ab6fc43ead1403797a67686de299230939a4e5a9562b200bbab61fc7b91d996a`. Work origin warning and all three choices fit above footer. Historical desktop Universal browser replay JPEG SHA-256 `ae6ce11d8a1fc3f8933debe287b1a047e6692565d06996bfeb04470ba042c69c`. Three work-origin choices and warning fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
