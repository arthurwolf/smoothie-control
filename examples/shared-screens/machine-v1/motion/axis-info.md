# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `machine-v1-motion-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dfa5ea2fbd548a957baae2b160f1c46efa59f58917632e2422fc94b529c6312b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Root kind: `container`.
- Component/node kinds in current source: `text` (133), `container` (84), `button` (63), `navigate` (49), `back` (7), `banner` (7), `machine_request` (7), `refresh_status` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Axis positions`, `Position is stale`, `X machine`, `Reference not reported`, `Y machine`, `Z machine`, `A machine`, `B machine`, `C machine`, `Refresh`, `Back`, `Stop`, `Axis readings`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions
- CNC: CNC operating modes > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Axis positions] Axis positions
- CNC: CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Axis positions] Axis positions

Outgoing authored navigation targets (sample): `shared/machine-v1/information/observe-axis.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-center.md](../../../interface-sets/smoothie-glcd/coordinate-center.md), [coordinate-center-alt.md](../common/coordinate-center-alt.md), [coordinate-center.md](../common/coordinate-center.md).

Shared body for 7 explicit aliases: [cnc/axis-info.yaml](../../../interface-sets/cnc/axis-info.md), [laser/axis-info.yaml](../../../interface-sets/laser/axis-info.md), [marlin/axis-info.yaml](../../../interface-sets/marlin/axis-info.md), [plotter/axis-info.yaml](../../../interface-sets/plotter/axis-info.md), [printer/axis-info.yaml](../../../interface-sets/printer/axis-info.md), [prusa/axis-info.yaml](../../../interface-sets/prusa/axis-info.md), [smoothie-glcd/axis-info.yaml](../../../interface-sets/smoothie-glcd/axis-info.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4242/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+87/−243).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2462/−321).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+204/−256).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3989/−6159).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-08 · Session input (authorship unverified), Claude 9f6f03c0-6360-41c1-a695-2b8379f86b99 item 02066250-e096-4933-acd3-fe5b48b6e76d: None until Arthur says to resume (his last instruction: "pause this work for now"). On resume, follow the plan's resume steps: "capture and view group 009 (set files plus `examples/shared-screens/machine-v1/motion/axis-info.yaml`); check how the capture tool renders shared screens now that the per-set alias files are gone...; re-point page chapters 004-006 at override-adjust; add the machine name to the sheet captions."
- 2026-12-09 · Session input (authorship unverified), Claude 9f6f03c0-6360-41c1-a695-2b8379f86b99 item 4c1d23f2-0345-4b10-9509-e17c6e65c756: nstruction: "pause this work for now"). Continue answering Stop-hook firings with the short pause/status message and no tool calls. On resume, follow the plan's resume steps: "capture and view group 009 (set files plus `examples/shared-screens/machine-v1/motion/axis-info.yaml`); check how the capture tool renders shared screens now that the per-set alias files are gone...; re-point page chapters 004-006 at override-adjust; add the machine name to the sheet captions." Re-read `generate.py` before editing (the peer session may have changed it) and do not generate while `$S/gen.peer` or `gen.log` shows a concurrent run.
- 2026-12-09 · Session input (authorship unverified), Claude 9f6f03c0-6360-41c1-a695-2b8379f86b99 item 996f6411-a6d8-4167-98eb-96e4c6cba4b6: nstruction: "pause this work for now"). Continue answering Stop-hook firings with the short pause/status message and no tool calls. On resume, follow the plan's resume steps: "capture and view group 009 (set files plus `examples/shared-screens/machine-v1/motion/axis-info.yaml`); check how the capture tool renders shared screens now that the per-set alias files are gone...; re-point page chapters 004-006 at override-adjust; add the machine name to the sheet captions." Re-read the plan (53 `[s]` lines) and `generate.py` before editing (the peer session changed them) and do not generate while `$S/gen.peer` or `gen.log` sh
- 2026-12-09 · Session input (authorship unverified), Claude c0017e38-2133-4f8c-ba7b-030baebd06db item 63288e98-5009-4757-beb0-26ccafdfa7ce: - Generated outputs changed in the scratch `root/`: `{cnc,laser,lathe,marlin,plotter,printer,prusa,smoothie-glcd,universal,universal-large,universal-small}/homing.yaml` and `*/peripherals.yaml`, `{lathe,universal,universal-small,universal-large}/axis-info.yaml`, and `examples/shared-screens/machine-v1/motion/axis-info.yaml`.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/motion/axis-info.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 47. The most visible defect is loss of reference status: Reference not reported is truncated even at 800×480, cut in all four round rows and reduced to fragments at 256×144 and 640×172. The 800 view separates observations from their eye actions with a blank band; Refresh is partly or wholly below the short views. The stale banner appears above apparently plausible numbers. These are machine-frame positions, not work coordinates or jog controls. Proposal 1: banner · accept | position_stale | Extend the small nonclosable warning to stale observations on every displayed configured axis, including A/B/C where present. Keep the banner within round chords and pair it with per-axis validity wording. Only display a last value as such, never as current via the controller_length fallback. | A rotary-only stale report becomes visible without making every valid axis look stale. Proposal 2: stack · accept | n33 | Place each observation and its eye button in an aligned small-gap group. On wide panels use equal growing columns with a shared Machine heading and prominent signed values; on round use compact aligned rows with the corresponding named eye action. Keep n33–n38 visibility, profile exclusions and lowercase axis arguments intact. | Removes the unused band and makes the selected detail target obvious, unlike a detached picker. Proposal 3: label · revise | n11 | For each mapped axis branch first on validity. Show a supplied known value with its reported human-readable unit, a clearly qualified Last value only when stale data may be displayed, otherwise Stale or No reading. Never infer mm from controller_length. Use short three-way reference labels derived from machine.homed, with explicit axis-aware accessible context and wrapping primitive text where needed. | The value bindings currently allow controller_length values through a fallback even when validity is not known; the normal known branch may also print controller_length literally. Label's text child does not implement configurable wrapping or automatic accessible context. Proposal 4: scroll_area · accept | n39 | Reserve the existing shell exits and a compact accessible Refresh placement first on short roots; use a single vertical body around complete axis groups if overflow remains. On 640×172 try an adjacent Refresh column instead of the cut third row. Keep primary values together on entry. | Makes refresh reachable without paging or reducing the measurements to illegible text. Proposal 5: icon_button · additional | position_stale | Where a verified stale-position help destination and admitted help asset exist, put a separate labeled help icon beside the warning banner in a measured row. Keep the banner informational icon passive or use its documented action_text/action event for the same verified route. | Provides an identifiable help route without treating a warning as a movement control or adding a fabricated refresh mechanism. Checks/uncertainties: Test all seven hosts and sparse configured_axes mappings, including zero, one, two, four and six axes, pure-lathe Y exclusion and hybrid profiles. Ensure absent mappings do not create phantom readings or orphaned eye buttons. | Check all known_homed, known_unhomed and absent combinations, large signed values, valid zero, rotary units and stale-only A/B/C reports. Preserve the machine frame in accessible names. | Preserve the n33–n38 observation pushes with lowercase logical axis arguments; verify correct detail and restored focus after return. | Exercise touch, wheel, encoder, joystick and two-button access to offscreen axes and Refresh. Verify refresh_status and checking/no-reply/not-sent outcomes, fixed Back/Home/Stop and no movement requests. | The exact stale-trigger source behind the displayed numbers, unit conventions, help destination and observation cadence are not established. The notes mention job progress but no corresponding node is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/axis-info.yaml: 3.49-inch bar, landscape cnc/axis-info.yaml 6 13.2 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/axis-info.yaml: 3.49-inch bar, landscape laser/axis-info.yaml 5 16.7 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/axis-info.yaml: 3.49-inch bar, landscape marlin/axis-info.yaml 4 22.5 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/axis-info.yaml: 3.49-inch bar, landscape plotter/axis-info.yaml 4 22.5 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/axis-info.yaml: 3.49-inch bar, landscape printer/axis-info.yaml 4 22.5 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/axis-info.yaml: 3.49-inch bar, landscape prusa/axis-info.yaml 4 22.5 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/axis-info.yaml: 3.49-inch bar, landscape smoothie-glcd/axis-info.yaml 6 13.2 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/axis-info.yaml: 2.41-inch cnc/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/axis-info.yaml: 2.41-inch laser/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/axis-info.yaml: 2.41-inch marlin/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/axis-info.yaml: 2.41-inch plotter/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/axis-info.yaml: 2.41-inch printer/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/axis-info.yaml: 2.41-inch prusa/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/axis-info.yaml: 2.41-inch smoothie-glcd/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/axis-info.yaml: 1.85-inch round cnc/axis-info.yaml 8 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/axis-info.yaml: 1.85-inch round laser/axis-info.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/axis-info.yaml: 1.85-inch round marlin/axis-info.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/axis-info.yaml: 1.85-inch round plotter/axis-info.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/axis-info.yaml: 1.85-inch round printer/axis-info.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/axis-info.yaml: 1.85-inch round prusa/axis-info.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/axis-info.yaml: 1.85-inch round smoothie-glcd/axis-info.yaml 8 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/axis-info.yaml: 3.49-inch bar, portrait cnc/axis-info.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/axis-info.yaml: 3.49-inch bar, portrait laser/axis-info.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/axis-info.yaml: 3.49-inch bar, portrait marlin/axis-info.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/axis-info.yaml: 3.49-inch bar, portrait plotter/axis-info.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/axis-info.yaml: 3.49-inch bar, portrait printer/axis-info.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/axis-info.yaml: 3.49-inch bar, portrait prusa/axis-info.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/axis-info.yaml: 3.49-inch bar, portrait smoothie-glcd/axis-info.yaml 7 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-36
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-36). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/axis-info.yaml: Axis observations: The observation index follows controller-configured identifiers, so reference and position views use the same axis mapping as jogging. Session transcript line 27972. Reference axes, machine status, dashboards, job monitors, probing and calibration use configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units. Before route examples/interface-sets/cnc/axis-info.yaml · source SHA-256 303a8454110d0210b9e1f45aaec063a81590dccfcc1dc9f0d583b3cdb520b060 After route examples/interface-sets/cnc/axis-info.yaml · source SHA-256 e1b0424296ddb47469566955bd1c8498191cc2651ced35bd4138c26bcb343e06

