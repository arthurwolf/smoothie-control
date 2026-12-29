# Manual movement — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `universal-large-motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f74be0db08ba41767b5e8fb3b2f45e8474d2614bbd06066bf347a47db2727078` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Manual movement hub leading to jogging each axis, homing, work coordinates, Z offset and probe.

- Root kind: `container`.
- Component/node kinds in current source: `button` (106), `navigate` (106), `text` (90), `container` (87), `menu_link` (8), `back` (6), `icon` (6), `axis_jog_steps` (4), `axis_pad` (4), `divider` (4), `z_control` (4), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Manual movement`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Jog X`, `Jog Y`, `Jog Z`, `Jog A`, `Jog B`, `Jog C`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `(machine.configured_axes.X ?? "x")`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Exact Y" : "Exact"`.
- Current variant roots: 5 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`; `{"min_width": 720, "min_height": 360, "shape": "rect", "priority": 30}`; `{"min_width": 560, "min_height": 440, "shape": "rect", "priority": 31}`; `{"min_width": 720, "min_height": 440, "shape": "rect", "priority": 35}`; `{"min_width": 800, "min_height": 360, "shape": "rect", "priority": 36}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement
- Universal workspace > [Job] Job > [Motion] Manual movement
- Universal workspace > [Coordinates] Axis positions > [Motion] Manual movement

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `settings.yaml`, `shared/machine-v1/motion/jog-axis.yaml`, `filament.yaml`, `homing.yaml`, `work-offset.yaml`, `z-offset.yaml`, `probe.yaml`, `preferences.yaml`, `motion-step-menu.yaml`, `absolute-move.yaml`, `stop.yaml`.

Direct incoming source references (83, not a reachability claim): [alarms.md](alarms.md), [axis-info.md](axis-info.md), [babystep.md](babystep.md), [connection-review.md](connection-review.md), [connection.md](connection.md), [console.md](console.md), [coordinate-center.md](coordinate-center.md), [coordinate-g59-1.md](coordinate-g59-1.md), [coordinate-g59-2.md](coordinate-g59-2.md), [coordinate-g59-3.md](coordinate-g59-3.md), [coordinate-system.md](coordinate-system.md), [coordinate-systems.md](coordinate-systems.md), [diagnostics.md](diagnostics.md), [discovery.md](discovery.md), [drawing-preflight.md](drawing-preflight.md), [extensions.md](extensions.md), [fan.md](fan.md), [fans.md](fans.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1555/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+48/−8).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+72/−24).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5812/−642).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1832/−4994).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+56/−97).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+168/−111).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+170/−40).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3842/−3750).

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

Catalogue case 333. The 800×480 direct-control root has a crowded small XY wheel with overlapping-looking signed ring labels, a Z readout of 30.00 mm and a very narrow Current position column whose No reading lines are visibly cut. Waiting for status contradicts an apparently current numeric Z. At 360 the menu-only root shows Jog X/Y/Z/A, Filament setup and Reference, with separate XY map. At 640×172 the first jog row is bisected; the 256×144 body is effectively replaced by XY map and exits. These roots have different actions, not merely different arrangement. Proposal 1: axis_pad · revise | motion_xy_wheel | Trial the 200 px medium wheel only after reserving a readable configured-axis band, Z group and reachable navigation. Preserve mapped axis_x/y, feed 300, max_step 10 and show_home false. Keep the complete outer enabled_when, add verified nonnull/fresh source checks and require service-level feed/travel validation. Test the actual 14% corner selector hits and retain the existing menu-only alternative where geometry or input cannot safely separate scrolling from a jog. | The axis_pad template permits Idle or Jog, sends from pointer press and encoder adjust, and its internal travel checks can pass when a configured bound is absent. Merely enlarging the wheel does not establish safe dispatch. Proposal 2: z_control · revise | motion_z_control | Show the direct_steps control only with verified matching Z telemetry and supported limits policy; render a separate unavailable/stale presentation otherwise rather than binding a null value. Retain feed 60, maximum 10, confirm_above 10, show_home false and all outer guards. Confirm service-side limits; do not invent a floor or assume the default −1000 protects the machine. | z_control.value falls back to machine.axes when its binding returns null; its readout lacks an independent validity gate. min_z is a decode-time number and cannot be live-bound to arbitrary per-machine limits. Proposal 3: key_value · accept | motion_position_x–motion_position_c | Show the visible primary axes together above direct controls with short labels and mono values; use actual axis_slots values only under the existing timestamp/validity/unit checks. Retain the pure-lathe X radial/Z longitudinal treatment, no invented Y, and compact secondary rows. Bind Exact's caption to the same resolved axis used in n52's argument. | Makes position and intended exact-entry axis identifiable without a clipped side list. Proposal 4: alert · revise | Jog unavailable | Derive one local nonclosable warning per affected group from the effective predicates including both XY readings, representable feed and machine/job restrictions. Preserve exact navigation even while motion is blocked. Use the established stale-position warning/help pattern only if an actual help destination is available. | The existing blocker prioritizes X freshness but can miss stale Y and feed-limit failures. The supplied data does not expose a generic authorization outcome. Proposal 5: scroll_area · accept | Jog X | Keep all visible Jog and setup links in one continuous viewport; reserve Exact/XY map and exits outside where practical. For constrained retained layouts use a compact utility rail rather than leaving a few pixels of menu height. Preserve lathe XY-map exclusion and all push arguments. | Makes the full movement hub reachable without scrolling individual buttons or reducing hit targets. Checks/uncertainties: Simulate all segment signs and rings, missed touches, drag initiation, encoder selection and up to five detents. Steps equal to 10 are not double-confirmed by the template's strict greater-than comparison. Verify no Home request or duplicate jog. | Exercise X/Z pure lathe with radial/longitudinal semantics, mixed roles, stale Y, removed selected Y, all job exclusions, permissions and reconnect. Check Exact's resolved axis and entry=exact, XY-map exclusion, every jog and setup push. | Measure native and Wasm geometry, continuation, physical focus, scroll isolation and rail consistency across Job/Motion/Settings. | The cause of the contradictory simulated readings, full root selectors, service travel protections and physical wheel usability are unseen. The historical joystick would change fixed-step and release semantics and is unsuitable.

