# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `universal-large-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `29605ea91e2e78e39963b9d1d6732f86673aa8bbb7e901ffea59f9dcfa78b4a9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `text` (24), `navigate` (20), `button` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `machine_request` (3), `refresh_status` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Probe and reference`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Probe routines`, `Probe signal unavailable`, `Reported Z unavailable`, `Active system: Unavailable`, `Inspect work systems`, `Refresh`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Probe] Probe and reference
- Universal workspace > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Probe and reference] Probe and reference
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Probe] Probe and reference

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `shared/machine-v1/probing/groups.yaml`, `coordinate-systems.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [leveling.md](leveling.md), [motion.md](motion.md), [observation-center.md](observation-center.md), [peripherals.md](peripherals.md), [stock.md](stock.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1717/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+28/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2761/−790).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+580/−3292).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+16/−35).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+112/−53).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+329/−38).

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

Catalogue case 349. At 800×480 Probe signal unavailable and Reported Z: 30 mm are centered while Active system: Unavailable is left-aligned above Inspect work systems, Refresh and Select work system. The 360 view reaches Refresh but not the final destination; the 640×172 bar initially shows only signal and Z, and 256×144 shows workspace metadata. Probe routines is conditional on both configuration and probing.available; it is not visible here. A reported Z position is neither a contact result nor evidence of a known work frame. Proposal 1: status_led · accept | n22 | Use a small nonblinking warning lamp with supported on binding machine.probe == 'triggered', visible only when the configured probe reports triggered or open. Keep explicit Probe triggered, Probe open and Probe signal unavailable text, including an accessible name. | Makes a contact transition noticeable without misrepresenting missing data as an untriggered sensor. Proposal 2: key_value · accept | n23 / n24 | Use foreground mono values for Reported Z and Active system, inline where wide and stacked where needed. Preserve known/non-null/unit tests and integer G54–G59.3 conversion, distinguishing stale and unavailable. Place them with the probe signal before probe_catalogue and its unchanged guards. | Separates reference identity from the Z observation without suggesting Z belongs to that frame. Proposal 3: alert · revise | n26 | Keep n26 visibly named Refresh with Checking… and a pending enabled_when exclusion for its own request. Render not_sent and uncertain in a short nonclosable warning separate from the probe observation. Preserve stale/unknown readings until the relevant observation changes and do not claim that an acknowledgment alone refreshed them. Do not invent automatic polling. | The displayed status_refresh_delivery is a delivery state, not a timestamp proving a fresh observation. The excerpt supplies no query correlation or subscription mechanism. Proposal 4: scroll_area · accept | n25–n27 | Use one vertical labeled viewport with readings first, followed by guarded routes and a reachable Refresh; keep exits outside. Use a short two-column readings/actions arrangement on the bar if measured fit permits. | Preserves Select work system access without clipping the observation group. Checks/uncertainties: Check configured probe absent, triggered, open, null and unexpected. Lamp must bind quoted on, require a meaningful accessible label and stay hidden for unrecognized states. Verify no implicit probe motion. | Test valid/signed Z and missing or stale values; exercise offset indices 1–9 and invalid/fractional reports. Keep work-system identity separate from the axis slot's unspecified coordinate frame. | Check both catalogue predicates and shared/machine-v1/probing/groups.yaml, coordinate-systems.yaml and work-offset.yaml pushes. Refresh alone issues refresh_status; verify no duplicate pending request. | Exercise touch, wheel, keyboard, rotary, joystick and buttons to the last route, Back through all callers, true overflow reveal, resize and supported rectangular workspace selection. | No operation-specific probe geometry, sampled heights, configuration of a mesh or save event is supplied. The historical heatmap, histogram, popover, tooltip and transient success proposals would add unsupported data or instruction. An isometric schematic belongs to verified routine choices, not this generic observation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/probe.yaml 3 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/probe.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/probe.yaml 7 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/probe.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #probe-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#probe-2-1). Historic evidence; reconcile actual current revision before acting.

A centered probe readout with refresh directly beneath: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the probe signal and reported Z together above Refresh so the operator can assess both at a glance. Move the round and tall narrow readouts into the usable middle of the display, and give their signal state stronger emphasis. On the shortest panels retain start-aligned scrolling and inline refresh controls, using more of the available height for the action. Preserve Back, Stop and the large interface’s independent navigation rail. The narrow portrait title lacks a symbol, which cannot be added through presentation fields. Unpictured roots, unavailable readings, long values, focus reveal and rail movement need companion renders. Verify that Refresh actually updates probe observations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../docs/research/screen-reviews/universal-large/probe.md). Historic evidence; reconcile actual current revision before acting.

# Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ee6509692f32f01510278c4447f4b3bbe098e701893e154a028c4dda822a7691`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The advisory loses its ending after “before adding”. The missing probe state, Z reading and disabled probing control are visible. [Shared sidebar sizing investigation](console.md#rebuilt-desktop-reproduction). Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `ca9fac05f790ac4ba00e322bd99d09e1400404079af86e3802987bb97dab79d2`. ## Rebuilt desktop advisory The rebuilt 1280×720 browser shows the complete advisory. The preview exposes this route while the controller remains disconnected. The matched replay uses the same disconnected preview features and 990 px width. The advisory ending and control placement were inspected. The advisory grew from 22.40625 to 44.796875 px and its last line is visible. Before PNG SHA-256 `b89ac617728142b5712c75499e4fc5635c71037bcd0ee0c26affa97b98d9bf8a`. No control was activated. [Shared repair and build provenance](console.md#verified-desktop-console-repair). Preview PNG SHA-256 `94a7632b16de24e883342bde1f0cd9f27b2086d77bd3079bd7594922f752e96e`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `3a915f6874d6cf76bd54da7e26f867092db214a2ec6b1ee1a9b8cf355c449450` for universal-large. The missing probe reading and Z position of 30 fit. The following control begins at the lower scroll edge, with both footer buttons visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M149 / M150 native cloud replay
Exact authored Probe screens: 10 synthetic viewport/family cases, three independently named observation subjects correct, pending/no-reply/not-sent and retry verified. Acknowledgement initially returns to Refresh without visible success. Simple Refreshed candidate rejected (old connection success persisted); epoch-guarded candidate using existing native receipt shows Refreshed on all 10 and resets on controller replacement. Late old-session acknowledgement becomes No reply. Shared YAML remains unchanged; source proposal and runtime bounds/text only, visual/hardware acceptance pending. [Evidence and exact patch](../../../docs/research/shift-notes-iris-20261224/M149-M150-PROBE-REFRESH-CLOUD-20261229.json).

### 2026-12-29 · M150 timestamp and M151 navigation
The extended isolated candidate adds last successful status-check age, keeping it visible through a later failed attempt while the Refresh control shows No reply. Ten native runtime cases show Checked now, Checked 5s ago, and Not checked on controller replacement, with the age line fully inside its clip. The same ten verify separate inspect/selection routes, G55 detail and Back before and after the candidate without machine effects. Shared YAML not modified. [Timestamp and exact superseding patch](../../../docs/research/shift-notes-iris-20261224/M150-TIMESTAMP-CLOUD-20261229.json); [navigation replay](../../../docs/research/shift-notes-iris-20261224/M151-PROBE-ORIGIN-CLOUD-20261229.json). Visual/hardware acceptance remains pending.
