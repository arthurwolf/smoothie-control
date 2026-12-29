# Positioning — screen design history

**Source:** [motion-step-menu.yaml](motion-step-menu.yaml) · ID `machine-v1-motion-motion-step-menu` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c16464c3fe7b83d9675f1fb1046e523611c913b2712b02700e1e0f61f96fa0be` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which axis to move in fine or travel steps (mode chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (64), `container` (64), `navigate` (56), `text` (24), `back` (8), `icon` (8).
- Current visible labels from authored roots (sample, not a render): `Positioning`, `0.01 mm per step`, `No axes reported`, `Back`, `Stop`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Addressable binding references (sample): `(parameters.mode == "fine") ? ("Fine motion") : ("Coarse motion")`, `(parameters.mode == "fine") ? ("0.01 mm per step") : ("1 mm per step")`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Fine · 0.01 mm] Positioning
- Laser: Laser workflow > [Move] Manual movement > [Fine · 0.01 mm] Positioning
- Printer: Printer dashboard > [Move] Manual movement > [Fine · 0.01 mm] Positioning

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/move-axis.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [motion.md](../../../interface-sets/cnc/motion.md), [motion-alt.md](../common/motion-alt.md), [motion.md](../common/motion.md).

Shared body for 7 explicit aliases: [cnc/motion-step-menu.yaml](../../../interface-sets/cnc/motion-step-menu.md), [laser/motion-step-menu.yaml](../../../interface-sets/laser/motion-step-menu.md), [marlin/motion-step-menu.yaml](../../../interface-sets/marlin/motion-step-menu.md), [plotter/motion-step-menu.yaml](../../../interface-sets/plotter/motion-step-menu.md), [printer/motion-step-menu.yaml](../../../interface-sets/printer/motion-step-menu.md), [prusa/motion-step-menu.yaml](../../../interface-sets/prusa/motion-step-menu.md), [smoothie-glcd/motion-step-menu.yaml](../../../interface-sets/smoothie-glcd/motion-step-menu.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3260/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+777/−79).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+252/−607).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+77/−28).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+52/−28).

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

Catalogue case 81. The four visible X/Y/Z/A choices and the centered 0.01 mm per step reminder work well at 800×480, 360 round, 256×144 and 640×172. The principal issue is semantic: a displayed A need not be linear. The destination source routes a degree A/B/C onward to rotary jogging rather than executing the linear increment. Historical button_group and stepper_input proposals would either require static options or turn axis navigation into distance editing; neither suits the individually filtered push links. Proposal 1: label · revise | n6 | Preserve n6's centered primitive text. Validate mode as fine or coarse; retain 0.01 mm or 1 mm for known linear axes, prefix Linear when mixed, and mark degree entries using the resolved machine.axes unit. For rotary-only show a short rotary-navigation indication without an angular step. For unsupported units avoid claiming a usable mm step. Hide the increment when no final axes are visible. | label has no horizontal text alignment prop. The mode ternary currently treats any non-fine argument as coarse, and a unit cue should follow the same resolved axis source used at the destination. Proposal 2: stack · accept | n8–n13 axis buttons | Use a wrapping row stack with a visible gap and equal grow/basis peers. Retain the shown two-column arrangement for four axes; measure three-column primary and secondary rows for five or six on wide roots. Count only visible mapped axes, preserving the Y profile rule. Bypass a sole safe link only after confirming the destination retains mode/step context and one Back returns to the meaningful parent. | Avoids dead space and makes additional axes reachable without a joined selection control. Proposal 3: empty_state · accept | n14 | Use a small neutral empty_state with title “No axes reported” in the remaining body, driven by the existing final negated visibility expression. Keep the mode title, Back/Home/Stop and avoid adding an unverified discovery action. | Makes a genuinely empty configuration distinguishable from a broken grid. Checks/uncertainties: Exercise every host with fine and coarse arguments and zero through six axes, sparse configured_axes, remapped IDs, degree and linear A/B/C, pure-lathe Y suppression and hybrid profiles. Test invalid mode separately. | Check that the negated empty-state predicate exactly mirrors the six final visibility conditions. Use small empty_state without an action and preserve the task title and exits. | Compare the present 2×2 four-axis baseline with a wrapping stack having explicit measured peer minimum widths. Verify no stranded large final tile or phantom hidden-axis row, especially five/six axes and 360 chords. | For each choice verify a push to move-axis.yaml with the logical axis and original mode, not a jog. A sole-link bypass must preserve the shown increment and one-Back return; otherwise retain this context. Test physical focus, touch, resize and continuous overflow. | The pictured A has no visible unit. Only fine mode with four choices is rendered. Per-host mappings, single-link history and physical hit sizes are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/motion-step-menu.yaml: 3.49-inch bar, landscape cnc/motion-step-menu.yaml 5 34.1 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion-step-menu.yaml: 3.49-inch bar, landscape laser/motion-step-menu.yaml 4 34.1 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion-step-menu.yaml: 3.49-inch bar, landscape marlin/motion-step-menu.yaml 3 34.1 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion-step-menu.yaml: 3.49-inch bar, landscape plotter/motion-step-menu.yaml 3 34.1 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion-step-menu.yaml: 3.49-inch bar, landscape printer/motion-step-menu.yaml 3 34.1 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion-step-menu.yaml: 3.49-inch bar, landscape prusa/motion-step-menu.yaml 3 34.1 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion-step-menu.yaml: 3.49-inch bar, landscape smoothie-glcd/motion-step-menu.yaml 5 34.1 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/motion-step-menu.yaml: 2.41-inch cnc/motion-step-menu.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion-step-menu.yaml: 2.41-inch laser/motion-step-menu.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion-step-menu.yaml: 2.41-inch marlin/motion-step-menu.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion-step-menu.yaml: 2.41-inch plotter/motion-step-menu.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion-step-menu.yaml: 2.41-inch printer/motion-step-menu.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion-step-menu.yaml: 2.41-inch prusa/motion-step-menu.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion-step-menu.yaml: 2.41-inch smoothie-glcd/motion-step-menu.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/motion-step-menu.yaml: 1.85-inch round cnc/motion-step-menu.yaml 7 16.0 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion-step-menu.yaml: 1.85-inch round laser/motion-step-menu.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion-step-menu.yaml: 1.85-inch round marlin/motion-step-menu.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion-step-menu.yaml: 1.85-inch round plotter/motion-step-menu.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion-step-menu.yaml: 1.85-inch round printer/motion-step-menu.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion-step-menu.yaml: 1.85-inch round prusa/motion-step-menu.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion-step-menu.yaml: 1.85-inch round smoothie-glcd/motion-step-menu.yaml 7 16.0 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/motion-step-menu.yaml: 3.49-inch bar, portrait cnc/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion-step-menu.yaml: 3.49-inch bar, portrait laser/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion-step-menu.yaml: 3.49-inch bar, portrait marlin/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion-step-menu.yaml: 3.49-inch bar, portrait plotter/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion-step-menu.yaml: 3.49-inch bar, portrait printer/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion-step-menu.yaml: 3.49-inch bar, portrait prusa/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion-step-menu.yaml: 3.49-inch bar, portrait smoothie-glcd/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s7
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s7). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/motion-step-menu.yaml: Fine motion: The heading already names the mode. Removing a second heading and icon makes the step size the first fact above the axis choices.

### Historical comparison or proposal — screen-layout-trials.html #trial8
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial8). Historic evidence; reconcile actual current revision before acting.

Fine motion: My assessment Accept. All four axis names line up under their icons. The layout retains the step size, key hint and footer. There is still spare space on the square display. Kilo The X card centers the motion icon above the axis label rather than beside it, giving each tile stronger alignment and a clearer touch target with no lost labels.

### Historical comparison or proposal — screen-layout-trials.html #trial8
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial8). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion-step-menu.yaml: Fine motion: My assessment Accept. All four axis names line up under their icons. The layout retains the step size, key hint and footer. There is still spare space on the square display. Kilo The X card centers the motion icon above the axis label rather than beside it, giving each tile stronger alignment and a clearer touch target with no lost labels.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../../docs/research/screen-reviews/cnc/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/motion-step-menu.yaml: # CNC Motion Step Menu Reviewed the initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). Fine motion fits in the round header. The compact fold cuts into the Z/A row near the marker. Round and landscape show all four axes in the synthetic profile. See the [shared findings](../shared-causes.md). Alternate themes, focused, scrolled, disabled and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../../docs/research/screen-reviews/laser/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/motion-step-menu.yaml: # Fine motion alias Historical browser capture with a synthetic controller. These snapshots resolve the parameter to Fine motion and show 0.01 increments. Compact shows the first row; round and desktop expose the complete set of permitted axes. Other parameter values are separate rows. The fixture exposes X, Y, Z and A for Laser. | Initial preview | JPEG SHA-256 | | --- | --- | | 256×144 | `6ef368c4c5cc222e07019aa7f89c0047bf1bfec9184825c742c371accdf630fc` | | 360×360 round | `3fe314c875c0e1427e77f3a53ef6229f3a3e22656dfb02691f53eff082ba39a7` | | 1280×720 | `ef822cdb4d1583e8010cef5448027bfca7605f3cc437645c37f1ecf6643ec927` | No control was activated. Interaction and other states remain open.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../../docs/research/screen-reviews/marlin/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion-step-menu.yaml: # Fine motion default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3fe314c875c0e1427e77f3a53ef6229f3a3e22656dfb02691f53eff082ba39a7`). The generic route opens Fine motion. The 0.01 increment explanation and X/Y/Z/A links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/motion-step-menu.md#browser-initial-1280720-desktop). SHA-256 `ef822cdb4d1583e8010cef5448027bfca7605f3cc437645c37f1ecf6643ec927`. Alternate states and interaction require separate evidence. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../universal-small/fine-motion.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `c74a9f15a751bb96367528cb4f58721768339f3960059afa13d7c75cbf36428f`.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../../docs/research/screen-reviews/plotter/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/motion-step-menu.yaml: # Fine motion default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3fe314c875c0e1427e77f3a53ef6229f3a3e22656dfb02691f53eff082ba39a7`). The JPEG exactly matches the [Marlin review](../marlin/motion-step-menu.md). The four axes and fine increment explanation fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/motion-step-menu.md#browser-initial-1280720-desktop). SHA-256 `ef822cdb4d1583e8010cef5448027bfca7605f3cc437645c37f1ecf6643ec927`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `50906202372e5743b46e5deaee917fda304d932e222c1545028349e0bb8339f0` for plotter. Fine positioning guidance and X and Y fit. Other axes continue below the scroll cue. No control was activated.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../../docs/research/screen-reviews/printer/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion-step-menu.yaml: # Motion step menu Source is `examples/interface-sets/printer/motion-step-menu.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `7d5b3ecbe7604929c84d61da53afa39b54f1fcf577e36ac69c5061d005984939`). The fine positioning card and X/Y actions fit. The lower axis row needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `adc998a1c9cc5b949f4aa7a6123211f68d586167a3f8998b55cf0fc4d58d0b96`. The positioning instruction and X and Y choices fit. Historical desktop Printer browser replay JPEG SHA-256 `4be94869882f9319f54946e1da25f90e18a6c39d5786f743e394c236fe9cfead`. Guidance and all four axis choices fit.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../../docs/research/screen-reviews/prusa/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion-step-menu.yaml: # Fine motion default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3fe314c875c0e1427e77f3a53ef6229f3a3e22656dfb02691f53eff082ba39a7`). The JPEG exactly matches the [Marlin review](../marlin/motion-step-menu.md). The four axes and fine increment explanation fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/motion-step-menu.md#browser-initial-1280720-desktop). SHA-256 `ef822cdb4d1583e8010cef5448027bfca7605f3cc437645c37f1ecf6643ec927`. Alternate states and interaction require separate evidence. ## Historical compact operations review 10 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../prusa/fine-motion.md#historical-compact-operations-review-10). No control was activated. JPEG SHA-256 `6ef368c4c5cc222e07019aa7f89c0047bf1bfec9184825c742c371accdf630fc`.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../../docs/research/screen-reviews/smoothie-glcd/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion-step-menu.yaml: # Fine motion default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3fe314c875c0e1427e77f3a53ef6229f3a3e22656dfb02691f53eff082ba39a7`). The JPEG exactly matches the [Marlin review](../marlin/motion-step-menu.md). The four axes and fine increment explanation fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The Fine positioning guidance and four axis destinations fit in a two-column layout above the fixed footer. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `ef822cdb4d1583e8010cef5448027bfca7605f3cc437645c37f1ecf6643ec927`. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The fine-step explanation and X and Y labels are visible. Other axes continue below the cue. No control was activated. JPEG SHA-256 `345d2e1719464230722ad2eb1fde8fb1ef78609a31cf4a953e4be7282ae1b068`.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M185 motion picker terminology
Current laser Motion, Fine/Coarse axis picker and Z positioner: 18/18 journeys show mode and magnitude consistently; Back restores axis and original Motion focus; no motion activation. [Native evidence](../../../../docs/research/shift-notes-iris-20261224/M185-LASER-MODE-VOCABULARY-20261229.json). Pixel review and other families remain open. No source changes.
