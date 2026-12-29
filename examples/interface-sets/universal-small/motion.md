# Manual movement — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `universal-small-motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3d718bb17794fe7e1f0dd5605ab1d5eab302efcf53ef9a8fce886f2d85ec3bb4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Manual movement hub leading to jogging each axis, homing, work coordinates, Z offset and probe.

- Root kind: `container`.
- Component/node kinds in current source: `button` (138), `navigate` (130), `container` (70), `text` (44), `back` (8), `icon` (7), `axis_jog_steps` (2), `axis_pad` (2), `z_control` (2).
- Current visible labels from authored roots (sample, not a render): `Manual movement`, `Jog X`, `Jog Y`, `Jog Z`, `Jog A`, `Jog B`, `Jog C`, `Filament setup`, `Reference`, `Work system`, `Z offset`, `Probe`, `Exact preset`, `Fine · 0.01 mm`, `Coarse · 1 mm`, `Back`.
- Addressable binding references (sample): `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `(machine.configured_axes.X ?? "x")`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Exact Y" : "Exact"`.
- Current variant roots: 7 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_width": 720, "min_height": 360, "shape": "rect", "priority": 30}`; `{"min_width": 560, "min_height": 440, "shape": "rect", "priority": 31}`; `{"max_height": 240, "min_height": 160, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 37}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement
- Machine dashboard > [Tasks] Drawing preparation > [Media] Align media > [Motion] Manual movement
- Machine dashboard > [Tasks] Drawing preparation > [Pen] Pen and media > [Motion] Manual movement

Outgoing authored navigation targets (sample): `jog-axis.yaml`, `filament.yaml`, `homing.yaml`, `work-offset.yaml`, `z-offset.yaml`, `probe.yaml`, `preferences.yaml`, `motion-step-menu.yaml`, `absolute-move.yaml`, `stop.yaml`.

Direct incoming source references (6, not a reachability claim): [extensions.md](extensions.md), [home.md](home.md), [jog-axis.md](jog-axis.md), [media-load.md](media-load.md), [pen.md](pen.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+981/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−6).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4402/−402).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+134/−343).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−58).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+47/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+153/−23).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1843/−522).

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

Catalogue case 423. The 800×480 simulation exposes a material contradiction: Waiting for status and four No reading entries sit beside a disabled Z control displaying 30.00 mm. The wheel's small concentric labels are crowded. Only Jog X is fully visible before the scroll cue, while Exact and XY map have a fixed helper row. The 360, 256×144 and 640×172 variants are navigation-first with XYZ, A and setup links; the short bar has a fixed map above them. Existing axis_pad, axis_jog_steps and z_control are not interchangeable with an analog joystick: the latter can request two axes on release, including canceled touches. Applying it here would change motion semantics. Proposal 1: alert · revise | n9, motion_xy_wheel, motion_x_steps, motion_z_control | Use exclusive visible_when branches for a validated numeric Z control versus an unavailable readout; retain enabled_when and show_home:false. Validate mapped non-null mm observations and original job, timestamp, capability, feed and limit rules. Derive axis-specific reasons for X/Y/Z and lathe X, sharing only genuinely common blockers. Use compact nonclosable warning treatment for stale positions and normal text for waiting. | A null z_control value falls back to machine.axes; its disabled prop is not bindable. axis_pad's event checks allow Idle or Jog and do not independently enforce the full outer job/freshness gates. Shared messages currently inspect X rather than stale Y. Proposal 2: key_value · revise | motion_position_x through motion_position_c | Keep the six independent slot expressions and visibility conditions, including lathe-only filtering. On wide roots use inline foreground pairs; on compact roots put measured passive position text with its corresponding axis link where all primary axes still fit. Preserve exact signed digits, actual units and stale versus missing text. Do not infer work or machine frame or radial conversion. | key_value works for bounded rows but not a simultaneous heading, centered compact measurement and button hit surface. Dynamic mapping presence differs from an available observation. Proposal 3: label · revise | n9 / n52 | Keep the button and its exact push. Bind the displayed axis to the same eligible resolution as its argument; if retained Y is no longer valid disable and explain it. Use an independent short active-axis label only while the pad is eligible. Preserve no-axis and lathe-only behavior. | n52 is a navigation button with dynamic text, not a label. A retained Y selection must not silently switch target after remapping. Proposal 4: panel · accept | Current position / Jog X | On 800 use stretched, compact direct-control and reading regions, then distribute visible Jog X–C links in equal-width rows before auxiliary actions. Do not reduce wheel hit geometry or Z direction separation. Keep compact variants navigation-first with their existing fixed map action. | Exposes more than one jog choice before scrolling without introducing another movement controller. Proposal 5: scroll_area · revise | Jog X through Coarse · 1 mm | Maintain distinct nonoverlapping direct-control and destination regions at 800. Use one labeled fill viewport for links, with fixed helpers/exits and no nested vertical scroll. Do not introduce swipe initiation over a live pad; verify host gesture arbitration separately. | A vertical scroller containing the pad can conflict with its press event, which may already dispatch a jog before a drag is classified as scrolling. Checks/uncertainties: Capture disabled and active wheel touches, travel limits, feed clamping, five-detent limit, lathe X and direct Z ±0.1/1/10, no home. Check that 10 is not assumed to require confirmation when confirm_above is 10. | Test 0–6 axes, stale Y, unknown Z, remapping, active job, lost authorization, resize and recovery. Confirm exact and axis link arguments, Fine/Coarse modes, preferences and gated filament/probe routes. | Verify touch, wheel, keyboard, buttons and joystick focus cannot accidentally jog during scrolling or navigation. | Only waiting and compact navigation states are pictured; pad hit arbitration, service safeguards, frame contract, root selectors and observed Z provenance are unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/motion.yaml 13 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/motion.yaml 24 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/motion.yaml 15 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/motion.yaml 24 5.0 x 5.0

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../docs/research/screen-reviews/universal-small/motion.md). Historic evidence; reconcile actual current revision before acting.

# Manual movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `395e7dbd29993369d9a67e0b8a4d3918256ce6e920c7cfc37c975e4ffb745f31`). The full title, fine and travel choices, the four axis links, Home axes and Work coordinates fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop All ten destinations fit in the compact central menu, with a large empty region above the fixed footer. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `27cdb1866a6658f181b5099a4a2bc433a910a418e8c6a94a73e524d002f0390a`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e1153c9bbd284582de9690f60eb9f54b2c1fc4d76f52665a07be622c27825759` for universal-small. The first four movement links fit. Jog Z reaches the scroll edge above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.