### Historical comparison or proposal — screen-layout-trials.html #saved37
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved37). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/axis-info.yaml: Axis positions: The wrapped group reserved unused space between readings and buttons. Let it measure its content and center the readings over their matching actions.

### Historical comparison or proposal — screen-layout-trials.html #saved37
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved37). Historic evidence; reconcile actual current revision before acting.

Axis positions: The wrapped group reserved unused space between readings and buttons. Let it measure its content and center the readings over their matching actions.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../../docs/research/screen-reviews/cnc/axis-info.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/axis-info.yaml: # CNC — Axis info The browser qualification capture for `examples/interface-sets/cnc/axis-info.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `fa9d3d6f66d595016c2c88ad9e7e5d18faaf4227b7060d8b27e1d76fdc34222d`. The header renders as “Axis…” with no visible full title in the starting viewport. The downward indicator touches the A label. X, Y and Z are separated by large gaps with little visible indication that they are choices. Check the focused and pressed states before deciding whether the minimal button treatment is intentional. This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending. ## Additional browser sizes Compact keeps the full title but the first metric is only partly visible. Wide keeps the full title and more metrics, but the four axis controls are still unusually sparse. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`. - 144p original scene JPEG SHA-256 `c2b242262a08b59a9b506a42b16c879b6557a4e989ca290703580ea2d4165249` - 720p original scene JPEG SHA-256 `65345227142b3415a29133d58e688a60b8dae522c4b8b61ef41a75d3bd1fc43e` The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The heading ellipsizes and the scroll marker touches A. JPEG SHA-256 `506f1dbce11c522f0b9dcf555f21f730446c2ef7c02840bad0e87aaf31f4f21f`. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../../docs/research/screen-reviews/laser/axis-info.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/axis-info.yaml: # Laser axis info ## Browser initial 256×144 The first four axis choices fit. The next card begins below the scroll edge. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `8b1c7f276fd413d1f9003c27722a620dccefada0db1d03348f54f31ba8c696f1`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Axis…”. The frame predates the [shared two-line title repair](../shared-causes.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `b5e6678b905f5e780c8188ce4e1fe23fd6c8602d351b42269251110dcd642672`. ## Browser initial 1280×720 desktop The full title and axis choices fit. Readouts continue below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `50f909bcf4de8d3e71fc8569ff9599b679db7057dcaef5c07189d3cf78c1759c`. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../../docs/research/screen-reviews/marlin/axis-info.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/axis-info.yaml: # Axis information Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3e5d9b5f9969d15c28bd107c050e3564e449ee1adb2f5a78e361154e24ba6167`). The historical header truncates to “Axis…”. X, Y and Z fit. The next axis is below the body clip and must be scrolled into view. Back and Stop are separately visible. No control was invoked. Current runtime, other geometries and interaction remain open. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../universal-small/axis-info.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `98e3b0e7666a197c0b0bd8f6a0c69f0e3b8be3a9440a035914b5e480837d8be4`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d1ceaaa64681e1d18746c7caae7d8831d0388a32b4584c2e3b9d344c9b557701` for marlin. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../../docs/research/screen-reviews/plotter/axis-info.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/axis-info.yaml: # Axis info The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `8b170144661aa626dbb8d7759827a807f848e7c55d2deee7ac3dca83f0d55954` | [Reviewed frame](../smoothie-glcd/axis-info.md) | ### Historical compact initial viewport Browser replay JPEG SHA-256 `e9e3f36406c3470aa54da2525eee881d0ba742ca99c89b6d9edba060e723b648` for plotter. The four axis links fit above the scroll cue. Observation rows continue below the initial edge. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `17fbea343df4055d6cbeb4c16b6c323e425550b55b4170045fb344d09319fb3c` for plotter. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../../docs/research/screen-reviews/printer/axis-info.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/axis-info.yaml: # Printer axis info ## Browser initial 256×144 Four axis links fit. Another item starts below the scroll edge. Validate selected-axis and capability variants separately. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `e7af9598f8a6eb90660e705f907ec35c4e82efb932226bc1bd37507845c30b42`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay X, Y and Z links fit. Further items require scrolling. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `2a04dfbae208e118365d3b97e46f28d0da4fe6cc059598f60c9b769caee4df16`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Four axis links and most readouts fit. The marker indicates further readings. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `735a5c1062b2f6dc38e0229ea58ada500a3c3f5f179b95e9261f1deb006c6eb8`. Viewed in the desktop overview. No active controller. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../../docs/research/screen-reviews/prusa/axis-info.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/axis-info.yaml: # Prusa axis info ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/axis-info.md). SHA-256 `8b1c7f276fd413d1f9003c27722a620dccefada0db1d03348f54f31ba8c696f1`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `32f1e9eb77733da11f82e323f4bab8e480d3425dbf7ddeea2a126d90f1092e01`). The historical header truncates to “Axis…”. X, Y and Z fit. The next axis is below the body clip and must be scrolled into view. Back and Stop are separately visible. No control was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `49710ccbad400c767802a436d93a08e53ab7907141c808bd50f6259b92fa0368` for prusa. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../../docs/research/screen-reviews/smoothie-glcd/axis-info.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/axis-info.yaml: # Axis information Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8b170144661aa626dbb8d7759827a807f848e7c55d2deee7ac3dca83f0d55954`). The historical header truncates to “Axis…”. X, Y and Z fit. The next axis is below the body clip and must be scrolled into view. Back and Stop are separately visible. No control was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `22da342ca09e14c13e178cdc15dfce8529f57edadff17574b1e14f2051573ae9` for smoothie-glcd. The four axis links fit above the scroll cue. Observation rows continue below the initial edge. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `fec5f26c3449f6b7d5016a9bd2eb694f065c11eeee81dd999721ae8af3fbe640` for smoothie-glcd. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R28 astra-46-3: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Pixel-identical: full signed value and metric/rotary units already fit. Full X and A values now visible rather than cropped at right edge; Refresh still mostly below viewport. Full signed X and rotary A units fit after reduction; retain stale banner and reported missing values. Good fit candidate. No production change or workflow approval. Baseline `968c8bba6755799119332a049964b2917c48b0e718f7342cc8c35ed4aaf0c6ea`; draft `7733d1d8375c9a1361f4abe9b0e0209817b8e89529cb163f9efa099b34ad0c8d`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-46-3).
