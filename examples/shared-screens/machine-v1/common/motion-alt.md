# Manual movement — screen design history

**Source:** [motion-alt.yaml](motion-alt.yaml) · ID `machine-v1-common-motion-alt` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b05523a8e49a3035f1ee5d2055af7a84585b1bb87b9a61f5bef258300941837d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Root kind: `container`.
- Component/node kinds in current source: `button` (156), `navigate` (147), `container` (90), `text` (63), `back` (9), `icon` (8), `axis_jog_steps` (3), `axis_pad` (3), `z_control` (3).
- Current visible labels from authored roots (sample, not a render): `Manual movement`, `Jog X`, `Jog Y`, `Jog Z`, `Jog A`, `Jog B`, `Jog C`, `Filament setup`, `Reference`, `Work system`, `Z offset`, `Probe`, `Exact preset`, `Fine · 0.01 mm`, `Coarse · 1 mm`, `Back`.
- Addressable binding references (sample): `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `(machine.configured_axes.X ?? "x")`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Exact Y" : "Exact"`.
- Current variant roots: 8 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_width": 720, "min_height": 360, "shape": "rect", "priority": 30}`; `{"min_width": 560, "min_height": 440, "shape": "rect", "priority": 31}`; `{"min_width": 720, "min_height": 440, "shape": "rect", "priority": 35}`; `{"max_height": 240, "min_height": 160, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 37}`.

Authored navigation examples:
- Printer: Printer dashboard > [Move] Manual movement
- Marlin: Info screen > [Menu] Main > [Motion] Manual movement
- Prusa: Home > [Control] Control > [Move axis] Manual movement

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/filament.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/z-offset-alt.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/motion/motion-step-menu.yaml`, `shared/machine-v1/common/absolute-move.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (5, not a reachability claim): [main.md](../../../interface-sets/marlin/main.md), [home.md](../../../interface-sets/printer/home.md), [control.md](../../../interface-sets/prusa/control.md), [jog-increment.md](../../../interface-sets/smoothie-glcd/jog-increment.md), [prepare.md](prepare.md).

Shared body for 4 explicit aliases: [marlin/motion.yaml](../../../interface-sets/marlin/motion.md), [printer/motion.yaml](../../../interface-sets/printer/motion.md), [prusa/motion.yaml](../../../interface-sets/prusa/motion.md), [smoothie-glcd/motion.yaml](../../../interface-sets/smoothie-glcd/motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+4906/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−58).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+74/−67).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+165/−23).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4040/−4939).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 19:16:48.6403263350 examples/shared-screens/machine-v1/common/motion-alt.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "warning", "path": "examples/shared-screens/machine-v1/common/motion-alt.yaml", "message": "no description in descriptions.yaml"}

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

