# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `universal-small-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `925fa56b3edd4b82a7c7a4f83e0ac5e9c9fd4df2951acf2cc9eaebd8b1761252` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Root kind: `container`.
- Component/node kinds in current source: `button` (36), `container` (24), `navigate` (24), `text` (24), `back` (6), `machine_request` (6), `refresh_status` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Probe and reference`, `Probe routines`, `Probe signal unavailable`, `Reported Z unavailable`, `Active system: Unavailable`, `Inspect work systems`, `Refresh`, `Refresh controller status`, `Select work system`, `Back`, `Stop`, `Probe`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Probe] Probe and reference
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Probe] Probe and reference
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Probe and reference] Probe and reference

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/groups.yaml`, `coordinate-systems.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [leveling.md](leveling.md), [motion.md](motion.md), [observation-center.md](observation-center.md), [peripherals.md](peripherals.md), [stock.md](stock.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1224/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2359/−497).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+95/−2001).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+30/−66).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−14).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+8/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+551/−74).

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

Catalogue case 439. The probe signal and frame are unavailable in every sample, although the simulated Z value is 30 mm. On 800×480 the Z and active system have less emphasis than the very broad Inspect, Refresh and Select actions. The 360 signal wraps into two lines and the three buttons fit tightly. The 256×144 view cuts the later action at a scroll edge, and the 640×172 bar fits all three with tiny captions. Probe routines is absent from the fixture, not necessarily unsupported. Neither a leveling_heatmap nor histogram is backed by a mesh or sample series; the historical tooltip/popover and transient success suggestions are not substitutes for a persistent observation. Proposal 1: status_led · accept | n6 | Use a small steady lamp only for a configured probe with a reported triggered or open state, on for triggered, with an accessible Probe triggered label and adjacent explicit current text. Omit the lamp in unknown or stale states. Preserve the existing signal absence message and avoid claiming any interlock. | Improves quick recognition during contact checks without a misleading unlit unknown lamp. Proposal 2: key_value · revise | n7/n8 | Use short literal labels and independent bindings.value with full sign and unit, preserving known integral work_offset 1–9 and G59.1–G59.3 mapping. Prefer compact inline values on 360 if measured to fit; retain centered wrapping primitives when better. Show stale separately from no reading, and do not derive homing from position. | Stacking both key_value pairs on the already full round body adds height and aligns them to start. A known slot is not proof that Z is a work coordinate or that it is referenced. Proposal 3: panel · revise | Probe and reference | Use a plain two-column presentation on 800 and trial it on 640, grouping status and Refresh in one column and inspection/selection in the other. Retain a full-size Probe routines button under both existing flags. Add a pending-only repeat guard to Refresh after confirming delivery ownership, retaining manual refresh_status and mapped text. Keep compact layouts focused on the first useful observation and route. | The existing n10 has no shown pending enabled_when, and the supplied status source does not establish a subscription cadence. Reorganizing controls must not hide the conditional gallery route or alter its guards. Proposal 4: scroll_area · accept | Inspect work systems / Select work system | Use one continuous action viewport in overflowing roots, with title and fixed exits outside, a trailing cue and no internal button scrolling. | Makes the last frame action accessible without further reducing target height. Checks/uncertainties: Exercise probe profile true/false and probing.available separately, signal open, triggered, absent or unexpected. Use a quoted 'on' binding for the known-state lamp and accessible name; no contact state indicates authorization or issues a probe command. | Test mapped Z, signed extremes, missing units, stale frames and all work-system values. Inspect and Select must push coordinate-systems.yaml and work-offset.yaml respectively. The catalogue pushes shared/machine-v1/probing/groups.yaml only. | Check touch, wheel, keyboard, rotary, buttons and joystick access to the final row; preserve fixed exits, focus, resize and recovery. Compare pending, no reply, not sent and fresh observations independently. | No routines-enabled, valid-frame or known signal render is supplied. Signal freshness, exact source mapping and automatic update support need confirmation. A routine-specific schematic belongs on a verified operation choice, not this generic signal view.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/probe.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/probe.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../docs/research/screen-reviews/universal-small/probe.md). Historic evidence; reconcile actual current revision before acting.

# Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `30f97d24e786947288c479eacd627326ec258f29af70c8940a025cb6b624321a`). The truncated heading is followed by the unknown probe input, simulated Z position, and refresh control. The disabled probe cycle and its explanatory text fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The complete machine-specific routine guidance is visible. The unset probe reading, populated Z reading and disabled Run probing cycle control remain distinct. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `1959420be6d73193b0f657a414ec923ff1330a7692442c2e547a2988de13a617`. ## Historical compact observation and editor review 256×144 engine viewport, retained browser preview, synthetic fixture. The unset probe input and simulated Z reading of 30 fit. Refresh begins below the scroll boundary. No control was activated. JPEG SHA-256 `9d7e0cb3e0b555c5423b12a32d159e25043b0d07624269140a504af5f76500f8`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M149 / M150 native cloud replay
Exact authored Probe screens: 10 synthetic viewport/family cases, three independently named observation subjects correct, pending/no-reply/not-sent and retry verified. Acknowledgement initially returns to Refresh without visible success. Simple Refreshed candidate rejected (old connection success persisted); epoch-guarded candidate using existing native receipt shows Refreshed on all 10 and resets on controller replacement. Late old-session acknowledgement becomes No reply. Shared YAML remains unchanged; source proposal and runtime bounds/text only, visual/hardware acceptance pending. [Evidence and exact patch](../../../docs/research/shift-notes-iris-20261224/M149-M150-PROBE-REFRESH-CLOUD-20261229.json).

### 2026-12-29 · M150 timestamp and M151 navigation
The extended isolated candidate adds last successful status-check age, keeping it visible through a later failed attempt while the Refresh control shows No reply. Ten native runtime cases show Checked now, Checked 5s ago, and Not checked on controller replacement, with the age line fully inside its clip. The same ten verify separate inspect/selection routes, G55 detail and Back before and after the candidate without machine effects. Shared YAML not modified. [Timestamp and exact superseding patch](../../../docs/research/shift-notes-iris-20261224/M150-TIMESTAMP-CLOUD-20261229.json); [navigation replay](../../../docs/research/shift-notes-iris-20261224/M151-PROBE-ORIGIN-CLOUD-20261229.json). Visual/hardware acceptance remains pending.