### Historical comparison or proposal — architecture-rework.html #fix32
Source: [architecture-rework.html](../../../docs/architecture-rework.html#fix32). Historic evidence; reconcile actual current revision before acting.

Keep a consistent navigation rail: The wide Motion layout starts at 800 pixels. The workspace check locates links inside the rail and follows one to another page. It also checks whether changing a time estimate moves any of the four links.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/motion.yaml 15 27.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/motion.yaml 24 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/motion.yaml 15 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/motion.yaml 19 0.0 x 6.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/motion.yaml 24 5.0 x 5.0

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-5
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-5). Historic evidence; reconcile actual current revision before acting.

Absolute move: The movement workflow gains a work-area map. It distinguishes the reported XY position from the chosen target and shows a travel line when fresh telemetry confirms movement. Earlier workflow shown on Manual movement . Session transcript line 39705. Absolute move labels last-reported coordinates and draws the travel line only when fresh position telemetry confirms motion. Before route examples/interface-sets/universal-large/motion.yaml · source SHA-256 0613ff1faac0da1368f43d27f314e44b62c1f518c7b0c9f192ac577168f3b0c2 After route examples/interface-sets/universal-large/absolute-move.yaml · source SHA-256 fd19b969e4e55c7e44b953a29cb43bcf3756cf5181945f2f7f325dcb68a791c5

### Historical comparison or proposal — astra-screen-design.html #motion-6-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#motion-6-4). Historic evidence; reconcile actual current revision before acting.

A compact jog grid with a readable setup list: Fixed workspace rail Manual movement starts with choosing an axis. Center the paired jog tiles and tighten their grid so setup actions appear sooner on square displays. Use smaller inline labels for the longer setup actions to avoid the awkward stacked Work coordinates icon and clipped positioning labels. On narrow portrait displays, let the action rows absorb unused space above Back, Map and Stop. On wide panels, reduce list gaps while retaining button height and left-aligned scanning. Keep round, micro landscape and dedicated action-rail layouts unchanged. The large sidebar gets a centered state and an inline progress reading. The supplied frames do not establish live axis values, conditional movement-pad visibility, focus reveal, alarm states or rail continuity between destinations. Check companion frames and populated fixtures, including additional configured axes. Verify unpictured roots and the Universal Large eligibility threshold above 800 × 600 separately from the generator minimum of 600 × 400. Related wide-screen columns would require structural changes beyond this patch.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../docs/research/screen-reviews/universal-large/motion.md). Historic evidence; reconcile actual current revision before acting.

# Manual movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `5c9dff44c593fe49c282115e93eefaec70c0ff94f239179666f3b47dabffca1a`). The heading truncates. Fine positioning, Travel positioning and Jog X fit. The following link meets the historical marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop All ten movement and reference destinations fit beside the sidebar. The footer stays clear. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `3dda98f15baaddd0d07f5cfdc51cc3dab601356b1b105184db7d4d3684df9b30`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `007e2d4ae0b1b81ecdbcda9267fc136d5d2dea370f3a0f0b88929f3bf038dcce` for universal-large. The first four movement links fit. Jog Z reaches the scroll edge above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.
