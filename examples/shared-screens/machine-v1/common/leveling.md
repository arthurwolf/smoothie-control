# Bed and calibration — screen design history

**Source:** [leveling.yaml](leveling.yaml) · ID `machine-v1-common-leveling` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a1b8b9733297c1102effb4bd8bdafafa5c9e0d0f07712edb59dde4f0620f990f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Bed and Z calibration hub with homing state, probe reading, live Z and home offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (35), `container` (28), `text` (28), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Bed and calibration`, `Z reference not reported`, `Reference`, `Probe signal unavailable`, `Probe observation`, `Reported Z unavailable`, `Live Z adjustment`, `Home Z offset`, `Back`, `Stop`, `Bed`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Prusa: Home > [Control] Control > [Calibration and tests] Bed and calibration
- Prusa: Home > [More controls] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration

Outgoing authored navigation targets (sample): `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/common/babystep.yaml`, `shared/machine-v1/common/z-offset-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [control.md](../../../interface-sets/prusa/control.md), [prepare.md](prepare.md).

Shared body for 4 explicit aliases: [marlin/leveling.yaml](../../../interface-sets/marlin/leveling.md), [printer/leveling.yaml](../../../interface-sets/printer/leveling.md), [prusa/leveling.yaml](../../../interface-sets/prusa/leveling.md), [smoothie-glcd/leveling.yaml](../../../interface-sets/smoothie-glcd/leveling.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2039/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+35/−77).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+48/−48).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+45/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+63/−50).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 193. At 800×480 four full-width links fit, but the status above each can appear detached from its corresponding button. The 360 round version already shows all four and should remain the compact baseline. The 256×144 view ends below Reported Z: 30 mm; the 640×172 bar cuts that reading at the scroll boundary before either Z destination. This hub opens tasks; its displayed Z is not a home offset and its probe text is not a measured mesh. Proposal 1: panel · accept | n6–n12 | Use a plain two-column body on 800×480 and 640×172. Pair reference and conditional probe functions in one region and reported Z with Live Z adjustment and Home Z offset in the other. Allocate only visible rows; preserve one column on the circle and 144p. Refit peer captions rather than relying on inherited fixed font pins. | Brings the two Z destinations into the first short-bar view without shrinking them. Proposal 2: card · accept | n6/n7 and n8/n9 | Use small-padding plain-content cards without duplicate titles on roomy roots, each containing the relevant state and its named route with a distinct button border. Apply the probe visibility test to the whole group. | Associates an observation with the corrective destination rather than its neighboring action. Proposal 3: key_value · accept | n10 | Show Reported Z as an inline foreground pair on wide layouts and compact stacked value where needed. Preserve exact signed controller value and unit and distinguish stale, No reading and absent mapping. Do not present it as a saved offset. | Lets the operator compare current Z with the intended task without interpreting a generic unavailable string. Proposal 4: label · revise | n6 / n8 | Use foreground body labels only where measured to fit. Retain wrapping primitive text on dense roots with the original configured-Z homing lookup and three-way probe logic. Hide both probe nodes together under machine.interface_profile.probe == true. | The label template does not expose wrap or text alignment, and body-role text on every compact root may push usable links offscreen. Proposal 5: scroll_area · accept | n7 / n9 / n11 / n12 | Use one labeled vertical fill viewport with a trailing affordance for genuine overflow on compact roots, with external Back/Home/Stop. Reveal an observation and its focused route together when space permits. | Keeps Home Z offset and Live Z reachable without paging. Proposal 6: alert · additional | n10 reported Z | Where the axis observation is explicitly stale, use a compact nonclosable warning with a short Z-specific stale message replacing the unavailable line. Use an admitted information icon and an action only if a verified explanatory destination exists. Preserve both downstream Z links and their guards. | Distinguishes an old position from a missing mapping without claiming the machine has lost its reference. Checks/uncertainties: Compare wide two-column layouts with and without probe, including the 640 rail and long pinned captions; remove pins only after remeasurement. | Exercise known_homed, known_unhomed, missing reference, probe open/triggered/unavailable, Z zero, negative, wrong or missing unit, stale and unconfigured. | Verify the homing, probe, babystep and z-offset-alt pushes independently on all four hosts. Neither focus nor activation on this hub issues a motion request. | Check scrolling to Home Z offset, return and resizing by touch, wheel, encoder, joystick and two-button input. | No mesh list, histogram bins or controller-supported calibration sequence is shown. Neither historical leveling_heatmap nor histogram proposal is justified here; a toast or popover also cannot replace persistent status. Actual stale-help route and hardware hit bounds are unknown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/leveling.yaml: 2.41-inch marlin/leveling.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/leveling.yaml: 2.41-inch printer/leveling.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/leveling.yaml: 2.41-inch prusa/leveling.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/leveling.yaml: 2.41-inch smoothie-glcd/leveling.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/leveling.yaml: 1.85-inch round marlin/leveling.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/leveling.yaml: 1.85-inch round printer/leveling.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/leveling.yaml: 1.85-inch round prusa/leveling.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/leveling.yaml: 1.85-inch round smoothie-glcd/leveling.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/leveling.yaml: 3.49-inch bar, portrait marlin/leveling.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/leveling.yaml: 3.49-inch bar, portrait printer/leveling.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/leveling.yaml: 3.49-inch bar, portrait prusa/leveling.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/leveling.yaml: 3.49-inch bar, portrait smoothie-glcd/leveling.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — leveling.md
Source: [leveling.md](../../../../docs/research/screen-reviews/marlin/leveling.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/leveling.yaml: # Bed and leveling Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8dccdcf430003a80c8798af57777b3362f430e78b0483582682bf7a809e58979`). The first three navigation rows fit. The historical title truncates and the restricted mesh action starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/leveling.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `10830ada929e4417e93b474c5d0d56eea868cd66e09d0997b371382981a47a8b`. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/leveling.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `85388ca1fbc3b0eb5f7bf267bfe20fa3b5964dbcceadb776ec9653438987513a`.

### Existing Markdown review (recorded at earlier revision) — leveling.md
Source: [leveling.md](../../../../docs/research/screen-reviews/printer/leveling.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/leveling.yaml: # Leveling Source is `examples/interface-sets/printer/leveling.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `599d8add9bf781315958e8ab15e1746e112fe6dd13572db8ad5d60696b40b3e3`). Reference axes, Probe observation and Live Z adjustment fit. Additional content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `bfc8cac017ff05f201424745f2a8a83f6169727245a3b196c27f3181458c237f`. Three destinations and the subdued mesh action fit. Its explanation continues below the scroll cue. Historical desktop Printer browser replay JPEG SHA-256 `e270462f1b3a5fc4372724ea5c693f1bb8504cc2226f64b0bc489ff28e97ff8d`. Three destinations and the subdued mesh action and explanation fit.

### Existing Markdown review (recorded at earlier revision) — leveling.md
Source: [leveling.md](../../../../docs/research/screen-reviews/prusa/leveling.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/leveling.yaml: # Bed and leveling Historical round browser first frame at 360×360 with the synthetic profile (JPEG `fff3f410426b4791e87c9dbdefdad5910101a911e02ee6e45f6c7da1cbfbc4ee`). The first three navigation rows fit. The historical title truncates and the restricted mesh action starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/leveling.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `10830ada929e4417e93b474c5d0d56eea868cd66e09d0997b371382981a47a8b`. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/leveling.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `85388ca1fbc3b0eb5f7bf267bfe20fa3b5964dbcceadb776ec9653438987513a`.

### Existing Markdown review (recorded at earlier revision) — leveling.md
Source: [leveling.md](../../../../docs/research/screen-reviews/smoothie-glcd/leveling.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/leveling.yaml: # Bed and leveling Historical round browser first frame at 360×360 with the synthetic profile (JPEG `fff3f410426b4791e87c9dbdefdad5910101a911e02ee6e45f6c7da1cbfbc4ee`). The first three navigation rows fit. The historical title truncates and the restricted mesh action starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. Reference axes, Probe observation and Live Z adjustment fit. Mesh bed leveling looks disabled and its two-line explanation is visible. No control was activated. JPEG SHA-256 `10830ada929e4417e93b474c5d0d56eea868cd66e09d0997b371382981a47a8b`. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. The three navigation destinations and the subdued mesh action fit, along with the verified-probe-routine advisory. No control was activated. JPEG SHA-256 `85388ca1fbc3b0eb5f7bf267bfe20fa3b5964dbcceadb776ec9653438987513a`.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M155 point-of-choice timing
Thirteen native cloud cases open Live Z and Home Z as distinct routes with Back. The baseline choice labels omit timing; isolated literal candidate says Live Z now / Home Z at homing and preserves exact focused rectangles, routes and Back. The two round 240 choices require scroll into focus in both versions. No source adoption or machine effects; pixel text fitting and hardware pending. [Replay and exact patch](../../../../docs/research/shift-notes-iris-20261224/M155-TIMING-CHOICE-CLOUD-20261229.json).