Catalogue case 195. The 800×480 version has a serious inconsistency: Waiting for status and No reading for X/Y/Z/A coexist with an unqualified 30.00 mm Z display. Its large wheel and Z steps dominate the viewport and Jog X is partially visible below. The 360 and 256×144 variants instead present axis links, setup routes and fixed XY map; 640×172 uses the same compact pattern with the map above three primary axis cells. These are distinct interaction models, not interchangeable motor controls. Proposal 1: z_control · revise | motion_z_control | Render the control only for a mapped, current, known non-null mm Z reading consistent with its actual axis; bind that numeric value, retain the complete enabled_when, direct_steps:true, show_home:false, feed_rate:60 and both 10 limits. Otherwise replace the whole widget with a local reason. Verify device travel bounds and service enforcement; do not invent a floor or claim 10 mm is confirmed. | z_control reads its configured machine.axes value whenever the supplied value is null. Its min_z and disabled props are decode-time, not live bindings; the default floor is -1000. Direct steps above, not equal to, confirm_above require a second press. Proposal 2: axis_pad · revise | motion_xy_wheel | Retain the mapped pad only on fitting roots with both axes eligible. Preserve the external job, timestamp, unit, validity and capability gates, also require non-null current positions. Keep feed 300, max_step 10, no hub, and existing encoder step. Measure the 200/260 px pad and 14% corner targets; fix internal collision or unsafe gesture arbitration in the shared engine/component if verified. | The expansion allows Idle or Jog and sends a segment request on press, not release. Encoder adjustments are unconfirmed and clamped to five detents. Captions and ring coordinates are internal, not authored styling props. Proposal 3: key_value · accept | motion_position_x through motion_position_c | Use aligned foreground inline pairs with exact value strings and actual units. Show only configured or mapped axes under a verified frame label. Add compact primary-axis observations above their navigation links where height permits, retaining rotary axes separately. | Improves correspondence between the operator's chosen axis and its current reading. Proposal 4: label · revise | n9 / n11 / n14 / n52 | Keep n52 as a button with entry:exact and its original axis resolution. Bind its text to that same resolved axis, including valid fallback axes; block stale selections rather than silently switching targets. Use centered wrapping text for encoder state and explicit X/Y-specific blockers. Keep Exact preset as the preferences route. | A label cannot replace the actionable Exact button or guarantee its centered alignment. Proposal 5: alert · revise | motion_x_steps / motion_xy_wheel / motion_z_control | Use a single compact nonclosable warning for each distinct blocker, with a verified stale-position information/help path where available. Give radial steps an explicit mapped-X presence/current-mm gate plus existing job and authority protections; retain their internal travel and feed checks. Keep longitudinal and radial labeling. | axis_jog_steps already expands into guarded per-distance pairs, but its current X fallback can select x when a configured map lacks X. Parent readiness must not depend on Y for a pure lathe. Proposal 6: empty_state · accept | n35 | Center No axes reported in the observation region only when the final configured-axis set is empty; keep available setup/navigation links outside. | Explains a truly empty position pane without abandoning the whole task. Proposal 7: panel · accept | n6–n20 | On 640×172 group axis links into equal growing rows and pair related setup links in two columns when captions fit. Preserve 360 and 144p first-axis grouping and the existing XY-map visibility and side rail. | Reclaims horizontal space for Reference and work-system access. Proposal 8: scroll_area · revise | n36–n46 | Use a labeled vertical scroll_area for secondary links only, not the active pad. Give the region a usable minimum height, reclaim oversized pad space if needed, and keep Exact, XY map and exits outside. Validate engine gesture routing before adoption. | An enclosing scroll area cannot prevent the pad's press handler from requesting a jog at the beginning of a swipe. Checks/uncertainties: Use non-actuating traces for all ring directions, boundaries, crossed limits, 0.1/1/10 steps, feed caps, encoder detents and duplicate suppression. | Check timestamp zero, stale/null Y or Z, active and transitioning jobs, pure XZ and mixed profiles, remapping, rotary units and zero axes. | Verify all four callers, exact fallback identity, Fine/Coarse arguments, scrolling and return across size changes. No motion from focus, navigation, blocked input or reconnect. | Actual controller lower-limit policy, native gesture capture, clock freshness and mapping reconciliation require evidence. Historical joystick alternatives would change fixed-step semantics and introduce release-triggered multi-axis requests.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: 3.49-inch bar, landscape marlin/motion.yaml 11 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion.yaml: 3.49-inch bar, landscape printer/motion.yaml 11 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion.yaml: 3.49-inch bar, landscape prusa/motion.yaml 11 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion.yaml: 3.49-inch bar, landscape smoothie-glcd/motion.yaml 12 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: 2.41-inch marlin/motion.yaml 22 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion.yaml: 2.41-inch printer/motion.yaml 22 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion.yaml: 2.41-inch prusa/motion.yaml 22 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion.yaml: 2.41-inch smoothie-glcd/motion.yaml 23 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: 1.85-inch round marlin/motion.yaml 13 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion.yaml: 1.85-inch round printer/motion.yaml 13 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion.yaml: 1.85-inch round prusa/motion.yaml 13 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion.yaml: 1.85-inch round smoothie-glcd/motion.yaml 14 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: 3.49-inch bar, portrait marlin/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion.yaml: 3.49-inch bar, portrait printer/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion.yaml: 3.49-inch bar, portrait prusa/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion.yaml: 3.49-inch bar, portrait smoothie-glcd/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: 5-inch marlin/motion.yaml 22 5.0 x 5.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion.yaml: 5-inch printer/motion.yaml 22 5.0 x 5.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion.yaml: 5-inch prusa/motion.yaml 22 5.0 x 5.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion.yaml: 5-inch smoothie-glcd/motion.yaml 23 5.0 x 5.0

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: marlin/motion.yaml roobot-dark · 600 px 79.06 79.70 +0.644

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: marlin/motion.yaml · roobot-dark · 600 × 450 74.76 73.72 +1.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: marlin/motion.yaml · roobot-dark · 600 67.35 63.75 +5.3% 42

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../../docs/research/screen-reviews/marlin/motion.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/motion.yaml: # Manual movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `f9731d3bb7882da161dee6a097fddc459522680c72b8ef865198e126bc0c1228`). The heading truncates. Fine positioning, Travel positioning and Jog X fit. The following link meets the historical marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/motion.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `ff155b7d8f562ee415904ab26c00dd4eed65d27e3dc16c3470782b8458354cdc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `f424fdcf9dc238d5f3eefbf13e38e3971d132b3f537cad66a8b50944b3f1f917` for marlin. The first four movement links fit. Jog Z reaches the scroll edge above the fixed footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../../docs/research/screen-reviews/printer/motion.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/motion.yaml: # Motion Source is `examples/interface-sets/printer/motion.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `331f70547d30712166be07151b23b9af83359d13adb9a5babc1455a76796e9b5`). Fine positioning, Travel positioning and Jog X fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `edb6d6cb219f982acfa8453c7e90c8ddb0572beaf165321cbf4e2522fcfbb015`. Four movement destinations fit. Jog Z starts at the scroll cue. Historical desktop Printer browser replay JPEG SHA-256 `178f7ce88a04d69c1b900faae5d0169933a630315f355a7d8c360047af63bdee`. All ten movement destinations fit.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../../docs/research/screen-reviews/prusa/motion.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/motion.yaml: # Manual movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b21b84c7b4b8b13ff78704272e8670c38e7be9a3629b893ca3ca62205deed873`). The heading truncates. Fine positioning, Travel positioning and Jog X fit. The following link meets the historical marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/motion.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `ff155b7d8f562ee415904ab26c00dd4eed65d27e3dc16c3470782b8458354cdc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `0c09ccfa8f0a7a439665b0f824de0d41aebe8c3d4f39ca720b33f548f762c077` for prusa. The first four movement links fit. Jog Z reaches the scroll edge above the fixed footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../../docs/research/screen-reviews/smoothie-glcd/motion.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/motion.yaml: # Manual movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0e3ed441f397a0d74eb39bb72a7eb1b5494550a5f8368f794be77851a5cf278b`). The heading truncates. Fine positioning, Travel positioning and Jog X fit. The following link meets the historical marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. All ten movement destinations fit, from Fine positioning through Probe. No control was activated. JPEG SHA-256 `ff155b7d8f562ee415904ab26c00dd4eed65d27e3dc16c3470782b8458354cdc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `923771472f9b1d1ea90638fb296862c144ad3ac4fc0512a6a9a8a5d690be4631` for smoothie-glcd. The first four movement links fit. Jog Z reaches the scroll edge above the fixed footer. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.
