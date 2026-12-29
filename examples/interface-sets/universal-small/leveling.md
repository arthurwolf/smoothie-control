# Bed and calibration — screen design history

**Source:** [leveling.yaml](leveling.yaml) · ID `universal-small-leveling` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e615de9653f41cc0a858018b83b5a4b27139fad564d675cd295b3c60fda23497` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Bed and Z calibration hub with homing state, probe reading, live Z and home offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (36), `navigate` (30), `container` (24), `text` (24), `back` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Bed and calibration`, `Z reference not reported`, `Reference`, `Probe signal unavailable`, `Probe observation`, `Reported Z unavailable`, `Live Z adjustment`, `Home Z offset`, `Back`, `Stop`, `Bed`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration

Outgoing authored navigation targets (sample): `homing.yaml`, `probe.yaml`, `babystep.yaml`, `z-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1128/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3109/−335).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+301/−2446).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+30/−66).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+9/−9).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+17/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+54/−43).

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

Catalogue case 413. This is a calibration hub, not a mesh viewer. At 800×480 small left-aligned state lines precede four full-width controls, leaving a substantial lower gap. At 360 all four fit with the two-line title and little room for extra decoration. At 256×144 the initial view ends after Reported Z: 30 mm; at 640×172 Live Z adjustment is visible and Home Z offset is below the boundary. The continuation cues suggest intentional overflow. A simulated Z value does not establish homing, probe contact or a usable calibration result. Neither a sampled distribution nor a probe matrix is supplied for the historical histogram or leveling_heatmap proposals. Proposal 1: card · accept | n6–n12 | On 800 use two equal columns for Reference and profile-gated Probe observation, then a full-width reported-Z group with independent Live Z adjustment and Home Z offset buttons. Use small padding, no repeated header, and grow visible peers. On 640 try paired prerequisite/action groups side by side; retain single-column order on round and micro. | Associates each reading with its next action and recovers horizontal space without combining commands. Proposal 2: key_value · accept | n10 | Bind an inline Reported Z pair to the existing slot value and unit only when known and non-null; explicitly render Stale or No reading otherwise. Use stacked layout for long signed values where necessary. | Separates telemetry from the adjustment destination without imposing a fixed numeric unit. Proposal 3: label · revise | n6, n8 | Keep the existing mapped machine.homed and probe expressions. Use mutually exclusive foreground and warning label instances for ordinary versus confirmed known_unhomed Z, with identical sizing and no extra focus stops. Retain wrapping primitive text where a label would not fit. Show probe text and its link only under the existing probe gate; distinguish open, triggered and unavailable without claiming an alarm. | The supplied label tone is a decode-time enum, not a bindable warning state. The three-way homing report and probe observation must not collapse to booleans. Proposal 4: scroll_area · accept | Reference through Home Z offset | Use one vertical fill viewport with a trailing affordance, no nested scrolling, and fixed external exits. Preserve existing continuous scrolling if already provided by the parent rather than doubling it. | Keeps offset access practical on 256 and 640 without shrinking rows further. Checks/uncertainties: Compare printer and probe independently enabled and disabled, configured Z aliases, homed/unhomed/unreported, triggered/open/unknown, zero or negative Z, missing units and stale values. A profile without printer must not gain Live Z adjustment. | Check small-padding card children and measured row minima; use existing compact surfaces rather than extra card layers if 360 loses a visible action. Confirm 640 pairing actually exposes more usable content, and the 256 scroll affordance never covers the last focused row. | Traverse Reference, Probe observation, Live Z adjustment and Home Z offset by touch, keyboard, encoder, joystick and buttons. Each must push homing.yaml, probe.yaml, babystep.yaml or z-offset.yaml as applicable, without issuing a command. Verify return and resize restoration. | No mesh data, recorded probe sequence or confirmed probe operation is present. Actual scroll accessibility and changing source freshness cannot be established from the four static samples. The supplied n10 slot does not identify a work or machine frame.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/leveling.yaml 4 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/leveling.yaml 6 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/leveling.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/leveling.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/leveling.yaml 2 53.6 x 3.8

### Historical comparison or proposal — panel-random-check.html #s20
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s20). Historic evidence; reconcile actual current revision before acting.

Bed and calibration: Identical · 0 pixels changed (0.00%) Both views show the same unknown reference and calibration actions.

### Historical comparison or proposal — screen-layout-trials.html #saved5
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved5). Historic evidence; reconcile actual current revision before acting.

Bed and calibration: Tiny navigation labels were competing with the readings. Larger text separates actions from the reported Z position.

### Existing Markdown review (recorded at earlier revision) — leveling.md
Source: [leveling.md](../../../docs/research/screen-reviews/universal-small/leveling.md). Historic evidence; reconcile actual current revision before acting.

# Bed and leveling Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a89cbce0d8d3e92c233967a28ff35d10fb4545de177ea2d41cf788e5a9cb30f4`). The title still truncates, but all three links, the disabled Mesh bed leveling action and the explanatory copy fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop Three navigation labels, the disabled mesh control and the full machine-specific routine advisory fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `673b7539fed0738161f7cbffcfc4a163ad229a35601f3f86d613d10e81fda701`. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/leveling.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `10830ada929e4417e93b474c5d0d56eea868cd66e09d0997b371382981a47a8b`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M155 point-of-choice timing
Thirteen native cloud cases open Live Z and Home Z as distinct routes with Back. The baseline choice labels omit timing; isolated literal candidate says Live Z now / Home Z at homing and preserves exact focused rectangles, routes and Back. The two round 240 choices require scroll into focus in both versions. No source adoption or machine effects; pixel text fitting and hardware pending. [Replay and exact patch](../../../docs/research/shift-notes-iris-20261224/M155-TIMING-CHOICE-CLOUD-20261229.json).
